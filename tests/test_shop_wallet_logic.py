import unittest

from BaseClasses import CollectionState
from test_runtime_features import build_world
from worlds.sfa.locations import LOCATION_SHOP
from worlds.sfa.rules import CanBuy


class ShopWalletTests(unittest.TestCase):
    def test_purchase_rules_match_each_wallet_capacity(self):
        m = build_world(167)
        w = m.worlds[1]
        state = CollectionState(m)
        prices = (0, 1, 3, 5, 10, 11, 15, 20, 25, 50, 51, 60, 100, 101, 130, 200, 201)
        rules = {price: CanBuy(price).resolve(w) for price in prices}
        for bags, capacity in enumerate((10, 50, 100, 200)):
            for price, rule in rules.items():
                self.assertEqual(rule(state), price <= capacity, (bags, capacity, price))
            if bags < 3:
                state.collect(w.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)
        for bags, capacity in ((2, 100), (1, 50), (0, 10)):
            state.remove(w.create_item("Scarab Bag (Progressive)"))
            for price, rule in rules.items():
                self.assertEqual(rule(state), price <= capacity, (bags, capacity, price))

    def test_tracker_reachable_shop_list_includes_all_starting_wallet_purchases(self):
        m = build_world(168, shop_locations="all_items")
        w = m.worlds[1]
        state = CollectionState(m)
        state.collect(w.create_item("Dinosaur Planet Access"), prevent_sweep=True)
        for bags, capacity in enumerate((10, 50, 100, 200)):
            reachable = {loc.name for loc in m.get_reachable_locations(state, 1)}
            for name, data in LOCATION_SHOP.items():
                self.assertEqual(name in reachable, data.cost <= capacity, (name, bags, data.cost))
            if bags < 3:
                state.collect(w.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)

    def test_fixed_fee_wells_and_bribes_still_need_a_larger_wallet(self):
        m = build_world(169)
        w = m.worlds[1]
        state = m.get_all_state()
        while state.has("Scarab Bag (Progressive)", 1):
            state.remove(w.create_item("Scarab Bag (Progressive)"))
        for name in ("TTH Store: Cheat Token Well", "CC: BribeClaw"):
            self.assertFalse(w.get_location(name).access_rule(state), name)
        state.collect(w.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)
        for name in ("TTH Store: Cheat Token Well", "CC: BribeClaw"):
            self.assertTrue(w.get_location(name).access_rule(state), name)
