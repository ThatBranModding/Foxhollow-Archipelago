from .id_layout import ID_LAYOUT_VERSION
from . import item_appearance
import asyncio
import hashlib
from collections import deque
from pathlib import Path
from . import overlay_chat
from . import runtime_features
from .goal_settings import resolve_goal_modes
from .shop_maps import sync_shop_maps
import json
import sys
import traceback
import Utils
from CommonClient import ClientStatus, get_base_parser, gui_enabled, logger, server_loop
from .addresses import (
    CAPE_CLAW_ID,
    COMBAT_SHRINE_ID,
    DARKICE_TOP_ID,
    FEAR_SHRINE_ID,
    ICE_MOUNTAIN_BOTTOM_ID,
    KNOWLEDGE_SHRINE_ID,
    KRAZOA_PALACE_ID,
    LIGHTFOOT_VILLAGE_ID,
    MAGIC_CAVE_ID,
    MAIN_MENU_ID,
    REDEYE_BOSS_ID,
    SHOP_ID,
    SKIP_TUTO_ADDRESS,
    SKIP_TUTO_VALUE,
    STRENGTH_SHRINE_ID,
    T2_ADDRESS,
    THORNTAIL_HOLLOW_ACT_OFFSET,
    THORNTAIL_HOLLOW_ID,
    WORLD_MAP_ID,
)
from .bit_helper import GameBit, read_value_bytes, set_value_bytes, set_flag_bit, set_on_or_bytes
from .game_flags import (
    CONSTANT_FLAGS,
    CUTSCENE_SKIP_FLAGS,
    INTRO_OPENED_FLAGS,
    KRAZOA_SPIRIT_1,
    KRAZOA_SPIRIT_1_DEPOSITED,
    CC_ACT_GAMEBIT,
    CC_GOLD_BARS_HELD,
    CC_GOLD_BARS_USED,
    DINO_CAVE,
    DIM_OBJGROUP_VALUE,
    STARTING_FLAGS,
    TRICKY_FOOD_COUNT,
)
from .hooks import SFAHookHandlers
from .items import (
    USED_ITEM_BITS,
    FILLER_ITEMS,
    ITEM_INVENTORY,
    ITEM_TRICKY,
    USEFUL_ITEMS,
    SFAItemData,
    SFAItemTags,
    SFALockedConsumableItemData,
    SFAResourceItemData,
    SFAProgressiveItemData,
    SFACountItemData,
    SFAQuestItemData,
    SFAPlanetItemData,
    ALL_ITEMS_TABLE,
    give_item_in_game,
)
from .locations import (
    LOCATION_ANY,
    LOCATION_TABLE,
    LOCATION_SHOP,
    LOCATION_UPGRADE,
    NORMAL_TABLES,
    SFALocationData,
    SFALocationTags,
)
from .player_hooks import register_default_special_hooks
from . import foxhollow_backend as fhb

TRACKER_LOADED = False
try:
    from worlds.tracker.TrackerClient import TrackerCommandProcessor as SuperCommandProcessor
    from worlds.tracker.TrackerClient import TrackerGameContext as SuperContext

    TRACKER_LOADED = True
except ModuleNotFoundError:
    from CommonClient import ClientCommandProcessor as SuperCommandProcessor
    from CommonClient import CommonContext as SuperContext


def _safe_objdef_ptr(ptr: int, extra: int = 0) -> bool:
    try:
        value = int(ptr)
    except (TypeError, ValueError, OverflowError):
        return False
    return 2147483648 <= value and value + extra < 2172649472


FOXHOLLOW_CONNECTED_STATUS = "Foxhollow connected successfully."
FOXHOLLOW_LOST_STATUS = "Foxhollow connection was lost."
FOXHOLLOW_INITIAL_STATUS = "Foxhollow connection has not been initiated."
FOXHOLLOW_HOST = "127.0.0.1"
FOXHOLLOW_PORT = 38282
FOXHOLLOW_DEBUG_COMMANDS = asyncio.Queue()
_FH_MAP_ALIASES = {
    "dr": 2,
    "dragonrock": 2,
    "dragon_rock": 2,
    "vfp": 4,
    "volcanoforcepoint": 4,
    "tth": 7,
    "thorn_tail_hollow": 7,
    "thorntail": 7,
    "snowhorn": 10,
    "snowhornwastes": 10,
    "kp": 11,
    "krazoapalace": 11,
    "crf": 12,
    "cloudrunnerfortress": 12,
    "wc": 13,
    "walledcity": 13,
    "lfv": 14,
    "lightfoot": 14,
    "lightfootvillage": 14,
    "mmp": 18,
    "moonmountainpass": 18,
    "darkice": 19,
    "dim": 19,
    "darkicemines": 19,
    "darkicetop": 19,
    "ofpbottom": 21,
    "icemountain": 23,
    "darkicebottom": 27,
    "cc": 29,
    "capeclaw": 29,
    "combatshrine": 31,
    "fearshrine": 32,
    "knowledgeshrine": 34,
    "strengthshrine": 39,
    "ofp": 50,
    "oceanforcepoint": 50,
    "shop": 51,
    "magiccave": 54,
    "icemountainbottom": 56,
}


def _fh_parse_map(ctx, token: str):
    t = (token or "").strip().lower().replace("-", "").replace(" ", "")
    if t in ("current", "here"):
        return int(getattr(ctx, "foxhollow_state", {}).get("pending_map", -1))
    if t in _FH_MAP_ALIASES:
        return _FH_MAP_ALIASES[t]
    return int(token, 0)


class SFACommandProcessor(SuperCommandProcessor):

    def output(self, text):
        overlay_chat.queue_line(self.ctx, text)
        super().output(text)

    def _cmd_connect(self, address: str = "") -> bool:
        if not address:
            address = getattr(self.ctx, "overlay_last_server", "")
            remembered_slot = getattr(self.ctx, "overlay_last_slot", "")
            if remembered_slot:
                self.ctx.auth = remembered_slot
        return super()._cmd_connect(address)

    def _cmd_slot(self, *name: str) -> bool:
        slot = " ".join(name).strip()
        if not slot:
            self.output("Usage: /slot Your Slot Name")
            return False
        self.ctx.auth = self.ctx.username = slot
        self.output(f"AP slot: {slot}")
        return True

    def _cmd_sync(self, name: str = "") -> bool:
        if name == "":
            self.ctx.sync_task = asyncio.create_task(sync_full_player_state(self.ctx))
            logger.info("Player state synchronized with server state.")
        else:
            return give_item_in_game(self.ctx, SFAItemData.get_by_name(name))
        return True

    def _cmd_export_json(self) -> bool:
        from .export import export_json as export_main

        export_main()
        logger.info("Exported location and item data to locations-output.json.")
        return True


