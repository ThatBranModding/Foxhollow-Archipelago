from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum, auto
from typing import TYPE_CHECKING

from BaseClasses import ItemClassification, Location
from rule_builder.options import OptionFilter
from rule_builder.rules import Has, HasAll, HasAllCounts, HasAny, Rule, True_

from .addresses import T0_ADDRESS, T1_ADDRESS
from .bit_helper import GameBit
from .constants import SFAEvent, SFAFullGameEvent
from .items import ITEM_STAFF, UT_GLITCH_LOGIC
from .options import LightfootQuests
from .regions import SFARegion
from .rules import GoalRequirements, CanBuy, CanExplodeBombPlant, CanGoDarkRoom, CanGrowMoonSeed

if TYPE_CHECKING:
    from .world import SFAWorld


class SFALocation(Location):

    game: str = "Star Fox Adventures"


class SFALocationTags(Enum):

    MAP = auto()
    ACTIVE_ZONE = auto()
    SIDE_QUEST = auto()
    BOSS = auto()
    SPELLSTONE = auto()
    SPIRIT = auto()
    RUNTIME = auto()
    FOOD_SHOP = auto()


@dataclass
class SFALocationData:

    id: int
    game_bit: GameBit
    region: SFARegion
    rule: Rule[SFAWorld]
    tags: list[SFALocationTags] = field(default_factory=lambda: [])

    @classmethod
    def get_by_id(cls, id: int) -> SFALocationData | None:

        for item in LOCATION_TABLE.values():
            if item.id == id:
                return item
        return None

    @classmethod
    def get_by_name(cls, name: str) -> SFALocationData | None:

        return LOCATION_TABLE.get(name)

    def is_checked(self) -> bool:

        return self.game_bit.get_bit()

    def get_bit(self) -> bool:

        return self.game_bit.get_bit()

    def set_bit(self, state: bool) -> None:

        self.game_bit.set_bit(state)


@dataclass
class SFATimedLocationData(SFALocationData):

    max_time: int = 65535

    def is_checked(self) -> bool:

        return 0 < self.game_bit.get_value() <= self.max_time


@dataclass
class SFAUpgradeLocationData(SFALocationData):

    linked_item: int = 0
    mc_bitflag: int = 0


@dataclass
class SFAShopLocationData(SFALocationData):

    linked_item: int = 0
    cost: int = 0

    def is_checked(self) -> bool:
        return SFALocationTags.FOOD_SHOP not in self.tags and super().is_checked()


@dataclass
class SFACountLocationData(SFALocationData):

    count: int = 1

    def is_checked(self):

        value = self.game_bit.get_value()
        return value >= self.count


def locations_name_to_id_dict() -> dict[str, int]:

    return {name: data.id for name, data in LOCATION_TABLE.items()}


def create_regular_locations(world: SFAWorld) -> None:

    for loc_name, loc_data in LOCATION_TABLE.items():
        if SFALocationTags.FOOD_SHOP in loc_data.tags:
            if world.options.shop_locations != "all_items":
                continue
        elif world.options.shop_locations == "nothing" and loc_data in LOCATION_SHOP.values():
            continue
        if world.options.shop_locations == "no_map" and SFALocationTags.MAP in loc_data.tags:
            continue
        if world.options.lightfoot_quests == 0 and SFALocationTags.SIDE_QUEST in loc_data.tags:
            continue

        region = world.get_region(loc_data.region.value)
        sfa_location = SFALocation(world.player, loc_name, loc_data.id, region)
        region.locations.append(sfa_location)
        world.progress_locations.add(loc_name)
        world.set_rule(sfa_location, loc_data.rule)
        if loc_name in {"KP: Krystal Intro Bafomdad Below", "Intro: Scales galleon gold key below deck"}:
            sfa_location.item_rule = (
                lambda item, previous=sfa_location.item_rule, game=world.game: previous(item)
                and (item.game != game or item.name not in ITEM_STAFF)
            )

        if loc_name in {
            "WC2: Test of Knowledge",
            "KP: Release Spirit 5",
            "KP: Obtain Spirit 6",
            "KP: Release Spirit 6",
        }:
            if world.multiworld.players > 1:
                sfa_location.item_rule = (
                    lambda item, previous=sfa_location.item_rule, sfa_player=world.player: previous(
                        item
                    )
                    and item.player != sfa_player
                )
            else:
                sfa_location.item_rule = lambda item, previous=sfa_location.item_rule: previous(
                    item
                ) and not bool(item.classification & ItemClassification.progression)


def create_events(world: SFAWorld) -> None:

    def _create_loc_event(loc_name: str, event_name: str) -> None:

        loc_data = LOCATION_TABLE[loc_name]
        region = world.get_region(loc_data.region.value)
        region.add_event(event_name, event_name, loc_data.rule, show_in_spoiler=False)

    _create_loc_event("DIM: Defeat Boss Galdon", SFAEvent.BOSS_DIM)
    _create_loc_event("CRF: Defeat Boss SharpClaw Race", SFAEvent.BOSS_CRF)
    _create_loc_event("VFP: Insert Fire SpellStone 1", SFAEvent.FIRE_SPELLSTONE_1)
    _create_loc_event("OFP: Insert Water SpellStone 1", SFAEvent.WATER_SPELLSTONE_1)
    _create_loc_event("CC: Give HighTop Gold Bars", SFAEvent.HIGHTOP_GOLD_BARS)
    _create_loc_event("KP: Release Spirit 2", SFAEvent.SPIRIT_2)
    _create_loc_event("KP: Release Spirit 3", SFAEvent.SPIRIT_3)
    _create_loc_event("WC1: Defeat Boss RedEye King", SFAFullGameEvent.BOSS_WC)
    _create_loc_event("VFP: Insert Fire SpellStone 2", SFAFullGameEvent.FIRE_SPELLSTONE_2)
    _create_loc_event("SHW: Test of Strength", SFAFullGameEvent.SPIRIT_4)
    _create_loc_event("DR: Defeat Boss Drakor", SFAFullGameEvent.BOSS_DR)
    _create_loc_event("OFP: Insert Water SpellStone 2", SFAFullGameEvent.WATER_SPELLSTONE_2)
    _create_loc_event("WC2: Test of Knowledge", SFAFullGameEvent.SPIRIT_5)
    _create_loc_event("KP: Release Spirit 4", SFAFullGameEvent.RELEASE_SPIRIT_4)
    _create_loc_event("KP: Release Spirit 5", SFAFullGameEvent.RELEASE_SPIRIT_5)
    _create_loc_event("KP: Obtain Spirit 6", SFAFullGameEvent.OBTAIN_SPIRIT_6)
    _create_loc_event("KP: Release Spirit 6", SFAFullGameEvent.RELEASE_SPIRIT_6)

    final_region = world.get_region(SFARegion.FINAL_BATTLE.value)
    final_region.add_event(
        SFAFullGameEvent.FINAL, SFAFullGameEvent.FINAL, True_(), show_in_spoiler=False
    )


