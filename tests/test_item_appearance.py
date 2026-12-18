import unittest
import re
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import AsyncMock, Mock

from test_runtime_features import build_world
from worlds.sfa import item_appearance as appearance
from worlds.sfa.items import ALL_ITEMS_TABLE
from worlds.sfa.locations import LOCATION_SHOP, LOCATION_TABLE
from NetUtils import NetworkItem


class ItemAppearanceTests(unittest.IsolatedAsyncioTestCase):
    def context(self):
        return SimpleNamespace(
            slot=1,
            team=0,
            server_seed_name="appearance-test",
            server_locations={location.id for location in LOCATION_TABLE.values()},
            locations_info={},
            item_names=SimpleNamespace(lookup_in_slot=Mock(return_value="Sun Stone")),
            player_names={1: "Local Fox", 2: "Other Fox"},
            _native_policy_ready=True,
            _mp_hud_icon=True,
            send_msgs=AsyncMock(),
        )

    def test_all_reward_and_inventory_icons_have_resident_sources(self):
        source = (Path(__file__).resolve().parents[1] / "native/src/global_item_icons.inc").read_text()
        entries = source.split("g_globalIcons[] = {", 1)[1].split("};", 1)[0]
        resident = {int(value, 16) for value in re.findall(r"\{(0x[0-9A-F]+), 0\}", entries)}
        expected = set(appearance.ITEM_TEXTURES.values())
        self.assertEqual(resident, expected | {0x181, 0x182, 0xBC6, 0xBD3, 0xBD5, 0xBD7})

    def test_every_local_item_has_a_native_icon(self):
        self.assertEqual(
            {item.name for item in ALL_ITEMS_TABLE.values()}, appearance.ITEM_TEXTURES.keys()
        )
        self.assertTrue(all(texture > 0 for texture in appearance.ITEM_TEXTURES.values()))
        self.assertEqual(appearance.ITEM_TEXTURES["Sun Stone"], 0x3A8)
        self.assertEqual(appearance.ITEM_TEXTURES["MP Upgrade"], 0x7FFE)
        self.assertEqual(appearance.ITEM_TEXTURES["FireFly"], 0xBD9)
        self.assertNotEqual(appearance.ITEM_TEXTURES["FireFly"], appearance.ITEM_TEXTURES["FireFly Lantern"])
        self.assertNotEqual(appearance.ITEM_TEXTURES["MP Upgrade"], appearance.ITEM_TEXTURES["Magic Refill"])
        self.assertEqual(appearance.ITEM_TEXTURES["Tricky (Progressive)"], 0xBDB)
        self.assertEqual(
            len(
                {
                    appearance.ITEM_TEXTURES[appearance.ITEMS_BY_ID[item].name]
                    for item in (ALL_ITEMS_TABLE[name].id for name in ("Fire Blaster", "Staff Booster", "Freeze Blast", "Ground Quake", "SharpClaw Disguise", "Portal Device", "Super Ground Quake"))
                }
            ),
            7,
        )

    def test_access_rewards_on_fuel_cells_use_the_shop_map_sprite(self):
        ctx = self.context()
        location = LOCATION_TABLE["TTH: Queen Cave Fuel Cell"].id
        for name in ("Dinosaur Planet Access", "DarkIce Mines Access", "CloudRunner Fortress Access",
                     "Walled City Access", "Dragon Rock Access", "Fuel Cell"):
            command = appearance.appearance_command(ctx, NetworkItem(ALL_ITEMS_TABLE[name].id, location, 1))
            self.assertEqual(int(command.split()[5]), 0xC19 if name == "Fuel Cell" else 0xC72, name)

    def test_magic_hud_icon_is_negotiated_with_the_native_bridge(self):
        ctx = self.context()
        location = LOCATION_TABLE["TTH: Queen Cave Fuel Cell"].id
        reward = NetworkItem(ALL_ITEMS_TABLE["MP Upgrade"].id, location, 1)
        for supported, texture in ((False, 0xC0E), (True, 0x7FFE)):
            ctx._mp_hud_icon = supported
            self.assertEqual(int(appearance.appearance_command(ctx, reward).split()[5]), texture)
        del ctx._mp_hud_icon
        self.assertEqual(int(appearance.appearance_command(ctx, reward).split()[5]), 0xC0E)

    def test_recipient_controls_foreign_icons_even_for_other_sfa_players(self):
        ctx = self.context()
        location = LOCATION_TABLE["TTH: Queen Cave Fuel Cell"].id
        for player, item, texture in ((1, ALL_ITEMS_TABLE["Sun Stone"].id, 0x3A8), (2, ALL_ITEMS_TABLE["Sun Stone"].id, -1), (2, 123456, -1)):
            reward = NetworkItem(item, location, player)
            command = appearance.appearance_command(ctx, reward)
            fields = command.split()
            self.assertEqual(int(fields[5]), texture)
            self.assertEqual(bytes.fromhex(fields[6]).decode(), "Sun Stone")
            self.assertEqual(bytes.fromhex(fields[7]).decode(), ctx.player_names[player])
            ctx.item_names.lookup_in_slot.assert_called_with(item, player)
        ctx.server_locations.clear()
        self.assertIsNone(appearance.appearance_command(ctx, reward))

    def test_item_link_groups_that_include_this_player_use_local_icons(self):
        ctx = self.context()
        ctx.slot_concerns_self = lambda player: player in (1, 3)
        ctx.player_names[3] = "Shared SFA Items"
        location = LOCATION_TABLE["TTH: Queen Cave Fuel Cell"].id
        command = appearance.appearance_command(ctx, NetworkItem(ALL_ITEMS_TABLE["Sun Stone"].id, location, 3))
        self.assertEqual(int(command.split()[5]), 0x3A8)
        self.assertEqual(bytes.fromhex(command.split()[7]).decode(), "Shared SFA Items")

    def test_shop_names_and_icons_use_the_scouted_reward(self):
        ctx = self.context()
        for player in (1, 2):
            ctx.locations_info = {
                location.id: NetworkItem(ALL_ITEMS_TABLE["Sun Stone"].id, location.id, player)
                for location in LOCATION_SHOP.values()
            }
            pending = dict(appearance.pending_appearances(ctx))
            self.assertEqual(len(pending), 26)
            for command in pending.values():
                fields = command.split()
                self.assertEqual(int(fields[5]), 0x3A8 if player == 1 else -1)
                self.assertEqual(bytes.fromhex(fields[6]).decode(), "Sun Stone")
                self.assertEqual(bytes.fromhex(fields[7]).decode(), ctx.player_names[player])
        ctx._appearance_sent = pending
        self.assertFalse(list(appearance.pending_appearances(ctx)))
        location = next(iter(LOCATION_SHOP.values())).id
        ctx.locations_info[location] = NetworkItem(ALL_ITEMS_TABLE["Sun Stone"].id, location, 1)
        self.assertEqual([item[0] for item in appearance.pending_appearances(ctx)], [location])

    def test_names_cannot_inject_protocol_commands_or_game_text_controls(self):
        text = appearance.display_text("\x00Sun\n Stone\uf8ff\u202e" + "界" * 200, 255)
        self.assertNotIn("\n", text)
        self.assertNotIn("\uf8ff", text)
        self.assertLessEqual(len(text.encode()), 255)
        self.assertEqual(appearance.display_text("", 95), "Unknown")

    async def test_scouts_include_only_seed_locations_and_never_create_hints(self):
        for mode, count in (("all_items", 26), ("no_map", 6), ("nothing", 0)):
            multiworld = build_world(1, shop_locations=mode)
            ctx = self.context()
            ctx.server_locations = {
                location.address for location in multiworld.get_locations(1) if location.address
            }
            await appearance.request_scouts(ctx)
            await appearance.request_scouts(ctx)
            ctx.send_msgs.assert_awaited_once()
            packet = ctx.send_msgs.call_args.args[0][0]
            self.assertEqual(packet["create_as_hint"], 0)
            shop = {location.id for location in LOCATION_SHOP.values()}
            self.assertEqual(len(set(packet["locations"]) & shop), count)
            ctx.server_seed_name = "different-seed"
            await appearance.request_scouts(ctx)
            self.assertEqual(ctx.send_msgs.await_count, 2)