class SFAContext(SuperContext):
    command_processor = SFACommandProcessor
    game = "Star Fox Adventures"
    items_handling = 7
    expected_idx = 0
    received_items_id: list[int]
    victory = False
    redeye_boss_entered = False
    drakor_death_seen = False
    andross_entered = False
    andross_defeated = False
    andross_last_runtime_map = None
    fuel_cell_count = 0
    shop_visited = False
    stored_map = 63
    stored_dim_objgroup = 0
    stored_dim2 = 0

    def __init__(self, server_address, password):
        super().__init__(server_address, password)
        self.received_items_id = []
        self.overlay_lines = deque(maxlen=256)
        self.overlay_last_server = ""
        self.overlay_last_slot = ""
        self.overlay_settings_path = None
        self.send_index: int = 0
        self.syncing = True
        self.awaiting_bridge = False
        self.foxhollow_status: str = FOXHOLLOW_INITIAL_STATUS
        self.foxhollow_version: str | None = None
        self._mp_hud_icon = False
        self.foxhollow_state: dict = {}
        self.foxhollow_sync_task: asyncio.Task[None] | None = None
        self.awaiting_rom: bool = False
        self.tags = {"AP"}
        self.sync_task: asyncio.Task[None] | None = None
        self.hooks = SFAHookHandlers(self)
        self.dev59_k5_freeroam_armed: bool = False
        self.dev60_k5_transition_armed: bool = False
        self.dev60_k5_transition_events: list[str] = []
        self.dev60_last_transition_state = None
        self.dev61_k5_departure_armed: bool = False
        self.dev62_tth_arrival_armed: bool = False
        self.dev62_arrival_events = []
        self.dev62_last_arrival_state = None
        self.dev63_tth_act_intercept_armed: bool = False
        self.dev63_intercepts: int = 0
        self.dev78_tth_preload_mode: int = 8
        register_default_special_hooks(self)

    def on_deathlink(self, data):
        if not getattr(self, "options", {}).get("death_link", False):
            return
        super().on_deathlink(data)
        runtime_features.receive_death(self, data)

    async def server_auth(self, password_requested: bool = False):
        if password_requested and (not self.password):
            await super().server_auth(password_requested)
        await self.get_username()
        await self.send_connect()

    def make_gui(self):
        ui = super().make_gui()
        ui.base_title = "SFA Foxhollow Client"
        return ui

    def on_print(self, args):
        overlay_chat.queue_line(self, args.get("text", ""))
        super().on_print(args)

    def on_print_json(self, args):
        overlay_chat.queue_line(self, overlay_chat.render_json(self, args))
        super().on_print_json(args)

    async def send_msgs(self, msgs):
        identity = (getattr(self, "server_seed_name", None) or self.seed_name, self.team, self.slot)
        previous = getattr(self, "_sfa_session_identity", None)
        if previous is not None and previous != identity:
            msgs = [
                message
                for message in msgs
                if message.get("cmd") not in ("LocationChecks", "LocationScouts", "StatusUpdate")
            ]
        await super().send_msgs(msgs)

    def on_package(self, cmd: str, args: dict):
        if cmd == "Connected":
            self._id_layout_rejected = (
                args.get("slot_data", {}).get("id_layout_version") != ID_LAYOUT_VERSION
            )
            if self._id_layout_rejected:
                self.slot = None
                self._native_policy_ready = False
                self._fh_inventory_ready = False
                self.received_items_id = []
                logger.error(
                    "Incompatible SFA seed ID layout. Generate a new seed with APWorld 0.3.0 "
                    "or use the matching older client and native mod for this seed."
                )
                return
        if cmd == "ReceivedItems" and getattr(self, "_id_layout_rejected", False):
            return
        super().on_package(cmd, args)
        if cmd == "ReceivedItems" and args.get("index") == 0:
            self._fh_inventory_ready = True
            if not getattr(self, "_fh_initial_backlog_recorded", False):
                _record_received_items_without_effects(self)
        if cmd == "Retrieved" and getattr(self, "_fh_inventory_barrier", None) in args.get(
            "keys", {}
        ):
            self._fh_inventory_ready = True
            if not getattr(self, "_fh_initial_backlog_recorded", False):
                _record_received_items_without_effects(self)
        if cmd == "RoomInfo":
            self.server_seed_name = args["seed_name"]
        if cmd == "Connected":
            self._appearance_sent = {}
            self._appearance_scout_identity = None
            self.slot_data = args["slot_data"]
            self.options = self.slot_data["options"]
            self._fh_endgame_policy = None
            identity = (
                getattr(self, "server_seed_name", None) or self.seed_name,
                self.team,
                self.slot,
            )
            if getattr(self, "_sfa_session_identity", None) != identity:
                self.expected_idx = 0
                self.received_items_id = []
                self.locations_checked.clear()
                self.stored_map = MAIN_MENU_ID
                self.stored_dim_objgroup = 0
                self.shop_visited = False
                self.k2_warpstone_bag_armed = False
                self._fh_was_gameplay_ready = False
                self.hooks.list_active_zones.clear()
                for task in self.hooks.running_tasks.values():
                    task.cancel()
                self.hooks.running_tasks.clear()
                self._fh_owned_spirits_mask = 0
                self._fh_spirit_policy_state = None
                self._fh_initial_backlog_recorded = False
                self._fh_inventory_ready = False
                self._native_policy_ready = False
                self._shop_policy_ready = False
                self.foxhollow_state = {}
                self._fh_deferred_player_actions = []
                self.andross_defeated = False
                self.gameplay_checks = set()
                self.finished_game = False
                fhb.writes.clear()
                fhb.raw_writes.clear()
                fhb.player_writes.clear()
                fhb.tricky_food_writes.clear()
                fhb.player_actions.clear()
                fhb.refreshes.clear()
                FOXHOLLOW_DEBUG_COMMANDS.put_nowait("reset_boss_events")
                FOXHOLLOW_DEBUG_COMMANDS.put_nowait("reset_shop")
                FOXHOLLOW_DEBUG_COMMANDS.put_nowait("reset_appearance")
                FOXHOLLOW_DEBUG_COMMANDS.put_nowait("reset_blocks")
                FOXHOLLOW_DEBUG_COMMANDS.put_nowait("reset_inventory")
            self._sfa_session_identity = identity
            runtime_features.connected(self)
            _restore_pending_checks(self)
            self._fh_inventory_ready = False
            self._fh_inventory_barrier_number = getattr(self, "_fh_inventory_barrier_number", 0) + 1
            self._fh_inventory_barrier = (
                f"sfa_inventory_barrier_{self.team}_{self.slot}_{self._fh_inventory_barrier_number}"
            )
            Utils.async_start(
                self.send_msgs([{"cmd": "Get", "keys": [self._fh_inventory_barrier]}]),
                name="SFAInventoryBarrier",
            )
            overlay_chat.remember_server(self)
            overlay_chat.queue_line(self, f"Connected to {self.server_address} as {self.auth}.")
        return


STAFF_PEDESTAL_LOCATIONS = (
    "TTH: Fire Blaster Upgrade",
    "TTH Well: Staff Booster Upgrade",
    "VFP: Freeze Blast Upgrade",
    "MMP: Ground Quake Upgrade",
    "TTH: Portal Device Upgrade",
    "WC: Super Ground Quake Upgrade",
)
PICKUP_LOCATIONS = (
    "DIM: Shackle Key Chest",
    "DIM: Silver Key Chest",
    "DIM: Gold Key Chest",
    "WC2: Collect Sun Stone",
    "WC2: Collect Moon Stone",
    "DIM: Enemy Gate Cog Chest",
    "DIM: Hut Cog Chest",
    "DIM: Ice Cog Chest",
    "WC1: Gold Tooth Chest",
    "WC1: Silver Tooth Chest",
    "SHW: Behind Strength Shrine Gate Fuel Cell Left",
    "SHW: Behind Strength Shrine Gate Fuel Cell Right",
)
TRIAL_LOCATIONS = (
    "MMP: Test of Combat",
    "LFV: Test of Fear",
    "SHW: Test of Strength",
    "WC2: Test of Knowledge",
    "KP: Obtain Spirit 6",
)


def _owned_flag_payload(ctx):
    policy = {}
    for item in ALL_ITEMS_TABLE.values():
        if isinstance(item, SFAProgressiveItemData):
            count = ctx.received_items_id.count(item.id)
            for index, bit in enumerate(item.progressive_data):
                if item.name == "Scarab Bag (Progressive)" and index == 1:
                    continue
                if bit.address and bit.bit_size == 1:
                    bank, offset = fhb.resolve_bit_address(bit.address, bit.offset, bit.bit_size)
                    policy[bank, offset] = int(count > index)
            continue
        if type(item) is not SFAItemData and (not isinstance(item, SFAPlanetItemData)):
            continue
        if not item.game_bit.address or SFAItemTags.SPIRIT in item.tags:
            continue
        if item.name == "LightFoot Village Gate" and ctx.options["lightfoot_entrance"] != "ap_item":
            continue
        owned = item.id in ctx.received_items_id
        bits = [item.game_bit]
        if isinstance(item, SFAPlanetItemData):
            bits.append(item.gate_bit)
        for bit in bits:
            if bit.address and bit.bit_size == 1:
                bank, offset = fhb.resolve_bit_address(bit.address, bit.offset, bit.bit_size)
                policy[bank, offset] = int(owned)
    return "".join(
        (f"{bank:02x}{offset:04x}{owned:02x}" for (bank, offset), owned in sorted(policy.items()))
    )


def _capture_native_pickups(ctx):
    events = int(getattr(ctx, "foxhollow_state", {}).get("pickup_events", 0))
    for index, name in enumerate(PICKUP_LOCATIONS):
        location = LOCATION_TABLE[name]
        if events & 1 << index and location.id in ctx.server_locations:
            ctx.locations_checked.add(location.id)


def _capture_native_trials(ctx):
    events = int(getattr(ctx, "foxhollow_state", {}).get("trial_events", 0))
    for index, name in enumerate(TRIAL_LOCATIONS):
        location = LOCATION_TABLE[name]
        if events & 1 << index and location.id in ctx.server_locations:
            ctx.locations_checked.add(location.id)


def _pending_checks_path(ctx):
    identity = getattr(ctx, "_sfa_session_identity", None)
    settings = getattr(ctx, "overlay_settings_path", None)
    if identity is None or not settings:
        return None
    token = hashlib.sha256(json.dumps(identity).encode()).hexdigest()
    return Path(settings).parent / "pending_checks" / f"{token}.json"


def _persist_pending_checks(ctx):
    path = _pending_checks_path(ctx)
    if path is None:
        return
    pending = {
        "checks": sorted(ctx.locations_checked - ctx.checked_locations & ctx.server_locations),
        "andross_defeated": bool(getattr(ctx, "andross_defeated", False)),
        "gameplay_checks": sorted(getattr(ctx, "gameplay_checks", set())),
    }
    if pending == getattr(ctx, "_pending_checks_snapshot", None):
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(".tmp")
    temporary.write_text(json.dumps(pending), encoding="utf-8")
    temporary.replace(path)
    ctx._pending_checks_snapshot = pending


def _restore_pending_checks(ctx):
    path = _pending_checks_path(ctx)
    ctx._pending_checks_snapshot = None
    if path is None or not path.exists():
        return
    try:
        pending = json.loads(path.read_text(encoding="utf-8"))
        if isinstance(pending, dict):
            gameplay = pending.get("gameplay_checks", [])
            if not isinstance(gameplay, list) or any(
                (type(value) is not int for value in gameplay)
            ):
                raise ValueError("Expected gameplay location IDs")
            completed = pending.get("andross_defeated", False)
            if type(completed) is not bool:
                raise ValueError("Expected Andross completion state")
            pending = pending.get("checks")
        else:
            completed = False
            gameplay = []
        if not isinstance(pending, list) or any((type(value) is not int for value in pending)):
            raise ValueError("Expected location IDs")
    except (OSError, ValueError) as error:
        logger.warning("Cannot restore pending SFA checks from %s: %s", path, error)
        return
    pending = (set(pending) & ctx.server_locations) - ctx.checked_locations
    ctx.andross_defeated = completed
    ctx.gameplay_checks = (
        getattr(ctx, "gameplay_checks", set()) | set(gameplay) & ctx.server_locations
    )
    ctx.locations_checked.update(pending)
    if pending:
        Utils.async_start(
            ctx.send_msgs([{"cmd": "LocationChecks", "locations": sorted(pending)}]),
            name="SFARestorePendingChecks",
        )


GAMEPLAY_LOCATIONS = (
    "DIM: Defeat Boss Galdon",
    "CRF: Defeat Boss SharpClaw Race",
    "WC1: Defeat Boss RedEye King",
    "DR: Defeat Boss Drakor",
    "VFP: Insert Fire SpellStone 1",
    "OFP: Insert Water SpellStone 1",
    "VFP: Insert Fire SpellStone 2",
    "OFP: Insert Water SpellStone 2",
    *(f"KP: Release Spirit {number}" for number in range(2, 7)),
    "WC2: Test of Knowledge",
    "KP: Obtain Spirit 6",
)


def _gameplay_checks(ctx):
    return getattr(ctx, "gameplay_checks", set())


