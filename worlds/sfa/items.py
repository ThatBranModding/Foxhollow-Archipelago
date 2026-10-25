from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass, field
from enum import Enum, auto
from typing import TYPE_CHECKING, Literal

from BaseClasses import Item, ItemClassification

from .addresses import PLAYER_CUR_HP, PLAYER_CUR_MP, PLAYER_MAX_HP, PLAYER_MAX_MP, SHOP_ID
from .bit_helper import GameBit
from . import foxhollow_backend as fhb

if TYPE_CHECKING:
    from .SFAClient import SFAContext
    from .world import SFAWorld

UT_GLITCH_LOGIC = "UT Glitch Logic"


class SFAItem(Item):

    game: str = "Star Fox Adventures"


class SFAItemTags(Enum):

    SHOP = auto()
    STARTING_ITEM = auto()
    SKIP_ITEMPOOL = auto()
    SEED = auto()
    DARK_ROOM = auto()
    SPELLSTONE = auto()
    SPIRIT = auto()


@dataclass
class SFAItemData:

    id: int
    name: str
    game_bit: GameBit
    ap_classification: ItemClassification
    tags: list[SFAItemTags] = field(default_factory=lambda: [])
    post_hook: Callable[[SFAItemData], None] | None = None

    @classmethod
    def get_by_id(cls, id: int) -> SFAItemData | None:

        for item in ALL_ITEMS_TABLE.values():
            if item.id == id:
                return item
        return None

    @classmethod
    def get_by_name(cls, name: str) -> SFAItemData:

        return ALL_ITEMS_TABLE.get(
            name, SFAItemData(0, "", GameBit(0x0, 0x0), ItemClassification.filler)
        )

    def get_value(self) -> bool:

        return self.game_bit.get_bit()

    def set_value(self, value: bool) -> None:

        self.game_bit.set_bit(value)


@dataclass
class SFAProgressiveItemData(SFAItemData):

    game_bit: None
    progressive_data: list[GameBit] = field(default_factory=lambda: [])

    def set_value(self, value: int) -> None:

        for index, bit in enumerate(self.progressive_data):
            bit.set_bit(value > index)


@dataclass
class SFACountItemData(SFAItemData):

    max_count: int = 1
    count_increment: int = 1
    start_amount: int = 0

    def set_value(self, value: int) -> None:

        if value > self.max_count:
            value = self.max_count
        value = self.start_amount + value * self.count_increment
        self.game_bit.set_value(value)


@dataclass
class SFAQuestItemData(SFACountItemData):

    used_count_bits: list[GameBit] = field(default_factory=lambda: [])
    used_state: Literal["sum", "last"] = "sum"

    def set_value(self, value: int) -> None:

        if value > self.max_count:
            value = self.max_count

        used_count = 0
        if self.used_state == "sum":
            used_count = sum(bit.get_value() for bit in self.used_count_bits)
        if self.used_state == "last":
            for index, bit in enumerate(self.used_count_bits):
                used_value = bit.get_value()
                if used_value > 0:
                    used_count = index + 1

        value = self.start_amount + (value - used_count) * self.count_increment
        if value < 0:
            value = 0
        self.game_bit.set_value(value)


@dataclass
class SFAResourceItemData(SFAItemData):

    increment_amount: int = 1
    max_amount_bit: GameBit | None = None

    def set_value(self, value: int = 0) -> None:

        current_value = self.game_bit.get_value()
        value = current_value + self.increment_amount
        max_value = (
            self.max_amount_bit.get_value() if isinstance(self.max_amount_bit, GameBit) else 0
        )
        if value > max_value:
            value = max_value
        self.game_bit.set_value(value)


@dataclass
class SFAPlanetItemData(SFAItemData):

    gate_bit: GameBit = field(default_factory=lambda: GameBit(0x0))

    def set_value(self, value: bool) -> None:

        self.game_bit.set_bit(value)
        self.gate_bit.set_bit(value)


@dataclass
class SFALockedConsumableItemData(SFAItemData):

    max_amount: int = 1

    def set_value(self, value: int) -> None:

        if value == -1:
            self.game_bit.set_value(self.max_amount)
        elif value == 0:
            self.game_bit.set_value(value)


def items_name_to_id_dict() -> dict[str, int]:

    return {name: data.id for name, data in ALL_ITEMS_TABLE.items()}


def get_random_filler_item_name(world: SFAWorld) -> str:

    choices = ["Health Refill", "Magic Refill"]
    if world.options.scarab_rewards:
        choices.extend(SCARAB_REWARDS)
    return world.random.choice(choices)


