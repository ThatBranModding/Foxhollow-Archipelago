import unittest

from test_runtime_features import build_world
from BaseClasses import CollectionState
from worlds.sfa.regions import SFARegion


class SnowhornReturnTests(unittest.TestCase):
    digs = (
        "SHW: Dig Alpine Root near Campfire",
        "SHW: Dig Alpine Root near Fallen Tree",
        "SHW: Dig Egg near Water Spout",
        "SHW: Dig BafomDad near Entrance",
        "SHW: Dig Cave BafomDad near Entrance",
        "SHW: Dig Cave near Entrance Fuel Cell",
    )

    def test_unopened_first_visit_gate_blocks_digs_without_rock_candy(self):
        multiworld = build_world(183)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        for name in ("Dinosaur Planet Access", "Staff", "Tricky (Progressive)"):
            if not state.has(name, 1):
                state.collect(world.create_item(name), prevent_sweep=True)
        tunnel = world.get_entrance("Return to SnowHorn Wastes through Current Tunnel")
        self.assertFalse(tunnel.access_rule(state))
        for name in self.digs:
            with self.subTest(location=name):
                self.assertFalse(world.get_location(name).can_reach(state))
        state.collect(world.create_item("Gate Key"), prevent_sweep=True)
        self.assertFalse(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 1))
        self.assertFalse(state.can_reach(SFARegion.SW_WATERSPOUT.value, "Region", 1))
        state.collect(world.create_item("Rock Candy"), prevent_sweep=True)
        self.assertTrue(tunnel.access_rule(state))
        for name in self.digs:
            with self.subTest(location=name):
                self.assertTrue(world.get_location(name).can_reach(state))
        state.remove(world.create_item("Tricky (Progressive)"))
        for name in self.digs:
            with self.subTest(location=name):
                self.assertFalse(world.get_location(name).can_reach(state))

    def test_ice_mountain_still_provides_first_visit_without_staff(self):
        multiworld = build_world(184)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        state.remove(world.create_item("Staff"))
        for name in ("Dinosaur Planet Access", "Rock Candy", "Tricky (Progressive)"):
            state.collect(world.create_item(name), prevent_sweep=True)
        tunnel = world.get_entrance("Return to SnowHorn Wastes through Current Tunnel")
        self.assertFalse(tunnel.access_rule(state))
        self.assertTrue(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 1))
        self.assertTrue(state.can_reach(SFARegion.SW_WATERSPOUT.value, "Region", 1))
        self.assertFalse(state.can_reach(SFARegion.SW_GATE.value, "Region", 1))
        state.collect(world.create_item("Gate Key"), prevent_sweep=True)
        self.assertTrue(state.can_reach(SFARegion.SW_GATE.value, "Region", 1))

    def test_another_players_rock_candy_does_not_open_the_route(self):
        multiworld = build_world(185, players=2)
        state = CollectionState(multiworld)
        for player in (1, 2):
            world = multiworld.worlds[player]
            for name in ("Dinosaur Planet Access", "Staff", "Tricky (Progressive)"):
                if not state.has(name, player):
                    state.collect(world.create_item(name), prevent_sweep=True)
        state.collect(multiworld.worlds[2].create_item("Rock Candy"), prevent_sweep=True)
        self.assertFalse(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 1))
        self.assertTrue(state.can_reach(SFARegion.SW_ENTRANCE.value, "Region", 2))
