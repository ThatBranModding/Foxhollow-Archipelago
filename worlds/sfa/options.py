from dataclasses import dataclass

from Options import Choice, OptionGroup, PerGameCommonOptions, Range, Toggle, Visibility


class GoalOption(Choice):

    display_name = "Goal"

    option_collect = 0
    option_place = 1
    option_independent = 2
    default = 2
    visibility = Visibility.none


class SpellStoneGoal(Choice):

    display_name = "SpellStone Requirement"
    option_carried = 0
    option_placed = 1
    alias_collect = 0
    alias_place = 1
    default = 0


class SpiritGoal(Choice):

    display_name = "Krazoa Spirit Requirement"
    option_carried = 0
    option_released = 1
    alias_placed = 1
    alias_collect = 0
    alias_place = 1

    default = 0


class RequiredBoss(Range):

    display_name = "Required Boss (Unused)"
    visibility = Visibility.none

    range_start = 0
    range_end = 4

    default = 4


class RequiredSpellStones(Range):

    display_name = "Required SpellStones"

    range_start = 0
    range_end = 4

    default = 4


class RequiredSpirits(Range):

    display_name = "Required Spirits"

    range_start = 0

    range_end = 5

    default = 5


class ShopLocations(Choice):

    display_name = "Shop Locations"

    option_all_items = 0
    alias_all = 0
    option_no_map = 1
    option_nothing = 2

    default = 0


class PlantShuffle(Toggle):

    display_name = "Shuffle Plant Items"

    default = True


class LightfootEntrance(Choice):

    display_name = "LightFoot Village Entrance"

    option_vanilla = 0
    option_always_open = 1
    option_ap_item = 2

    default = 0


class LightfootQuests(Toggle):

    display_name = "LightFoot Village Quests"

    default = False


class InfiniteConsumables(Toggle):

    display_name = "Infinite Consumables"

    default = False


class InfiniteTrickyFood(Toggle):

    display_name = "Infinite Tricky Food"

    default = False


class ScarabRewards(Toggle):
    display_name = "Scarab Rewards"
    default = False


class DeathLink(Toggle):
    display_name = "DeathLink"
    default = False


ScarabRewards.__doc__ = (
    "Add 10, 20 and 50 Scarabs to the filler pool. Awards respect your wallet capacity."
)
DeathLink.__doc__ = "Share deaths with other DeathLink players, both on foot and in Arwing combat."


@dataclass
class SFAOptions(PerGameCommonOptions):

    goal_completion: GoalOption
    spellstone_goal: SpellStoneGoal
    spirit_goal: SpiritGoal
    required_boss: RequiredBoss
    required_spellstones: RequiredSpellStones
    required_spirits: RequiredSpirits

    shop_locations: ShopLocations
    plant_shuffle: PlantShuffle
    lightfoot_entrance: LightfootEntrance
    lightfoot_quests: LightfootQuests

    infinite_consumables: InfiniteConsumables
    infinite_tricky_food: InfiniteTrickyFood
    scarab_rewards: ScarabRewards
    death_link: DeathLink


option_groups = [
    OptionGroup(
        "Goal Options",
        [SpellStoneGoal, RequiredSpellStones, SpiritGoal, RequiredSpirits],
    ),
    OptionGroup(
        "Logic Options",
        [ShopLocations, PlantShuffle, LightfootEntrance, LightfootQuests],
    ),
    OptionGroup(
        "Quality of Life Options",
        [InfiniteConsumables, InfiniteTrickyFood, ScarabRewards, DeathLink],
    ),
]


GoalOption.__doc__ = (
    """Legacy shared mode for old YAMLs; use the separate requirement controls in new YAMLs."""
)


SpellStoneGoal.__doc__ = """Carried counts distinct SpellStones received, including any already placed.
Placed counts SpellStones actually placed in the Force Point Temples."""


SpiritGoal.__doc__ = """Carried counts distinct Krazoa Spirits received. Released counts actual releases.
The configured requirements gate the Spirit 6 release pedestal and the final boss route.
Both Walled City visits are available with Walled City Access."""


RequiredBoss.__doc__ = (
    """Legacy option accepted for compatibility; boss checks do not gate endgame."""
)


RequiredSpellStones.__doc__ = (
    """Required number of distinct SpellStones, using the selected carried or placed requirement."""
)


RequiredSpirits.__doc__ = """Required number of distinct Krazoa Spirits (0-5), using the selected carried or released requirement. Krazoa Spirits 2 through 6 are the five randomized spirits."""


ShopLocations.__doc__ = """Choose which objects appear in the shop as locations.

All maps are available from the start in every mode.
all_items: All shop item, map and food-room slots award randomized checks when purchased
no_map: Only the six normal shop item slots award randomized checks
nothing: No shop checks; normal shop items are also obtained from the start"""


PlantShuffle.__doc__ = """Shuffle plant items.

Bomb Spores and Moon Seeds are locked at the beginning of the game,
and receiving the item unlocks the plant."""


LightfootEntrance.__doc__ = """Choose how to shuffle the entrance to LightFoot Village.

vanilla: The AP Gate item provides normal access. The vanilla tree code is shown as glitched access in Universal Tracker.
always_open: Gate is always open, no code required
ap_item: Gate stays closed and can only be opened with the AP item"""


LightfootQuests.__doc__ = """Put LightFoot Village tests and side quests in logic."""


InfiniteConsumables.__doc__ = """Always have max consumables once unlocked (seeds, fireflies, etc.).

Moon Seeds require Ground Quake to be collected without this option."""


InfiniteTrickyFood.__doc__ = """Always have max Tricky food."""


SFAOptions.__doc__ = """Star Fox Adventures options class."""