def create_all_locations(world: SFAWorld) -> None:

    create_regular_locations(world)
    create_events(world)


LOCATION_UPGRADE: dict[str, SFAUpgradeLocationData] = {
    "TTH: Fire Blaster Upgrade": SFAUpgradeLocationData(
        2000, GameBit(0x06FC), SFARegion.TH, True_(), linked_item=14001, mc_bitflag=0
    ),
    "TTH Well: Staff Booster Upgrade": SFAUpgradeLocationData(
        2008, GameBit(0x0706), SFARegion.TH_WELL, CanExplodeBombPlant(), linked_item=14002, mc_bitflag=1
    ),
    "VFP: Freeze Blast Upgrade": SFAUpgradeLocationData(
        7000,
        GameBit(0x0703),
        SFARegion.VFP_PAST_BRIDGE,
        Has("Fire Blaster") & Has("Fire SpellStone 1") & Has("Tricky (Progressive)", 2),
        linked_item=14003,
        mc_bitflag=3,
    ),
    "MMP: Ground Quake Upgrade": SFAUpgradeLocationData(
        6000,
        GameBit(0x06FE),
        SFARegion.MMP,
        Has("Moon Pass Key"),
        linked_item=14004,
        mc_bitflag=4,
    ),
    "WC: Super Ground Quake Upgrade": SFAUpgradeLocationData(
        12003,
        GameBit(0x06FF),
        SFARegion.WC_ACROSS_BRIDGE,
        Has("Ground Quake") & Has("Tricky (Progressive)", 2) & CanExplodeBombPlant(),
        linked_item=14007,
        mc_bitflag=5,
    ),
}


LOCATION_SHOP: dict[str, SFAShopLocationData] = {
    "TTH Store: Rock Candy": SFAShopLocationData(
        2101, GameBit(0x035F), SFARegion.TH, CanBuy(10), linked_item=14305, cost=10
    ),
    "TTH Store: Hi-Tech Display Device": SFAShopLocationData(
        2102, GameBit(0x035E), SFARegion.TH, CanBuy(20), linked_item=14306, cost=20
    ),
    "TTH Store: Tricky Ball": SFAShopLocationData(
        2103, GameBit(0x084C), SFARegion.TH, CanBuy(15), linked_item=14307, cost=15
    ),
    "TTH Store: BafomDad Holder": SFAShopLocationData(
        2104, GameBit(0x09EE), SFARegion.TH, CanBuy(20), linked_item=14308, cost=20
    ),
    "TTH Store: FireFly Lantern": SFAShopLocationData(
        2105, GameBit(0x0717), SFARegion.TH, CanBuy(20), linked_item=14309, cost=20
    ),
    "TTH Store: Snowhorn Artifact": SFAShopLocationData(
        2106, GameBit(0x0060), SFARegion.TH, CanBuy(130), linked_item=14311, cost=130
    ),
    "TTH Store: Map Cape Claw": SFAShopLocationData(
        2107, GameBit(0x0841), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map Ocean Force Point": SFAShopLocationData(
        2108, GameBit(0x083F), SFARegion.TH, CanBuy(10), [SFALocationTags.MAP], cost=10
    ),
    "TTH Store: Map Krazoa Palace": SFAShopLocationData(
        2109, GameBit(0x083D), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map Dragon Rock": SFAShopLocationData(
        2110, GameBit(0x0839), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map ThornTail Hollow": SFAShopLocationData(
        2111, GameBit(0x0837), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map Moon Pass": SFAShopLocationData(
        2112, GameBit(0x0845), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map LightFoot Village": SFAShopLocationData(
        2113, GameBit(0x0836), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map DarkIce Mines": SFAShopLocationData(
        2114, GameBit(0x0833), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map CloudRunner Fortress": SFAShopLocationData(
        2115, GameBit(0x0835), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map Walled City": SFAShopLocationData(
        2116, GameBit(0x0840), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map SnowHorn Wastes": SFAShopLocationData(
        2117, GameBit(0x0834), SFARegion.TH, CanBuy(5), [SFALocationTags.MAP], cost=5
    ),
    "TTH Store: Map Volcano Force Point": SFAShopLocationData(
        2118, GameBit(0x0832), SFARegion.TH, CanBuy(10), [SFALocationTags.MAP], cost=10
    ),
}

LOCATION_FOOD_SHOP: dict[str, SFAShopLocationData] = {
    "TTH Store: Dumbledang Pod": SFAShopLocationData(
        2119, GameBit(0), SFARegion.TH, CanBuy(3), [SFALocationTags.FOOD_SHOP], cost=3
    ),
    "TTH Store: Dumbledang Pods (4)": SFAShopLocationData(
        2120, GameBit(0), SFARegion.TH, CanBuy(10), [SFALocationTags.FOOD_SHOP], cost=10
    ),
    "TTH Store: PukPuk Egg": SFAShopLocationData(
        2121, GameBit(0), SFARegion.TH, CanBuy(6), [SFALocationTags.FOOD_SHOP], cost=6
    ),
    "TTH Store: PukPuk Eggs (7)": SFAShopLocationData(
        2122, GameBit(0), SFARegion.TH, CanBuy(15), [SFALocationTags.FOOD_SHOP], cost=15
    ),
    "TTH Store: Bomb Spore": SFAShopLocationData(
        2123, GameBit(0), SFARegion.TH, CanBuy(5), [SFALocationTags.FOOD_SHOP], cost=5
    ),
    "TTH Store: GrubTub Fungus": SFAShopLocationData(
        2124, GameBit(0), SFARegion.TH, CanBuy(12), [SFALocationTags.FOOD_SHOP], cost=12
    ),
    "TTH Store: FireFly": SFAShopLocationData(
        2125, GameBit(0), SFARegion.TH, CanBuy(10), [SFALocationTags.FOOD_SHOP], cost=10
    ),
    "TTH Store: Fuel Cell": SFAShopLocationData(
        2126, GameBit(0), SFARegion.TH, CanBuy(10), [SFALocationTags.FOOD_SHOP], cost=10
    ),
}
LOCATION_SHOP.update(LOCATION_FOOD_SHOP)