def _capture_gameplay_progress(ctx):
    state = getattr(ctx, "foxhollow_state", {})
    events = int(state.get("progress_events", 0))
    actual = _gameplay_checks(ctx).copy()
    for index, name in enumerate(GAMEPLAY_LOCATIONS):
        if events & 1 << index:
            actual.add(LOCATION_TABLE[name].id)
    for field, name in (
        ("boss_redeye", GAMEPLAY_LOCATIONS[2]),
        ("boss_drakor", GAMEPLAY_LOCATIONS[3]),
    ):
        if state.get(field):
            actual.add(LOCATION_TABLE[name].id)
    ctx.gameplay_checks = actual & ctx.server_locations
    ctx.locations_checked.update(ctx.gameplay_checks)


def _capture_native_events(ctx):
    _capture_gameplay_progress(ctx)
    if ctx.foxhollow_state.get("boss_andross"):
        ctx.andross_defeated = True
    _capture_native_pickups(ctx)
    _capture_native_trials(ctx)
    _capture_native_shop_checks(ctx)
    events = int(ctx.foxhollow_state.get("upgrade_events", 0))
    for index, name in enumerate(STAFF_PEDESTAL_LOCATIONS):
        location = LOCATION_TABLE[name]
        if events & 1 << index and location.id in ctx.server_locations:
            ctx.locations_checked.add(location.id)
    for flag, name in (
        ("boss_redeye", "WC1: Defeat Boss RedEye King"),
        ("boss_drakor", "DR: Defeat Boss Drakor"),
    ):
        location = LOCATION_TABLE[name]
        if ctx.foxhollow_state.get(flag) and location.id in ctx.server_locations:
            ctx.locations_checked.add(location.id)
    captured_locations = {LOCATION_TABLE[name].id for name in (*TRIAL_LOCATIONS, *PICKUP_LOCATIONS)}
    normal_locations = NORMAL_TABLES.values() if ctx.foxhollow_state.get("gameplay_ready") else ()
    for location in normal_locations:
        if (
            location.id in ctx.server_locations
            and location.id not in captured_locations
            and (SFALocationTags.ACTIVE_ZONE not in location.tags)
            and (SFALocationTags.RUNTIME not in location.tags)
            and location.is_checked()
        ):
            ctx.locations_checked.add(location.id)
    _persist_pending_checks(ctx)


def _sync_consumed_inventory_item(ctx, item):
    placed = USED_ITEM_BITS[item.name].get_bit()
    item.set_value(item.id in ctx.received_items_id and (not placed))


def _shop_masks(ctx):
    enabled = sum(
        (
            1 << index
            for index, location in enumerate(LOCATION_SHOP.values())
            if location.id in ctx.server_locations
        )
    )
    checked = sum(
        (
            1 << index
            for index, location in enumerate(LOCATION_SHOP.values())
            if location.id in ctx.checked_locations | ctx.locations_checked
        )
    )
    return (enabled, checked)


def _capture_native_shop_checks(ctx):
    if not getattr(ctx, "_shop_policy_ready", False):
        return
    events = int(getattr(ctx, "foxhollow_state", {}).get("shop_events", 0))
    for index, location in enumerate(LOCATION_SHOP.values()):
        if events & 1 << index and location.id in ctx.server_locations:
            ctx.locations_checked.add(location.id)


def _staff_checked_mask(ctx):
    checked = ctx.checked_locations | ctx.locations_checked
    return sum(
        (
            1 << index
            for index, name in enumerate(STAFF_PEDESTAL_LOCATIONS)
            if LOCATION_TABLE[name].id in checked
            or LOCATION_TABLE[name].id not in ctx.server_locations
        )
    )


async def runtime_staff_watcher(ctx):
    events = int(ctx.foxhollow_state.get("upgrade_events", 0))
    new_checks = []
    for index, name in enumerate(STAFF_PEDESTAL_LOCATIONS):
        location = LOCATION_TABLE[name]
        if (
            events & 1 << index
            and location.id in ctx.server_locations
            and (location.id not in ctx.checked_locations | ctx.locations_checked)
        ):
            ctx.locations_checked.add(location.id)
            new_checks.append(location.id)
    if new_checks:
        await ctx.send_msgs([{"cmd": "LocationChecks", "locations": new_checks}])


SPIRIT_RELEASE_LOCATIONS = {
    "Krazoa Spirit 2": "KP: Release Spirit 2",
    "Krazoa Spirit 3": "KP: Release Spirit 3",
    "Krazoa Spirit 4": "KP: Release Spirit 4",
    "Krazoa Spirit 5": "KP: Release Spirit 5",
    "Krazoa Spirit 6": "KP: Release Spirit 6",
}
RETAIL_HELD_SPIRIT_BITS = {
    "Krazoa Spirit 2": GameBit(1335),
    "Krazoa Spirit 3": GameBit(1338),
    "Krazoa Spirit 4": GameBit(1347),
    "Krazoa Spirit 5": GameBit(1344),
    "Krazoa Spirit 6": GameBit(1348),
}


def _sync_native_spirit_policy(ctx: SFAContext) -> None:
    if not fhb.enabled():
        return
    if getattr(ctx, "_fh_inventory_ready", False) and getattr(ctx, "_native_policy_ready", False):
        _sync_native_endgame_policy(ctx)
    owned_mask = int(getattr(ctx, "_fh_owned_spirits_mask", 0))
    released_mask = 0
    for n in range(2, 7):
        item = ITEM_INVENTORY[f"Krazoa Spirit {n}"]
        if item.id in ctx.received_items_id:
            owned_mask |= 1 << n
        release = LOCATION_ANY.get(f"KP: Release Spirit {n}")
        if release is not None and release.id in _gameplay_checks(ctx):
            released_mask |= 1 << n
    ctx._fh_owned_spirits_mask = owned_mask
    k5_test = LOCATION_ANY.get("WC2: Test of Knowledge")
    k5_ready = bool(k5_test and k5_test.id in _gameplay_checks(ctx))
    k6_ready = _goal_requirements_met(ctx, releasing_final_spirit=True)
    native_state = getattr(ctx, "foxhollow_state", {})
    current_map = fhb.current_map()
    current_act = int(native_state.get("map_act", -1))
    gameplay_ready = bool(native_state.get("gameplay_ready", False))
    state = (
        owned_mask,
        released_mask,
        int(k5_ready),
        int(k6_ready),
        current_map,
        current_act,
        gameplay_ready,
        tuple((GameBit(offset).get_bit() for offset in (1395, 1513, 1396, 1514))),
    )
    if getattr(ctx, "_fh_spirit_policy_state", None) == state:
        return
    ctx._fh_spirit_policy_state = state
    FOXHOLLOW_DEBUG_COMMANDS.put_nowait(
        f"sync_spirits {owned_mask} {released_mask} {int(k5_ready)} {int(k6_ready)}"
    )


def _sync_spirit_inventory(ctx: SFAContext, item: SFAItemData) -> None:
    if fhb.enabled():
        _sync_native_spirit_policy(ctx)
        return
    owned = item.id in ctx.received_items_id
    release_name = SPIRIT_RELEASE_LOCATIONS.get(item.name)
    released = (
        release_name is not None
        and LOCATION_ANY[release_name].id in ctx.checked_locations | ctx.locations_checked
    )
    carried = owned and (not released)
    if item.name == "Krazoa Spirit 6":
        obtain6 = LOCATION_ANY.get("KP: Obtain Spirit 6")
        obtained6 = (
            obtain6 is not None and obtain6.id in ctx.checked_locations | ctx.locations_checked
        )
        if not obtained6:
            if fhb.current_map() == KRAZOA_PALACE_ID:
                return
            carried = False
    if item.name == "Krazoa Spirit 5":
        k5_test = LOCATION_ANY.get("WC2: Test of Knowledge")
        k5_obtained = (
            k5_test is not None and k5_test.id in ctx.checked_locations | ctx.locations_checked
        )
        if not k5_obtained:
            carried = False
    if item.name == "Krazoa Spirit 6":
        obtain6 = LOCATION_ANY.get("KP: Obtain Spirit 6")
        obtained6 = (
            obtain6 is not None and obtain6.id in ctx.checked_locations | ctx.locations_checked
        )
        if not obtained6 and fhb.current_map() != KRAZOA_PALACE_ID:
            carried = False
    item.set_value(carried)
    retail_bit = RETAIL_HELD_SPIRIT_BITS.get(item.name)
    if retail_bit is not None and retail_bit.offset != item.game_bit.offset:
        retail_bit.set_bit(carried)


def _should_defer_spirit_injection(ctx: SFAContext, item: SFAItemData | None) -> bool:
    if item is None:
        return False
    shrine_tests = {
        "Krazoa Spirit 2": (COMBAT_SHRINE_ID, "MMP: Test of Combat"),
        "Krazoa Spirit 3": (FEAR_SHRINE_ID, "LFV: Test of Fear"),
        "Krazoa Spirit 4": (STRENGTH_SHRINE_ID, "SHW: Test of Strength"),
        "Krazoa Spirit 5": (KNOWLEDGE_SHRINE_ID, "WC2: Test of Knowledge"),
    }
    entry = shrine_tests.get(item.name)
    if entry is None:
        return False
    shrine_map, location_name = entry
    return (
        fhb.current_map() == shrine_map
        and LOCATION_ANY[location_name].id not in ctx.checked_locations
    )


def _sync_item_unless_test_active(ctx: SFAContext, item: SFAItemData) -> None:
    if not _should_defer_spirit_injection(ctx, item):
        _sync_spirit_inventory(ctx, item)


SPELLSTONE_PLACED_BITS = {
    "Fire SpellStone 1": GameBit(1395),
    "Water SpellStone 1": GameBit(1513),
    "Fire SpellStone 2": GameBit(1396),
    "Water SpellStone 2": GameBit(1514),
}


def _sync_spellstone_inventory(ctx: SFAContext, item: SFAItemData) -> None:
    placed_bit = SPELLSTONE_PLACED_BITS[item.name]
    owned = item.id in ctx.received_items_id
    placed = placed_bit.get_bit()
    debug_force = item.name == "Water SpellStone 2" and getattr(ctx, "_dev45_force_water2", False)
    if debug_force and placed:
        ctx._dev45_force_water2 = False
        debug_force = False
    should_carry = (owned or debug_force) and (not placed)
    if item.get_value() != should_carry:
        logger.info(
            "SpellStone sync: %s owned=%s placed=%s carried %s -> %s",
            item.name,
            owned,
            placed,
            item.get_value(),
            should_carry,
        )
    item.set_value(should_carry)


