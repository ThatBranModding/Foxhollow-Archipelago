from collections.abc import Mapping
from typing import TYPE_CHECKING, Any, ClassVar

from worlds.AutoWorld import World

from .items import (
    UT_GLITCH_LOGIC,
    SFAItem,
    create_all_items,
    create_item_classification,
    get_random_filler_item_name,
    items_name_to_id_dict,
)
from .locations import LOCATION_TABLE, create_all_locations, locations_name_to_id_dict
from .id_layout import ID_LAYOUT_VERSION, ITEM_ID_GROUPS, LOCATION_ID_GROUPS
from .options import SFAOptions
from .regions import connect_regions, create_all_regions
from .rules import Victory
from .web_world import SFAWebWorld
from .goal_settings import resolve_goal_modes

if TYPE_CHECKING:
    from Options import Option


class SFAWorld(World):

    game = "Star Fox Adventures"

    data_version = 10

    web = SFAWebWorld()

    options_dataclass = SFAOptions
    options: SFAOptions

    ut_can_gen_without_yaml = True
    glitches_item_name = UT_GLITCH_LOGIC
    item_name_to_id = items_name_to_id_dict()
    location_name_to_id = locations_name_to_id_dict()

    location_id_to_alias = {LOCATION_TABLE["TTH: WarpStone 100 Scarab Bag"].id: "release K2 first"}

    origin_region_name = "World Map"

    def collect_item(self, state, item, remove=False):
        if item.name == "Fuel Cell":
            return item.name
        return super().collect_item(state, item, remove)

    progress_locations: set[str] = set()

    item_name_groups: ClassVar = {
        "Tricky": {"Tricky (Progressive)"},
        "Spellstone": {
            "Fire SpellStone 1",
            "Water SpellStone 1",
            "Fire SpellStone 2",
            "Water SpellStone 2",
        },
        "Spirit": {
            "Krazoa Spirit 2",
            "Krazoa Spirit 3",
            "Krazoa Spirit 4",
            "Krazoa Spirit 5",
            "Krazoa Spirit 6",
        },
    }

    location_name_groups: ClassVar = {
        "Boss": {
            "DIM: Defeat Boss Galdon",
            "CRF: Defeat Boss SharpClaw Race",
            "WC1: Defeat Boss RedEye King",
            "DR: Defeat Boss Drakor",
        },
    }

    item_name_groups.update({
        label: set(group["items"])
        for label, group in ITEM_ID_GROUPS.items()
        if group["items"]
    })
    location_name_groups.update({
        area: {name for group in data["groups"].values() for name in group}
        for area, data in LOCATION_ID_GROUPS.items()
    })
    location_name_groups.update({
        f"{area}: {label}": set(names)
        for area, data in LOCATION_ID_GROUPS.items()
        for label, names in data["groups"].items()
        if names
    })

    def create_regions(self) -> None:

        create_all_regions(self)
        create_all_locations(self)
        connect_regions(self)

    def set_rules(self) -> None:

        self.set_completion_rule(Victory())

    def create_items(self) -> None:

        create_all_items(self)

    def create_item(self, name: str) -> SFAItem:

        return create_item_classification(self, name)

    def get_filler_item_name(self) -> str:

        return get_random_filler_item_name(self)

    def fill_slot_data(self) -> Mapping[str, Any]:

        options = self.options.as_dict(
            "shop_locations",
            "plant_shuffle",
            "lightfoot_entrance",
            "lightfoot_quests",
            "infinite_consumables",
            "infinite_tricky_food",
            "scarab_rewards",
            "death_link",
            "required_spellstones",
            "required_spirits",
        )
        shop = self.options.shop_locations.current_key
        options["shop_locations"] = "all" if shop == "all_items" else shop
        options["lightfoot_entrance"] = self.options.lightfoot_entrance.current_key
        options["spellstone_goal"], options["spirit_goal"] = self.goal_modes()
        return {"options": options, "id_layout_version": ID_LAYOUT_VERSION}

    def goal_modes(self):
        legacy = self.options.goal_completion.current_key
        if legacy != "independent":
            return resolve_goal_modes({"goal_completion": legacy})
        return resolve_goal_modes(
            {
                "spellstone_goal": "collect" if self.options.spellstone_goal.value == 0 else "place",
                "spirit_goal": "collect" if self.options.spirit_goal.value == 0 else "place",
            }
        )

    @staticmethod
    def interpret_slot_data(slot_data: dict[str, Any]) -> dict[str, Any]:

        return slot_data

    def generate_early(self) -> None:
        self.progress_locations = set()
        """Add slot data options for UT."""
        re_gen_passthrough = getattr(self.multiworld, "re_gen_passthrough", {})
        if re_gen_passthrough and self.game in re_gen_passthrough:

            slot_data: dict[str, Any] = re_gen_passthrough[self.game]

            slot_options: dict[str, Any] = slot_data.get("options", {})

            for key, value in slot_options.items():
                opt: Option | None = getattr(self.options, key, None)
                if opt is not None:

                    setattr(self.options, key, opt.from_any(value))
            stone_mode, spirit_mode = resolve_goal_modes(slot_options)
            self.options.goal_completion = self.options.goal_completion.from_any("independent")
            self.options.spellstone_goal = self.options.spellstone_goal.from_any(stone_mode)
            self.options.spirit_goal = self.options.spirit_goal.from_any(spirit_mode)