LOCATION_ANY: dict[str, SFALocationData] = {
    "Intro: Scales galleon gold key below deck": SFALocationData(
        1100, GameBit(0x01DC, T1_ADDRESS), SFARegion.WORLDMAP, True_(), [SFALocationTags.RUNTIME]
    ),
    "DR: Free EarthWalker": SFALocationData(
        13001, GameBit(0x04C0), SFARegion.DR, Has("Staff")
    ),
    "DR: Free HighTop": SFALocationData(
        13002, GameBit(0x04D4), SFARegion.DR, HasAll("Staff", "Fire Blaster", "Staff Booster")
    ),
    "DR: Free CloudRunner": SFALocationData(
        13003, GameBit(0x04DC), SFARegion.DR,
        HasAll("Staff", "Fire Blaster", "Staff Booster", "Freeze Blast") & Has("Tricky (Progressive)", 2)
    ),
    "CRF: Reactivate Wind Lifts": SFALocationData(
        9008, GameBit(0x02B0), SFARegion.CRF_POWERED, Has("Staff")
    ),
    "WC1: Open Central Chamber": SFALocationData(
        12009, GameBit(0x0436), SFARegion.WC_CENTRAL_TEMPLE, True_()
    ),
    "CC: BribeClaw": SFALocationData(8000, GameBit(0x022B), SFARegion.CC_OPEN, CanBuy(25)),
    "SHW: Give SnowHorn Golden Alpine Root": SFALocationData(
        3003,
        GameBit(0x0061),
        SFARegion.SW_ENTRANCE,
        Has("SnowHorn Artifact"),
    ),
    "TTH: Queen Cave Portal Device Door": SFALocationData(
        2010, GameBit(0x00FF), SFARegion.TH, Has("Portal Device")
    ),
    "SHW: Magic Upgrade": SFALocationData(
        3100, GameBit(0x0010), SFARegion.SW_WATERSPOUT, Has("Tricky (Progressive)")
    ),
    "SHW: Feed Alpine Root 1": SFACountLocationData(
        3000, GameBit(0x0033, bit_size=3), SFARegion.SW_WATERSPOUT, Has("SHW Alpine Root", 1), count=1
    ),
    "SHW: Feed Alpine Root 2": SFACountLocationData(
        3001, GameBit(0x0033, bit_size=3), SFARegion.SW_WATERSPOUT, Has("SHW Alpine Root", 2), count=2
    ),
    "SHW: Rescue GateKeeper": SFALocationData(3002, GameBit(0x0058), SFARegion.SW_GATE, True_()),
    "TTH Well: White GrubTub 1": SFALocationData(
        2001, GameBit(0x00A8), SFARegion.TH_WELL_BOTTOM, Has("FireFly Lantern")
    ),
    "TTH Well: White GrubTub 2": SFALocationData(
        2002, GameBit(0x00A7), SFARegion.TH_WELL_BOTTOM, Has("FireFly Lantern")
    ),
    "TTH Well: White GrubTub 3": SFALocationData(
        2003,
        GameBit(0x00A5),
        SFARegion.TH_WELL_BOTTOM,
        Has("FireFly Lantern") & CanExplodeBombPlant(),
    ),
    "TTH Well: White GrubTub 4": SFALocationData(
        2004, GameBit(0x00A3), SFARegion.TH_WELL_BOTTOM, Has("FireFly Lantern") & Has("Staff Booster")
    ),
    "TTH Well: White GrubTub 5": SFALocationData(
        2005,
        GameBit(0x00A4),
        SFARegion.TH_WELL_BOTTOM,
        Has("FireFly Lantern") & Has("Staff Booster") & CanExplodeBombPlant(),
    ),
    "TTH Well: White GrubTub 6": SFALocationData(
        2006,
        GameBit(0x00A6),
        SFARegion.TH_WELL_BOTTOM,
        Has("FireFly Lantern") & Has("Staff Booster") & CanExplodeBombPlant(),
    ),
    "TTH: Magic Upgrade above Store": SFALocationData(
        2100,
        GameBit(0x0011),
        SFARegion.TH,
        Has("Staff Booster") & Has("Fire Blaster") & CanExplodeBombPlant(),
    ),
    "TTH: Feed Queen White GrubTubs": SFACountLocationData(
        2007, GameBit(0x00AD, bit_size=3), SFARegion.TH, Has("White GrubTub", 6), count=6
    ),
    "DIM: Release Entrance SnowHorn": SFALocationData(
        5000,
        GameBit(0x0366),
        SFARegion.DIM_ENTRANCE,
        Has("Tricky (Progressive)") & Has("DIM Shackle Key"),
    ),
    "DIM: Rescue Injured SnowHorn": SFALocationData(
        5001, GameBit(0x036B), SFARegion.DIM_ENTRANCE, Has("Entrance Bridge Cog")
    ),
    "DIM: Feed Injured SnowHorn": SFALocationData(
        5002,
        GameBit(0x036D),
        SFARegion.DIM_ENTRANCE,
        HasAllCounts({"Entrance Bridge Cog": 1, "DIM Alpine Root": 2}),
    ),
    "DIM: Enemy Gate Cog Chest": SFALocationData(
        5004, GameBit(0x0370), SFARegion.DIM_FORT, Has("Staff Booster")
    ),
    "DIM: Hut Cog Chest": SFALocationData(
        5005, GameBit(0x0372), SFARegion.DIM_FORT, Has("Staff Booster")
    ),
    "DIM: Ice Cog Chest": SFALocationData(
        5006,
        GameBit(0x0374),
        SFARegion.DIM_FORT,
        Has("Staff Booster") & Has("Tricky (Progressive)", 2),
    ),
    "DIM: Fire Puzzle Reward": SFALocationData(
        5007,
        GameBit(0x03BC),
        SFARegion.DIM_FORT,
        Has("Fire Blaster")
        & HasAllCounts({"SharpClaw Fort Bridge Cogs": 3, "Tricky (Progressive)": 2}),
    ),
    "DIM: Shackle Key Chest": SFALocationData(
        5003,
        GameBit(0x0365),
        SFARegion.DIM_ENTRANCE,
        Has("Tricky (Progressive)"),
        tags=[SFALocationTags.ACTIVE_ZONE],
    ),
    "DIM: Silver Key Chest": SFALocationData(
        5008,
        GameBit(0x03DC),
        SFARegion.DIM_BOTTOM,
        Has("Fire Blaster") & Has("Staff Booster"),
        tags=[SFALocationTags.ACTIVE_ZONE],
    ),
    "DIM: Gold Key Chest": SFALocationData(
        5009,
        GameBit(0x03DA),
        SFARegion.DIM_BOTTOM,
        Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.ACTIVE_ZONE],
    ),
    "DIM: Open Silver Cell": SFALocationData(
        5010, GameBit(0x03E3), SFARegion.DIM_BOTTOM, Has("DIM Silver Key")
    ),
    "DIM: Open Gold Cell": SFALocationData(
        5011, GameBit(0x03E2), SFARegion.DIM_BOTTOM, Has("DIM Gold Key")
    ),
    "DIM: Defeat Boss Galdon": SFALocationData(
        5012,
        GameBit(0x0120, T0_ADDRESS),
        SFARegion.DIM_BOTTOM,
        Has("Fire Blaster") & Has("Tricky (Progressive)", 2) & Has("DIM Gold Key"),
        tags=[SFALocationTags.BOSS],
    ),
    "VFP: Insert Fire SpellStone 1": SFALocationData(
        7001,
        GameBit(0x0573),
        SFARegion.VFP_WARP_ROOM,
        Has("Fire SpellStone 1"),
        tags=[SFALocationTags.SPELLSTONE],
    ),
    "MMP: Test of Combat": SFALocationData(
        6001,
        GameBit(0x0537),
        SFARegion.MMP_SHRINE,
        Has("Freeze Blast") & Has("Tricky (Progressive)", 2) & Has("Fire Blaster"),
        [SFALocationTags.ACTIVE_ZONE],
    ),
    "KP: Release Spirit 2": SFALocationData(
        1000,
        GameBit(0x0523),
        SFARegion.KP_MAIN,
        Has("Krazoa Spirit 2") & Has("Fire Blaster"),
        tags=[SFALocationTags.SPIRIT],
    ),
    "KP: Release Spirit 3": SFALocationData(
        1001,
        GameBit(0x052A),
        SFARegion.KP_MAIN,
        Has("Krazoa Spirit 3") & Has("SharpClaw Disguise"),
        tags=[SFALocationTags.SPIRIT],
    ),
    "CC: Magic Upgrade": SFALocationData(
        8104, GameBit(0x0012), SFARegion.CC_OPEN, HasAll("Freeze Blast", "Portal Device")
    ),
    "CC: Give HighTop Gold Bars": SFALocationData(
        8001,
        GameBit(0x0242),
        SFARegion.CC_OPEN,
        Has("Gold Bars", 4) & (CanBuy(25) | Has("Staff Booster")),
    ),
    "CC: Rescue CloudRunner": SFALocationData(
        8002,
        GameBit(0x024A),
        SFARegion.CC_POST_QUEST,
        True_(),
    ),
    "CC: Fire Gem behind Waterfall": SFALocationData(
        8004,
        GameBit(0x025F),
        SFARegion.CC_POST_QUEST,
        Has("SharpClaw Disguise") & Has("Tricky (Progressive)") & Has("Freeze Blast"),
    ),
    "CC: Fire Gem from LightFoot": SFALocationData(
        8003,
        GameBit(0x0259),
        SFARegion.CC_OPEN,
        True_(),
    ),
    "CRF: Entrance Platform Race": SFALocationData(
        9000,
        GameBit(0x09F5),
        SFARegion.CRF_LANDING,
        True_(),
    ),
    "CRF: Explode Prison Ceiling": SFALocationData(
        9001,
        GameBit(0x02B9),
        SFARegion.CRF_PRISON,
        True_(),
    ),
    "CRF: Rescue Gradabug": SFALocationData(
        9002,
        GameBit(0x02A1),
        SFARegion.CRF_PRISON,
        Has("Staff"),
    ),
    "CRF: Red Crystal Chest": SFALocationData(
        9003,
        GameBit(0x02A7),
        SFARegion.CRF_MAIN,
        True_(),
    ),
    "CRF: Green Crystal Chest": SFALocationData(
        9004,
        GameBit(0x02A8),
        SFARegion.CRF_MAIN,
        Has("Freeze Blast"),
    ),
    "CRF: Blue Crystal Chest": SFALocationData(
        9005,
        GameBit(0x02A9),
        SFARegion.CRF_MAIN,
        Has("Freeze Blast") & Has("Staff Booster"),
    ),
    "CRF: Rescue Queen CloudRunner": SFALocationData(
        9006,
        GameBit(0x02CB),
        SFARegion.CRF_POWERED,
        Has("SharpClaw Disguise"),
    ),
    "CRF: Defeat Boss SharpClaw Race": SFALocationData(
        9007,
        GameBit(0x012B, T1_ADDRESS),
        SFARegion.CRF_POWERED,
        HasAll("Fire Blaster", "Staff Booster", "CloudRunner Flute") & CanGoDarkRoom(),
        tags=[SFALocationTags.BOSS],
    ),
    "OFP: Insert Water SpellStone 1": SFALocationData(
        10000,
        GameBit(0x05E9),
        SFARegion.OFP_ENTRANCE,
        HasAll(
            "Water SpellStone 1",
            "Staff Booster",
            "SharpClaw Disguise",
            "Fire Blaster",
            "Freeze Blast",
        )
        & Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.SPELLSTONE],
    ),
    "LFV: Entrance Baby Quest": SFALocationData(
        11000,
        GameBit(0x01AB),
        SFARegion.LFV_MAIN,
        HasAll(
            "Circle Block Platforms", "Staff Booster", options=[OptionFilter(LightfootQuests, True)]
        ),
        [SFALocationTags.SIDE_QUEST],
    ),
    "LFV: Forest Baby Quest": SFALocationData(
        11001,
        GameBit(0x01AC),
        SFARegion.LFV_MAIN,
        Has("Staff Booster", options=[OptionFilter(LightfootQuests, True)])
        & Has("Tricky (Progressive)", 2),
        [SFALocationTags.SIDE_QUEST],
    ),
    "LFV: Underground Baby Quest": SFALocationData(
        11002,
        GameBit(0x01AD),
        SFARegion.LFV_MAIN,
        True_(options=[OptionFilter(LightfootQuests, True)]),
        [SFALocationTags.SIDE_QUEST],
    ),
    "LFV: Tracking Test": SFATimedLocationData(
        11003,
        GameBit(0x0143, bit_size=16),
        SFARegion.LFV_MAIN,
        HasAll(
            "Staff Booster",
            "Circle Block Platforms",
            "Square Block Platforms",
            options=[OptionFilter(LightfootQuests, True)],
        ),
        [SFALocationTags.SIDE_QUEST],
        max_time=14999,
    ),
    "LFV: Test of Strength": SFATimedLocationData(
        11004,
        GameBit(0x010F, bit_size=16),
        SFARegion.LFV_MAIN,
        HasAll(
            "Staff Booster", "Circle Block Platforms", options=[OptionFilter(LightfootQuests, True)]
        ),
        [SFALocationTags.SIDE_QUEST],
    ),
    "LFV: Test of Fear": SFALocationData(
        11005,
        GameBit(0x053A),
        SFARegion.LFV_MAIN,
        HasAll("Fire Blaster", "Staff Booster"),
        [SFALocationTags.ACTIVE_ZONE],
    ),
    "WC1: Defeat Boss RedEye King": SFALocationData(
        12002,
        GameBit(0x0000),
        SFARegion.WC_CENTRAL_TEMPLE,
        HasAll("Walled City Access", "Fire Blaster", "Gold Tooth", "Silver Tooth")
        & Has("Ground Quake")
        & Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.BOSS, SFALocationTags.RUNTIME],
    ),
    "VFP: Insert Fire SpellStone 2": SFALocationData(
        7002,
        GameBit(0x0574),
        SFARegion.VFP_SECOND,
        Has("Fire SpellStone 2"),
        tags=[SFALocationTags.SPELLSTONE],
    ),
    "SHW: Test of Strength": SFALocationData(
        3004,
        GameBit(0x0543),
        SFARegion.SHW_KRAZOA4,
        True_(),
        tags=[SFALocationTags.SPIRIT, SFALocationTags.ACTIVE_ZONE],
    ),
    "DR: Defeat Boss Drakor": SFALocationData(
        13000,
        GameBit(0x0000),
        SFARegion.DR,
        HasAll("Dragon Rock Access", "Fire Blaster", "Staff Booster", "Freeze Blast")
        & Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.BOSS, SFALocationTags.RUNTIME],
    ),
    "OFP: Insert Water SpellStone 2": SFALocationData(
        10001,
        GameBit(0x05EA),
        SFARegion.OFP_SECOND,
        Has("Water SpellStone 2"),
        tags=[SFALocationTags.SPELLSTONE],
    ),
    "WC2: Test of Knowledge": SFALocationData(
        12008,
        GameBit(0x0540),
        SFARegion.WC_KRAZOA5,
        HasAll("Freeze Blast", "Fire Blaster"),
        tags=[SFALocationTags.SPIRIT, SFALocationTags.ACTIVE_ZONE],
    ),
    "KP: Release Spirit 4": SFALocationData(
        1002,
        GameBit(0x052C),
        SFARegion.KP_MAIN,
        Has("Krazoa Spirit 4") & Has("Portal Device"),
        tags=[SFALocationTags.SPIRIT],
    ),
    "KP: Release Spirit 5": SFALocationData(
        1003,
        GameBit(0x052E),
        SFARegion.KP_MAIN,
        Has("Krazoa Spirit 5"),
        tags=[SFALocationTags.SPIRIT],
    ),
    "KP: Obtain Spirit 6": SFALocationData(
        1004,
        GameBit(0x0544),
        SFARegion.KP_MAIN,
        Has(SFAFullGameEvent.RELEASE_SPIRIT_5),
        tags=[SFALocationTags.SPIRIT],
    ),
    "KP: Release Spirit 6": SFALocationData(
        1005,
        GameBit(0x0530),
        SFARegion.KP_ENDGAME,
        Has("Krazoa Spirit 6") & GoalRequirements(releasing_final_spirit=True),
        tags=[SFALocationTags.SPIRIT],
    ),
}