def _is_spellstone(item: SFAItemData | None) -> bool:
    return item is not None and item.name in SPELLSTONE_PLACED_BITS


def _sync_cape_claw_gold_bars(ctx: SFAContext) -> None:
    item = ITEM_INVENTORY["Gold Bars"]
    owned = min(ctx.received_items_id.count(item.id), item.max_count)
    if owned == 0:
        return
    used = CC_GOLD_BARS_USED.get_value()
    held = max(0, owned - used)
    if CC_GOLD_BARS_HELD.get_value() != held:
        logger.info(
            "Cape Claw AP Gold Bar sync: AP owned=%s retail used=%s; held -> %s",
            owned,
            used,
            held,
        )
    CC_GOLD_BARS_HELD.set_value(held)


def _sync_scarab_bag_inventory(ctx: SFAContext) -> None:
    bag = ITEM_INVENTORY["Scarab Bag (Progressive)"]
    count = ctx.received_items_id.count(bag.id)
    if getattr(ctx, "k2_warpstone_bag_armed", False):
        bag.progressive_data[0].set_bit(count > 0)
        bag.progressive_data[2].set_bit(count > 2)
        return
    bag.set_value(count)


def sync_player_state(ctx: SFAContext):
    give_item_in_game(ctx, FILLER_ITEMS["Fuel Cell"])
    give_item_in_game(ctx, ITEM_INVENTORY["SHW Alpine Root"])
    _sync_scarab_bag_inventory(ctx)
    give_item_in_game(ctx, USEFUL_ITEMS["HP Upgrade"])
    give_item_in_game(ctx, ITEM_INVENTORY["White GrubTub"])
    give_item_in_game(ctx, ITEM_INVENTORY["Gate Key"])
    give_item_in_game(ctx, ITEM_INVENTORY["Entrance Bridge Cog"])
    give_item_in_game(ctx, ITEM_INVENTORY["DIM Alpine Root"])
    give_item_in_game(ctx, ITEM_TRICKY["Tricky (Progressive)"])
    _sync_item_unless_test_active(ctx, ITEM_INVENTORY["Krazoa Spirit 2"])
    _sync_item_unless_test_active(ctx, ITEM_INVENTORY["Krazoa Spirit 3"])
    _sync_cape_claw_gold_bars(ctx)
    give_item_in_game(ctx, ITEM_INVENTORY["CRF Power Key"])
    give_item_in_game(ctx, ITEM_INVENTORY["CRF Light Gem (Progressive)"])
    give_item_in_game(ctx, ITEM_INVENTORY["CloudRunner Flute"])
    give_item_in_game(ctx, ITEM_INVENTORY["Fire Gem"])
    _sync_spellstone_inventory(ctx, ITEM_INVENTORY["Fire SpellStone 1"])
    _sync_spellstone_inventory(ctx, ITEM_INVENTORY["Water SpellStone 1"])
    _sync_spellstone_inventory(ctx, ITEM_INVENTORY["Fire SpellStone 2"])
    _sync_spellstone_inventory(ctx, ITEM_INVENTORY["Water SpellStone 2"])
    _sync_item_unless_test_active(ctx, ITEM_INVENTORY["Krazoa Spirit 4"])
    _sync_item_unless_test_active(ctx, ITEM_INVENTORY["Krazoa Spirit 5"])
    _sync_spirit_inventory(ctx, ITEM_INVENTORY["Krazoa Spirit 6"])
    _sync_native_spirit_policy(ctx)
    give_item_in_game(ctx, ITEM_INVENTORY["SnowHorn Artifact"])
    give_item_in_game(ctx, ITEM_INVENTORY["Sun Stone"])
    give_item_in_game(ctx, ITEM_INVENTORY["Moon Stone"])


def _reconcile_ap_inventory(ctx: SFAContext) -> None:
    owned_ids = ctx.received_items_id
    holder = ITEM_INVENTORY.get("BafomDad Holder") or ALL_ITEMS_TABLE["BafomDad Holder"]
    capacity = 10 if holder.id in owned_ids else 1
    if fhb.player[10] != capacity:
        fhb.player[10] = capacity
        fhb.player_writes.append((10, bytes([capacity]).hex()))
    seen = set()
    for item in ALL_ITEMS_TABLE.values():
        if item.id == 0 or item.id in seen:
            continue
        seen.add(item.id)
        if isinstance(item, SFAResourceItemData):
            continue
        if item.name == "MP Upgrade":
            target = item.start_amount + item.count_increment * min(
                owned_ids.count(item.id), item.max_count
            )
            if int.from_bytes(fhb.player[6:8], "big") != target:
                fhb.player[6:8] = target.to_bytes(2, "big")
                fhb.player_writes.append((6, target.to_bytes(2, "big").hex()))
            continue
        if item.name in USED_ITEM_BITS:
            _sync_consumed_inventory_item(ctx, item)
            continue
        if _is_spellstone(item):
            _sync_spellstone_inventory(ctx, item)
            continue
        if SFAItemTags.SPIRIT in item.tags:
            _sync_spirit_inventory(ctx, item)
            continue
        if item.name == "Gold Bars":
            _sync_cape_claw_gold_bars(ctx)
            continue
        if item.name == "LightFoot Village Gate":
            if ctx.options["lightfoot_entrance"] == "always_open":
                item.set_value(True)
                continue
            if ctx.options["lightfoot_entrance"] == "vanilla" and item.id not in owned_ids:
                continue
        if item.post_hook is not None and fhb.enabled():
            continue
        if isinstance(item, SFAProgressiveItemData):
            if item.name == "Scarab Bag (Progressive)":
                _sync_scarab_bag_inventory(ctx)
            else:
                item.set_value(owned_ids.count(item.id))
            continue
        if getattr(getattr(item, "game_bit", None), "address", 0) == 0:
            logger.debug("reconciliation skipped placeholder item %s", item.name)
            continue
        if isinstance(item, (SFAProgressiveItemData, SFACountItemData, SFAQuestItemData)):
            item.set_value(owned_ids.count(item.id))
        elif isinstance(item, SFAPlanetItemData):
            owned = item.id in owned_ids
            item.game_bit.set_bit(owned)
            if getattr(item.gate_bit, "address", 0) != 0:
                item.gate_bit.set_bit(owned)
        else:
            item.set_value(item.id in owned_ids)


async def sync_full_player_state(ctx: SFAContext):
    logger.debug("Syncing full player state")
    if fhb.enabled():
        _reconcile_ap_inventory(ctx)
    received_items = ctx.items_received
    for _, item in enumerate(received_items):
        item_data = SFAItemData.get_by_id(item.item)
        if item_data is None:
            continue
        if _should_defer_spirit_injection(ctx, item_data):
            continue
        if _is_spellstone(item_data):
            _sync_spellstone_inventory(ctx, item_data)
            continue
        if item_data is not None and SFAItemTags.SPIRIT in item_data.tags:
            _sync_spirit_inventory(ctx, item_data)
            continue
        if item_data is not None and item_data.name == "Gold Bars":
            _sync_cape_claw_gold_bars(ctx)
            continue
        if (
            fhb.enabled()
            and item_data is not None
            and (
                item_data.name
                in (
                    "MP Upgrade",
                    "Magic Refill",
                    "Health Refill",
                    "10 Scarabs",
                    "20 Scarabs",
                    "50 Scarabs",
                )
            )
        ):
            continue
        while not give_item_in_game(ctx, item_data):
            await asyncio.sleep(0.01)
    sync_player_state(ctx)


async def _wait_cutscene_end():
    seq = fhb.current_seq()
    while seq != 0:
        seq = fhb.current_seq()
        await asyncio.sleep(0.1)


INTRO_BAFOMDAD_LOCATION = "KP: Krystal Intro Bafomdad Below"


INTRO_LOCATIONS = (INTRO_BAFOMDAD_LOCATION, "Intro: Scales galleon gold key below deck")


def intro_check_mask(ctx):
    return sum(1 << i for i, name in enumerate(INTRO_LOCATIONS)
               if LOCATION_TABLE[name].id in ctx.server_locations)


async def intro_location_watcher(ctx):
    state = getattr(ctx, "foxhollow_state", {})
    if (
        state.get("ui") != 1
        or not state.get("player_ready")
        or state.get("map_loaded", 0) <= 0
        or state.get("character") not in (0, 1)
    ):
        return
    checked = []
    for name in INTRO_LOCATIONS:
        location = LOCATION_TABLE[name]
        if (location.id in ctx.server_locations
                and location.id not in ctx.locations_checked
                and location.id not in ctx.checked_locations
                and location.is_checked()):
            ctx.locations_checked.add(location.id)
            checked.append(location.id)
    if checked:
        _persist_pending_checks(ctx)
        await ctx.send_msgs([{"cmd": "LocationChecks", "locations": checked}])


