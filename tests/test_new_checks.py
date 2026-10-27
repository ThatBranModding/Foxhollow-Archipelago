from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

from test_runtime_features import build_world
from BaseClasses import CollectionState
from Fill import distribute_items_restrictive
from worlds.sfa import SFAClient as client, foxhollow_backend as backend
from worlds.sfa.locations import LOCATION_TABLE, LOCATION_FOOD_SHOP
from worlds.sfa.world import SFAWorld


class NewCheckLogicTests(unittest.TestCase):
    def test_new_check_flags_are_completion_flags(self):
        expected = {
            "DR: Free EarthWalker": (13001, 0x4C0, 0xE27),
            "DR: Free HighTop": (13002, 0x4D4, 0x632),
            "DR: Free CloudRunner": (13003, 0x4DC, 0x609),
            "CRF: Reactivate Wind Lifts": (9008, 0x2B0, 0x57),
            "WC1: Open Central Chamber": (12009, 0x436, 0x7F8),
        }
        for name, (identifier, offset, retail) in expected.items():
            location = LOCATION_TABLE[name]
            self.assertEqual(location.id, identifier)
            self.assertEqual(location.game_bit.offset, offset)
            self.assertEqual(backend.retail_gamebit_id(2, offset, 1), retail)
        self.assertEqual(len({data.id for data in LOCATION_TABLE.values()}), len(LOCATION_TABLE))

    def test_dr_rescues_have_individual_ability_requirements(self):
        m = build_world(1600)
        w = m.worlds[1]
        requirements = {
            "DR: Free EarthWalker": {"Dragon Rock Access": 1},
            "DR: Free HighTop": {"Dragon Rock Access": 1, "Fire Blaster": 1, "Staff Booster": 1},
            "DR: Free CloudRunner": {"Dragon Rock Access": 1, "Fire Blaster": 1, "Staff Booster": 1, "Freeze Blast": 1, "Tricky (Progressive)": 2},
        }
        for name, needed in requirements.items():
            state = CollectionState(m)
            for item, count in needed.items():
                for _ in range(count):
                    state.collect(w.create_item(item), prevent_sweep=True)
            self.assertTrue(w.get_location(name).can_reach(state), name)
            for item in needed:
                state.remove(w.create_item(item))
                self.assertFalse(w.get_location(name).can_reach(state), (name, item))
                state.collect(w.create_item(item), prevent_sweep=True)

    def test_chamber_and_wind_lifts_require_their_route_items(self):
        m = build_world(1602)
        w = m.worlds[1]
        requirements = {
            "WC1: Open Central Chamber": {"Walled City Access": 1, "Ground Quake": 1, "Tricky (Progressive)": 2},
            "CRF: Reactivate Wind Lifts": {"CloudRunner Fortress Access": 1, "CRF Power Key": 1, "SharpClaw Disguise": 1, "CRF Light Gem (Progressive)": 3},
        }
        for name, needed in requirements.items():
            state = CollectionState(m)
            for item, count in needed.items():
                for _ in range(count):
                    state.collect(w.create_item(item), prevent_sweep=True)
            self.assertTrue(w.get_location(name).can_reach(state), name)
            for item in needed:
                state.remove(w.create_item(item))
                self.assertFalse(w.get_location(name).can_reach(state), (name, item))
                state.collect(w.create_item(item), prevent_sweep=True)

    def test_all_items_shop_mode_includes_food_room(self):
        food = set(LOCATION_FOOD_SHOP)
        self.assertEqual(len(food), 8)
        for mode in ("all_items", "no_map", "nothing"):
            m = build_world(1601, shop_locations=mode)
            w = m.worlds[1]
            present = {loc.name for loc in w.get_locations()} & food
            self.assertEqual(present, food if mode == "all_items" else set())
            self.assertNotIn("food_shop_checks", w.fill_slot_data()["options"])
            state = m.get_all_state()
            for name in present:
                self.assertTrue(w.get_location(name).can_reach(state))
            distribute_items_restrictive(m)
            self.assertTrue(m.can_beat_game())


class NewCheckRuntimeTests(unittest.IsolatedAsyncioTestCase):
    async def test_completed_rescues_and_openings_send_once(self):
        names = ("DR: Free EarthWalker", "DR: Free HighTop", "DR: Free CloudRunner", "CRF: Reactivate Wind Lifts", "WC1: Open Central Chamber")
        backend.enable(True)
        backend.reset_connection()
        for data in backend.banks.values():
            data[:] = bytes(len(data))
        context = SimpleNamespace(server_locations={LOCATION_TABLE[n].id for n in names}, locations_checked=set(), checked_locations=set(), received_items_id=[], foxhollow_state={}, send_msgs=AsyncMock())
        backend.state.update(runtime_map=22, pending_map=22, map_loaded=1, seq=0)
        try:
            with patch.object(client, "_persist_pending_checks"), patch.object(client, "_wait_cutscene_end", AsyncMock()), patch.object(client, "sync_player_state"):
                await client.locations_watcher(context)
                self.assertFalse(context.locations_checked)
                for name in names:
                    LOCATION_TABLE[name].game_bit.set_bit(True)
                    await client.locations_watcher(context)
                    self.assertIn(LOCATION_TABLE[name].id, context.locations_checked)
                sent = {identifier for call in context.send_msgs.call_args_list for message in call.args[0] for identifier in message["locations"]}
                await client.locations_watcher(context)
                self.assertEqual(len(sent), 5)
                self.assertEqual(context.locations_checked, sent)
        finally:
            backend.enable(False)
            backend.reset_connection()

    async def test_food_ownership_never_substitutes_for_purchase_events(self):
        for location in LOCATION_FOOD_SHOP.values():
            with patch.object(location.game_bit, "get_bit", return_value=True):
                self.assertFalse(location.is_checked())
        food_ids = {location.id for location in LOCATION_FOOD_SHOP.values()}
        ctx = SimpleNamespace(server_locations=food_ids, locations_checked=set(), checked_locations=set(), _shop_policy_ready=True, foxhollow_state={"shop_events": 0})
        client._capture_native_shop_checks(ctx)
        self.assertFalse(ctx.locations_checked)
        ctx.foxhollow_state["shop_events"] = sum(1 << i for i in range(18, 26))
        client._capture_native_shop_checks(ctx)
        client._capture_native_shop_checks(ctx)
        self.assertEqual(ctx.locations_checked, food_ids)
