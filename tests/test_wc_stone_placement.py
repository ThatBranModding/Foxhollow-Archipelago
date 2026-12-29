import itertools
import unittest

from BaseClasses import CollectionState
from test_runtime_features import build_world


class WalledCityStonePlacementTests(unittest.TestCase):
    def test_each_stone_needs_underground_access_and_only_its_own_stone(self):
        for stone in ("Sun Stone", "Moon Stone"):
            multiworld = build_world(184)
            world = multiworld.worlds[1]
            location = world.get_location(f"WC2: Place {stone}")
            other_stone = "Moon Stone" if stone == "Sun Stone" else "Sun Stone"
            for access, quake, tricky, owned in itertools.product(
                (False, True), (False, True), range(3), (False, True)
            ):
                with self.subTest(stone=stone, access=access, quake=quake, tricky=tricky, owned=owned):
                    state = CollectionState(multiworld)
                    for name, count in (
                        ("Walled City Access", int(access)),
                        ("Ground Quake", int(quake)),
                        ("Tricky (Progressive)", tricky),
                        (stone, int(owned)),
                    ):
                        for _ in range(count):
                            state.collect(world.create_item(name), prevent_sweep=True)
                    self.assertFalse(state.has(other_stone, 1))
                    self.assertEqual(location.can_reach(state), access and quake and tricky == 2 and owned)

    def test_another_players_underground_items_do_not_unlock_placement(self):
        multiworld = build_world(185, players=2)
        state = CollectionState(multiworld)
        for player in (1, 2):
            world = multiworld.worlds[player]
            for name in ("Walled City Access", "Sun Stone", "Moon Stone"):
                state.collect(world.create_item(name), prevent_sweep=True)
        world = multiworld.worlds[2]
        for name in ("Ground Quake", "Tricky (Progressive)", "Tricky (Progressive)"):
            state.collect(world.create_item(name), prevent_sweep=True)
        for stone in ("Sun Stone", "Moon Stone"):
            self.assertFalse(multiworld.worlds[1].get_location(f"WC2: Place {stone}").can_reach(state))
            self.assertTrue(world.get_location(f"WC2: Place {stone}").can_reach(state))
