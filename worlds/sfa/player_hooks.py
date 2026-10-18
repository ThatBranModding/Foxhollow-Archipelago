from typing import TYPE_CHECKING
from CommonClient import logger
from .addresses import (
    CLOUDRUNNER_FORTRESS_ID,
    COMBAT_SHRINE_ID,
    CRF_OBJGROUP_ADDRESS,
    DARKICE_TOP_ID,
    DIM_BIKE_ZONE_TRANSITION,
    DIM_BLIZZARD_ZONE_TRANSITION,
    DIM_COGS_ZONE_VALUE,
    DIM_COGS_ZONE_VALUE2,
    FEAR_SHRINE_ID,
    KNOWLEDGE_SHRINE_ID,
    LIGHTFOOT_VILLAGE_ID,
    MAGIC_CAVE_ID,
    MOON_MOUNTAIN_PASS_ACT_OFFSET,
    MOON_MOUNTAIN_PASS_ID,
    SHOP_ID,
    SNOWHORN_WASTES_ID,
    STRENGTH_SHRINE_ID,
    T1_ADDRESS,
    T2_ADDRESS,
    THORNTAIL_HOLLOW_ID,
    VOLCANO_FORCE_POINT_ID,
    WORLD_MAP_ID,
)
from .bit_helper import GameBit, read_value_bytes, set_flag_bit, set_value_bytes
from .game_flags import (
    CRF_ENTRANCE_RACE,
    CRF_OPEN_BACK_PATH,
    CRF_OPEN_POST_BOSS,
    CRF_PRISON_WIND,
    CRF_QUEEN_BROKEN_PILLAR,
    CRF_QUEEN_CHILDREN_CHECK,
    DIM_OPEN_BIKE,
    DIM_OPEN_BLIZZARD,
    LFV_ACT_GAMEBIT,
    LFV_GATE,
)
from .hooks import PlayerCoordZone
from .items import (
    ITEM_INVENTORY,
    ITEM_PLANET,
    ITEM_STAFF,
    SFAItemData,
    SFAProgressiveItemData,
    SFAQuestItemData,
    give_item_in_game,
)
from .locations import (
    LOCATION_ANY,
    LOCATION_SHOP,
    LOCATION_TABLE,
    LOCATION_UPGRADE,
    SFALocationTags,
)

if TYPE_CHECKING:
    from .SFAClient import SFAContext


async def _sync_current_map(ctx: "SFAContext", entered_map: int, _from_map: int) -> None:
    await ctx.send_msgs(
        [
            {
                "cmd": "Set",
                "key": f"SFA_current_map_{ctx.team}_{ctx.slot}",
                "default": {},
                "operations": [{"operation": "replace", "value": entered_map}],
            }
        ]
    )


async def _handle_magic_cave_transition(ctx: "SFAContext", entered_map: int, from_map: int) -> None:
    if from_map == MAGIC_CAVE_ID:
        for location in LOCATION_UPGRADE.values():
            item = SFAItemData.get_by_id(location.linked_item)
            if item is not None:
                item.set_value(item.id in ctx.received_items_id)
        item = SFAItemData.get_by_name("Portal Device")
        item.set_value(item.id in ctx.received_items_id)
    return


async def _handle_portal_upgrade_transition(
    ctx: "SFAContext", entered_map: int, from_map: int
) -> None:
    portal_loc = LOCATION_TABLE["TTH: Portal Device Upgrade"]
    portal_item = ITEM_STAFF["Portal Device"]
    portal_disabled = GameBit(1806)
    portal_checked = portal_loc.id in ctx.checked_locations | ctx.locations_checked
    portal_owned = portal_item.id in ctx.received_items_id
    if entered_map == MAGIC_CAVE_ID and from_map == THORNTAIL_HOLLOW_ID:
        if portal_checked:
            portal_item.set_value(True)
        portal_disabled.set_bit(False)
    if from_map == MAGIC_CAVE_ID and entered_map == THORNTAIL_HOLLOW_ID:
        portal_item.set_value(portal_owned)
        portal_disabled.set_bit(not portal_owned)


async def _handle_shop_transition(ctx: "SFAContext", entered_map: int, from_map: int) -> None:
    if entered_map != SHOP_ID and from_map != SHOP_ID:
        return
    if entered_map == SHOP_ID and (not ctx.shop_visited):
        await ctx.send_msgs(
            [
                {
                    "cmd": "LocationScouts",
                    "locations": [
                        loc.id for loc in LOCATION_SHOP.values() if loc.id in ctx.server_locations
                    ],
                    "create_as_hint": 2,
                }
            ]
        )
        ctx.shop_visited = True
    for loc_data in LOCATION_SHOP.values():
        if loc_data.id not in ctx.server_locations and SFALocationTags.MAP in loc_data.tags:
            loc_data.set_bit(True)
    return