async def locations_watcher(ctx):

    def _check_location_flag(ctx: SFAContext, location: SFALocationData) -> bool:
        if location.id not in ctx.server_locations or location.id in ctx.locations_checked:
            return False
        if fhb.enabled() and location.id in {
            LOCATION_TABLE[name].id for name in (*TRIAL_LOCATIONS, *PICKUP_LOCATIONS)
        }:
            return False
        if location.is_checked():
            ctx.locations_checked.add(location.id)
            return True
        return False

    for location_data in NORMAL_TABLES.values():
        if (
            SFALocationTags.ACTIVE_ZONE not in location_data.tags
            and SFALocationTags.RUNTIME not in location_data.tags
        ):
            _check_location_flag(ctx, location_data)
    portal_loc = LOCATION_TABLE["TTH: Portal Device Upgrade"]
    if (
        not fhb.enabled()
        and portal_loc.id in ctx.server_locations
        and (portal_loc.id not in ctx.locations_checked)
        and GameBit(1794, T2_ADDRESS).get_bit()
    ):
        ctx.locations_checked.add(portal_loc.id)
        logger.info(
            "detected retail GameBit 0x05BD (T2+0x0702); sent TTH: Portal Device Upgrade as an AP check."
        )
    _sync_scarab_bag_inventory(ctx)
    k2_bag_loc = LOCATION_TABLE["TTH: WarpStone 100 Scarab Bag"]
    if (
        getattr(ctx, "k2_warpstone_bag_armed", False)
        and k2_bag_loc.id in ctx.server_locations
        and (k2_bag_loc.id not in ctx.locations_checked)
        and GameBit(860, T2_ADDRESS).get_bit()
    ):
        ctx.locations_checked.add(k2_bag_loc.id)
        ctx.k2_warpstone_bag_armed = False
        _sync_scarab_bag_inventory(ctx)
        logger.info(
            "detected vanilla K2 WarpStone 100-Scarab Bag reward (retail 0x091A / T2+0x035C); sent TTH: WarpStone 100 Scarab Bag as an AP check."
        )
    map_value = fhb.current_map()
    if map_value == CAPE_CLAW_ID and fhb.current_seq() == 0:
        _sync_cape_claw_gold_bars(ctx)
    if not fhb.enabled() and map_value == MAGIC_CAVE_ID and (ctx.stored_map == MAGIC_CAVE_ID):
        for loc_data in LOCATION_UPGRADE.values():
            _check_location_flag(ctx, loc_data)
    if fhb.enabled():
        _capture_native_shop_checks(ctx)
    elif map_value == SHOP_ID and ctx.stored_map == SHOP_ID:
        for loc_data in LOCATION_SHOP.values():
            _check_location_flag(ctx, loc_data)
    if fhb.enabled():
        _capture_native_pickups(ctx)
        _capture_native_trials(ctx)
    if not fhb.enabled() and ctx.stored_map == COMBAT_SHRINE_ID:
        _check_location_flag(ctx, LOCATION_ANY["MMP: Test of Combat"])
    if not fhb.enabled() and ctx.stored_map == FEAR_SHRINE_ID:
        _check_location_flag(ctx, LOCATION_ANY["LFV: Test of Fear"])
    if not fhb.enabled() and ctx.stored_map == STRENGTH_SHRINE_ID:
        _check_location_flag(ctx, LOCATION_ANY["SHW: Test of Strength"])
    if not fhb.enabled() and ctx.stored_map == KNOWLEDGE_SHRINE_ID:
        _check_location_flag(ctx, LOCATION_ANY["WC2: Test of Knowledge"])
    if not fhb.enabled() and "DIM_SHACKLE_CHEST" in ctx.hooks.list_active_zones:
        _check_location_flag(ctx, LOCATION_ANY["DIM: Shackle Key Chest"])
    if not fhb.enabled() and "DIM_SILVER_KEY" in ctx.hooks.list_active_zones:
        _check_location_flag(ctx, LOCATION_ANY["DIM: Silver Key Chest"])
    if not fhb.enabled() and "DIM_GOLD_KEY" in ctx.hooks.list_active_zones:
        _check_location_flag(ctx, LOCATION_ANY["DIM: Gold Key Chest"])
    locations_checked = ctx.locations_checked.difference(ctx.checked_locations)
    if locations_checked:
        _persist_pending_checks(ctx)
        await _wait_cutscene_end()
        sync_player_state(ctx)
        await ctx.send_msgs([{"cmd": "LocationChecks", "locations": locations_checked}])


async def give_items(ctx: SFAContext):
    expected_idx = ctx.expected_idx
    received_items = ctx.items_received
    if len(received_items) <= expected_idx:
        ctx.syncing = False
        return
    for idx, item in enumerate(received_items[expected_idx:], expected_idx):
        logger.debug(f"Received item: {item}")
        ctx.received_items_id.append(item.item)
        item_data = SFAItemData.get_by_id(item.item)
        if item_data is None:
            logger.warning("Ignoring unknown SFA item ID %s", item.item)
            ctx.expected_idx = idx + 1
            continue
        if item_data is not None and SFAItemTags.SPIRIT in item_data.tags:
            for _spirit_n in range(2, 7):
                if item_data.name == f"Krazoa Spirit {_spirit_n}":
                    ctx._fh_owned_spirits_mask = (
                        int(getattr(ctx, "_fh_owned_spirits_mask", 0)) | 1 << _spirit_n
                    )
                    ctx._fh_spirit_policy_state = None
                    break
        logger.info(
            "AP receive: id=%s name=%s location=%s player=%s",
            item.item,
            item_data.name if item_data is not None else "<unknown>",
            item.location,
            item.player,
        )
        if item_data is not None and item_data.name == "MP Upgrade":
            fhb.queue_player_action("add_max_magic", 25)
        elif item_data is not None and item_data.name == "Magic Refill":
            fhb.queue_player_action("add_magic", item_data.increment_amount)
        elif item_data is not None and item_data.name == "Health Refill":
            fhb.queue_player_action("add_health", item_data.increment_amount)
        elif _should_defer_spirit_injection(ctx, item_data):
            logger.info(f"Deferring {item_data.name} injection until leaving its Krazoa test map.")
        elif item_data is not None and SFAItemTags.SPIRIT in item_data.tags:
            _sync_spirit_inventory(ctx, item_data)
        else:
            if item_data is not None and item_data.name == "Gold Bars":
                _sync_cape_claw_gold_bars(ctx)
            else:
                while not give_item_in_game(ctx, item_data):
                    await asyncio.sleep(0.01)
            if item_data is not None and item_data.name == "Portal Device":
                GameBit(1806, T2_ADDRESS).set_bit(False)
                logger.info(
                    "received AP Portal Device; cleared retail PortalSpell_Disabled (0x0960)."
                )
        await _foxhollow_flush_gamebit_writes(ctx)
        ctx.expected_idx = idx + 1


async def force_gameflags(ctx: SFAContext) -> None:
    if ctx.syncing:
        return
    for item in CONSTANT_FLAGS:
        set_flag_bit(item.address, item.offset, item.state)
    if ctx.stored_map == ICE_MOUNTAIN_BOTTOM_ID:
        tricky_item = SFAItemData.get_by_name("Tricky (Progressive)")
        tricky_commands_flag = tricky_item.progressive_data[0]
        tricky_commands_flag.set_bit(tricky_item.id in ctx.received_items_id)
    if DINO_CAVE.get_bit():
        dino_horn = SFAItemData.get_by_name("Dinosaur Horn")
        dino_horn.set_value(dino_horn.id in ctx.received_items_id)
    if ctx.options["infinite_tricky_food"]:
        TRICKY_FOOD_COUNT.set_value(TRICKY_FOOD_COUNT.max_value)
    for item in ITEM_INVENTORY.values():
        if isinstance(item, SFALockedConsumableItemData):
            plant_value = 1
            if ctx.options["infinite_consumables"]:
                plant_value = -1
            if ctx.options["plant_shuffle"] and SFAItemTags.SEED in item.tags:
                if item.id not in ctx.received_items_id:
                    plant_value = 0
            item.set_value(plant_value)


def apply_intro_speedups(ctx: SFAContext) -> None:
    state = getattr(ctx, "foxhollow_state", {})
    if (
        state.get("character") != 0
        or not state.get("player_ready")
        or state.get("map_loaded", 0) <= 0
        or (state.get("ui") != 1)
        or (state.get("runtime_map", -1) in (-1, MAIN_MENU_ID))
    ):
        return
    set_on_or_bytes(SKIP_TUTO_ADDRESS, SKIP_TUTO_VALUE, 2)
    for flag in (*INTRO_OPENED_FLAGS, *CUTSCENE_SKIP_FLAGS):
        flag.set_bit(flag.state)
    map_id = state["runtime_map"]
    if (
        map_id == KRAZOA_PALACE_ID
        and state.get("map_act") == 1
        and (not KRAZOA_SPIRIT_1_DEPOSITED.get_bit())
    ):
        KRAZOA_SPIRIT_1.set_bit(True)


async def set_starting_flags(ctx: SFAContext) -> None:
    logger.debug("Set starting flags")
    sync_shop_maps(ctx)
    set_on_or_bytes(SKIP_TUTO_ADDRESS, SKIP_TUTO_VALUE, 2)
    for item in STARTING_FLAGS:
        item.set_bit(item.state)
    await sync_full_player_state(ctx)


def _prepare_cape_claw_waterfall_state(ctx: SFAContext, map_value: int) -> None:
    if map_value in (CAPE_CLAW_ID, MAIN_MENU_ID):
        return
    desired_act = 2
    current_act = CC_ACT_GAMEBIT.get_value()
    if current_act == desired_act:
        return
    CC_ACT_GAMEBIT.set_value(desired_act)
    logger.info("Cape Claw: prepared act 2 for the next visit.")


def _arm_k2_warpstone_scarab_bag_reward(ctx: SFAContext, entered_map: int) -> None:
    if entered_map != THORNTAIL_HOLLOW_ID:
        return
    release = LOCATION_ANY["KP: Release Spirit 2"]
    reward = LOCATION_TABLE["TTH: WarpStone 100 Scarab Bag"]
    checked = ctx.checked_locations | ctx.locations_checked
    if release.id not in checked or reward.id in checked:
        return
    if reward.id not in ctx.server_locations:
        return
    ctx.k2_warpstone_bag_armed = True
    GameBit(860, T2_ADDRESS).set_bit(False)
    logger.info(
        "Krazoa Spirit 2 released: armed vanilla WarpStone 100-Scarab Bag reward check (retail 0x091A / T2+0x035C)."
    )


def _tth_special_act_lifecycle_pending(ctx: SFAContext) -> str | None:
    checked = ctx.checked_locations | ctx.locations_checked
    k2_release = LOCATION_ANY["KP: Release Spirit 2"]
    k2_reward = LOCATION_TABLE["TTH: WarpStone 100 Scarab Bag"]
    if (
        k2_reward.id in ctx.server_locations
        and k2_release.id in checked
        and (k2_reward.id not in checked)
    ):
        return "K2 WarpStone 100-Scarab Bag reward"
    return None


