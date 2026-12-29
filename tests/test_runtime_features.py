import asyncio
from argparse import Namespace
import itertools
import json
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import AsyncMock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "build/client-runtime"))
os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"

from BaseClasses import CollectionState, MultiWorld
from Fill import distribute_items_restrictive
from worlds.sfa import runtime_features as features
from worlds.sfa.items import ALL_ITEMS_TABLE, SCARAB_REWARDS, UT_GLITCH_LOGIC
from BaseClasses import ItemClassification
from worlds.sfa.locations import (
    LOCATION_CHEAT_WELLS,
    LOCATION_TABLE,
    LOCATION_SHOP,
    SFALocationTags,
)
from worlds.sfa.world import SFAWorld


def build_world(seed, players=1, **overrides):
    multiworld = MultiWorld(players)
    multiworld.player_name = {player: f"Test{player}" for player in multiworld.player_ids}
    multiworld.game = {player: SFAWorld.game for player in multiworld.player_ids}
    multiworld.set_seed(seed)
    options = Namespace()
    for name, option in SFAWorld.options_dataclass.type_hints.items():
        setattr(
            options,
            name,
            {
                player: option.from_any(overrides.get(name, option.default))
                for player in multiworld.player_ids
            },
        )
    multiworld.set_options(options)
    multiworld.state = CollectionState(multiworld)
    for step in ("generate_early", "create_regions", "create_items", "set_rules"):
        for world in multiworld.worlds.values():
            getattr(world, step)()
    return multiworld