LOCATION_FUEL_CELL: dict[str, SFALocationData] = {
    "WC1: Gold Tooth Chest": SFALocationData(
        12000,
        GameBit(0x0452),
        SFARegion.WC_ACROSS_BRIDGE,
        HasAll("Ground Quake", "Super Ground Quake") & Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.RUNTIME],
    ),
    "WC1: Silver Tooth Chest": SFALocationData(
        12001,
        GameBit(0x0451),
        SFARegion.WC_ACROSS_BRIDGE,
        Has("Fire Blaster"),
        tags=[SFALocationTags.RUNTIME],
    ),
    "TTH: Queen Cave Fuel Cell": SFALocationData(2200, GameBit(0x0945), SFARegion.TH, True_()),
    "TTH: Portal Device Upgrade": SFALocationData(
        2009, GameBit(0x0702), SFARegion.TH, True_(), tags=[SFALocationTags.RUNTIME]
    ),
    "TTH: WarpStone 100 Scarab Bag": SFALocationData(
        2011, GameBit(0x035C), SFARegion.TH, Has(SFAEvent.SPIRIT_2), tags=[SFALocationTags.RUNTIME]
    ),
    "WC2: Collect Sun Stone": SFALocationData(
        12004,
        GameBit(0x0455),
        SFARegion.WC_PALACES,
        HasAll(
            "Ground Quake", "Portal Device", "Fire Blaster", "Freeze Blast", "Hi-Tech Display Device"
        )
        & Has("Tricky (Progressive)", 2),
        tags=[SFALocationTags.RUNTIME],
    ),
    "WC2: Collect Moon Stone": SFALocationData(
        12005,
        GameBit(0x0456),
        SFARegion.WC_MOON_PALACE,
        HasAll("Ground Quake", "Hi-Tech Display Device", "Portal Device", "Fire Blaster"),
        tags=[SFALocationTags.RUNTIME],
    ),
    "WC2: Place Sun Stone": SFALocationData(
        12006, GameBit(0x0457), SFARegion.WC_SECOND_TEMPLE, Has("Sun Stone")
    ),
    "WC2: Place Moon Stone": SFALocationData(
        12007, GameBit(0x0458), SFARegion.WC_SECOND_TEMPLE, Has("Moon Stone")
    ),
    "TTH: Pillar Fuel Cell Left": SFALocationData(2201, GameBit(0x0946), SFARegion.TH, True_()),
    "TTH: Pillar Fuel Cell Right": SFALocationData(2202, GameBit(0x0943), SFARegion.TH, True_()),
    "TTH: Beside WarpStone Fuel Cell Left": SFALocationData(
        2203, GameBit(0x0947), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Beside WarpStone Fuel Cell Right": SFALocationData(
        2204, GameBit(0x0949), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Waterfall Cave Fuel Cell Center": SFALocationData(
        2205, GameBit(0x094E), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Waterfall Cave Fuel Cell Left": SFALocationData(
        2206, GameBit(0x094C), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Waterfall Cave Fuel Cell Right": SFALocationData(
        2207, GameBit(0x0950), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Waterfall Cave Fuel Cell Back": SFALocationData(
        2208, GameBit(0x0948), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: South Cave Fuel Cell Center": SFALocationData(
        2209, GameBit(0x0944), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: South Cave Fuel Cell Right": SFALocationData(
        2210, GameBit(0x0942), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: South Cave Fuel Cell Left": SFALocationData(
        2211, GameBit(0x0941), SFARegion.TH, CanExplodeBombPlant()
    ),
    "TTH: Above Store Fuel Cell Left": SFALocationData(
        2212, GameBit(0x094F), SFARegion.TH, Has("Staff Booster")
    ),
    "TTH: Above Store Fuel Cell Right": SFALocationData(
        2213, GameBit(0x094D), SFARegion.TH, Has("Staff Booster")
    ),
    "TTH Well: Fuel Cell Left": SFALocationData(
        2216, GameBit(0x095D), SFARegion.TH_WELL, Has("Staff Booster")
    ),
    "TTH Well: Fuel Cell Right": SFALocationData(
        2217, GameBit(0x095E), SFARegion.TH_WELL, Has("Staff Booster")
    ),
    "IM: Cheat Well Fuel Cell": SFALocationData(4200, GameBit(0x0957), SFARegion.IM, True_()),
    "IM: Race Cave Fuel Cell Front": SFALocationData(4201, GameBit(0x0955), SFARegion.IM, True_()),
    "IM: Race Cave Fuel Cell Back": SFALocationData(4202, GameBit(0x0956), SFARegion.IM, True_()),
    "SHW: Ice Block Fuel Cell Left": SFALocationData(3200, GameBit(0x0958), SFARegion.IM, True_()),
    "SHW: Ice Block Fuel Cell Right": SFALocationData(3201, GameBit(0x0959), SFARegion.IM, True_()),
    "SHW: Water Platform Fuel Cell Left": SFALocationData(
        3202, GameBit(0x0952), SFARegion.IM, True_()
    ),
    "SHW: Water Platform Fuel Cell Right": SFALocationData(
        3203, GameBit(0x0953), SFARegion.IM, True_()
    ),
    "SHW: Dig Cave near Entrance Fuel Cell": SFALocationData(
        3204, GameBit(0x0954), SFARegion.SW_ENTRANCE, Has("Tricky (Progressive)")
    ),
    "SHW: Path to TTH Booster Fuel Cell Left": SFALocationData(
        3205,
        GameBit(0x095F),
        SFARegion.SW_ENTRANCE,
        Has("Fire Blaster") & Has("Staff Booster"),
    ),
    "SHW: Path to TTH Booster Fuel Cell Right": SFALocationData(
        3206,
        GameBit(0x0960),
        SFARegion.SW_ENTRANCE,
        Has("Fire Blaster") & Has("Staff Booster"),
    ),
    "SHW: Blast Tree past Gate Fuel Cell Left": SFALocationData(
        3207, GameBit(0x0967), SFARegion.SW_GATE, Has("Fire Blaster")
    ),
    "SHW: Blast Tree past Gate Fuel Cell Right": SFALocationData(
        3208, GameBit(0x0968), SFARegion.SW_GATE, Has("Fire Blaster")
    ),
    "SHW: River past Gate Cheat Well Fuel Cell": SFALocationData(
        3209, GameBit(0x0984), SFARegion.SW_GATE, True_()
    ),
    "SHW: River Ledge past Gate Fuel Cell Center": SFALocationData(
        3210, GameBit(0x095A), SFARegion.SW_GATE, True_()
    ),
    "SHW: River Ledge past Gate Fuel Cell Right": SFALocationData(
        3211, GameBit(0x095B), SFARegion.SW_GATE, Has("Fire Blaster")
    ),
    "SHW: River Ledge past Gate Fuel Cell Left": SFALocationData(
        3212, GameBit(0x095C), SFARegion.SW_GATE, Has("Fire Blaster")
    ),
    "SHW: Behind Strength Shrine Gate Fuel Cell Left": SFALocationData(
        3213, GameBit(0x088F), SFARegion.SHW_KRAZOA4, True_()
    ),
    "SHW: Behind Strength Shrine Gate Fuel Cell Right": SFALocationData(
        3214, GameBit(0x0890), SFARegion.SHW_KRAZOA4, True_()
    ),
    "TTH: Entrance to LFV Fuel Cell Right": SFALocationData(
        2214, GameBit(0x094A), SFARegion.LFV_ENTRANCE, Has("Staff")
    ),
    "TTH: Entrance to LFV Fuel Cell Left": SFALocationData(
        2215, GameBit(0x094B), SFARegion.LFV_ENTRANCE, Has("Staff")
    ),
    "LFV: Entrance Booster Ledge Right": SFALocationData(
        11200, GameBit(0x096B), SFARegion.LFV_ENTRANCE, Has("Staff Booster")
    ),
    "LFV: Entrance Booster Ledge Left": SFALocationData(
        11201, GameBit(0x096C), SFARegion.LFV_ENTRANCE, Has("Staff Booster")
    ),
    "LFV: Forest near Chief Fuel Cell": SFALocationData(
        11202,
        GameBit(0x0969),
        SFARegion.LFV_MAIN,
        Has("Tricky (Progressive)", 2) & Has("Staff Booster"),
    ),
    "LFV: Forest Cheat Well Fuel Cell": SFALocationData(
        11203, GameBit(0x096A), SFARegion.LFV_MAIN, Has("Staff Booster")
    ),
    "LFV: Lone Hut Fuel Cell Left": SFALocationData(
        11204, GameBit(0x098C), SFARegion.LFV_MAIN, Has("Triangle Block Platforms")
    ),
    "LFV: Lone Hut Fuel Cell Right": SFALocationData(
        11205, GameBit(0x098B), SFARegion.LFV_MAIN, Has("Triangle Block Platforms")
    ),
    "MMP: Entrance Wind Draft North Fuel Cell": SFALocationData(
        6200, GameBit(0x0985), SFARegion.MMP, True_()
    ),
    "MMP: Entrance Wind Draft South Fuel Cell": SFALocationData(
        6201, GameBit(0x097E), SFARegion.MMP, True_()
    ),
    "MMP: Barrel Hill Fuel Cell": SFALocationData(6202, GameBit(0x0961), SFARegion.MMP, True_()),
    "MMP: Behind Fort Fuel Cell": SFALocationData(
        6203, GameBit(0x0966), SFARegion.MMP, Has("Moon Pass Key")
    ),
    "MMP: Meteorite Area Fuel Cell": SFALocationData(
        6204, GameBit(0x0977), SFARegion.MMP_METEORITE, True_()
    ),
    "MMP: Cheat Well near Combat Shrine Fuel Cell": SFALocationData(
        6205, GameBit(0x0978), SFARegion.MMP_SHRINE, CanGrowMoonSeed()
    ),
    "MMP: Beside Combat Shrine Fuel Cell": SFALocationData(
        6206, GameBit(0x0979), SFARegion.MMP_SHRINE, True_()
    ),
    "VFP: Freeze Blast Alcove Fuel Cell Left": SFALocationData(
        7200, GameBit(0x096F), SFARegion.VFP, Has("Staff Booster") & Has("Freeze Blast")
    ),
    "VFP: Freeze Blast Alcove Fuel Cell Right": SFALocationData(
        7201, GameBit(0x0970), SFARegion.VFP, Has("Staff Booster") & Has("Freeze Blast")
    ),
    "VFP: Disguise Alcove Fuel Cell Left": SFALocationData(
        7202, GameBit(0x0973), SFARegion.VFP, Has("Staff Booster") & Has("SharpClaw Disguise")
    ),
    "VFP: Disguise Alcove Fuel Cell Right": SFALocationData(
        7203, GameBit(0x0974), SFARegion.VFP, Has("Staff Booster") & Has("SharpClaw Disguise")
    ),
    "VFP: Below Bridge Fuel Cell": SFALocationData(7204, GameBit(0x098A), SFARegion.VFP, True_()),
    "VFP: Cheat Well Fuel Cell Left": SFALocationData(
        7205, GameBit(0x097A), SFARegion.VFP_PAST_BRIDGE, CanGrowMoonSeed()
    ),
    "VFP: Cheat Well Fuel Cell Right": SFALocationData(
        7206, GameBit(0x097B), SFARegion.VFP_PAST_BRIDGE, CanGrowMoonSeed()
    ),
    "VFP: Round Room Ledge Fuel Cell": SFALocationData(
        7207, GameBit(0x0989), SFARegion.VFP_WARP_ROOM, True_()
    ),
    "VFP: Warp Room Fuel Cell": SFALocationData(
        7208,
        GameBit(0x0962),
        SFARegion.VFP_WARP_ROOM,
        True_(),
    ),
    "VFP: Second Visit Fuel Cell 1": SFALocationData(
        7209, GameBit(0x097F), SFARegion.VFP_SECOND, True_()
    ),
    "VFP: Second Visit Fuel Cell 2": SFALocationData(
        7210, GameBit(0x0980), SFARegion.VFP_SECOND, True_()
    ),
    "VFP: Second Visit Fuel Cell 3": SFALocationData(
        7211, GameBit(0x0981), SFARegion.VFP_SECOND, True_()
    ),
    "CC: Transition Bottom Platform Fuel Cell": SFALocationData(
        8200,
        GameBit(0x0983),
        SFARegion.CC_TRANSITION,
        Has("Staff Booster") | Has(UT_GLITCH_LOGIC),
    ),
    "CC: Transition Bottom Waterfall Fuel Cell": SFALocationData(
        8201,
        GameBit(0x0982),
        SFARegion.CC_TRANSITION,
        Has("Staff Booster") | Has(UT_GLITCH_LOGIC),
    ),
    "CC: Transition Bottom Weeds Fuel Cell": SFALocationData(
        8202,
        GameBit(0x0986),
        SFARegion.CC_TRANSITION,
        Has("Staff Booster") | Has(UT_GLITCH_LOGIC),
    ),
    "CC: Drop from Bridge Fuel Cell": SFALocationData(
        8203, GameBit(0x0964), SFARegion.CC_OPEN, True_()
    ),
    "CC: Drop from Deck Fuel Cell": SFALocationData(
        8204, GameBit(0x0963), SFARegion.CC_OPEN, True_()
    ),
    "CC: Dig in Back Cave Fuel Cell": SFALocationData(
        8205, GameBit(0x0965), SFARegion.CC_OPEN, Has("Tricky (Progressive)")
    ),
    "CC: Poison Room Fuel Cell Left": SFALocationData(
        8206, GameBit(0x0972), SFARegion.CC_POST_QUEST, True_()
    ),
    "CC: Poison Room Fuel Cell Right": SFALocationData(
        8207, GameBit(0x0971), SFARegion.CC_POST_QUEST, True_()
    ),
    "OFP: Small Platform Fuel Cell Left": SFALocationData(
        10200, GameBit(0x096D), SFARegion.OFP_ENTRANCE, True_()
    ),
    "OFP: Small Platform Fuel Cell Right": SFALocationData(
        10201, GameBit(0x096E), SFARegion.OFP_ENTRANCE, True_()
    ),
    "OFP: Warp Platform Fuel Cell Left": SFALocationData(
        10202, GameBit(0x0988), SFARegion.OFP_ENTRANCE, True_()
    ),
    "OFP: Warp Platform Fuel Cell Right": SFALocationData(
        10203, GameBit(0x0987), SFARegion.OFP_ENTRANCE, True_()
    ),
    "OFP: Booster Ledge Fuel Cell Left": SFALocationData(
        10204, GameBit(0x0975), SFARegion.OFP_ENTRANCE, Has("Staff Booster")
    ),
    "OFP: Booster Ledge Fuel Cell Right": SFALocationData(
        10205, GameBit(0x0976), SFARegion.OFP_ENTRANCE, Has("Staff Booster")
    ),
}