async def _handle_map_entry_state(ctx: "SFAContext", entered_map: int, from_map: int) -> None:
    if entered_map == MOON_MOUNTAIN_PASS_ID:
        set_value_bytes(T1_ADDRESS, MOON_MOUNTAIN_PASS_ACT_OFFSET, 2, value_size=4)
    if entered_map == CLOUDRUNNER_FORTRESS_ID:
        set_value_bytes(CRF_OBJGROUP_ADDRESS, 16, 1)
        CRF_ENTRANCE_RACE.set_bit(True)
    if entered_map == WORLD_MAP_ID:
        SFAItemData.get_by_name("Fire Blaster").set_value(False)
        for planet in ITEM_PLANET.values():
            planet.set_value(planet.id in ctx.received_items_id)
        for flag in CRF_OPEN_POST_BOSS:
            flag.set_bit(flag.state)
    elif from_map == WORLD_MAP_ID:
        item = SFAItemData.get_by_name("Fire Blaster")
        item.set_value(item.id in ctx.received_items_id)
    if entered_map == COMBAT_SHRINE_ID:
        LOCATION_ANY["MMP: Test of Combat"].set_bit(False)
    if entered_map == FEAR_SHRINE_ID:
        LOCATION_ANY["LFV: Test of Fear"].set_bit(False)
    if entered_map == STRENGTH_SHRINE_ID:
        LOCATION_ANY["SHW: Test of Strength"].set_bit(False)
    if entered_map == KNOWLEDGE_SHRINE_ID:
        LOCATION_ANY["WC: Test of Knowledge"].set_bit(False)
    if entered_map == LIGHTFOOT_VILLAGE_ID:
        LFV_ACT_GAMEBIT.set_value(6)


async def _handle_dim_zone_transition(ctx: "SFAContext", entered_zone: int, from_zone: int) -> None:
    logger.debug(f"Entering dim zone {entered_zone:x}")
    if entered_zone == DIM_COGS_ZONE_VALUE or entered_zone == DIM_COGS_ZONE_VALUE2:
        item = ITEM_INVENTORY.get("SharpClaw Fort Bridge Cogs")
        assert isinstance(item, SFAProgressiveItemData)
        count = ctx.received_items_id.count(item.id)
        for index, progress in enumerate(item.progressive_data):
            set_flag_bit(progress.address, progress.offset, count > index)
            set_flag_bit(progress.address, progress.offset - 1, False)
    elif (
        entered_zone - from_zone == DIM_BLIZZARD_ZONE_TRANSITION
        or from_zone - entered_zone == DIM_BLIZZARD_ZONE_TRANSITION
    ):
        logger.debug("Entering Blizzard zone")
        for flag in DIM_OPEN_BLIZZARD:
            flag.set_bit(False)
    elif from_zone - entered_zone == DIM_BIKE_ZONE_TRANSITION:
        logger.debug("Bike zone transition")
        for flag in DIM_OPEN_BIKE:
            flag.set_bit(False)
    else:
        item = ITEM_INVENTORY.get("SharpClaw Fort Bridge Cogs")
        locations = [
            LOCATION_ANY["DIM: Enemy Gate Cog Chest"],
            LOCATION_ANY["DIM: Hut Cog Chest"],
            LOCATION_ANY["DIM: Ice Cog Chest"],
        ]
        assert isinstance(item, SFAProgressiveItemData)
        for progress in item.progressive_data:
            progress.set_bit(True)
        for location in locations:
            location.set_bit(location.id in ctx.checked_locations)


async def _handle_fire_spellstone_door(ctx: "SFAContext", zone_name: str) -> None:
    item = ITEM_INVENTORY["Fire SpellStone 1"]
    item.set_value(item.id in ctx.received_items_id)


async def _show_race_ring(ctx: "SFAContext", zone_name: str) -> None:
    if zone_name != "CRF_ENTRANCE_RACE_START" and zone_name != "CRF_ENTRANCE_RACE_LADDER":
        return
    CRF_ENTRANCE_RACE.set_bit(zone_name == "CRF_ENTRANCE_RACE_LADDER")


async def _turn_off_up_draft(ctx: "SFAContext", zone_name: str) -> None:
    CRF_PRISON_WIND.set_bit(True)
    give_item_in_game(ctx, ITEM_INVENTORY["CRF Power Key"])
    give_item_in_game(ctx, ITEM_STAFF["SharpClaw Disguise"])


async def _toggle_babies_quest(ctx: "SFAContext", zone_name: str) -> None:
    quest_condition = (
        SFAItemData.get_by_name("Fire Blaster").id in ctx.received_items_id
        and SFAItemData.get_by_name("Staff Booster").id in ctx.received_items_id
        and (SFAItemData.get_by_name("CloudRunner Flute").id in ctx.received_items_id)
        and CRF_QUEEN_BROKEN_PILLAR.get_bit()
    )
    CRF_QUEEN_CHILDREN_CHECK.set_bit(quest_condition)


async def _prevent_softlock_on_back_path(ctx: "SFAContext", zone_name: str) -> None:
    for flag in CRF_OPEN_BACK_PATH:
        flag.set_bit(flag.state)


async def _close_back_path(ctx: "SFAContext", zone_name: str) -> None:
    if SFAItemData.get_by_name("SharpClaw Disguise").id not in ctx.received_items_id:
        CRF_OPEN_BACK_PATH[0].set_bit(False)