class FeatureLogicTests(unittest.TestCase):
    def test_four_hp_upgrades_generate_and_deliver_seven_hearts(self):
        from worlds.sfa.items import USEFUL_ITEMS
        item = USEFUL_ITEMS["HP Upgrade"]
        for seed, mode in itertools.product(range(10), ("all_items", "no_map", "nothing")):
            multiworld = build_world(seed, shop_locations=mode)
            self.assertEqual(sum(i.name == "HP Upgrade" for i in multiworld.itempool), 4)
            self.assertEqual(len(multiworld.itempool), len(multiworld.get_unfilled_locations(1)))
        for count in range(5):
            with patch.object(item.game_bit, "set_value") as write:
                item.set_value(count)
                write.assert_called_once_with(12 + count * 4)

    def test_ocean_upper_ledge_bafomdad_requires_second_visit_access(self):
        multiworld = build_world(144)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        location = world.get_location("OFP: Second Visit Upper Ledge BafomDad")
        self.assertTrue(location.can_reach(state))
        state.remove(world.create_item("Water SpellStone 2"))
        self.assertFalse(location.can_reach(state))
        self.assertTrue(world.get_region("Ocean Force Point - Entrance").can_reach(state))
        state.collect(world.create_item("Water SpellStone 2"), prevent_sweep=True)
        self.assertTrue(location.can_reach(state))
        state.remove(world.create_item("Portal Device"))
        self.assertFalse(location.can_reach(state))


    def test_cape_claw_cannon_rewards_only_need_cape_access_freeze_and_portal(self):
        multiworld = build_world(141)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        for name in ("Staff", "Scarab Bag (Progressive)", "Scarab Bag (Progressive)"):
            state.collect(world.create_item(name), prevent_sweep=True)
        names = ("CC: Cannon Wall Under Wooden Walkway Cheat Token Well", "CC: Magic Upgrade",
                 "CC: Magic Cave Rock BafomDad")
        for name in names:
            self.assertFalse(world.get_location(name).can_reach(state), name)
        state.collect(world.create_item("Freeze Blast"), prevent_sweep=True)
        for name in names:
            self.assertFalse(world.get_location(name).can_reach(state), name)
        state.collect(world.create_item("Portal Device"), prevent_sweep=True)
        for name in names:
            self.assertTrue(world.get_location(name).can_reach(state), name)
        for missing in ("Freeze Blast", "Portal Device", "Staff", "Scarab Bag (Progressive)"):
            count = state.count(missing, 1)
            for _ in range(count):
                state.remove(world.create_item(missing))
            for name in names:
                self.assertFalse(world.get_location(name).can_reach(state), (name, missing))
            for _ in range(count):
                state.collect(world.create_item(missing), prevent_sweep=True)
        self.assertFalse(state.has("Gold Bars", 1))
        self.assertFalse(state.has("SharpClaw Disguise", 1))


    def test_dim_cages_and_gold_chest_do_not_require_fire_or_gold_for_entry(self):
        multiworld = build_world(136)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        for name in ("Fire Blaster", "DIM Gold Key", "DIM Silver Key"):
            while state.has(name, 1):
                state.remove(world.create_item(name))
        chest = world.get_location("DIM: Gold Key Chest")
        silver = world.get_location("DIM: Open Silver Cell")
        gold = world.get_location("DIM: Open Gold Cell")
        boss = world.get_location("DIM: Defeat Boss Galdon")
        self.assertTrue(chest.can_reach(state))
        self.assertFalse(silver.can_reach(state))
        self.assertFalse(gold.can_reach(state))
        self.assertFalse(boss.can_reach(state))
        state.collect(world.create_item("DIM Silver Key"), prevent_sweep=True)
        self.assertTrue(silver.can_reach(state))
        self.assertFalse(gold.can_reach(state))
        state.collect(world.create_item("DIM Gold Key"), prevent_sweep=True)
        self.assertTrue(gold.can_reach(state))
        self.assertFalse(boss.can_reach(state))
        self.assertFalse(world.get_location("DIM: Silver Key Chest").can_reach(state))
        state.remove(world.create_item("Dinosaur Horn"))
        self.assertFalse(chest.can_reach(state))
        self.assertFalse(silver.can_reach(state))
        self.assertFalse(gold.can_reach(state))

    def test_super_ground_quake_requires_normal_ground_quake(self):
        multiworld = build_world(103, plant_shuffle=True)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        for item in ("Ground Quake", "Fire Blaster"):
            while state.has(item, 1):
                state.remove(world.create_item(item))
        self.assertTrue(state.has("Super Ground Quake", 1))
        names = (
            "WC: Super Ground Quake Upgrade",
            "WC1: Gold Tooth Chest",
            "WC1: Defeat Boss RedEye King",
        )
        for name in names:
            self.assertFalse(world.get_location(name).access_rule(state), name)
        state.collect(world.create_item("Ground Quake"), prevent_sweep=True)
        for name in names:
            if name != "WC1: Defeat Boss RedEye King":
                self.assertTrue(world.get_location(name).access_rule(state), name)
        state.collect(world.create_item("Fire Blaster"), prevent_sweep=True)
        self.assertTrue(world.get_location("WC1: Defeat Boss RedEye King").access_rule(state))
        state.remove(world.create_item("Super Ground Quake"))
        self.assertFalse(world.get_location("WC1: Gold Tooth Chest").access_rule(state))

    def test_default_options_and_location_ids(self):
        multiworld = build_world(102)
        world = multiworld.worlds[1]
        self.assertFalse(world.options.death_link)
        self.assertFalse(world.options.scarab_rewards)
        self.assertEqual({data.id for data in LOCATION_CHEAT_WELLS.values()}, {2400, 3400, 4400, 6400, 7400, 8400, 10400, 11400})
        self.assertEqual(len({data.id for data in LOCATION_TABLE.values()}), len(LOCATION_TABLE))
        self.assertFalse(set(SCARAB_REWARDS) & {item.name for item in multiworld.itempool})
        self.assertTrue(set(LOCATION_CHEAT_WELLS) <= {loc.name for loc in world.get_locations()})
        self.assertFalse(hasattr(world.options, "crate_sanity"))

    def test_solo_and_multiworld_options_generate_beatable_seeds(self):
        for players, scarabs, death in itertools.product((1, 2), (False, True), (False, True)):
            with self.subTest(players=players, scarabs=scarabs, death=death):
                multiworld = build_world(
                    1020 + players, players, scarab_rewards=scarabs, death_link=death
                )
                self.assertEqual(len(multiworld.itempool), len(multiworld.get_unfilled_locations()))
                for world in multiworld.worlds.values():
                    options = world.fill_slot_data()["options"]
                    self.assertEqual(bool(options["death_link"]), death)
                    self.assertEqual(bool(options["scarab_rewards"]), scarabs)
                distribute_items_restrictive(multiworld)
                self.assertTrue(multiworld.can_beat_game())

    def test_walled_city_far_side_requires_quake_and_two_tricky_upgrades(self):
        multiworld = build_world(111)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        far_side = (
            "WC: BafomDad Across Bridge Dig Spot",
            "WC: BafomDad Behind Sun Temple Cave",
            "WC: BafomDad Near Bomb Plant Cave",
            "WC: Super Ground Quake Upgrade",
            "WC1: Gold Tooth Chest",
            "WC1: Silver Tooth Chest",
            "WC1: Defeat Boss RedEye King",
        )
        for name in ("Ground Quake", "Tricky (Progressive)"):
            while state.has(name, 1):
                state.remove(world.create_item(name))
        for quake, tricky in ((False, 0), (True, 0), (True, 1), (False, 2), (True, 2)):
            for name in ("Ground Quake", "Tricky (Progressive)"):
                while state.has(name, 1):
                    state.remove(world.create_item(name))
            if quake:
                state.collect(world.create_item("Ground Quake"), prevent_sweep=True)
            for _ in range(tricky):
                state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
            for name in far_side:
                with self.subTest(quake=quake, tricky=tricky, location=name):
                    self.assertEqual(
                        world.get_location(name).can_reach(state), quake and tricky == 2
                    )
            self.assertEqual(
                world.get_location("WC: BafomDad Near Arwing Dig Spot").can_reach(state),
                quake and tricky >= 1,
            )

    def test_walled_city_sun_stone_requires_freeze_blast(self):
        multiworld = build_world(113)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        sun = world.get_location("WC2: Collect Sun Stone")
        moon = world.get_location("WC2: Collect Moon Stone")
        self.assertTrue(sun.can_reach(state))
        while state.has("Freeze Blast", 1):
            state.remove(world.create_item("Freeze Blast"))
        self.assertTrue(sun.parent_region.can_reach(state))
        self.assertTrue(moon.can_reach(state))
        self.assertFalse(sun.can_reach(state))
        state.collect(world.create_item("Freeze Blast"), prevent_sweep=True)
        self.assertTrue(sun.can_reach(state))

    def test_walled_city_moon_stone_requires_portal_fire_and_display(self):
        for required in ("Ground Quake", "Portal Device", "Fire Blaster", "Hi-Tech Display Device"):
            with self.subTest(required=required):
                multiworld = build_world(114)
                world = multiworld.worlds[1]
                state = multiworld.get_all_state()
                moon = world.get_location("WC2: Collect Moon Stone")
                self.assertTrue(moon.can_reach(state))
                while state.has(required, 1):
                    state.remove(world.create_item(required))
                self.assertTrue(moon.parent_region.can_reach(state))
                self.assertFalse(moon.can_reach(state))
                state.collect(world.create_item(required), prevent_sweep=True)
                self.assertTrue(moon.can_reach(state))

    def test_walled_city_moon_palace_does_not_require_central_temple_access(self):
        multiworld = build_world(115)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        while state.has("Tricky (Progressive)", 1):
            state.remove(world.create_item("Tricky (Progressive)"))
        moon = world.get_location("WC2: Collect Moon Stone")
        self.assertTrue(moon.can_reach(state))
        self.assertFalse(world.get_region("Walled City - Central Temple").can_reach(state))
        self.assertFalse(world.get_location("WC2: Collect Sun Stone").can_reach(state))
        self.assertFalse(world.get_location("WC2: Place Moon Stone").can_reach(state))
        while state.has("Krazoa Spirit 6", 1):
            state.remove(world.create_item("Krazoa Spirit 6"))
        self.assertTrue(moon.can_reach(state))
        state.collect(world.create_item("Krazoa Spirit 6"), prevent_sweep=True)
        self.assertTrue(moon.can_reach(state))

    def test_walled_city_sun_palace_has_direct_access_but_requires_tricky_flame(self):
        multiworld = build_world(116)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        sun = world.get_location("WC2: Collect Sun Stone")
        moon = world.get_location("WC2: Collect Moon Stone")
        city = world.get_region("Walled City")
        for palace in (sun.parent_region, moon.parent_region):
            self.assertTrue(any(exit.connected_region == palace for exit in city.exits))
        while state.has("Tricky (Progressive)", 1):
            state.remove(world.create_item("Tricky (Progressive)"))
        self.assertTrue(sun.parent_region.can_reach(state))
        for tricky in range(3):
            with self.subTest(tricky=tricky):
                self.assertEqual(sun.can_reach(state), tricky == 2)
                self.assertTrue(moon.can_reach(state))
            if tricky < 2:
                state.collect(world.create_item("Tricky (Progressive)"), prevent_sweep=True)
        while state.has("Ground Quake", 1):
            state.remove(world.create_item("Ground Quake"))
        self.assertFalse(sun.can_reach(state))
        self.assertFalse(moon.can_reach(state))

    def test_walled_city_visit_labels_keep_all_location_ids(self):
        expected = {
            "WC1: Open Central Chamber": 12009,
            "WC1: Defeat Boss RedEye King": 12002,
            "WC1: Gold Tooth Chest": 12000,
            "WC1: Silver Tooth Chest": 12001,
            "WC2: Collect Sun Stone": 12004,
            "WC2: Collect Moon Stone": 12005,
            "WC2: Place Sun Stone": 12006,
            "WC2: Place Moon Stone": 12007,
            "WC2: Test of Knowledge": 12008,
            "WC: Super Ground Quake Upgrade": 12003,
            "WC: BafomDad Near Arwing Dig Spot": 12300,
            "WC: BafomDad Across Bridge Dig Spot": 12301,
            "WC: BafomDad Behind Sun Temple Cave": 12302,
            "WC: BafomDad Near Bomb Plant Cave": 12303,
        }
        for name, identifier in expected.items():
            self.assertEqual(LOCATION_TABLE[name].id, identifier)
        self.assertEqual(
            {name for name in LOCATION_TABLE if name.startswith(("WC:", "WC1:", "WC2:"))},
            set(expected),
        )
        multiworld = build_world(117)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        for name in expected:
            self.assertTrue(world.get_location(name).can_reach(state))

    def test_krazoa_five_requires_all_seven_prerequisites_without_endgame(self):
        multiworld = build_world(117)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        requirements = {
            "Walled City Access": 1,
            "Ground Quake": 1,
            "Sun Stone": 1,
            "Moon Stone": 1,
            "Tricky (Progressive)": 2,
            "Freeze Blast": 1,
            "Fire Blaster": 1,
        }
        for name, count in requirements.items():
            for _ in range(count):
                state.collect(world.create_item(name), prevent_sweep=True)
        knowledge = world.get_location("WC2: Test of Knowledge")
        self.assertTrue(knowledge.can_reach(state))
        self.assertFalse(state.has("Krazoa Spirit 6", 1))
        for name in requirements:
            with self.subTest(missing=name):
                state.remove(world.create_item(name))
                self.assertFalse(knowledge.can_reach(state))
                state.collect(world.create_item(name), prevent_sweep=True)
                self.assertTrue(knowledge.can_reach(state))

    def test_walled_city_central_temple_routes_are_separate_from_bridge(self):
        multiworld = build_world(112)
        world = multiworld.worlds[1]
        boss = world.get_location("WC1: Defeat Boss RedEye King")
        sun = world.get_location("WC2: Place Sun Stone")
        moon = world.get_location("WC2: Place Moon Stone")
        self.assertEqual(boss.parent_region.name, "Walled City - Central Temple")
        self.assertEqual(sun.parent_region.name, "Walled City - Act 2 Central Temple")
        self.assertEqual(moon.parent_region, sun.parent_region)
        city = world.get_region("Walled City")
        self.assertTrue(any(e.connected_region == sun.parent_region for e in city.exits))
        state = multiworld.get_all_state()
        while state.has("Moon Stone", 1):
            state.remove(world.create_item("Moon Stone"))
        self.assertTrue(sun.can_reach(state))
        self.assertFalse(moon.can_reach(state))
        state.collect(world.create_item("Moon Stone"), prevent_sweep=True)
        self.assertTrue(moon.can_reach(state))

    def test_cape_claw_transition_bottom_cells_allow_tracker_save_quit_route(self):
        multiworld = build_world(104)
        world = multiworld.worlds[1]
        names = (
            "CC: Transition Bottom Platform Fuel Cell",
            "CC: Transition Bottom Waterfall Fuel Cell",
            "CC: Transition Bottom Weeds Fuel Cell",
        )
        for cape_access, booster, glitched in itertools.product((False, True), repeat=3):
            with self.subTest(cape_access=cape_access, booster=booster, glitched=glitched):
                state = CollectionState(multiworld)
                for name in ("Dinosaur Planet Access", "Staff", "Scarab Bag (Progressive)"):
                    state.collect(world.create_item(name), prevent_sweep=True)
                if cape_access:
                    state.collect(world.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)
                if booster:
                    state.collect(world.create_item("Staff Booster"), prevent_sweep=True)
                if glitched:
                    state.collect(world.create_item(UT_GLITCH_LOGIC), prevent_sweep=True)
                for name in names:
                    self.assertEqual(
                        world.get_location(name).can_reach(state),
                        cape_access and (booster or glitched),
                        name,
                    )
        self.assertFalse(any(item.name == UT_GLITCH_LOGIC for item in multiworld.itempool))

    def test_vanilla_lightfoot_tree_code_is_tracker_glitch_access_only(self):
        for mode in ("vanilla", "ap_item", "always_open"):
            with self.subTest(mode=mode):
                multiworld = build_world(112, lightfoot_entrance=mode)
                world = multiworld.worlds[1]
                state = CollectionState(multiworld)
                for name in ("Dinosaur Planet Access", "Staff"):
                    state.collect(world.create_item(name), prevent_sweep=True)
                region = world.get_region("LightFoot Village - Main Area")
                self.assertEqual(region.can_reach(state), mode == "always_open")
                state.collect(world.create_item(UT_GLITCH_LOGIC), prevent_sweep=True)
                self.assertEqual(region.can_reach(state), mode != "ap_item")
                state.remove(world.create_item(UT_GLITCH_LOGIC))
                self.assertEqual(region.can_reach(state), mode == "always_open")
                state.collect(world.create_item("LightFoot Village Gate"), prevent_sweep=True)
                self.assertTrue(region.can_reach(state))

    def test_new_interaction_checks_keep_their_item_requirements(self):
        multiworld = build_world(113)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        handin = world.get_location("SHW: Give SnowHorn Golden Alpine Root")
        door = world.get_location("TTH: Queen Cave Portal Device Door")
        for name in ("SnowHorn Artifact", "Portal Device", "Tricky (Progressive)"):
            while state.has(name, 1):
                state.remove(world.create_item(name))
        self.assertFalse(handin.can_reach(state))
        self.assertFalse(door.can_reach(state))
        state.collect(world.create_item("SnowHorn Artifact"), prevent_sweep=True)
        self.assertTrue(handin.access_rule(state))
        self.assertTrue(handin.can_reach(state))
        self.assertFalse(state.has("Tricky (Progressive)", 1))
        state.remove(world.create_item("Rock Candy"))
        self.assertFalse(handin.can_reach(state))
        state.remove(world.create_item("Staff"))
        self.assertFalse(handin.can_reach(state))
        state.collect(world.create_item("Rock Candy"), prevent_sweep=True)
        self.assertTrue(handin.can_reach(state))
        state.collect(world.create_item("Portal Device"), prevent_sweep=True)
        self.assertTrue(door.can_reach(state))
        for name in (
            "Circle Block Platforms",
            "Triangle Block Platforms",
            "Square Block Platforms",
        ):
            self.assertTrue(world.create_item(name).classification & ItemClassification.progression)

    def test_rock_candy_reaches_snowhorn_wastes_without_tricky(self):
        multiworld = build_world(115)
        world = multiworld.worlds[1]
        state = CollectionState(multiworld)
        state.remove(world.create_item("Staff"))
        state.collect(world.create_item("Dinosaur Planet Access"), prevent_sweep=True)
        entrance = world.get_region("SnowHorn Wastes - Entrance")
        handin = world.get_location("SHW: Give SnowHorn Golden Alpine Root")
        self.assertFalse(entrance.can_reach(state))
        state.collect(world.create_item("Rock Candy"), prevent_sweep=True)
        self.assertTrue(entrance.can_reach(state))
        self.assertFalse(handin.can_reach(state))
        state.collect(world.create_item("SnowHorn Artifact"), prevent_sweep=True)
        self.assertTrue(handin.can_reach(state))
        self.assertFalse(world.get_location("SHW: Dig Alpine Root near Campfire").can_reach(state))
        state.remove(world.create_item("Rock Candy"))
        self.assertFalse(entrance.can_reach(state))
        self.assertFalse(handin.can_reach(state))

    def test_shop_modes_generate_the_expected_checks_and_roundtrip_slot_data(self):
        from worlds.sfa.items import PROGRESSION_ITEMS, SFAItemTags
        from worlds.sfa.options import ShopLocations

        maps = {name for name, data in LOCATION_SHOP.items() if SFALocationTags.MAP in data.tags}
        for mode, count in (("all_items", 26), ("all", 26), ("no_map", 6), ("nothing", 0)):
            with self.subTest(mode=mode):
                multiworld = build_world(116, shop_locations=mode)
                world = multiworld.worlds[1]
                locations = {location.name for location in world.get_locations()}
                shops = locations & LOCATION_SHOP.keys()
                self.assertEqual(len(shops), count)
                self.assertEqual(shops & maps, maps if count == 26 else set())
                value = world.fill_slot_data()["options"]["shop_locations"]
                self.assertEqual(
                    ShopLocations.from_any(value).value, world.options.shop_locations.value
                )
                starting = {item.name for item in multiworld.precollected_items[1]}
                for name, data in PROGRESSION_ITEMS.items():
                    if SFAItemTags.SHOP in data.tags:
                        self.assertEqual(name in starting, mode == "nothing", name)
                distribute_items_restrictive(multiworld)
                self.assertTrue(multiworld.can_beat_game())

    def test_cape_claw_bribe_and_gold_handin_have_separate_requirements(self):
        multiworld = build_world(114)
        world = multiworld.worlds[1]
        state = multiworld.get_all_state()
        bribe = world.get_location("CC: BribeClaw")
        handin = world.get_location("CC: Give HighTop Gold Bars")
        while state.has("Staff Booster", 1):
            state.remove(world.create_item("Staff Booster"))
        self.assertTrue(bribe.can_reach(state))
        self.assertTrue(handin.can_reach(state))
        while state.has("Scarab Bag (Progressive)", 1):
            state.remove(world.create_item("Scarab Bag (Progressive)"))
        self.assertFalse(bribe.access_rule(state))
        self.assertFalse(handin.access_rule(state))
        state.collect(world.create_item("Staff Booster"), prevent_sweep=True)
        self.assertFalse(bribe.access_rule(state))
        self.assertTrue(handin.access_rule(state))
        state.remove(world.create_item("Staff Booster"))
        state.collect(world.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)
        self.assertTrue(bribe.access_rule(state))
        self.assertTrue(handin.access_rule(state))
        state.remove(world.create_item("Gold Bars"))
        self.assertFalse(handin.access_rule(state))
        state.collect(world.create_item("Staff Booster"), prevent_sweep=True)
        self.assertFalse(handin.access_rule(state))

    def test_ice_mountain_well_shares_fuel_cell_access_plus_wallet(self):
        for plant_shuffle in (False, True):
            with self.subTest(plant_shuffle=plant_shuffle):
                multiworld = build_world(1022, plant_shuffle=plant_shuffle)
                world = multiworld.worlds[1]
                state = CollectionState(multiworld)
                fuel = world.get_location("IM: Cheat Well Fuel Cell")
                well = world.get_location("IM: Bomb Wall Near Cannon Cheat Token Well")
                self.assertFalse(fuel.can_reach(state))
                self.assertFalse(well.can_reach(state))
                for name in ("Dinosaur Planet Access", "Rock Candy"):
                    state.collect(world.create_item(name), prevent_sweep=True)
                self.assertTrue(fuel.can_reach(state))
                self.assertFalse(well.can_reach(state))
                state.collect(world.create_item("Scarab Bag (Progressive)"), prevent_sweep=True)
                self.assertTrue(well.can_reach(state))
                for name in ("Bomb Plant", "Fire Blaster", "Ground Quake"):
                    self.assertFalse(state.has(name, 1))
                state.remove(world.create_item("Rock Candy"))
                self.assertFalse(fuel.can_reach(state))
                self.assertFalse(well.can_reach(state))

    def test_wells_keep_their_local_access_requirements(self):
        multiworld = build_world(1021)
        state = multiworld.get_all_state()
        for prefix, item in (
            ("OFP:", "Portal Device"),
            ("CC:", "Freeze Blast"),
            ("CC:", "Portal Device"),
            ("LFV:", "Staff Booster"),
            ("MMP:", "Moon Seed"),
            ("VFP:", "Moon Seed"),
        ):
            location = next(
                loc
                for loc in multiworld.get_locations()
                if loc.name.startswith(prefix) and "Cheat Token Well" in loc.name
            )
            self.assertTrue(location.access_rule(state), location.name)
            owned = [entry for entry in multiworld.itempool if entry.name == item]
            for entry in owned:
                state.remove(entry)
            self.assertFalse(location.access_rule(state), location.name)
            for entry in owned:
                state.collect(entry, True)