def _safeguard_thorntail_hollow_act(ctx: SFAContext, entered_map: int) -> None:
    if entered_map != THORNTAIL_HOLLOW_ID:
        return
    lifecycle = _tth_special_act_lifecycle_pending(ctx)
    if lifecycle is not None:
        logger.info("TTH act safeguard: allowing vanilla act for %s.", lifecycle)
        return
    before = read_value_bytes(T2_ADDRESS, THORNTAIL_HOLLOW_ACT_OFFSET, value_size=4)
    if before != 2:
        set_value_bytes(T2_ADDRESS, THORNTAIL_HOLLOW_ACT_OFFSET, 2, value_size=4)
        logger.info("TTH act safeguard: stored act %s -> 2 on map entry.", before)


async def native_map_watcher(ctx: SFAContext) -> None:
    map_value = fhb.current_map()
    if map_value < 0:
        return
    if getattr(ctx, "k2_warpstone_bag_armed", False) and map_value != THORNTAIL_HOLLOW_ID:
        ctx.k2_warpstone_bag_armed = False
        _sync_scarab_bag_inventory(ctx)
    _prepare_cape_claw_waterfall_state(ctx, map_value)
    if ctx.stored_map != map_value:
        previous = ctx.stored_map
        if previous == MAIN_MENU_ID:
            await set_starting_flags(ctx)
        if (
            map_value == THORNTAIL_HOLLOW_ID
            and previous in (WORLD_MAP_ID, KRAZOA_PALACE_ID)
            and (_tth_special_act_lifecycle_pending(ctx) is None)
            and (ctx.foxhollow_state.get("map_act", 2) != 2)
        ):
            FOXHOLLOW_DEBUG_COMMANDS.put_nowait("refresh_groups 7 2")
        _arm_k2_warpstone_scarab_bag_reward(ctx, map_value)
        if previous != MAGIC_CAVE_ID:
            _safeguard_thorntail_hollow_act(ctx, map_value)
        await ctx.hooks.run_map_transition(map_value, previous)
        ctx.stored_map = map_value
        logger.info("Foxhollow map transition %02X -> %02X", previous, map_value)
    if fhb.current_seq() == 0:
        pos = fhb.position
        if pos.get("ok") and pos.get("map") == map_value:
            await ctx.hooks.update_player_coord_transitions(pos["x"], pos["y"], pos["z"], map_value)
    if map_value == DARKICE_TOP_ID:
        groups = DIM_OBJGROUP_VALUE.get_value()
        if groups != ctx.stored_dim_objgroup:
            await ctx.hooks.run_zone_transition(groups, ctx.stored_dim_objgroup, map_value)
            ctx.stored_dim_objgroup = groups


async def runtime_boss_watcher(ctx: SFAContext) -> None:
    previous_checks = ctx.checked_locations | ctx.locations_checked
    _capture_gameplay_progress(ctx)
    map_value = fhb.runtime_map()
    if map_value == REDEYE_BOSS_ID:
        ctx.redeye_boss_entered = True
    native = getattr(ctx, "foxhollow_state", {})
    new_checks = list(_gameplay_checks(ctx) - previous_checks)
    for field, name in (
        ("boss_redeye", "WC1: Defeat Boss RedEye King"),
        ("boss_drakor", "DR: Defeat Boss Drakor"),
    ):
        if native.get(field):
            location = LOCATION_ANY[name]
            if location.id in ctx.server_locations:
                if location.id not in ctx.checked_locations | ctx.locations_checked:
                    new_checks.append(location.id)
                ctx.locations_checked.add(location.id)
    if native.get("boss_andross"):
        ctx.andross_defeated = True
    if new_checks:
        await ctx.send_msgs([{"cmd": "LocationChecks", "locations": new_checks}])


def _goal_requirements_met(
    ctx: SFAContext, opening_endgame: bool = False, releasing_final_spirit: bool = False
) -> bool:
    options = getattr(ctx, "options", None)
    if not options or not {"required_spellstones", "required_spirits"}.issubset(options):
        return False
    spellstone_mode, spirit_mode = resolve_goal_modes(ctx.options)
    if spellstone_mode == "collect":
        spellstone_count = sum(
            (
                1
                for item_id in set(ctx.received_items_id)
                if (item_data := SFAItemData.get_by_id(item_id)) is not None
                and SFAItemTags.SPELLSTONE in item_data.tags
            )
        )
        spellstone_condition = spellstone_count >= ctx.options["required_spellstones"]
    else:
        spellstone_count = sum(
            (
                1
                for location_id in _gameplay_checks(ctx)
                if (location_data := SFALocationData.get_by_id(location_id)) is not None
                and SFALocationTags.SPELLSTONE in location_data.tags
            )
        )
        spellstone_condition = spellstone_count >= ctx.options["required_spellstones"]
    if spirit_mode == "collect":
        spirit_count = sum(
            (
                1
                for item_id in set(ctx.received_items_id)
                if (item_data := SFAItemData.get_by_id(item_id)) is not None
                and SFAItemTags.SPIRIT in item_data.tags
            )
        )
        spirit_condition = spirit_count >= ctx.options["required_spirits"]
    else:
        releases = {
            LOCATION_ANY[name].id
            for spirit, name in SPIRIT_RELEASE_LOCATIONS.items()
            if (not opening_endgame or int(spirit.rsplit(" ", 1)[1]) <= 5)
            and (not releasing_final_spirit or int(spirit.rsplit(" ", 1)[1]) <= 5)
        }
        spirit_count = sum(
            (
                1
                for location_id in _gameplay_checks(ctx)
                if (location_data := SFALocationData.get_by_id(location_id)) is not None
                and location_id in releases
            )
        )
        required = ctx.options["required_spirits"]
        if opening_endgame:
            required = max(0, required - 1)
        elif releasing_final_spirit:
            required = max(0, required - 1)
        spirit_condition = spirit_count >= required
    owned_endgame_spirits = ITEM_INVENTORY["Krazoa Spirit 6"].id in ctx.received_items_id
    return (
        spellstone_condition
        and spirit_condition
        and (not (opening_endgame or releasing_final_spirit) or owned_endgame_spirits)
    )


def _check_victory(ctx: SFAContext) -> bool:
    return ctx.andross_defeated and _goal_requirements_met(ctx)


def _sync_native_endgame_policy(ctx: SFAContext) -> None:
    ready = _goal_requirements_met(ctx, releasing_final_spirit=True)
    if getattr(ctx, "_fh_endgame_policy", None) != ready:
        ctx._fh_endgame_policy = ready
        FOXHOLLOW_DEBUG_COMMANDS.put_nowait(f"sync_endgame {int(ready)}")


def _record_received_items_without_effects(ctx: SFAContext) -> None:
    received_items = ctx.items_received
    initial_backlog = not getattr(ctx, "_fh_initial_backlog_recorded", False)
    deferred = getattr(ctx, "_fh_deferred_player_actions", [])
    for idx, item in enumerate(received_items[ctx.expected_idx :], ctx.expected_idx):
        ctx.received_items_id.append(item.item)
        data = SFAItemData.get_by_id(item.item)
        logger.info(
            "queued until save load: id=%s name=%s",
            item.item,
            data.name if data else "<unknown>",
        )
        if not initial_backlog and data is not None:
            if data.name == "Magic Refill":
                deferred.append(("add_magic", data.increment_amount))
            elif data.name == "Health Refill":
                deferred.append(("add_health", data.increment_amount))
        ctx.expected_idx = idx + 1
    ctx._fh_deferred_player_actions = deferred
    ctx._fh_initial_backlog_recorded = True


async def game_watcher(ctx: SFAContext):
    while not ctx.exit_event.is_set():
        try:
            if not fhb.enabled() or ctx.slot is None:
                await asyncio.sleep(1)
                continue
            if not getattr(ctx, "_fh_inventory_ready", False):
                await asyncio.sleep(0.1)
                continue
            if not getattr(ctx, "_native_policy_ready", False):
                await asyncio.sleep(0.1)
                continue
            await runtime_boss_watcher(ctx)
            await runtime_staff_watcher(ctx)
            await intro_location_watcher(ctx)
            if _check_victory(ctx) and (not ctx.finished_game):
                await ctx.send_msgs([{"cmd": "StatusUpdate", "status": ClientStatus.CLIENT_GOAL}])
                ctx.finished_game = True
            gameplay_ready = bool(getattr(ctx, "foxhollow_state", {}).get("gameplay_ready", False))
            if not gameplay_ready:
                apply_intro_speedups(ctx)
                _record_received_items_without_effects(ctx)
                ctx._fh_was_gameplay_ready = False
                await asyncio.sleep(0.1)
                continue
            if not getattr(ctx, "_fh_was_gameplay_ready", False):
                ctx._fh_was_gameplay_ready = True
                ctx._fh_spirit_policy_state = None
                for action, amount in getattr(ctx, "_fh_deferred_player_actions", []):
                    fhb.queue_player_action(action, amount)
                ctx._fh_deferred_player_actions = []
                await sync_full_player_state(ctx)
            await force_gameflags(ctx)
            await native_map_watcher(ctx)
            await locations_watcher(ctx)
            _reconcile_ap_inventory(ctx)
            await give_items(ctx)
            if _check_victory(ctx) and (not ctx.finished_game):
                await ctx.send_msgs([{"cmd": "StatusUpdate", "status": ClientStatus.CLIENT_GOAL}])
                ctx.finished_game = True
            await asyncio.sleep(0.1)
        except Exception:
            logger.error(
                "SFA game watcher failed while the game backend remains connected.\n%s",
                traceback.format_exc(),
            )
            await asyncio.sleep(1.0)


async def _flush_native_player_writes(ctx, reader, writer) -> None:
    fields = {(1, 1): "max_hp", (6, 2): "max_magic", (9, 1): "cur_baf", (10, 1): "max_baf"}
    while fhb.player_writes and getattr(ctx, "foxhollow_state", {}).get("gameplay_ready", False):
        pending = fhb.player_writes[0]
        off, hexdata = pending
        data = bytes.fromhex(hexdata)
        field = fields.get((off, len(data)))
        if field is None:
            if off not in (0, 4):
                logger.warning("Refused untyped player write offset=0x%X data=%s", off, hexdata)
            fhb.player_writes.popleft()
            continue
        value = int.from_bytes(data, "big")
        writer.write(f"set_player_stat {field} {value}\n".encode())
        await writer.drain()
        raw = await asyncio.wait_for(reader.readline(), 3.0)
        if not raw:
            raise ConnectionError("Foxhollow bridge disconnected during typed player-state write")
        ack = json.loads(raw)
        if (
            ack.get("type") != "set_player_stat"
            or ack.get("field") != field
            or ack.get("value") != value
        ):
            raise ConnectionError("Unexpected native player-state acknowledgement")
        if ack.get("ok") is not True:
            if ack.get("deferred") is True:
                return
            raise ConnectionError(f"Native player write rejected: {field}")
        if fhb.player_writes and fhb.player_writes[0] == pending:
            fhb.player_writes.popleft()