def create_item_classification(world: SFAWorld, name: str) -> SFAItem:

    if name == UT_GLITCH_LOGIC:
        return SFAItem(name, ItemClassification.progression, None, world.player)
    data = SFAItemData.get_by_name(name)
    return SFAItem(name, data.ap_classification, data.id, world.player)


def create_all_items(world: SFAWorld) -> None:

    itempool: list[Item] = []

    for name, data in PROGRESSION_ITEMS.items():
        if SFAItemTags.SKIP_ITEMPOOL in data.tags:
            continue
        if SFAItemTags.SEED in data.tags and not world.options.plant_shuffle:
            continue
        if (
            data.name == "LightFoot Village Gate"
            and world.options.lightfoot_entrance == "always_open"
        ):
            continue
        if SFAItemTags.STARTING_ITEM in data.tags or (
            world.options.shop_locations == "nothing" and SFAItemTags.SHOP in data.tags
        ):
            world.push_precollected(world.create_item(name))
        elif isinstance(data, SFACountItemData):
            itempool.extend([world.create_item(name) for _ in range(data.max_count)])
        elif isinstance(data, SFAProgressiveItemData):
            itempool.extend([world.create_item(name) for _ in range(len(data.progressive_data))])
        else:
            itempool.append(world.create_item(name))

    itempool.extend(world.create_item("Fuel Cell") for _ in range(42))

    itempool.append(world.create_item("MP Upgrade"))
    itempool.append(world.create_item("MP Upgrade"))
    itempool.extend(world.create_item("HP Upgrade") for _ in range(4))

    needed_number_of_filler_items = len(
        world.multiworld.get_unfilled_locations(world.player)
    ) - len(itempool)

    if needed_number_of_filler_items < 0:
        raise ValueError("SFA progression item pool exceeds enabled locations")
    itempool += [world.create_filler() for _ in range(needed_number_of_filler_items)]

    world.multiworld.itempool += itempool


def give_item_in_game(ctx: SFAContext, item: SFAItemData | None) -> bool:

    if item is None or item.id == 0:
        return False

    if item.name == "LightFoot Village Gate":
        if ctx.options["lightfoot_entrance"] == "always_open":
            item.set_value(True)
            return True
        if ctx.options["lightfoot_entrance"] == "vanilla" and item.id not in ctx.received_items_id:
            return True
    if item.name in USED_ITEM_BITS:
        placed = USED_ITEM_BITS[item.name].get_bit()
        item.set_value(item.id in ctx.received_items_id and not placed)
        return True

    if item.name in SCARAB_REWARDS:
        return True

    if item.name == "Victory":
        return True

    if ctx.stored_map == SHOP_ID and (SFAItemTags.SHOP in item.tags):

        return True

    if isinstance(item, (SFAProgressiveItemData, SFACountItemData, SFAQuestItemData)):
        count = ctx.received_items_id.count(item.id)
        item.set_value(count)
        return True

    if isinstance(item, SFAResourceItemData):
        item.set_value()
        return True

    if isinstance(item, SFAPlanetItemData):
        item.game_bit.set_bit(item.id in ctx.received_items_id)
        item.gate_bit.set_bit(item.id in ctx.received_items_id)
        return True

    if item.post_hook is not None and fhb.enabled():
        return True

    item.set_value(item.id in ctx.received_items_id)

    if item.post_hook is not None:
        item.post_hook(item)
    return True


ITEM_STAFF: dict[str, SFAItemData] = {
    "Staff": SFAItemData(
        14000, "Staff", GameBit(0x0080), ItemClassification.progression, [SFAItemTags.STARTING_ITEM]
    ),
    "Fire Blaster": SFAItemData(
        14001, "Fire Blaster", GameBit(0x06FC), ItemClassification.progression, []
    ),
    "Staff Booster": SFAItemData(
        14002, "Staff Booster", GameBit(0x0706), ItemClassification.progression, []
    ),
    "Freeze Blast": SFAItemData(
        14003, "Freeze Blast", GameBit(0x0703), ItemClassification.progression, []
    ),
    "Ground Quake": SFAItemData(
        14004, "Ground Quake", GameBit(0x06FE), ItemClassification.progression, []
    ),
    "SharpClaw Disguise": SFAItemData(
        14005, "SharpClaw Disguise", GameBit(0x06FD), ItemClassification.progression, []
    ),
    "Portal Device": SFAItemData(
        14006,
        "Portal Device",
        GameBit(0x0702),
        ItemClassification.progression,
        [],
    ),
    "Super Ground Quake": SFAItemData(
        14007, "Super Ground Quake", GameBit(0x06FF), ItemClassification.progression, []
    ),
}


