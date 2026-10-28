from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

from test_runtime_features import build_world
from BaseClasses import CollectionState
from Fill import distribute_items_restrictive
from worlds.sfa import SFAClient as client, foxhollow_backend as backend
from worlds.sfa.items import ALL_ITEMS_TABLE, ITEM_STAFF
from worlds.sfa.locations import LOCATION_TABLE
from worlds.sfa.game_flags import INTRO_OPENED_FLAGS
from worlds.sfa.addresses import T1_ADDRESS


class IntroCheckTests(unittest.IsolatedAsyncioTestCase):
    def test_intro_checks_are_reachable_and_cannot_hold_staff_abilities(self):
        m = build_world(166, players=2)
        for world in m.worlds.values():
            for name in client.INTRO_LOCATIONS:
                location = world.get_location(name)
                self.assertTrue(location.can_reach(CollectionState(m)))
                for other in m.worlds.values():
                    for ability in ITEM_STAFF:
                        self.assertFalse(location.item_rule(other.create_item(ability)))
        self.assertNotIn("Intro: Scales galleon gold key below deck", ALL_ITEMS_TABLE)
        distribute_items_restrictive(m)
        self.assertTrue(m.can_beat_game())

    def test_intro_door_flags_do_not_collect_the_key(self):
        self.assertNotIn((T1_ADDRESS, 0x1DC), {(f.address, f.offset) for f in INTRO_OPENED_FLAGS})
        self.assertIn(0xADA, [backend.retail_gamebit_id(backend.ADDRESS_TO_BANK[f.address], f.offset, 1) for f in INTRO_OPENED_FLAGS])
        self.assertIn(0xA4B, [backend.retail_gamebit_id(backend.ADDRESS_TO_BANK[f.address], f.offset, 1) for f in INTRO_OPENED_FLAGS])
        backend.enable(True)
        backend.reset_connection()
        try:
            for f in INTRO_OPENED_FLAGS:
                f.set_bit(f.state)
            self.assertFalse(LOCATION_TABLE[client.INTRO_LOCATIONS[1]].is_checked())
        finally:
            backend.enable(False)

    async def test_manual_or_swept_checks_send_once_and_preserve_old_seeds(self):
        for character in (0, 1):
            for names in (client.INTRO_LOCATIONS[:1], client.INTRO_LOCATIONS[1:], client.INTRO_LOCATIONS):
                backend.enable(True)
                backend.reset_connection()
                for data in backend.banks.values():
                    data[:] = bytes(len(data))
                ids = [LOCATION_TABLE[n].id for n in names]
                ctx = SimpleNamespace(server_locations=set(ids), locations_checked=set(), checked_locations=set(),
                    foxhollow_state=dict(ui=1, player_ready=True, map_loaded=1, character=character), send_msgs=AsyncMock())
                try:
                    with patch.object(client, "_persist_pending_checks") as persist:
                        await client.intro_location_watcher(ctx)
                        ctx.send_msgs.assert_not_awaited()
                        for name in names:
                            LOCATION_TABLE[name].set_bit(True)
                        await client.intro_location_watcher(ctx)
                        await client.intro_location_watcher(ctx)
                        ctx.send_msgs.assert_awaited_once_with([{"cmd": "LocationChecks", "locations": ids}])
                        persist.assert_called_once()
                        self.assertEqual(ctx.locations_checked, set(ids))
                        self.assertEqual(client.intro_check_mask(ctx), sum(1 << i for i, n in enumerate(client.INTRO_LOCATIONS) if n in names))
                finally:
                    backend.enable(False)

    async def test_title_and_unloaded_game_cannot_send_checks(self):
        for override in ({"ui": 5}, {"player_ready": False}, {"map_loaded": 0}, {"character": 2}):
            ctx = SimpleNamespace(server_locations={LOCATION_TABLE[n].id for n in client.INTRO_LOCATIONS},
                locations_checked=set(), checked_locations=set(), foxhollow_state=dict(ui=1, player_ready=True, map_loaded=1, character=0), send_msgs=AsyncMock())
            ctx.foxhollow_state.update(override)
            await client.intro_location_watcher(ctx)
            ctx.send_msgs.assert_not_awaited()
