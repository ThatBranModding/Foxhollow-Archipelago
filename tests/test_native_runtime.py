from pathlib import Path
from argparse import Namespace
import os
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "build/client-runtime"))
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"

from worlds.sfa import foxhollow_backend as backend
from worlds.sfa import player_hooks
from worlds.sfa import SFAClient as client
from worlds.sfa.addresses import MAGIC_CAVE_ID, THORNTAIL_HOLLOW_ID
from worlds.sfa.bit_helper import GameBit
from worlds.sfa.items import ITEM_STAFF
from worlds.sfa.world import SFAWorld
from BaseClasses import CollectionState, MultiWorld


class NativeRuntimeTests(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        backend.enable(True)
        backend.reset_connection()
        backend.writes.clear()
        for data in backend.banks.values():
            data[:] = bytes(len(data))

    async def test_forcepoint_and_cape_bafomdads_use_direct_collection_flags(self):
        cape = client.LOCATION_TABLE["CC: Magic Cave Rock BafomDad"]
        ocean = client.LOCATION_TABLE["OFP: Second Visit Upper Ledge BafomDad"]
        self.assertEqual(backend.retail_gamebit_id(2, 0x90A, 1), 0x750)
        context = SimpleNamespace(
            server_locations={cape.id, ocean.id}, locations_checked=set(),
            checked_locations=set(), received_items_id=[],
            foxhollow_state={"pickup_events": 0}, send_msgs=AsyncMock(),
        )
        backend.state.update(runtime_map=21, pending_map=21, map_loaded=1, seq=0)
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            GameBit(0x705).set_bit(True)
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            ocean.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {ocean.id})
            cape.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {ocean.id, cape.id})

    async def test_cape_magic_upgrade_and_well_report_independent_flags(self):
        magic = client.LOCATION_TABLE["CC: Magic Upgrade"]
        well = client.LOCATION_TABLE["CC: Cannon Wall Under Wooden Walkway Cheat Token Well"]
        bafomdad = client.LOCATION_TABLE["CC: Magic Cave Rock BafomDad"]
        self.assertEqual(backend.retail_gamebit_id(2, 0x12, 1), 0x1B6)
        self.assertEqual(backend.retail_gamebit_id(2, 0x8CD, 1), 0x713)
        context = SimpleNamespace(
            server_locations={magic.id, well.id, bafomdad.id}, locations_checked=set(),
            checked_locations=set(), received_items_id=[],
            foxhollow_state={"pickup_events": 0}, send_msgs=AsyncMock(),
        )
        backend.state.update(runtime_map=29, pending_map=29, map_loaded=1, seq=0)
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            well.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {well.id})
            magic.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {well.id, magic.id})
            bafomdad.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {well.id, magic.id, bafomdad.id})

    async def test_dim_cell_checks_are_independent_of_keys_and_each_other(self):
        gold = client.LOCATION_TABLE["DIM: Open Gold Cell"]
        silver = client.LOCATION_TABLE["DIM: Open Silver Cell"]
        context = SimpleNamespace(
            server_locations={gold.id, silver.id},
            locations_checked=set(), checked_locations=set(), received_items_id=[],
            foxhollow_state={"pickup_events": 0}, send_msgs=AsyncMock(),
        )
        backend.state.update(runtime_map=27, pending_map=27, map_loaded=1, seq=0)
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            GameBit(0x03DA).set_bit(True)
            GameBit(0x03DC).set_bit(True)
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            gold.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {gold.id})
            silver.game_bit.set_bit(True)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {gold.id, silver.id})

    async def test_lightfoot_results_use_full_recorded_times(self):
        tracking = client.LOCATION_TABLE["LFV: Tracking Test"]
        strength = client.LOCATION_TABLE["LFV: Test of Strength"]
        cases = (
            (tracking, ((0, False), (8548, True), (8549, True), (14999, True),
                        (15000, False), (15001, False), (65535, False))),
            (strength, ((0, False), (198, True), (199, True), (200, True))),
        )
        for location, times in cases:
            for value, expected in times:
                with self.subTest(location=location.id, time=value):
                    location.game_bit.set_value(value)
                    backend.writes.clear()
                    self.assertEqual(location.is_checked(), expected)
                    self.assertEqual(location.game_bit.get_value(), value)
                    self.assertFalse(backend.writes)

    async def test_lightfoot_saved_results_send_without_replaying(self):
        tracking = client.LOCATION_TABLE["LFV: Tracking Test"]
        strength = client.LOCATION_TABLE["LFV: Test of Strength"]
        context = SimpleNamespace(
            server_locations={tracking.id, strength.id},
            locations_checked=set(),
            checked_locations=set(),
            received_items_id=[],
            foxhollow_state={"pickup_events": 0},
            send_msgs=AsyncMock(),
        )
        backend.state.update(runtime_map=10, pending_map=10, map_loaded=1, seq=0)
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            tracking.game_bit.set_value(15001)
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            tracking.game_bit.set_value(8548)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {tracking.id})
            strength.game_bit.set_value(200)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {tracking.id, strength.id})
            context.checked_locations.update(context.locations_checked)
            context.send_msgs.reset_mock()
            await client.locations_watcher(context)
            self.assertFalse(context.send_msgs.called)
            self.assertEqual(tracking.game_bit.get_value(), 8548)
            self.assertEqual(strength.game_bit.get_value(), 200)

    async def test_cape_claw_base_act_stays_two_for_both_ocean_visits(self):
        first = client.LOCATION_ANY["OFP: Insert Water SpellStone 1"].id
        second = client.LOCATION_ANY["OFP: Insert Water SpellStone 2"].id
        hightop = client.LOCATION_ANY["CC: Give HighTop Gold Bars"].id
        waterfall = client.LOCATION_ANY["CC: Fire Gem behind Waterfall"].id
        room_flags = [GameBit(offset) for offset in (0x257, 0x258, 0x25F, 0x267, 0x269)]
        for flag in room_flags:
            flag.set_bit(False)
        context = SimpleNamespace(checked_locations=set(), locations_checked=set())
        cases = ((set(), 2), ({hightop}, 2), ({first}, 2), ({first, second}, 2), ({second}, 2))
        for checked, expected in cases:
            context.checked_locations = checked.copy()
            client.CC_ACT_GAMEBIT.set_value(1)
            client._prepare_cape_claw_waterfall_state(context, client.CAPE_CLAW_ID)
            self.assertEqual(client.CC_ACT_GAMEBIT.get_value(), 1)
            client._prepare_cape_claw_waterfall_state(context, client.MAIN_MENU_ID)
            self.assertEqual(client.CC_ACT_GAMEBIT.get_value(), 1)
            client._prepare_cape_claw_waterfall_state(context, client.LIGHTFOOT_VILLAGE_ID)
            self.assertEqual(client.CC_ACT_GAMEBIT.get_value(), expected)
            self.assertEqual(context.checked_locations, checked)
            self.assertNotIn(waterfall, context.checked_locations | context.locations_checked)
            self.assertFalse(any(flag.get_bit() for flag in room_flags))
        context.checked_locations = set()
        context.locations_checked = {first}
        client.CC_ACT_GAMEBIT.set_value(2)
        client._prepare_cape_claw_waterfall_state(context, client.CAPE_CLAW_ID)
        self.assertEqual(client.CC_ACT_GAMEBIT.get_value(), 2)
        client._prepare_cape_claw_waterfall_state(context, client.WORLD_MAP_ID)
        self.assertEqual(client.CC_ACT_GAMEBIT.get_value(), 2)

    async def test_walled_city_pickup_cannot_award_strength_gate_fuel_cells(self):
        table = client.LOCATION_TABLE
        left = table["SHW: Behind Strength Shrine Gate Fuel Cell Left"]
        right = table["SHW: Behind Strength Shrine Gate Fuel Cell Right"]
        bafomdad = table["WC: BafomDad Near Arwing Dig Spot"]
        backend.state.update(runtime_map=13, pending_map=13, map_loaded=1, seq=0)
        GameBit(0x88F).set_bit(True)
        GameBit(0x890).set_bit(True)
        GameBit(0x8F4).set_bit(True)
        context = SimpleNamespace(
            server_locations={left.id, right.id, bafomdad.id},
            locations_checked=set(),
            checked_locations=set(),
            received_items_id=[],
            foxhollow_state={"pickup_events": 0},
            send_msgs=AsyncMock(),
        )
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {bafomdad.id})
            backend.state.update(runtime_map=10, pending_map=10)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {bafomdad.id})
            context.foxhollow_state["pickup_events"] = 1 << 11
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {bafomdad.id, right.id})
            context.foxhollow_state["pickup_events"] |= 1 << 10
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, {bafomdad.id, right.id, left.id})

    async def test_interaction_completion_flags_report_only_their_own_checks(self):
        names = (
            "CC: BribeClaw",
            "SHW: Give SnowHorn Golden Alpine Root",
            "TTH: Queen Cave Portal Device Door",
        )
        locations = [client.LOCATION_TABLE[name] for name in names]
        context = SimpleNamespace(
            server_locations={location.id for location in locations},
            locations_checked=set(),
            checked_locations=set(),
            received_items_id=[],
            foxhollow_state={"pickup_events": 0},
            send_msgs=AsyncMock(),
        )
        backend.state.update(runtime_map=7, pending_map=7, map_loaded=1, seq=0)
        GameBit(0x0060).set_bit(True)
        ITEM_STAFF["Portal Device"].set_value(True)
        GameBit(0x0039).set_bit(True)
        with patch.object(client, "_persist_pending_checks"), patch.object(
            client, "_wait_cutscene_end", AsyncMock()
        ), patch.object(client, "sync_player_state"):
            await client.locations_watcher(context)
            self.assertFalse(context.locations_checked)
            expected = set()
            for location in locations:
                location.game_bit.set_bit(True)
                expected.add(location.id)
                await client.locations_watcher(context)
                self.assertEqual(context.locations_checked, expected)
            await client.locations_watcher(context)
            self.assertEqual(context.locations_checked, expected)

    async def test_free_maps_remain_separate_from_shop_purchase_checks(self):
        from worlds.sfa.locations import LOCATION_SHOP, SFALocationTags
        from worlds.sfa.shop_maps import sync_shop_maps
        from worlds.sfa.addresses import ITEM_MAP_ADDRESS

        maps = [
            location for location in LOCATION_SHOP.values() if SFALocationTags.MAP in location.tags
        ]
        items = [
            location
            for location in LOCATION_SHOP.values()
            if SFALocationTags.MAP not in location.tags and SFALocationTags.FOOD_SHOP not in location.tags
        ]
        for mode, enabled in (("all_items", items + maps), ("no_map", items), ("nothing", [])):
            with self.subTest(mode=mode):
                context = SimpleNamespace(
                    server_locations={location.id for location in enabled},
                    checked_locations=set(),
                    locations_checked=set(),
                    _shop_policy_ready=True,
                    foxhollow_state={"shop_events": 0},
                )
                backend.write_bytes(ITEM_MAP_ADDRESS, bytes(3))
                client._capture_native_shop_checks(context)
                self.assertFalse(context.locations_checked)
                sync_shop_maps(context)
                for location in maps:
                    self.assertTrue(location.get_bit())
                self.assertEqual(client._shop_masks(context), ((1 << len(enabled)) - 1, 0))
                self.assertFalse(context.locations_checked)
                if mode == "all_items":
                    for index, location in enumerate(list(LOCATION_SHOP.values())[:18]):
                        context.foxhollow_state["shop_events"] |= 1 << index
                        client._capture_native_shop_checks(context)
                        sync_shop_maps(context)
                        self.assertIn(location.id, context.locations_checked)
                        for map_location in maps:
                            self.assertTrue(map_location.get_bit())
                    self.assertEqual(len(context.locations_checked), 18)
                    context.checked_locations = context.locations_checked.copy()
                    context.locations_checked.clear()
                    sync_shop_maps(context)
                    self.assertTrue(all(location.get_bit() for location in maps))
                else:
                    context.foxhollow_state["shop_events"] = (1 << 18) - 1
                    client._capture_native_shop_checks(context)
                    self.assertEqual(
                        context.locations_checked, {location.id for location in enabled}
                    )

    async def test_prison_exit_opens_without_granting_fire_blaster_or_checks(self):
        from worlds.sfa.game_flags import CRF_PRISON_EXIT_OPEN
        from worlds.sfa.locations import LOCATION_ANY

        context = SimpleNamespace(
            syncing=False,
            stored_map=12,
            received_items_id=[],
            options={
                "infinite_tricky_food": False,
                "infinite_consumables": False,
                "plant_shuffle": False,
            },
        )
        await client.force_gameflags(context)
        self.assertTrue(CRF_PRISON_EXIT_OPEN.get_bit())
        self.assertFalse(ITEM_STAFF["Fire Blaster"].get_value())
        for name in (
            "CRF: Rescue Gradabug",
            "CRF: Explode Prison Ceiling",
            "CRF: Red Crystal Chest",
        ):
            self.assertFalse(LOCATION_ANY[name].get_bit())

    def test_adjacent_fields_and_coalesced_native_writes(self):
        field = GameBit(0x30, bit_size=3, max_value=7)
        neighbor = GameBit(0x33, bit_size=3, max_value=7)
        field.set_value(3)
        neighbor.set_value(5)
        field.set_value(7)
        self.assertEqual(field.get_value(), 7)
        self.assertEqual(neighbor.get_value(), 5)
        self.assertEqual(list(backend.writes), [(2, 0x33, 3, 5), (2, 0x30, 3, 7)])

    async def test_cave_exit_removes_unowned_vanilla_staff_reward(self):
        portal = ITEM_STAFF["Portal Device"]
        portal.set_value(True)
        context = SimpleNamespace(received_items_id=[])
        await player_hooks._handle_magic_cave_transition(
            context, THORNTAIL_HOLLOW_ID, MAGIC_CAVE_ID
        )
        self.assertFalse(portal.get_value())

    async def test_cave_exit_preserves_received_staff_ability(self):
        portal = ITEM_STAFF["Portal Device"]
        context = SimpleNamespace(received_items_id=[portal.id])
        await player_hooks._handle_magic_cave_transition(
            context, THORNTAIL_HOLLOW_ID, MAGIC_CAVE_ID
        )
        self.assertTrue(portal.get_value())

    async def test_native_map_report_uses_server_storage(self):
        context = SimpleNamespace(team=0, slot=3, send_msgs=AsyncMock())
        await player_hooks._sync_current_map(context, MAGIC_CAVE_ID, THORNTAIL_HOLLOW_ID)
        packet = context.send_msgs.call_args.args[0][0]
        self.assertEqual(packet["key"], "SFA_current_map_0_3")
        self.assertEqual(packet["operations"], [{"operation": "replace", "value": MAGIC_CAVE_ID}])

    def test_gold_bar_inventory_tracks_every_remaining_bar(self):
        item = client.ITEM_INVENTORY["Gold Bars"]
        for owned in range(1, 7):
            for used in range(6):
                with self.subTest(owned=owned, used=used):
                    client.CC_GOLD_BARS_USED.set_value(used)
                    context = SimpleNamespace(received_items_id=[item.id] * owned)
                    client._sync_cape_claw_gold_bars(context)
                    self.assertEqual(
                        client.CC_GOLD_BARS_HELD.get_value(), max(0, min(owned, 4) - used)
                    )
                    self.assertEqual(client.CC_GOLD_BARS_USED.get_value(), used)

    async def test_portal_cave_exit_preserves_locally_selected_act(self):
        portal = ITEM_STAFF["Portal Device"]
        context = SimpleNamespace(
            received_items_id=[portal.id], checked_locations=set(), locations_checked=set()
        )
        for act in (2, 4, 5, 6):
            client.set_value_bytes(
                client.T2_ADDRESS, client.THORNTAIL_HOLLOW_ACT_OFFSET, act, value_size=4
            )
            await player_hooks._handle_portal_upgrade_transition(
                context, THORNTAIL_HOLLOW_ID, MAGIC_CAVE_ID
            )
            self.assertEqual(
                client.read_value_bytes(
                    client.T2_ADDRESS, client.THORNTAIL_HOLLOW_ACT_OFFSET, value_size=4
                ),
                act,
            )

    def test_k3_release_does_not_hold_the_whole_hollow_in_act_five(self):
        release = client.LOCATION_ANY["KP: Release Spirit 3"]
        portal = client.LOCATION_TABLE["TTH: Portal Device Upgrade"]
        context = SimpleNamespace(
            checked_locations={release.id}, locations_checked=set(), server_locations={portal.id}
        )
        self.assertIsNone(client._tth_special_act_lifecycle_pending(context))


