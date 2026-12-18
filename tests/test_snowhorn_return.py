import unittest

from test_runtime_features import build_world
from BaseClasses import CollectionState
from worlds.sfa.regions import SFARegion


class SnowhornReturnTests(unittest.TestCase):
    def test_return_from_hollow_needs_staff_but_not_tricky_or_repeat_race(self):
        multiworld = build_world(171)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        state.remove(world.create_item("Staff"))
        state.collect(world.create_item("Dinosaur Planet Access"), prevent_sweep=True)
        self.assertFalse(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 1))
        state.collect(world.create_item("Staff"), prevent_sweep=True)
        self.assertFalse(state.has("Tricky (Progressive)", 1))
        self.assertFalse(state.has("Rock Candy", 1))
        self.assertTrue(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 1))
        self.assertTrue(state.can_reach(SFARegion.SW_WATERSPOUT.value, "Region", 1))
        self.assertFalse(state.can_reach(SFARegion.SW_GATE.value, "Region", 1))
        state.collect(world.create_item("Gate Key"), prevent_sweep=True)
        self.assertTrue(state.can_reach(SFARegion.SW_GATE.value, "Region", 1))