ITEM_TRICKY: dict[str, SFAProgressiveItemData] = {
    "Tricky (Progressive)": SFAProgressiveItemData(
        14008,
        "Tricky (Progressive)",
        None,
        ItemClassification.progression,
        progressive_data=[GameBit(0x0846), GameBit(0x084B)],
    ),
}

ITEM_PLANET: dict[str, SFAItemData] = {
    "Dinosaur Planet Access": SFAItemData(
        14300,
        "Dinosaur Planet Access",
        GameBit(0x0930),
        ItemClassification.progression,
        [SFAItemTags.STARTING_ITEM],
    ),
    "DarkIce Mines Access": SFAPlanetItemData(
        14301,
        "DarkIce Mines Access",
        GameBit(0x093D),
        ItemClassification.progression,
        gate_bit=GameBit(0x0931),
    ),
    "CloudRunner Fortress Access": SFAPlanetItemData(
        14302,
        "CloudRunner Fortress Access",
        GameBit(0x093E),
        ItemClassification.progression,
        gate_bit=GameBit(0x0932),
    ),
    "Walled City Access": SFAPlanetItemData(
        14303,
        "Walled City Access",
        GameBit(0x093F),
        ItemClassification.progression,
        gate_bit=GameBit(0x0933),
    ),
    "Dragon Rock Access": SFAPlanetItemData(
        14304,
        "Dragon Rock Access",
        GameBit(0x0940),
        ItemClassification.progression,
        gate_bit=GameBit(0x0934),
    ),
}

