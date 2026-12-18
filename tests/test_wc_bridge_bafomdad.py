import unittest

from test_runtime_features import build_world
from BaseClasses import CollectionState


class WalledCityBridgeBafomdadTests(unittest.TestCase):
    def test_dig_spot_needs_city_quake_and_two_tricky_without_bomb_plant(self):
        for shuffled in (False, True):
            with self.subTest(plant_shuffle=shuffled):
                multiworld = build_world(172, plant_shuffle=shuffled)
                world = multiworld.worlds[1]
                state = CollectionState(multiworld)
                location = world.get_location("WC: BafomDad Across Bridge Dig Spot")
                self.assertFalse(location.can_reach(state))
                state.collect(world.create_item("Walled City Access"), prevent_sweep=True)
                state.collect(world.create_item("Ground Quake"), prevent_sweep=True)
                state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
                self.assertFalse(location.can_reach(state))
                state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
                self.assertFalse(state.has("Bomb Plant", 1))
                self.assertFalse(state.has("Fire Blaster", 1))
                self.assertTrue(location.can_reach(state))
                for item in ("Walled City Access", "Ground Quake", "Tricky (Progressive)"):
                    state.remove(world.create_item(item))
                    self.assertFalse(location.can_reach(state), item)
                    state.collect(world.create_item(item), prevent_sweep=True)
                    self.assertTrue(location.can_reach(state), item)
