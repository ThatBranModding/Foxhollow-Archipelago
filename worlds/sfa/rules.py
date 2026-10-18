from dataclasses import dataclass
from typing import TYPE_CHECKING, override

from BaseClasses import CollectionState
from NetUtils import JSONMessagePart
from rule_builder.options import OptionFilter
from rule_builder.rules import Has, HasAny, HasFromListUnique, Rule, True_

from .constants import SFAEvent, SFAFullGameEvent
from .items import UT_GLITCH_LOGIC
from .options import InfiniteConsumables, PlantShuffle

if TYPE_CHECKING:
    from .world import SFAWorld


@dataclass()
class GoalRequirements(Rule["SFAWorld"], game="Star Fox Adventures"):
    opening_endgame: bool = False
    releasing_final_spirit: bool = False

    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:
        rule = True_()
        spellstone_mode, spirit_mode = world.goal_modes()
        if self.opening_endgame or self.releasing_final_spirit:
            rule &= Has("Krazoa Spirit 6")

        if world.options.required_spellstones.value != 0:
            if spellstone_mode == "collect":
                rule &= HasFromListUnique(
                    "Fire SpellStone 1",
                    "Water SpellStone 1",
                    "Fire SpellStone 2",
                    "Water SpellStone 2",
                    count=world.options.required_spellstones.value,
                )
            elif spellstone_mode == "place":
                rule &= HasFromListUnique(
                    SFAEvent.FIRE_SPELLSTONE_1,
                    SFAEvent.WATER_SPELLSTONE_1,
                    SFAFullGameEvent.FIRE_SPELLSTONE_2,
                    SFAFullGameEvent.WATER_SPELLSTONE_2,
                    count=world.options.required_spellstones.value,
                )
        if world.options.required_spirits.value != 0:
            if spirit_mode == "collect":
                rule &= HasFromListUnique(
                    "Krazoa Spirit 2",
                    "Krazoa Spirit 3",
                    "Krazoa Spirit 4",
                    "Krazoa Spirit 5",
                    "Krazoa Spirit 6",
                    count=world.options.required_spirits.value,
                )
            elif spirit_mode == "place":
                required = world.options.required_spirits.value
                releases = (
                    SFAEvent.SPIRIT_2,
                    SFAEvent.SPIRIT_3,
                    SFAFullGameEvent.RELEASE_SPIRIT_4,
                    SFAFullGameEvent.RELEASE_SPIRIT_5,
                    SFAFullGameEvent.RELEASE_SPIRIT_6,
                )
                if self.opening_endgame:

                    releases = releases[:4]
                    required = max(0, required - 1)
                elif self.releasing_final_spirit:
                    releases = releases[:4]
                    required = max(0, required - 1)
                if required:
                    rule &= HasFromListUnique(*releases, count=required)
        return rule.resolve(world)


@dataclass()
class Victory(Rule["SFAWorld"], game="Star Fox Adventures"):
    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:
        return (GoalRequirements() & Has(SFAFullGameEvent.FINAL)).resolve(world)


@dataclass()
class CanExplodeBombPlant(Rule["SFAWorld"], game="Star Fox Adventures"):

    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:
        return (
            Has("Bomb Plant", options=[OptionFilter(PlantShuffle, True)], filtered_resolution=True)
            & HasAny("Fire Blaster", "Ground Quake", "Super Ground Quake")
        ).resolve(world)


@dataclass()
class CanGrowMoonSeed(Rule["SFAWorld"], game="Star Fox Adventures"):

    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:
        plant_shuffle_rule = Has(
            "Moon Seed", options=[OptionFilter(PlantShuffle, True)], filtered_resolution=True
        )
        can_collect_seeds_rule = Has(
            "Ground Quake",
            options=[OptionFilter(InfiniteConsumables, False)],
            filtered_resolution=True,
        )
        return (
            plant_shuffle_rule & can_collect_seeds_rule & Has("Tricky (Progressive)", count=2)
        ).resolve(world)


@dataclass()
class CanGoDarkRoom(Rule["SFAWorld"], game="Star Fox Adventures"):

    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:

        return self.Resolved(player=world.player, caching_enabled=False)

    class Resolved(Rule.Resolved):

        @override
        def _evaluate(self, state: CollectionState) -> bool:
            return state.has("FireFly Lantern", self.player) or state.has(
                UT_GLITCH_LOGIC, self.player
            )


@dataclass()
class CanBuy(Rule["SFAWorld"], game="Star Fox Adventures"):

    price: int

    @override
    def _instantiate(self, world: "SFAWorld") -> Rule.Resolved:

        return self.Resolved(self.price, player=world.player, caching_enabled=False)

    class Resolved(Rule.Resolved):

        price: int

        @override
        def _evaluate(self, state: CollectionState) -> bool:
            if self.price <= 10:

                return state.has("Scarab Bag (Progressive)", self.player, 1)
            if self.price <= 50:
                return state.has("Scarab Bag (Progressive)", self.player, 1)
            if self.price <= 100:
                return state.has("Scarab Bag (Progressive)", self.player, 2)

            return state.has("Scarab Bag (Progressive)", self.player, 3)

        @override
        def item_dependencies(self) -> dict[str, set[int]]:

            return {"Scarab Bag (Progressive)": {id(self)}}

        @override
        def explain_json(self, state: CollectionState | None = None) -> list[JSONMessagePart]:

            return [
                {"type": "text", "text": "Buy for "},
                {
                    "type": "color",
                    "color": "green" if state and self(state) else "salmon",
                    "text": str(self.price),
                },
                {"type": "text", "text": " scarabs"},
            ]