ITEM_INVENTORY: dict[str, SFAItemData] = {
    "Krazoa Spirit 2": SFAItemData(
        14100,
        "Krazoa Spirit 2",
        GameBit(0x0537),
        ItemClassification.progression,
        tags=[SFAItemTags.SPIRIT],
    ),
    "Krazoa Spirit 3": SFAItemData(
        14101,
        "Krazoa Spirit 3",
        GameBit(0x053A),
        ItemClassification.progression,
        tags=[SFAItemTags.SPIRIT],
    ),
    "Krazoa Spirit 4": SFAItemData(
        14102,
        "Krazoa Spirit 4",
        GameBit(0x0543),
        ItemClassification.progression,
        tags=[SFAItemTags.SPIRIT],
    ),
    "Krazoa Spirit 5": SFAItemData(
        14103,
        "Krazoa Spirit 5",
        GameBit(0x0540),
        ItemClassification.progression,
        tags=[SFAItemTags.SPIRIT],
    ),
    "Krazoa Spirit 6": SFAItemData(
        14104,
        "Krazoa Spirit 6",
        GameBit(0x0544),
        ItemClassification.progression,
        tags=[SFAItemTags.SPIRIT],
    ),
    "Fire SpellStone 1": SFAItemData(
        14200,
        "Fire SpellStone 1",
        GameBit(0x039E),
        ItemClassification.progression,
        tags=[SFAItemTags.SPELLSTONE],
    ),
    "Water SpellStone 1": SFAItemData(
        14201,
        "Water SpellStone 1",
        GameBit(0x01C3),
        ItemClassification.progression,
        tags=[SFAItemTags.SPELLSTONE],
    ),
    "Fire SpellStone 2": SFAItemData(
        14202,
        "Fire SpellStone 2",
        GameBit(0x0626),
        ItemClassification.progression,
        tags=[SFAItemTags.SPELLSTONE],
    ),
    "Water SpellStone 2": SFAItemData(
        14203,
        "Water SpellStone 2",
        GameBit(0x0627),
        ItemClassification.progression,
        tags=[SFAItemTags.SPELLSTONE],
    ),
    "SHW Alpine Root": SFAQuestItemData(
        14310,
        "SHW Alpine Root",
        GameBit(0x0030, bit_size=3),
        ItemClassification.progression,
        max_count=2,
        used_count_bits=[GameBit(0x0033, bit_size=3)],
    ),
    "SnowHorn Artifact": SFAItemData(
        14311,
        "SnowHorn Artifact",
        GameBit(0x0060),
        ItemClassification.progression,
        tags=[SFAItemTags.SHOP],
    ),
    "Gate Key": SFAItemData(14312, "Gate Key", GameBit(0x00B0), ItemClassification.progression),
    "Entrance Bridge Cog": SFAItemData(
        14313, "Entrance Bridge Cog", GameBit(0x036E), ItemClassification.progression
    ),
    "White GrubTub": SFAQuestItemData(
        14314,
        "White GrubTub",
        GameBit(0x00A9, bit_size=3),
        ItemClassification.progression,
        max_count=6,
        used_count_bits=[GameBit(0x00AD, bit_size=3)],
    ),
    "Bomb Plant": SFALockedConsumableItemData(
        14315,
        "Bomb Plant",
        GameBit(0x0077, bit_size=3),
        ItemClassification.progression,
        [SFAItemTags.SEED],
        max_amount=7,
    ),
    "Scarab Bag (Progressive)": SFAProgressiveItemData(
        14316,
        "Scarab Bag (Progressive)",
        None,
        ItemClassification.progression,
        progressive_data=[GameBit(0x035B), GameBit(0x035C), GameBit(0x035D)],
    ),
    "DIM Alpine Root": SFAQuestItemData(
        14317,
        "DIM Alpine Root",
        GameBit(0x037E, bit_size=2),
        ItemClassification.progression,
        max_count=2,
        used_count_bits=[GameBit(0x036C), GameBit(0x036D)],
        used_state="last",
    ),
    "SharpClaw Fort Bridge Cogs": SFAProgressiveItemData(
        14318,
        "SharpClaw Fort Bridge Cogs",
        None,
        ItemClassification.progression,
        progressive_data=[GameBit(0x0371), GameBit(0x0373), GameBit(0x0375)],
    ),
    "DIM Shackle Key": SFAItemData(
        14319, "DIM Shackle Key", GameBit(0x0365), ItemClassification.progression
    ),
    "Dinosaur Horn": SFAItemData(
        14320, "Dinosaur Horn", GameBit(0x03A0), ItemClassification.progression
    ),
    "DIM Silver Key": SFAItemData(
        14321, "DIM Silver Key", GameBit(0x03DC), ItemClassification.progression
    ),
    "DIM Gold Key": SFAItemData(
        14322, "DIM Gold Key", GameBit(0x03DA), ItemClassification.progression
    ),
    "Moon Pass Key": SFAItemData(
        14323, "Moon Pass Key", GameBit(0x017B), ItemClassification.progression
    ),
    "Moon Seed": SFALockedConsumableItemData(
        14324,
        "Moon Seed",
        GameBit(0x01FE, bit_size=3),
        ItemClassification.progression,
        [SFAItemTags.SEED],
        max_amount=7,
    ),
    "Gold Bars": SFAQuestItemData(
        14325,
        "Gold Bars",
        GameBit(0x023B, bit_size=3),
        ItemClassification.progression,
        max_count=4,
        used_count_bits=[GameBit(0x023E, bit_size=3)],
    ),
    "Fire Gem": SFAQuestItemData(
        14326,
        "Fire Gem",
        GameBit(0x025A, bit_size=2),
        ItemClassification.progression,
        max_count=2,
        used_count_bits=[GameBit(0x269), GameBit(0x267)],
        used_state="sum",
    ),
    "CRF Power Key": SFAQuestItemData(
        14327,
        "CRF Power Key",
        GameBit(0x02C0),
        ItemClassification.progression,
        used_count_bits=[GameBit(0x02BF)],
    ),
    "CRF Light Gem (Progressive)": SFAProgressiveItemData(
        14328,
        "CRF Light Gem (Progressive)",
        None,
        ItemClassification.progression,
        progressive_data=[GameBit(0x02A4), GameBit(0x02A5), GameBit(0x02A6)],
    ),
    "CloudRunner Flute": SFAItemData(
        14329, "CloudRunner Flute", GameBit(0x02DE), ItemClassification.progression
    ),
    "LightFoot Village Gate": SFAItemData(
        14330, "LightFoot Village Gate", GameBit(0x017F), ItemClassification.progression
    ),
    "Triangle Block Platforms": SFAItemData(
        14331,
        "Triangle Block Platforms",
        GameBit(0x019B),
        ItemClassification.progression,
    ),
    "Square Block Platforms": SFAItemData(
        14332,
        "Square Block Platforms",
        GameBit(0x018D),
        ItemClassification.progression,
    ),
    "Circle Block Platforms": SFAItemData(
        14333,
        "Circle Block Platforms",
        GameBit(0x0194),
        ItemClassification.progression,
    ),
    "Gold Tooth": SFAItemData(14334, "Gold Tooth", GameBit(0x0452), ItemClassification.progression),
    "Silver Tooth": SFAItemData(
        14335, "Silver Tooth", GameBit(0x0451), ItemClassification.progression
    ),
    "Sun Stone": SFAItemData(14336, "Sun Stone", GameBit(0x0455), ItemClassification.progression),
    "Moon Stone": SFAItemData(14337, "Moon Stone", GameBit(0x0456), ItemClassification.progression),
    "FireFly": SFALockedConsumableItemData(
        14338,
        "FireFly",
        GameBit(0x071D, bit_size=5),
        ItemClassification.progression,
        [SFAItemTags.SKIP_ITEMPOOL],
        max_amount=31,
    ),
}

