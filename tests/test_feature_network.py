import asyncio
import functools
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from test_runtime_features import build_world
from worlds.sfa import runtime_features as features
from worlds.sfa.SFAClient import SFAContext
from worlds.sfa.world import SFAWorld
from CommonClient import server_loop
import MultiServer
from NetUtils import LocationStore, NetworkSlot, SlotType
from Utils import Version
import websockets


class FeatureNetworkTests(unittest.IsolatedAsyncioTestCase):
    async def test_well_sends_scarabs_and_deathlink_between_actual_ap_clients(self):
        multiworld = build_world(1022, 2, scarab_rewards=True, death_link=True)
        source = multiworld.get_location("TTH Store: Cheat Token Well", 1)
        source.place_locked_item(multiworld.worlds[2].create_item("20 Scarabs"))
        server = MultiServer.Context("127.0.0.1", 0, "", "", 1, 10, False)
        server.seed_name = "SFA-feature-network"
        server.locations = LocationStore({
            player: {source.address: (source.item.code, 2, int(source.item.classification))}
            if player == 1 else {} for player in (1, 2)
        })
        server.clients = {0: {1: [], 2: []}}
        server.games = {player: SFAWorld.game for player in (1, 2)}
        server.slot_info = {
            player: NetworkSlot(f"Test{player}", SFAWorld.game, SlotType.player)
            for player in (1, 2)
        }
        server.player_names = {(0, player): f"Test{player}" for player in (1, 2)}
        server.connect_names = {f"Test{player}": (0, player) for player in (1, 2)}
        server.minimum_client_versions = {player: Version(0, 6, 6) for player in (1, 2)}
        server.slot_data = {
            player: multiworld.worlds[player].fill_slot_data() for player in (1, 2)
        }
        contexts = [SFAContext(None, None), SFAContext(None, None)]
        tasks = []
        commands = []

        async def wait_for(predicate):
            async with asyncio.timeout(10):
                while not predicate():
                    await asyncio.sleep(0.01)

        async def exchange(reader, writer, command):
            commands.append(command)
            if command == "extension_state":
                return dict(protocol=1, local_deaths=0, death_link=True, scarab_rewards=True)
            return dict(ok=True)

        with tempfile.TemporaryDirectory() as temporary:
            try:
                async with websockets.serve(
                    functools.partial(MultiServer.server, ctx=server), "127.0.0.1", 0
                ) as listener:
                    port = listener.sockets[0].getsockname()[1]
                    for number, context in enumerate(contexts, 1):
                        context.auth = f"Test{number}"
                        context.overlay_settings_path = str(Path(temporary) / str(number) / "connection.json")
                        context.foxhollow_version = "0.0.102"
                        tasks.append(asyncio.create_task(server_loop(context, f"127.0.0.1:{port}")))
                    await wait_for(lambda: all(context.slot for context in contexts))
                    await wait_for(lambda: all(
                        clients and "DeathLink" in clients[0].tags for clients in server.clients[0].values()
                    ))
                    await contexts[0].send_msgs([{"cmd": "LocationChecks", "locations": [source.address]}])
                    await wait_for(lambda: bool(contexts[1].items_received))
                    self.assertEqual(contexts[1].items_received[0].item, source.item.code)
                    await contexts[0].send_msgs([{"cmd": "LocationChecks", "locations": [source.address]}])
                    await asyncio.sleep(0.05)
                    self.assertEqual(len(contexts[1].items_received), 1)
                    with patch.object(features, "_exchange", exchange):
                        await features.sync(contexts[1], None, None)
                        await features.sync(contexts[1], None, None)
                        self.assertEqual(commands.count("grant_scarabs 0 20"), 1)
                        await contexts[0].send_death("Test1 died.")
                        await wait_for(lambda: contexts[1]._extension_pending_death is not None)
                        self.assertIsNone(contexts[0]._extension_pending_death)
                        await features.sync(contexts[1], None, None)
                        await features.sync(contexts[1], None, None)
                        self.assertEqual(commands.count("deathlink 1"), 1)
                        self.assertIsNone(contexts[0]._extension_pending_death)
            finally:
                for context in contexts:
                    context.exit_event.set()
                    if context.server:
                        await context.server.socket.close()
                    context.keep_alive_task.cancel()
                for task in tasks:
                    task.cancel()
                await asyncio.gather(
                    *tasks, *(context.keep_alive_task for context in contexts), return_exceptions=True
                )


if __name__ == "__main__":
    unittest.main()
