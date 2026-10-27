import csv
from pathlib import Path
import re
import unittest
from unittest.mock import patch

from test_runtime_features import build_world
from worlds.sfa.id_layout import (
    ID_LAYOUT_VERSION, ITEM_ID_GROUPS, ITEM_IDS,
    LOCATION_GROUP_OFFSETS, LOCATION_ID_GROUPS, LOCATION_IDS,
)
from worlds.sfa.items import ALL_ITEMS_TABLE, SFAItemData
from worlds.sfa.locations import LOCATION_TABLE, LOCATION_SHOP, LOCATION_UPGRADE, SFALocationData
from worlds.sfa.SFAClient import SFAContext

ROOT = Path(__file__).resolve().parents[1]


class IdLayoutTests(unittest.TestCase):
    def test_explicit_ids_cover_every_definition_and_are_unique(self):
        for definitions, ids, lookup in (
            (ALL_ITEMS_TABLE, ITEM_IDS, SFAItemData.get_by_id),
            (LOCATION_TABLE, LOCATION_IDS, SFALocationData.get_by_id),
        ):
            self.assertEqual({n: d.id for n, d in definitions.items()}, ids)
            self.assertEqual(len(ids), len(set(ids.values())))
            self.assertEqual(list(d.id for d in definitions.values()), sorted(ids.values()))
            for name, identifier in ids.items():
                self.assertIs(lookup(identifier), definitions[name])

    def test_first_visit_area_order_and_reserved_subgroups(self):
        self.assertEqual(list(LOCATION_ID_GROUPS), [
            "Krazoa Palace", "ThornTail Hollow", "SnowHorn Wastes", "Ice Mountain",
            "DarkIce Mines", "Moon Mountain Pass", "Volcano Force Point", "Cape Claw",
            "CloudRunner Fortress", "Ocean Force Point", "LightFoot Village", "Walled City", "Dragon Rock",
        ])
        for index, area in enumerate(LOCATION_ID_GROUPS.values(), 1):
            self.assertEqual((area["start"], area["end"]), (index * 1000, index * 1000 + 999))
            self.assertEqual(set(area["groups"]), set(LOCATION_GROUP_OFFSETS))
            for group, names in area["groups"].items():
                start = area["start"] + LOCATION_GROUP_OFFSETS[group]
                self.assertTrue(all(start <= value < start + 100 for value in names.values()))
                if "reserved" in group:
                    self.assertFalse(names)
        shw = LOCATION_ID_GROUPS["SnowHorn Wastes"]["groups"]["Main progression"]
        self.assertLess(shw["SHW: Rescue GateKeeper"], shw["SHW: Test of Strength"])
        for first, second in [("VFP: Insert Fire SpellStone 1", "VFP: Insert Fire SpellStone 2"),
                              ("OFP: Insert Water SpellStone 1", "OFP: Insert Water SpellStone 2")]:
            self.assertEqual(LOCATION_IDS[first] // 1000, LOCATION_IDS[second] // 1000)
            self.assertLess(LOCATION_IDS[first], LOCATION_IDS[second])

    def test_items_start_after_locations_and_keep_full_reserved_thousand(self):
        start = (max(area["end"] for area in LOCATION_ID_GROUPS.values()) // 1000 + 1) * 1000
        self.assertEqual(min(ITEM_IDS.values()), start)
        for index, group in enumerate(ITEM_ID_GROUPS.values()):
            self.assertEqual(group["start"], start + 100 * index)
            self.assertEqual(group["end"], group["start"] + 99)
            self.assertTrue(all(group["start"] <= value <= group["end"] for value in group["items"].values()))
        self.assertEqual(max(group["end"] for group in ITEM_ID_GROUPS.values()), start + 999)

    def test_linked_rewards_and_native_constants_match_new_ids(self):
        for data in [*LOCATION_SHOP.values(), *LOCATION_UPGRADE.values()]:
            if data.linked_item:
                self.assertIsNotNone(SFAItemData.get_by_id(data.linked_item))
        header = (ROOT / "native/include/ap_location_ids.h").read_text()
        parsed = dict((name, int(value)) for name, value in re.findall(r"(SFA_AP_LOCATION_\w+) = (\d+)", header))
        for name, identifier in LOCATION_IDS.items():
            constant = "SFA_AP_LOCATION_" + re.sub("[^A-Z0-9]+", "_", name.upper()).strip("_")
            self.assertEqual(parsed[constant], identifier)
        self.assertEqual(len(parsed), len(LOCATION_IDS))
        self.assertIn("KP: Dark Room BafomDad Crate", LOCATION_TABLE)
        self.assertNotIn("KP: Dark Room BafomDad", LOCATION_TABLE)

    def test_audit_lists_every_old_and_new_id_once(self):
        for filename, ids in [("item-id-migration.csv", ITEM_IDS), ("location-id-migration.csv", LOCATION_IDS)]:
            with (ROOT / "audit" / filename).open(newline="") as stream:
                rows = list(csv.DictReader(stream))
            self.assertEqual({r["name"]: int(r["new_id"]) for r in rows}, ids)
            self.assertEqual(len(rows), len(ids))
            self.assertEqual(len({r["old_id"] for r in rows}), len(rows))

    def test_generated_slot_and_tracker_groups_use_the_new_layout(self):
        world = build_world(149).worlds[1]
        self.assertEqual(world.fill_slot_data()["id_layout_version"], ID_LAYOUT_VERSION)
        for area, group in LOCATION_ID_GROUPS.items():
            self.assertEqual(world.location_name_groups[area], {name for entries in group["groups"].values() for name in entries})
        for label, group in ITEM_ID_GROUPS.items():
            if group["items"]:
                self.assertEqual(world.item_name_groups[label], set(group["items"]))


class IdLayoutClientTests(unittest.IsolatedAsyncioTestCase):
    async def test_old_seed_is_rejected_before_received_items_are_processed(self):
        context = SFAContext(None, None)
        try:
            for layout in (None, 1, 3):
                context.slot = 1
                context.received_items_id = [1, 2]
                with patch("worlds.sfa.SFAClient.logger.error") as error, patch("CommonClient.CommonContext.on_package") as upstream:
                    context.on_package("Connected", {"slot_data": {"id_layout_version": layout}})
                    context.on_package("ReceivedItems", {"index": 0, "items": []})
                    upstream.assert_not_called()
                    error.assert_called_once()
                self.assertIsNone(context.slot)
                self.assertFalse(context._native_policy_ready)
                self.assertEqual(context.received_items_id, [])
        finally:
            context.keep_alive_task.cancel()
            await __import__("asyncio").gather(context.keep_alive_task, return_exceptions=True)