USED_ITEM_BITS = {
    "Sun Stone": GameBit(0x0457),
    "Moon Stone": GameBit(0x0458),
    "Gold Tooth": GameBit(0x0459),
    "Silver Tooth": GameBit(0x045A),
}


ITEM_SHOP: dict[str, SFAItemData] = {
    "Hi-Tech Display Device": SFAItemData(
        14306,
        "Hi-Tech Display Device",
        GameBit(0x035E),
        ItemClassification.progression,
        [SFAItemTags.SHOP],
    ),
    "Tricky Ball": SFAItemData(
        14307, "Tricky Ball", GameBit(0x084C), ItemClassification.useful, [SFAItemTags.SHOP]
    ),
    "BafomDad Holder": SFAItemData(
        14308, "BafomDad Holder", GameBit(0x09EE), ItemClassification.useful, [SFAItemTags.SHOP]
    ),
    "FireFly Lantern": SFAItemData(
        14309,
        "FireFly Lantern",
        GameBit(0x0717),
        ItemClassification.progression,
        [SFAItemTags.SHOP, SFAItemTags.DARK_ROOM],
    ),
    "Rock Candy": SFAItemData(
        14305,
        "Rock Candy",
        GameBit(0x035F),
        ItemClassification.progression,
        [SFAItemTags.SHOP],
    ),
}

PROGRESSION_ITEMS: dict[str, SFAItemData] = {
    **ITEM_STAFF,
    **ITEM_INVENTORY,
    **ITEM_SHOP,
    **ITEM_TRICKY,
    **ITEM_PLANET,
    "Victory": SFAItemData(
        14700,
        "Victory",
        GameBit(0x0, 0x0),
        ItemClassification.progression,
        [SFAItemTags.SKIP_ITEMPOOL],
    ),
}

USEFUL_ITEMS: dict[str, SFAItemData] = {
    "HP Upgrade": SFACountItemData(
        14400,
        "HP Upgrade",
        GameBit(0x0, PLAYER_MAX_HP, bit_size=8),
        ItemClassification.useful,
        max_count=6,
        count_increment=4,
        start_amount=12,
    ),
    "MP Upgrade": SFACountItemData(
        14401,
        "MP Upgrade",
        GameBit(0x0, PLAYER_MAX_MP, bit_size=16),
        ItemClassification.useful,
        max_count=6,
        count_increment=25,
        start_amount=25,
    ),
}

FILLER_ITEMS: dict[str, SFAItemData] = {
    "Fuel Cell": SFACountItemData(
        14500,
        "Fuel Cell",
        GameBit(0x0935, bit_size=8),
        ItemClassification.filler,
        max_count=255,
    ),
    "Health Refill": SFAResourceItemData(
        14501,
        "Health Refill",
        GameBit(0x0, PLAYER_CUR_HP, bit_size=8),
        ItemClassification.filler,
        increment_amount=4,
        max_amount_bit=GameBit(0x0, PLAYER_MAX_HP, bit_size=8),
    ),
    "Magic Refill": SFAResourceItemData(
        14502,
        "Magic Refill",
        GameBit(0x0, PLAYER_CUR_MP, bit_size=16),
        ItemClassification.filler,
        increment_amount=25,
        max_amount_bit=GameBit(0x0, PLAYER_MAX_MP, bit_size=16),
    ),
}

SCARAB_REWARDS = {"10 Scarabs": 10, "20 Scarabs": 20, "50 Scarabs": 50}
for index, name in enumerate(SCARAB_REWARDS, 14503):
    FILLER_ITEMS[name] = SFAItemData(index, name, GameBit(0, 0), ItemClassification.filler)

ALL_ITEMS_TABLE: dict[str, SFAItemData] = {
    **PROGRESSION_ITEMS,
    **USEFUL_ITEMS,
    **FILLER_ITEMS,
}

ALL_ITEMS_TABLE = dict(sorted(ALL_ITEMS_TABLE.items(), key=lambda entry: entry[1].id))
