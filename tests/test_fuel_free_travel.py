import unittest

from test_runtime_features import build_world
from BaseClasses import CollectionState, ItemClassification
from Fill import distribute_items_restrictive
from worlds.sfa import foxhollow_backend as backend
from worlds.sfa.items import FILLER_ITEMS, ITEM_PLANET
from worlds.sfa.world import SFAWorld


class FuelFreeTravelTests(unittest.TestCase):
    def test_default_start_is_unchanged(self):
        multiworld = build_world(1200)
        starts = [item.name for item in multiworld.precollected_items[1]]
        self.assertIn("Dinosaur Planet Access", starts)
        self.assertNotIn("random_starting_dungeon", SFAWorld.options_dataclass.type_hints)
        for name in ITEM_PLANET:
            if name != "Dinosaur Planet Access":
                self.assertNotIn(name, starts)

    def test_each_flight_requires_only_its_access_item(self):
        multiworld = build_world(1201)
        world = multiworld.worlds[1]
        destinations = {
            "DarkIce Mines": "DarkIce Mines Access",
            "CloudRunner Fortress": "CloudRunner Fortress Access",
            "Walled City": "Walled City Access",
            "Dragon Rock": "Dragon Rock Access",
        }
        for destination, access in destinations.items():
            with self.subTest(destination=destination):
                state = CollectionState(multiworld)
                flight = world.get_entrance("Fly to " + destination)
                self.assertFalse(flight.can_reach(state))
                for _ in range(42):
                    state.collect(world.create_item("Fuel Cell"), prevent_sweep=True)
                self.assertFalse(flight.can_reach(state))
                state = CollectionState(multiworld)
                state.collect(world.create_item(access), prevent_sweep=True)
                self.assertEqual(state.count("Fuel Cell", 1), 0)
                self.assertTrue(flight.can_reach(state))
                for other in destinations:
                    if other != destination:
                        self.assertFalse(world.get_entrance("Fly to " + other).can_reach(state))

    def test_fuel_cells_are_filler_and_seeds_do_not_need_them(self):
        for seed, players in ((1202, 1), (1203, 1), (1204, 2)):
            with self.subTest(seed=seed, players=players):
                multiworld = build_world(seed, players, plant_shuffle=True)
                cells = [item for item in multiworld.itempool if item.name == "Fuel Cell"]
                self.assertEqual(len(cells), 42 * players)
                self.assertTrue(all(item.classification == ItemClassification.filler for item in cells))
                for index, item in enumerate(multiworld.itempool):
                    if item.name == "Fuel Cell":
                        multiworld.itempool[index] = multiworld.worlds[item.player].create_item("Health Refill")
                distribute_items_restrictive(multiworld)
                self.assertTrue(multiworld.can_beat_game())

    def test_native_travel_flags_unlock_together_without_fuel(self):
        backend.enable(True)
        backend.reset_connection()
        try:
            for data in backend.banks.values():
                data[:] = bytes(len(data))
            fuel = FILLER_ITEMS["Fuel Cell"].game_bit
            fuel.set_value(0)
            for name, item in ITEM_PLANET.items():
                if name == "Dinosaur Planet Access":
                    continue
                with self.subTest(access=name):
                    item.set_value(True)
                    self.assertTrue(item.game_bit.get_bit())
                    self.assertTrue(item.gate_bit.get_bit())
                    self.assertEqual(fuel.get_value(), 0)
                    item.set_value(False)
                    self.assertFalse(item.game_bit.get_bit())
                    self.assertFalse(item.gate_bit.get_bit())
        finally:
            backend.writes.clear()
            backend.enable(False)
