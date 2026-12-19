import unittest

from test_runtime_features import build_world


class DragonRockCloudrunnerBafomdadTests(unittest.TestCase):
    def test_one_tricky_is_sufficient_with_all_other_requirements(self):
        multiworld = build_world(178)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        location = world.get_location("DR: BafomDad Near CloudRunner Cage")
        while state.has("Tricky (Progressive)", 1):
            state.remove(world.create_item("Tricky (Progressive)"))
        self.assertFalse(location.can_reach(state))
        state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
        self.assertTrue(location.can_reach(state))
        for name in ("Dragon Rock Access", "Fire Blaster", "Freeze Blast", "Staff Booster"):
            state.remove(world.create_item(name))
            self.assertFalse(location.can_reach(state), name)
            state.collect(world.create_item(name), prevent_sweep=True)
            self.assertTrue(location.can_reach(state), name)
        cloudrunner = world.get_location("DR: Free CloudRunner")
        self.assertFalse(cloudrunner.can_reach(state))
        state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
        self.assertTrue(cloudrunner.can_reach(state))
