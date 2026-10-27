import itertools
import unittest

from test_runtime_features import build_world
from Options import Choice, Range, Toggle, Visibility
from worlds.sfa import options
from worlds.sfa.locations import LOCATION_FOOD_SHOP, LOCATION_SHOP, SFALocationTags


class OptionConsistencyTests(unittest.TestCase):
    def test_all_sfa_defaults_match_creator_display_and_yaml_export(self):
        audited = []
        for name, option in options.SFAOptions.type_hints.items():
            if option.__module__ != options.__name__:
                continue
            audited.append(name)
            with self.subTest(option=name):
                default = option.from_any(option.default)
                self.assertEqual(default.value, option.default)
                if issubclass(option, Choice):
                    self.assertIs(type(option.default), int)
                    self.assertTrue(all(type(value) is int for value in option.options.values()))
                    creator_display = option.get_option_name(option.default)
                    exported = option.name_lookup[option.default]
                    imported = option.from_any(exported)
                    self.assertEqual(imported.current_option_name, creator_display)
                    self.assertEqual(imported.value, default.value)
                    for key, value in option.options.items():
                        self.assertEqual(option.from_any(key).value, value)
                        self.assertEqual(option.from_any(value).value, value)
                elif issubclass(option, Range):
                    self.assertLessEqual(option.range_start, option.default)
                    self.assertLessEqual(option.default, option.range_end)
                    for value in range(option.range_start, option.range_end + 1):
                        self.assertEqual(option.from_any(str(value)).value, value)
                elif issubclass(option, Toggle):
                    self.assertIn(option.default, (0, 1))
                    self.assertEqual(option.from_any(True).value, 1)
                    self.assertEqual(option.from_any(False).value, 0)
        self.assertEqual(len(audited), 14)

    def test_visible_options_appear_once_in_their_groups(self):
        grouped = [option for group in options.option_groups for option in group.options
                   if option.__module__ == options.__name__]
        visible = {
            option for option in options.SFAOptions.type_hints.values()
            if option.__module__ == options.__name__ and option.visibility != Visibility.none
        }
        self.assertEqual(len(grouped), len(set(grouped)))
        self.assertEqual(set(grouped), visible)

    def test_default_shop_includes_maps_and_food(self):
        world = build_world(1620).worlds[1]
        present = {location.name for location in world.get_locations()}
        self.assertEqual(world.options.shop_locations.current_option_name, "All Items")
        self.assertEqual(present & LOCATION_SHOP.keys(), LOCATION_SHOP.keys())
        self.assertEqual(len(present & LOCATION_FOOD_SHOP.keys()), 8)
        self.assertEqual(world.fill_slot_data()["options"]["shop_locations"], "all")

    def test_every_choice_keeps_its_saved_seed_meaning(self):
        for shop, entrance, stones, spirits in itertools.product(
            ("all_items", "no_map", "nothing"),
            ("vanilla", "always_open", "ap_item"),
            ("carried", "placed"),
            ("carried", "released"),
        ):
            configured = dict(shop_locations=shop, lightfoot_entrance=entrance,
                              spellstone_goal=stones, spirit_goal=spirits)
            first = build_world(1621, **configured).worlds[1]
            saved = first.fill_slot_data()["options"]
            self.assertEqual(saved["shop_locations"], "all" if shop == "all_items" else shop)
            self.assertEqual(saved["lightfoot_entrance"], entrance)
            expected = ("collect" if stones == "carried" else "place",
                        "collect" if spirits == "carried" else "place")
            self.assertEqual(first.goal_modes(), expected)
            second = build_world(1621, **saved).worlds[1]
            self.assertEqual(second.fill_slot_data()["options"], saved)
            self.assertEqual({loc.address for loc in first.get_locations()},
                             {loc.address for loc in second.get_locations()})

    def test_legacy_goal_names_still_override_independent_controls(self):
        for legacy in ("collect", "place"):
            world = build_world(1622, goal_completion=legacy).worlds[1]
            self.assertEqual(world.goal_modes(), (legacy, legacy))
        for old, canonical in (("collect", "carried"), ("place", "placed")):
            self.assertEqual(options.SpellStoneGoal.from_any(old).value,
                             options.SpellStoneGoal.from_any(canonical).value)
        for old, canonical in (("collect", "carried"), ("place", "released"),
                               ("placed", "released")):
            self.assertEqual(options.SpiritGoal.from_any(old).value,
                             options.SpiritGoal.from_any(canonical).value)

    def test_old_no_map_seed_does_not_gain_default_shop_checks(self):
        world = build_world(1623, shop_locations="no_map").worlds[1]
        present = {location.name for location in world.get_locations()}
        excluded = {name for name, data in LOCATION_SHOP.items()
                    if SFALocationTags.MAP in data.tags or SFALocationTags.FOOD_SHOP in data.tags}
        self.assertFalse(present & excluded)

