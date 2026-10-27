import asyncio
import json
from types import SimpleNamespace
import itertools
import os
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "build/client-runtime"))
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"

from worlds.sfa import SFAClient as client
from worlds.sfa.items import ITEM_INVENTORY
from worlds.sfa.locations import LOCATION_ANY


class EndgameChoiceTests(unittest.TestCase):
    def context(self, stone_mode, spirit_mode, stones, spirits):
        return SimpleNamespace(
            options={
                "spellstone_goal": stone_mode,
                "spirit_goal": spirit_mode,
                "required_spellstones": stones,
                "required_spirits": spirits,
            },
            received_items_id=[ITEM_INVENTORY["Krazoa Spirit 6"].id],
            gameplay_checks=set(),
        )

    def test_final_release_goal_modes_and_every_configured_count(self):
        stone_items = ("Fire SpellStone 1", "Water SpellStone 1", "Fire SpellStone 2", "Water SpellStone 2")
        stone_checks = ("VFP: Insert Fire SpellStone 1", "OFP: Insert Water SpellStone 1", "VFP: Insert Fire SpellStone 2", "OFP: Insert Water SpellStone 2")
        for stone_mode, spirit_mode, stones, spirits in itertools.product(
            ("collect", "place"), ("collect", "place"), range(5), range(6)
        ):
            with self.subTest(stone_mode=stone_mode, spirit_mode=spirit_mode, stones=stones, spirits=spirits):
                ctx = self.context(stone_mode, spirit_mode, stones, spirits)
                for index in range(stones):
                    if stone_mode == "collect":
                        ctx.received_items_id.append(ITEM_INVENTORY[stone_items[index]].id)
                    else:
                        ctx.gameplay_checks.add(LOCATION_ANY[stone_checks[index]].id)
                for index in range(max(0, spirits - 1)):
                    number = index + 2
                    if spirit_mode == "collect":
                        ctx.received_items_id.append(ITEM_INVENTORY[f"Krazoa Spirit {number}"].id)
                    else:
                        ctx.gameplay_checks.add(LOCATION_ANY[f"KP: Release Spirit {number}"].id)
                self.assertTrue(client._goal_requirements_met(ctx, releasing_final_spirit=True))
                self.assertNotIn(LOCATION_ANY["WC2: Test of Knowledge"].id, ctx.gameplay_checks)
                if spirits > 1:
                    number = spirits
                    if spirit_mode == "collect":
                        removed = ITEM_INVENTORY[f"Krazoa Spirit {number}"].id
                        ctx.received_items_id.remove(removed)
                    else:
                        removed = LOCATION_ANY[f"KP: Release Spirit {number}"].id
                        ctx.gameplay_checks.remove(removed)
                    self.assertFalse(client._goal_requirements_met(ctx, releasing_final_spirit=True))
                    if spirit_mode == "collect":
                        ctx.received_items_id.append(removed)
                    else:
                        ctx.gameplay_checks.add(removed)
                if stones:
                    if stone_mode == "collect":
                        ctx.received_items_id.remove(ITEM_INVENTORY[stone_items[stones - 1]].id)
                    else:
                        ctx.gameplay_checks.remove(LOCATION_ANY[stone_checks[stones - 1]].id)
                    self.assertFalse(client._goal_requirements_met(ctx, releasing_final_spirit=True))

    def test_goal_readiness_stays_false_before_seed_settings_arrive(self):
        for options in (None, {}, {"required_spirits": 0}, {"required_spellstones": 0}):
            context = SimpleNamespace()
            if options is not None:
                context.options = options
            self.assertFalse(client._goal_requirements_met(context, releasing_final_spirit=True))

    def test_early_spirit_six_is_not_ready_without_goals(self):
        for stone_mode, spirit_mode in itertools.product(("collect", "place"), repeat=2):
            ctx = self.context(stone_mode, spirit_mode, 4, 5)
            self.assertFalse(client._goal_requirements_met(ctx, releasing_final_spirit=True))

    def test_spirit_policy_does_not_require_the_walled_city_knowledge_check(self):
        ctx = self.context("collect", "collect", 0, 0)
        ctx.foxhollow_state = {}
        with patch.object(client.fhb, "enabled", return_value=True), patch.object(
            client.fhb, "current_map", return_value=11
        ), patch.object(client.GameBit, "get_bit", return_value=False):
            while not client.FOXHOLLOW_DEBUG_COMMANDS.empty():
                client.FOXHOLLOW_DEBUG_COMMANDS.get_nowait()
            client._sync_native_spirit_policy(ctx)
            self.assertEqual(client.FOXHOLLOW_DEBUG_COMMANDS.get_nowait(), "sync_spirits 64 0 0 1")


class ClientStartupTests(unittest.IsolatedAsyncioTestCase):
    async def test_native_chat_keeps_working_before_server_authentication(self):
        polls = 0
        complete = asyncio.Event()
        commands = []

        async def bridge(reader, writer):
            nonlocal polls
            writer.write(b'{"type":"ready","version":"0.0.163","id_layout_version":2}\n')
            await writer.drain()
            try:
                while raw := await reader.readline():
                    command = raw.decode().strip()
                    commands.append(command)
                    if command == "capabilities":
                        names = (
                            "chat_overlay item_appearance inventory_policy staff_inventory "
                            "trial_events upgrade_events field_write live_position boss_events "
                            "routing save_state player_object cur_magic max_magic add_magic "
                            "add_max_magic cur_health max_health add_health map_act obj_groups"
                        )
                        reply = dict.fromkeys(names.split(), True)
                        reply.update(type="capabilities", pickup_count=12)
                    elif command == "chat_poll":
                        polls += 1
                        reply = {"ok": True, "data": ""}
                        if polls >= 3:
                            complete.set()
                    else:
                        reply = {"ok": True}
                    writer.write((json.dumps(reply) + "\n").encode())
                    await writer.drain()
            except ConnectionError:
                pass
            finally:
                writer.close()
                try:
                    await writer.wait_closed()
                except ConnectionError:
                    pass

        server = await asyncio.start_server(bridge, "127.0.0.1", 0)
        context = client.SFAContext(None, None)
        task = None
        try:
            self.assertFalse(hasattr(context, "options"))
            with patch.object(client, "FOXHOLLOW_PORT", server.sockets[0].getsockname()[1]):
                task = asyncio.create_task(client.foxhollow_sync_task(context))
                done = asyncio.create_task(complete.wait())
                finished, _ = await asyncio.wait((task, done), timeout=3, return_when=asyncio.FIRST_COMPLETED)
                if task in finished:
                    await task
                self.assertIn(done, finished)
                self.assertFalse(task.done())
                self.assertGreaterEqual(commands.count("chat_state 1"), 3)
                self.assertIn("sync_spirits 0 0 0 0", commands)
                self.assertNotIn("sync_endgame 1", commands)
                done.cancel()
                await asyncio.gather(done, return_exceptions=True)
        finally:
            context.exit_event.set()
            if task is not None:
                task.cancel()
                await asyncio.gather(task, return_exceptions=True)
            context.keep_alive_task.cancel()
            await asyncio.gather(context.keep_alive_task, return_exceptions=True)
            server.close()
            await server.wait_closed()
            client.fhb.enable(False)
            client.fhb.reset_connection()
            while not client.FOXHOLLOW_DEBUG_COMMANDS.empty():
                client.FOXHOLLOW_DEBUG_COMMANDS.get_nowait()