LOCATION_DIG_AND_BAFOMDAD: dict[str, SFALocationData] = {
    "KP: Krystal Intro Bafomdad Below": SFALocationData(
        1300, GameBit(0x08BD), SFARegion.WORLDMAP, True_(), [SFALocationTags.RUNTIME]
    ),
    "SHW: Dig Alpine Root near Campfire": SFALocationData(
        3101, GameBit(0x002F), SFARegion.SW_WATERSPOUT, Has("Tricky (Progressive)")
    ),
    "SHW: Dig Alpine Root near Fallen Tree": SFALocationData(
        3102, GameBit(0x002E), SFARegion.SW_WATERSPOUT, Has("Tricky (Progressive)")
    ),
    "SHW: Dig Egg near Water Spout": SFALocationData(
        3103, GameBit(0x003A), SFARegion.SW_WATERSPOUT, Has("Tricky (Progressive)")
    ),
    "SHW: Dig BafomDad near Entrance": SFALocationData(
        3300, GameBit(0x08D3), SFARegion.SW_ENTRANCE, Has("Tricky (Progressive)")
    ),
    "SHW: Dig in Cave past Gate": SFALocationData(
        3104, GameBit(0x08D2), SFARegion.SW_GATE, Has("Tricky (Progressive)")
    ),
    "SHW: Dig Cave BafomDad near Entrance": SFALocationData(
        3301, GameBit(0x08D4), SFARegion.SW_ENTRANCE, Has("Tricky (Progressive)")
    ),
    "SHW: Blast Tree past Gate BafomDad": SFALocationData(
        3302, GameBit(0x08D5), SFARegion.SW_GATE, Has("Fire Blaster")
    ),
    "TTH: Dig BafomDad near Store": SFALocationData(
        2300, GameBit(0x08BB), SFARegion.TH, Has("Tricky (Progressive)")
    ),
    "TTH: Dig BafomDad near Queen Cave": SFALocationData(
        2301, GameBit(0x08BA), SFARegion.TH, Has("Tricky (Progressive)")
    ),
    "TTH: Dig BafomDad in Entrance to LFV": SFALocationData(
        2302, GameBit(0x08BC), SFARegion.LFV_ENTRANCE, Has("Tricky (Progressive)")
    ),
    "DIM: Dig Alpine Root in Entrance Hut": SFALocationData(
        5100, GameBit(0x037C), SFARegion.DIM_ENTRANCE, Has("Tricky (Progressive)", 2)
    ),
    "DIM: Dig Alpine Root in Boulder Path": SFALocationData(
        5101,
        GameBit(0x037D),
        SFARegion.DIM_ENTRANCE,
        Has("Tricky (Progressive)", 2) & Has("Entrance Bridge Cog"),
    ),
    "VFP: BafomDad Cell": SFALocationData(
        7300, GameBit(0x08C9), SFARegion.VFP, Has("Staff Booster")
    ),
    "VFP: BafomDad Disguise Cell": SFALocationData(
        7301, GameBit(0x08CA), SFARegion.VFP, Has("Staff Booster") & Has("SharpClaw Disguise")
    ),
    "VFP: BafomDad Cheat Well": SFALocationData(
        7302, GameBit(0x08CB), SFARegion.VFP_PAST_BRIDGE, CanGrowMoonSeed()
    ),
    "MMP: BafomDad Ledge near Fort": SFALocationData(
        6300, GameBit(0x08EE), SFARegion.MMP, Has("Moon Pass Key") & CanGrowMoonSeed()
    ),
    "MMP: BafomDad in Moon Seed Zone": SFALocationData(
        6301, GameBit(0x08ED), SFARegion.MMP, Has("Moon Pass Key") & CanGrowMoonSeed()
    ),
    "MMP: Meteorite Area BafomDad": SFALocationData(
        6302, GameBit(0x08EF), SFARegion.MMP_METEORITE, True_()
    ),
    "MMP: Cheat Well BafomDad": SFALocationData(
        6303, GameBit(0x08F0), SFARegion.MMP_SHRINE, CanGrowMoonSeed()
    ),
    "KP: Dark Room BafomDad Crate": SFALocationData(
        1301, GameBit(0x08C7), SFARegion.KP_ENTRANCE, CanGoDarkRoom()
    ),
    "LFV: BafomDad Entrance Booster Ledge": SFALocationData(
        11300, GameBit(0x08C5), SFARegion.LFV_ENTRANCE, Has("Staff Booster")
    ),
    "LFV: Forest Cheat Well BafomDad": SFALocationData(
        11301, GameBit(0x08C6), SFARegion.LFV_MAIN, Has("Staff Booster")
    ),
    "LFV: Dig Triangle Block": SFALocationData(
        11100, GameBit(0x019C), SFARegion.LFV_MAIN, Has("Tricky (Progressive)")
    ),
    "LFV: Dig Square Block": SFALocationData(
        11101, GameBit(0x019D), SFARegion.LFV_MAIN, Has("Tricky (Progressive)", 2)
    ),
    "LFV: Dig Circle Block": SFALocationData(
        11102, GameBit(0x019E), SFARegion.LFV_MAIN, Has("Tricky (Progressive)")
    ),
    "OFP: Second Visit Upper Ledge BafomDad": SFALocationData(
        10300, GameBit(0x090A), SFARegion.OFP_SECOND, True_()
    ),
    "CC: Magic Cave Rock BafomDad": SFALocationData(
        8302, GameBit(0x08CD), SFARegion.CC_OPEN, HasAll("Freeze Blast", "Portal Device")
    ),
    "CC: Dig BafomDad middle of Water": SFALocationData(
        8300, GameBit(0x08CF), SFARegion.CC_OPEN, Has("Tricky (Progressive)")
    ),
    "CC: Dig Gold Bar near HighTop": SFALocationData(
        8100, GameBit(0x0231), SFARegion.CC_OPEN, Has("Tricky (Progressive)")
    ),
    "CC: Dig Gold Bar behind Bramble": SFALocationData(
        8101, GameBit(0x0233), SFARegion.CC_OPEN, Has("Tricky (Progressive)", 2)
    ),
    "CC: Dig Gold Bar before Bramble": SFALocationData(
        8102, GameBit(0x0234), SFARegion.CC_OPEN, Has("Tricky (Progressive)")
    ),
    "CC: Dig Gold Bar near CloudRunner Cell": SFALocationData(
        8103, GameBit(0x0235), SFARegion.CC_OPEN, Has("Tricky (Progressive)")
    ),
    "CC: Poison Room BafomDad": SFALocationData(
        8301, GameBit(0x08CC), SFARegion.CC_POST_QUEST, True_()
    ),
    "CRF: Cage BafomDad": SFALocationData(9300, GameBit(0x08C0), SFARegion.CRF_PRISON, True_()),
    "CRF: Cell BafomDad": SFALocationData(9301, GameBit(0x08C4), SFARegion.CRF_PRISON, True_()),
    "CRF: BafomDad on Back Crates": SFALocationData(
        9302, GameBit(0x08C1), SFARegion.CRF_POWERED, True_()
    ),
    "CRF: BafomDad near Boss Door": SFALocationData(
        9303, GameBit(0x08BE), SFARegion.CRF_POWERED, True_()
    ),
    "CRF: BafomDad in Dark Room": SFALocationData(
        9304,
        GameBit(0x08C3),
        SFARegion.CRF_POWERED,
        HasAll("Fire Blaster", "Staff Booster", "CloudRunner Flute") & CanGoDarkRoom(),
    ),
    "WC: BafomDad Near Arwing Dig Spot": SFALocationData(
        12300,
        GameBit(0x08F4),
        SFARegion.WC,
        CanExplodeBombPlant() & Has("Ground Quake") & Has("Tricky (Progressive)"),
    ),
    "WC: BafomDad Across Bridge Dig Spot": SFALocationData(
        12301,
        GameBit(0x08F5),
        SFARegion.WC_ACROSS_BRIDGE,
        Has("Ground Quake"),
    ),
    "WC: BafomDad Behind Sun Temple Cave": SFALocationData(
        12302,
        GameBit(0x08F6),
        SFARegion.WC_ACROSS_BRIDGE,
        CanExplodeBombPlant() & Has("Ground Quake"),
    ),
    "WC: BafomDad Near Bomb Plant Cave": SFALocationData(
        12303,
        GameBit(0x08F7),
        SFARegion.WC_ACROSS_BRIDGE,
        CanExplodeBombPlant() & Has("Ground Quake"),
    ),
    "DR: BafomDad HighTop Cage Bottom": SFALocationData(
        13300, GameBit(0x086C), SFARegion.DR, HasAll("Fire Blaster", "Staff Booster")
    ),
    "DR: BafomDad Near CloudRunner Cage": SFALocationData(
        13301,
        GameBit(0x086D),
        SFARegion.DR,
        HasAll("Fire Blaster", "Freeze Blast", "Staff Booster") & Has("Tricky (Progressive)", 2),
    ),
}