async def foxhollow_sync_task(ctx: SFAContext) -> None:
    logger.info("Starting Foxhollow connector on %s:%s.", FOXHOLLOW_HOST, FOXHOLLOW_PORT)
    while not ctx.exit_event.is_set():
        writer = None
        try:
            reader, writer = await asyncio.open_connection(FOXHOLLOW_HOST, FOXHOLLOW_PORT)
            overlay_form_state = None
            raw = await asyncio.wait_for(reader.readline(), 3.0)
            ready = json.loads(raw.decode("utf-8")) if raw else {}
            if ready.get("type") != "ready":
                raise ConnectionError(f"Unexpected Foxhollow handshake: {ready!r}")
            ctx.foxhollow_version = str(ready.get("version", "unknown"))
            if tuple((int(part) for part in ctx.foxhollow_version.split(".")[:3])) < (0, 0, 163):
                raise ConnectionError(
                    "This client requires native mod 0.0.163 or newer for the reorganised item and location IDs"
                )
            if ready.get("id_layout_version") != ID_LAYOUT_VERSION:
                raise ConnectionError("Native mod and client ID layouts do not match")
            ctx._fh_endgame_policy = None
            ctx._extension_bridge_seen = None
            ctx.foxhollow_status = FOXHOLLOW_CONNECTED_STATUS
            ctx._fh_spirit_policy_state = None
            ctx._native_policy_ready = False
            ctx._shop_policy_ready = False
            fhb.enable(True)
            logger.info(
                "Connected to Foxhollow native bridge v%s; enabling native GameBit/player-state backend.",
                ctx.foxhollow_version,
            )
            ctx._appearance_sent = {}
            writer.write(b"capabilities\n")
            await writer.drain()
            cap_raw = await asyncio.wait_for(reader.readline(), 3.0)
            if not cap_raw:
                raise ConnectionError("Bridge disconnected during capabilities read")
            cap = json.loads(cap_raw)
            ctx._mp_hud_icon = cap.get("mp_hud_icon") is True
            required = (
                "chat_overlay",
                "item_appearance",
                "inventory_policy",
                "staff_inventory",
                "trial_events",
                "upgrade_events",
                "field_write",
                "live_position",
                "boss_events",
                "routing",
                "save_state",
                "player_object",
                "cur_magic",
                "max_magic",
                "add_magic",
                "add_max_magic",
                "cur_health",
                "max_health",
                "add_health",
                "map_act",
                "obj_groups",
            )
            missing = [name for name in required if cap.get(name) is not True]
            if type(cap.get("pickup_count")) is not int or cap["pickup_count"] < len(
                PICKUP_LOCATIONS
            ):
                missing.append("pickup_count")
            if cap.get("type") != "capabilities" or missing:
                raise ConnectionError(
                    f"Native bridge lacks required capabilities: {', '.join(missing)}"
                )
            if any(location.id in ctx.server_locations for location in LOCATION_SHOP.values()
                   if SFALocationTags.FOOD_SHOP in location.tags) and cap.get("shop_count", 0) < 26:
                raise ConnectionError("Food-room checks require native mod 0.0.160 or newer")
            logger.debug("Foxhollow game APIs: %s", cap)
            if ctx.awaiting_rom:
                await ctx.server_auth()
            while not ctx.exit_event.is_set():
                if getattr(ctx, "_id_layout_rejected", False):
                    writer.write(b"sync_routing 0\n")
                    await writer.drain()
                    await asyncio.wait_for(reader.readline(), 3.0)
                    await asyncio.sleep(1)
                    continue
                while not FOXHOLLOW_DEBUG_COMMANDS.empty():
                    cmd = await FOXHOLLOW_DEBUG_COMMANDS.get()
                    writer.write((cmd + "\n").encode("utf-8"))
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if raw:
                        reply = json.loads(raw.decode("utf-8"))
                        if reply.get("type") == "get_act":
                            if reply.get("ok"):
                                logger.info(
                                    f"Foxhollow: map 0x{int(reply.get('map', 0)):02X} is act {reply.get('act')}."
                                )
                            else:
                                logger.info(
                                    f"Foxhollow: could not read act for map 0x{int(reply.get('map', 0)):02X}."
                                )
                        elif reply.get("type") == "set_act":
                            logger.info(
                                f"Foxhollow: map 0x{int(reply.get('map', 0)):02X} act set to {reply.get('act')}; readback={reply.get('readback')} reload={reply.get('reloaded')} (ok={reply.get('ok')})."
                            )
                        elif reply.get("type") in ("warp", "goto_map", "act_warp", "act_goto"):
                            if reply.get("ok"):
                                logger.info("Foxhollow navigation: %s", reply)
                            else:
                                logger.warning("Foxhollow navigation refused: %s", reply)
                        else:
                            logger.debug("Foxhollow bridge: %s", reply)
                if ctx.slot is not None and getattr(ctx, "_fh_inventory_ready", False):
                    writer.write(f"sync_upgrades {_staff_checked_mask(ctx)}\n".encode())
                    await writer.drain()
                    upgrade_reply = await asyncio.wait_for(reader.readline(), 3.0)
                    if not upgrade_reply or not json.loads(upgrade_reply).get("ok"):
                        raise ConnectionError("Native staff pedestal policy rejected")
                if ctx.slot is not None and getattr(ctx, "_fh_inventory_ready", False):
                    sync_shop_maps(ctx)
                    enabled, checked = _shop_masks(ctx)
                    writer.write(f"sync_shop {enabled} {checked}\n".encode())
                    await writer.drain()
                    reply = await asyncio.wait_for(reader.readline(), 3.0)
                    if not reply or not json.loads(reply).get("ok"):
                        raise ConnectionError("Native shop policy rejected")
                    ctx._shop_policy_ready = True
                if ctx.slot is not None and getattr(ctx, "_fh_inventory_ready", False):
                    names = (
                        "Triangle Block Platforms",
                        "Square Block Platforms",
                        "Circle Block Platforms",
                    )
                    owned = sum(
                        (
                            1 << index
                            for index, name in enumerate(names)
                            if ITEM_INVENTORY[name].id in ctx.received_items_id
                        )
                    )
                    writer.write(f"sync_blocks {owned}\n".encode())
                    await writer.drain()
                    reply = await asyncio.wait_for(reader.readline(), 3.0)
                    if not reply or not json.loads(reply).get("ok"):
                        raise ConnectionError("Native LightFoot block policy rejected")
                if ctx.slot is not None and getattr(ctx, "_fh_inventory_ready", False):
                    checked = ctx.checked_locations | ctx.locations_checked
                    pickups = sum(
                        (
                            1 << i
                            for i, name in enumerate(PICKUP_LOCATIONS)
                            if LOCATION_TABLE[name].id in checked
                        )
                    )
                    trials = sum(
                        (
                            1 << i
                            for i, name in enumerate(TRIAL_LOCATIONS)
                            if LOCATION_TABLE[name].id
                            in (_gameplay_checks(ctx) if i >= 3 else checked)
                        )
                    )
                    count_names = (
                        "SHW Alpine Root",
                        "White GrubTub",
                        "DIM Alpine Root",
                        "Gold Bars",
                        "CRF Power Key",
                        "Fire Gem",
                        "Fuel Cell",
                    )
                    counts = "".join(
                        (
                            f"{min(ctx.received_items_id.count(ALL_ITEMS_TABLE[name].id), ALL_ITEMS_TABLE[name].max_count):02x}"
                            for name in count_names
                        )
                    )
                    seed_mask = (
                        3
                        if not ctx.options["plant_shuffle"]
                        else sum(
                            (
                                1 << i
                                for i, name in enumerate(("Bomb Plant", "Moon Seed"))
                                if ITEM_INVENTORY[name].id in ctx.received_items_id
                            )
                        )
                    )
                    if tuple((int(part) for part in ctx.foxhollow_version.split(".")[:3])) >= (
                        0,
                        0,
                        74,
                    ):
                        boss_names = (
                            "DIM: Defeat Boss Galdon",
                            "CRF: Defeat Boss SharpClaw Race",
                            "WC1: Defeat Boss RedEye King",
                            "DR: Defeat Boss Drakor",
                        )
                        bosses = sum(
                            (
                                1 << i
                                for i, name in enumerate(boss_names)
                                if LOCATION_TABLE[name].id in _gameplay_checks(ctx)
                            )
                        )
                        writer.write(f"sync_boss_checks {bosses}\n".encode())
                        await writer.drain()
                        reply = await asyncio.wait_for(reader.readline(), 3.0)
                        if not reply or not json.loads(reply).get("ok"):
                            raise ConnectionError("Native boss-check policy rejected")
                    intro_enabled = intro_check_mask(ctx)
                    if intro_enabled & 2 and tuple(int(part) for part in ctx.foxhollow_version.split(".")[:3]) < (0, 0, 166):
                        raise ConnectionError("The galleon gold-key check requires native mod 0.0.166 or newer")
                    writer.write(f"sync_intro_checks {intro_enabled}\n".encode())
                    await writer.drain()
                    reply = await asyncio.wait_for(reader.readline(), 3.0)
                    if not reply or not json.loads(reply).get("ok"):
                        raise ConnectionError("Native intro-check policy rejected")
                    for command in (
                        f"sync_pickups {pickups}",
                        f"sync_trials {trials}",
                        f"sync_flags {_owned_flag_payload(ctx)}",
                        f"sync_counts {counts}",
                        f"sync_seeds {seed_mask}",
                    ):
                        writer.write((command + "\n").encode())
                        await writer.drain()
                        reply = await asyncio.wait_for(reader.readline(), 3.0)
                        if not reply or not json.loads(reply).get("ok"):
                            raise ConnectionError("Native inventory policy rejected")
                    ctx._native_policy_ready = True
                if ctx.slot is not None and getattr(ctx, "_native_policy_ready", False):
                    await runtime_features.sync(ctx, reader, writer)
                await item_appearance.request_scouts(ctx)
                if getattr(ctx, "_native_policy_ready", False):
                    for location, command in item_appearance.pending_appearances(ctx):
                        writer.write((command + "\n").encode("utf-8"))
                        await writer.drain()
                        response = json.loads(await asyncio.wait_for(reader.readline(), 3.0))
                        if response.get("ok") is not True:
                            raise ConnectionError("The native mod could not apply item appearances")
                        ctx._appearance_sent[location] = command
                writer.write(b"chat_state 1\n")
                await writer.drain()
                chat_ack = await asyncio.wait_for(reader.readline(), 3.0)
                if not chat_ack or not json.loads(chat_ack).get("ok"):
                    raise ConnectionError("Native chat unavailable")
                form_state = (ctx.overlay_last_server, ctx.overlay_last_slot, ctx.slot is not None)
                if form_state != overlay_form_state:
                    from urllib.parse import urlsplit

                    address = urlsplit(
                        ctx.overlay_last_server
                        if "://" in ctx.overlay_last_server
                        else "ws://" + ctx.overlay_last_server
                    )
                    fields = (
                        f"{address.scheme}://{address.hostname}" if address.hostname else "",
                        str(address.port or 38281),
                        ctx.overlay_last_slot,
                    )
                    for index, field in enumerate(fields):
                        if not field:
                            continue
                        writer.write(f"chat_field {index} {field.encode('utf-8').hex()}\n".encode())
                        await writer.drain()
                        reply = await asyncio.wait_for(reader.readline(), 3.0)
                        if not reply or not json.loads(reply).get("ok"):
                            raise ConnectionError("Native connection form rejected")
                    writer.write(f"chat_server {int(ctx.slot is not None)}\n".encode())
                    await writer.drain()
                    reply = await asyncio.wait_for(reader.readline(), 3.0)
                    if not reply or not json.loads(reply).get("ok"):
                        raise ConnectionError("Native connection status rejected")
                    overlay_form_state = form_state
                while ctx.overlay_lines:
                    text = ctx.overlay_lines[0]
                    writer.write(f"chat_line {text.encode('utf-8').hex()}\n".encode())
                    await writer.drain()
                    chat_ack = await asyncio.wait_for(reader.readline(), 3.0)
                    if not chat_ack or not json.loads(chat_ack).get("ok"):
                        raise ConnectionError("Native chat line rejected")
                    ctx.overlay_lines.popleft()
                writer.write(b"chat_poll\n")
                await writer.drain()
                chat_reply = await asyncio.wait_for(reader.readline(), 3.0)
                if not chat_reply:
                    raise ConnectionError("Native chat disconnected")
                chat_data = json.loads(chat_reply).get("data", "")
                if chat_data:
                    await overlay_chat.handle_input(ctx, bytes.fromhex(chat_data).decode("utf-8"))
                pending_actions = (
                    fhb.pop_player_actions()
                    if bool(getattr(ctx, "foxhollow_state", {}).get("gameplay_ready", False))
                    else []
                )
                for action, amount in pending_actions:
                    writer.write(f"{action} {amount}\n".encode())
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if not raw:
                        raise ConnectionError("Foxhollow bridge disconnected during player action")
                    ack = json.loads(raw.decode("utf-8"))
                    if not ack.get("ok", False):
                        logger.warning(
                            "Foxhollow player action failed action=%s amount=%s response=%s",
                            action,
                            amount,
                            ack,
                        )
                queued_writes = fhb.pop_writes()
                for bank, off, size, value in queued_writes:
                    command = fhb.native_write_command(bank, off, size, value)
                    writer.write((command + "\n").encode())
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if not raw:
                        raise ConnectionError(
                            "Foxhollow bridge disconnected during priority GameBit write"
                        )
                    ack = json.loads(raw.decode("utf-8"))
                    if not ack.get("ok", False):
                        logger.warning(
                            "Foxhollow native write failed bank=%d offset=0x%X size=%d",
                            bank,
                            off,
                            size,
                        )
                        raise ConnectionError(f"Native progression write rejected: {command}")
                for map_id, act in fhb.pop_refreshes():
                    writer.write(f"refresh_groups {map_id} {act}\n".encode())
                    await writer.drain()
                    response = await asyncio.wait_for(reader.readline(), 3.0)
                    if not response:
                        raise ConnectionError("Bridge disconnected during group refresh")
                    ack = json.loads(response)
                    if not ack.get("ok", False):
                        raise ConnectionError(f"Native group refresh rejected: {ack}")
                writer.write(b"state\n")
                await writer.drain()
                raw = await asyncio.wait_for(reader.readline(), 3.0)
                if not raw:
                    raise ConnectionError("Foxhollow bridge disconnected")
                st = json.loads(raw.decode("utf-8"))
                fhb.update_state(st)
                ctx.foxhollow_state = st
                writer.write(b"position\n")
                await writer.drain()
                position_raw = await asyncio.wait_for(reader.readline(), 3.0)
                if not position_raw:
                    raise ConnectionError("Bridge disconnected during position read")
                fhb.update_position(json.loads(position_raw))
                _sync_native_spirit_policy(ctx)
                for bank in range(4):
                    writer.write(f"dump_bank {bank}\n".encode())
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if not raw:
                        raise ConnectionError("Foxhollow bridge disconnected")
                    msg = json.loads(raw.decode("utf-8"))
                    if msg.get("type") == "bank":
                        fhb.update_bank(bank, msg["data"])
                writer.write(b"dump_player\n")
                await writer.drain()
                raw = await asyncio.wait_for(reader.readline(), 3.0)
                if not raw:
                    raise ConnectionError("Foxhollow bridge disconnected during player-state dump")
                msg = json.loads(raw.decode("utf-8"))
                if msg.get("type") == "player":
                    fhb.update_player(msg["data"])
                writer.write(b"get_player_stats\n")
                await writer.drain()
                stats_raw = await asyncio.wait_for(reader.readline(), 3.0)
                if not stats_raw:
                    raise ConnectionError("Bridge disconnected during stats read")
                stats = json.loads(stats_raw)
                fhb.update_player_stats(stats)
                if getattr(ctx, "_sfa_session_identity", None) and getattr(
                    ctx, "_native_policy_ready", False
                ):
                    _capture_native_events(ctx)
                if "tricky_food" in stats:
                    fhb.update_tricky_food(stats["tricky_food"])
                while fhb.tricky_food_writes:
                    value = fhb.tricky_food_writes[0]
                    writer.write(f"set_player_stat tricky_food {value}\n".encode())
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if not raw or not json.loads(raw).get("ok"):
                        raise ConnectionError("Native Tricky food write failed")
                    fhb.tricky_food_writes.popleft()
                await _flush_native_player_writes(ctx, reader, writer)
                for bank, off, hexdata in fhb.pop_raw_writes():
                    writer.write(f"set_bank_bytes {bank} {off} {hexdata}\n".encode())
                    await writer.drain()
                    raw = await asyncio.wait_for(reader.readline(), 3.0)
                    if not raw:
                        raise ConnectionError("Foxhollow bridge disconnected during raw bank write")
                    ack = json.loads(raw.decode("utf-8"))
                    if ack.get("type") != "set_bank_bytes" or not ack.get("ok"):
                        logger.warning(
                            "Foxhollow raw bank write failed bank=%d offset=0x%X", bank, off
                        )
                        raise ConnectionError(
                            f"Native save write rejected: bank {bank} offset {off}"
                        )
                await asyncio.sleep(0.01)
        except (OSError, ConnectionError, TimeoutError, ValueError) as exc:
            if fhb.enabled():
                logger.info("Foxhollow connection lost: %s", exc)
            ctx._fh_was_gameplay_ready = False
            ctx._fh_spirit_policy_state = None
            fhb.enable(False)
            fhb.reset_connection()
            ctx.foxhollow_state = {}
            ctx.foxhollow_status = FOXHOLLOW_LOST_STATUS
            await asyncio.sleep(2.0)
        finally:
            if writer is not None:
                writer.close()
                try:
                    await writer.wait_closed()
                except Exception:
                    pass