async def _handle_lfv_gate(ctx: "SFAContext", zone_name: str) -> None:
    if (
        ctx.options["lightfoot_entrance"] == "always_open"
        or SFAItemData.get_by_name("LightFoot Village Gate").id in ctx.received_items_id
    ):
        LFV_GATE.set_bit(True)
    elif ctx.options["lightfoot_entrance"] == "ap_item":
        LFV_GATE.set_bit(False)


async def _hide_shw_alpine_root(ctx: "SFAContext", zone_name: str) -> None:
    item = SFAItemData.get_by_name("SHW Alpine Root")
    assert isinstance(item, SFAQuestItemData)
    item.set_value(0)


async def _show_shw_alpine_root(ctx: "SFAContext", zone_name: str) -> None:
    item = SFAItemData.get_by_name("SHW Alpine Root")
    assert isinstance(item, SFAQuestItemData)
    item.set_value(ctx.received_items_id.count(item.id))


async def _hide_dim_alpine_root(ctx: "SFAContext", zone_name: str) -> None:
    item = SFAItemData.get_by_name("DIM Alpine Root")
    assert isinstance(item, SFAQuestItemData)
    item.set_value(0)


async def _show_dim_alpine_root(ctx: "SFAContext", zone_name: str) -> None:
    item = SFAItemData.get_by_name("DIM Alpine Root")
    assert isinstance(item, SFAQuestItemData)
    item.set_value(ctx.received_items_id.count(item.id))


def register_default_special_hooks(ctx: "SFAContext") -> None:
    ctx.hooks.add_map_transition(_sync_current_map)
    ctx.hooks.add_map_transition(_handle_magic_cave_transition)
    ctx.hooks.add_map_transition(_handle_portal_upgrade_transition)
    ctx.hooks.add_map_transition(_handle_shop_transition)
    ctx.hooks.add_map_transition(_handle_map_entry_state)
    ctx.hooks.add_zone_transition(_handle_dim_zone_transition, map_id=DARKICE_TOP_ID)
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.square(
            "VFP_SPELLSTONE_DOOR_ZONE", -17350, -17000, -420, -230, VOLCANO_FORCE_POINT_ID
        )
    )
    ctx.hooks.add_player_coord_transition(
        _handle_fire_spellstone_door, "VFP_SPELLSTONE_DOOR_ZONE", "enter"
    )
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.circle(
            "CRF_ENTRANCE_RACE_START", 2650, -17600, 100, CLOUDRUNNER_FORTRESS_ID
        )
    )
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.circle(
            "CRF_ENTRANCE_RACE_LADDER", 2529, -18360, 100, CLOUDRUNNER_FORTRESS_ID
        )
    )
    ctx.hooks.add_player_coord_transition(_show_race_ring, "CRF_ENTRANCE_RACE_START", "enter")
    ctx.hooks.add_player_coord_transition(_show_race_ring, "CRF_ENTRANCE_RACE_LADDER", "enter")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.square(
            "CRF_PRISON_WIND_DRAFT", 1650, 1520, -16770, -16690, CLOUDRUNNER_FORTRESS_ID
        )
    )
    ctx.hooks.add_player_coord_transition(_turn_off_up_draft, "CRF_PRISON_WIND_DRAFT", "enter")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.square(
            "CRF_QUEEN_ENTRANCE", -160, -100, -17520, -17660, CLOUDRUNNER_FORTRESS_ID
        )
    )
    ctx.hooks.add_player_coord_transition(_toggle_babies_quest, "CRF_QUEEN_ENTRANCE", "enter")
    ctx.hooks.add_player_coord_transition(_toggle_babies_quest, "CRF_QUEEN_ENTRANCE", "leave")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.square("CRF_BACK_PATH", 770, 680, -17040, -16900, CLOUDRUNNER_FORTRESS_ID)
    )
    ctx.hooks.add_player_coord_transition(_prevent_softlock_on_back_path, "CRF_BACK_PATH", "enter")
    ctx.hooks.add_player_coord_transition(_close_back_path, "CRF_BACK_PATH", "leave")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.square("LFV_GATE", -1600, -1800, -3000, -2585, LIGHTFOOT_VILLAGE_ID)
    )
    ctx.hooks.add_player_coord_transition(_handle_lfv_gate, "LFV_GATE", "enter")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.circle("DIM_ALPINE_ROOT", -7300, 12930, 500, DARKICE_TOP_ID)
    )
    ctx.hooks.add_player_coord_transition(_hide_shw_alpine_root, "DIM_ALPINE_ROOT", "enter")
    ctx.hooks.add_player_coord_transition(_show_shw_alpine_root, "DIM_ALPINE_ROOT", "leave")
    ctx.hooks.add_player_coord_zone(
        PlayerCoordZone.circle("SHW_ALPINE_ROOT", -3030, 2000, 500, SNOWHORN_WASTES_ID)
    )
    ctx.hooks.add_player_coord_transition(_hide_dim_alpine_root, "SHW_ALPINE_ROOT", "enter")
    ctx.hooks.add_player_coord_transition(_show_dim_alpine_root, "SHW_ALPINE_ROOT", "leave")