class FeatureClientTests(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.commands = []
        self.deaths = 0
        self.defer = False
        self.ctx = self.context()
        features.connected(self.ctx)
        await asyncio.sleep(0)
        self.exchange_patch = patch.object(features, "_exchange", self.exchange)
        self.exchange_patch.start()

    async def asyncTearDown(self):
        self.exchange_patch.stop()
        self.temporary.cleanup()

    def context(self):
        return SimpleNamespace(
            _sfa_session_identity=("Seed", 0, 1),
            overlay_settings_path=str(Path(self.temporary.name) / "connection.json"),
            options={"scarab_rewards": True, "death_link": True},
            foxhollow_version="0.0.102",
            items_received=[],
            slot=1,
            auth="Test",
            player_names={1: "Test"},
            update_death_link=AsyncMock(),
            send_death=AsyncMock(),
        )

    async def exchange(self, reader, writer, command):
        self.commands.append(command)
        key = command.split()[0]
        if key == "extension_state":
            return dict(protocol=1, local_deaths=self.deaths, death_link=True, scarab_rewards=True)
        if self.defer and key in ("deathlink", "grant_scarabs"):
            return dict(ok=False, deferred=True)
        return dict(ok=True)

    def rewards(self, *names):
        return [SimpleNamespace(item=ALL_ITEMS_TABLE[name].id) for name in names]

    async def test_scarab_backlog_is_delivered_once_and_survives_restart(self):
        self.ctx.items_received = self.rewards("20 Scarabs", "Fire Blaster", "50 Scarabs")
        await features.sync(self.ctx, None, None)
        await features.sync(self.ctx, None, None)
        restored = self.context()
        restored.items_received = self.ctx.items_received
        features.connected(restored)
        await asyncio.sleep(0)
        await features.sync(restored, None, None)
        self.assertEqual(
            [cmd for cmd in self.commands if cmd.startswith("grant_scarabs")],
            ["grant_scarabs 0 20", "grant_scarabs 2 50"],
        )

    async def test_scarab_deferral_keeps_receipts_in_order(self):
        self.ctx.items_received = self.rewards("10 Scarabs", "50 Scarabs")
        self.defer = True
        await features.sync(self.ctx, None, None)
        self.assertEqual(self.ctx._extension_journal["scarabs"], [])
        self.assertFalse(any(cmd == "grant_scarabs 1 50" for cmd in self.commands))
        self.defer = False
        await features.sync(self.ctx, None, None)
        self.assertEqual(self.ctx._extension_journal["scarabs"], [0, 1])

    async def test_receiving_scarabs_does_not_require_own_pool_option(self):
        self.ctx.options["scarab_rewards"] = False
        self.ctx.items_received = self.rewards("10 Scarabs")
        await features.sync(self.ctx, None, None)
        self.assertIn("grant_scarabs 0 10", self.commands)

    async def test_remote_death_is_deduplicated_deferred_and_never_echoed(self):
        event = dict(time=1234.0, source="Other game")
        features.receive_death(self.ctx, event)
        features.receive_death(self.ctx, event)
        self.assertEqual(self.ctx._extension_pending_death, 1)
        self.defer = True
        await features.sync(self.ctx, None, None)
        self.assertEqual(self.ctx._extension_pending_death, 1)
        self.defer = False
        await features.sync(self.ctx, None, None)
        self.assertIsNone(self.ctx._extension_pending_death)
        self.ctx.send_death.assert_not_awaited()

    async def test_multiple_pending_deaths_coalesce(self):
        features.receive_death(self.ctx, dict(time=1, source="A"))
        features.receive_death(self.ctx, dict(time=2, source="B"))
        await features.sync(self.ctx, None, None)
        self.assertIn("deathlink 2", self.commands)
        self.assertNotIn("deathlink 1", self.commands)

    async def test_local_death_is_sent_once(self):
        await features.sync(self.ctx, None, None)
        self.deaths = 1
        await features.sync(self.ctx, None, None)
        await features.sync(self.ctx, None, None)
        self.ctx.send_death.assert_awaited_once()

    async def test_deathlink_off_prevents_sending_and_receiving(self):
        self.ctx.options["death_link"] = False
        features.receive_death(self.ctx, dict(time=1, source="Other"))
        await features.sync(self.ctx, None, None)
        self.deaths = 2
        await features.sync(self.ctx, None, None)
        self.ctx.send_death.assert_not_awaited()
        self.assertFalse(any(cmd.startswith("deathlink ") for cmd in self.commands))
        self.assertTrue(any(cmd.endswith(" 0 0") for cmd in self.commands))

    async def test_new_seed_or_slot_does_not_reuse_receipts(self):
        self.ctx._extension_journal["scarabs"] = [0]
        features._save(self.ctx)
        for identity in (("Other", 0, 1), ("Seed", 1, 1), ("Seed", 0, 2)):
            restored = self.context()
            restored._sfa_session_identity = identity
            features.connected(restored)
            await asyncio.sleep(0)
            self.assertEqual(restored._extension_journal["scarabs"], [])

    async def test_corrupt_journal_is_rejected(self):
        path = features._path(self.ctx)
        path.parent.mkdir(parents=True, exist_ok=True)
        for data in (
            [],
            {"scarabs": [-1], "remote_serial": 0},
            {"scarabs": [True], "remote_serial": 0},
            {"scarabs": [], "remote_serial": -1},
        ):
            path.write_text(json.dumps(data))
            with self.subTest(data=data), self.assertRaises(ValueError):
                features.connected(self.context())

    async def test_old_native_can_only_use_disabled_features(self):
        self.ctx.foxhollow_version = "0.0.101"
        with self.assertRaises(ConnectionError):
            await features.sync(self.ctx, None, None)
        self.ctx.options = {}
        await features.sync(self.ctx, None, None)
        self.assertEqual(self.commands, [])
        self.ctx.items_received = self.rewards("50 Scarabs")
        with self.assertRaises(ConnectionError):
            await features.sync(self.ctx, None, None)

    async def test_protocol_mismatch_rejected_before_policy(self):
        with patch.object(
            features, "_exchange", AsyncMock(return_value={"protocol": 99})
        ) as exchange:
            with self.assertRaises(ConnectionError):
                await features.sync(self.ctx, None, None)
            self.assertEqual(exchange.await_count, 1)

    async def test_missing_hooks_report_feature_unavailable(self):
        state = dict(protocol=1, local_deaths=0, death_link=False, scarab_rewards=True)
        with patch.object(features, "_exchange", AsyncMock(return_value=state)):
            with self.assertRaisesRegex(ConnectionError, "DeathLink"):
                await features.sync(self.ctx, None, None)


if __name__ == "__main__":
    unittest.main()