class WorldLogicTests(unittest.TestCase):
    def test_cloudrunner_main_area_does_not_require_fire_blaster(self):
        multiworld = MultiWorld(1)
        multiworld.player_name = {1: "Test"}
        multiworld.game[1] = SFAWorld.game
        multiworld.set_seed(101)
        options = Namespace()
        for name, option in SFAWorld.options_dataclass.type_hints.items():
            setattr(options, name, {1: option.from_any(option.default)})
        multiworld.set_options(options)
        world = multiworld.worlds[1]
        world.generate_early()
        world.create_regions()
        state = CollectionState(multiworld)
        for name in ["CloudRunner Fortress Access"] + ["Fuel Cell"] * 10:
            state.collect(world.create_item(name), prevent_sweep=True)
        self.assertTrue(world.get_location("CRF: Red Crystal Chest").can_reach(state))
        self.assertFalse(world.get_location("CRF: Green Crystal Chest").can_reach(state))
        self.assertFalse(state.has("Fire Blaster", 1))

    def test_portal_cave_has_no_release_k3_tracker_alias(self):
        from worlds.sfa.world import SFAWorld

        self.assertNotIn(client.LOCATION_TABLE["TTH: Portal Device Upgrade"].id, SFAWorld.location_id_to_alias)

    def test_portal_cave_is_available_on_first_hollow_visit(self):
        multiworld = MultiWorld(1)
        multiworld.player_name = {1: "Test"}
        multiworld.game[1] = SFAWorld.game
        multiworld.set_seed(101)
        options = Namespace()
        for name, option in SFAWorld.options_dataclass.type_hints.items():
            setattr(options, name, {1: option.from_any(option.default)})
        multiworld.set_options(options)
        world = multiworld.worlds[1]
        world.generate_early()
        world.create_regions()
        state = CollectionState(multiworld)
        state.collect(world.create_item("Dinosaur Planet Access"), prevent_sweep=True)
        self.assertTrue(world.get_location("TTH: Portal Device Upgrade").can_reach(state))
        self.assertFalse(state.has("Krazoa Spirit 3", 1))


if __name__ == "__main__":
    unittest.main()