LOCATION_CHEAT_WELLS: dict[str, SFALocationData] = {
    "TTH Store: Cheat Token Well": SFALocationData(2400, GameBit(0x62C), SFARegion.TH, CanBuy(20)),
    "MMP: Krazoa Shrine Moon Seed Ledge Cheat Token Well": SFALocationData(
        6400, GameBit(0x62D), SFARegion.MMP_SHRINE, CanGrowMoonSeed() & CanBuy(20)
    ),
    "IM: Bomb Wall Near Cannon Cheat Token Well": SFALocationData(
        4400, GameBit(0x62E), SFARegion.IM, CanBuy(20)
    ),
    "VFP: Moon Seed Ledge Cheat Token Well": SFALocationData(
        7400, GameBit(0x62F), SFARegion.VFP_PAST_BRIDGE, CanGrowMoonSeed() & CanBuy(20)
    ),
    "LFV: Forest Booster Ledge Cheat Token Well": SFALocationData(
        11400, GameBit(0x630), SFARegion.LFV_MAIN, Has("Staff Booster") & CanBuy(20)
    ),
    "SHW: Frozen Lake Underwater Cheat Token Well": SFALocationData(
        3400, GameBit(0x631), SFARegion.SW_GATE, CanBuy(20)
    ),
    "CC: Cannon Wall Under Wooden Walkway Cheat Token Well": SFALocationData(
        8400, GameBit(0x632), SFARegion.CC_OPEN, HasAll("Freeze Blast", "Portal Device") & CanBuy(20)
    ),
    "OFP: Electric Floor Portal Room Cheat Token Well": SFALocationData(
        10400, GameBit(0x633), SFARegion.OFP_ENTRANCE, Has("Portal Device") & CanBuy(20)
    ),
}

NORMAL_TABLES: dict[str, SFALocationData] = {
    **LOCATION_ANY,
    **LOCATION_FUEL_CELL,
    **LOCATION_DIG_AND_BAFOMDAD,
    **LOCATION_CHEAT_WELLS,
}

LOCATION_TABLE: dict[str, SFALocationData] = {
    **LOCATION_UPGRADE,
    **LOCATION_SHOP,
    **LOCATION_ANY,
    **LOCATION_FUEL_CELL,
    **LOCATION_DIG_AND_BAFOMDAD,
    **LOCATION_CHEAT_WELLS,
}

LOCATION_TABLE = dict(sorted(LOCATION_TABLE.items(), key=lambda entry: entry[1].id))