async def _foxhollow_flush_gamebit_writes(ctx) -> None:
    await asyncio.sleep(0)


def main(*launch_args: str):
    parser = get_base_parser()
    args = parser.parse_args(launch_args)

    async def _main(connect, password):
        ctx = SFAContext(connect, password)
        ctx.server_task = asyncio.create_task(server_loop(ctx), name="ServerLoop")
        if TRACKER_LOADED:
            ctx.run_generator()
        if gui_enabled:
            ctx.run_gui()
        ctx.run_cli()
        await asyncio.sleep(1)
        ctx.foxhollow_sync_task = asyncio.create_task(
            foxhollow_sync_task(ctx), name="SFAFoxhollowSync"
        )
        progression_watcher = asyncio.create_task(game_watcher(ctx), name="SFANativeGameWatcher")
        await ctx.exit_event.wait()
        ctx.server_address = None
        await ctx.shutdown()
        if ctx.foxhollow_sync_task:
            await ctx.foxhollow_sync_task
        if progression_watcher:
            await progression_watcher

    asyncio.run(_main(args.connect, args.password))


if __name__ == "__main__":
    Utils.init_logging("SFA Foxhollow Client", exception_logger="Client")
    main(*sys.argv[1:])
SFACommandProcessor._cmd_connect.__doc__ = (
    "Connect to an AP server; no address uses the last successful server."
)
SFACommandProcessor._cmd_slot.__doc__ = "Set the AP slot name before connecting."
SFACommandProcessor._cmd_sync.__doc__ = "Synchronize items with server state.\n\n:param name: Which item to synchronize. Synchronizes all items if empty."
SFACommandProcessor._cmd_export_json.__doc__ = "Export location and item data to a JSON file.\n\nThis is a utility command for debugging and analysis purposes."
