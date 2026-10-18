import asyncio
from asyncio import Task
from collections.abc import Awaitable, Callable
from dataclasses import dataclass
from typing import TYPE_CHECKING, Literal

from CommonClient import logger

if TYPE_CHECKING:
    from .SFAClient import SFAContext

MapTransitionHook = Callable[["SFAContext", int, int], Awaitable[None] | None]
ZoneTransitionHook = Callable[["SFAContext", int, int], Awaitable[None] | None]
PlayerCoordHook = Callable[["SFAContext", str], Awaitable[None] | None]


@dataclass
class PlayerCoordZone:

    name: str
    zone_type: str
    map_id: int | None = None
    min_x: float | None = None
    max_x: float | None = None
    min_y: float | None = None
    max_y: float | None = None
    min_z: float | None = None
    max_z: float | None = None
    center_x: float | None = None
    center_z: float | None = None
    radius: float | None = None

    @staticmethod
    def square(
        name: str,
        x1: float,
        x2: float,
        z1: float,
        z2: float,
        map_id: int | None = None,
        min_y: float | None = None,
        max_y: float | None = None,
    ) -> "PlayerCoordZone":

        return PlayerCoordZone(
            name=name,
            zone_type="square",
            map_id=map_id,
            min_x=min(x1, x2),
            max_x=max(x1, x2),
            min_z=min(z1, z2),
            max_z=max(z1, z2),
            min_y=min_y,
            max_y=max_y,
        )

    @staticmethod
    def circle(
        name: str,
        center_x: float,
        center_z: float,
        radius: float,
        map_id: int | None = None,
        min_y: float | None = None,
        max_y: float | None = None,
    ) -> "PlayerCoordZone":

        return PlayerCoordZone(
            name=name,
            zone_type="circle",
            map_id=map_id,
            center_x=center_x,
            center_z=center_z,
            radius=abs(radius),
            min_y=min_y,
            max_y=max_y,
        )

    def contains(self, x: float, y: float, z: float, map_id: int) -> bool:

        if self.map_id is not None and self.map_id != map_id:
            return False

        min_y = self.min_y
        max_y = self.max_y
        if min_y is not None and max_y is not None:
            min_y, max_y = sorted((min_y, max_y))
        y_check = (min_y is None or y >= min_y) and (max_y is None or y <= max_y)

        if self.zone_type == "square":
            if None in (self.min_x, self.max_x, self.min_z, self.max_z):
                return False
            assert (
                self.min_x is not None
                and self.max_x is not None
                and self.min_z is not None
                and self.max_z is not None
            )
            return self.min_x <= x <= self.max_x and self.min_z <= z <= self.max_z and y_check

        if self.zone_type == "circle":
            if None in (self.center_x, self.center_z, self.radius):
                return False
            assert (
                self.center_x is not None and self.center_z is not None and self.radius is not None
            )
            dx = x - self.center_x
            dz = z - self.center_z
            return dx * dx + dz * dz <= self.radius * self.radius and y_check

        logger.warning("Unknown player coord zone type: %s", self.zone_type)
        return False


class ZoneTransitionEvaluator:

    @staticmethod
    def evaluate(
        zones: dict[str, PlayerCoordZone],
        active_zones: set[str],
        x: float,
        y: float,
        z: float,
        map_id: int,
    ) -> tuple[set[str], set[str], set[str]]:

        active_now = {
            zone_name for zone_name, zone in zones.items() if zone.contains(x, y, z, map_id)
        }
        entered = active_now.difference(active_zones)
        left = active_zones.difference(active_now)
        return active_now, entered, left


class SFAHookHandlers:

    def __init__(self, ctx: "SFAContext"):

        self.ctx = ctx
        self.map_transition_hooks: list[MapTransitionHook] = []
        self.zone_transition_hooks: dict[int | None, list[ZoneTransitionHook]] = {}
        self.player_coord_zones: dict[str, PlayerCoordZone] = {}
        self.list_active_zones: set[str] = set()
        self.player_coord_enter_hooks: dict[str, PlayerCoordHook] = {}
        self.player_coord_leave_hooks: dict[str, PlayerCoordHook] = {}
        self.player_active_coord_hooks: dict[str, PlayerCoordHook] = {}
        self.running_tasks: dict[str, Task[PlayerCoordHook]] = {}

    def add_map_transition(self, hook: MapTransitionHook) -> None:

        if hook not in self.map_transition_hooks:
            self.map_transition_hooks.append(hook)

    def remove_map_transition(self, hook: MapTransitionHook) -> None:

        if hook in self.map_transition_hooks:
            self.map_transition_hooks.remove(hook)

    async def run_map_transition(self, entered_map: int, from_map: int) -> None:

        for hook in self.map_transition_hooks:
            try:
                result = hook(self.ctx, entered_map, from_map)
                if asyncio.iscoroutine(result):
                    await result
            except Exception:
                logger.exception("Map transition hook failed (%x -> %x)", entered_map, from_map)

    def add_zone_transition(self, hook: ZoneTransitionHook, map_id: int | None) -> None:

        if map_id not in self.zone_transition_hooks:
            self.zone_transition_hooks[map_id] = []
        if hook not in self.zone_transition_hooks[map_id]:
            self.zone_transition_hooks[map_id].append(hook)

    def remove_zone_transition(self, hook: ZoneTransitionHook, map_id: int | None) -> None:

        if map_id in self.zone_transition_hooks and hook in self.zone_transition_hooks[map_id]:
            self.zone_transition_hooks[map_id].remove(hook)
            if not self.zone_transition_hooks[map_id]:
                del self.zone_transition_hooks[map_id]

    async def run_zone_transition(
        self,
        zone_objgroup_value: int,
        old_zone_objgroup_value: int,
        current_map: int,
    ) -> None:

        relevant_hooks = []
        if current_map in self.zone_transition_hooks:
            relevant_hooks.extend(self.zone_transition_hooks[current_map])
        if None in self.zone_transition_hooks:
            relevant_hooks.extend(self.zone_transition_hooks[None])
        for hook in relevant_hooks:
            try:
                result = hook(self.ctx, zone_objgroup_value, old_zone_objgroup_value)
                if asyncio.iscoroutine(result):
                    await result
            except Exception:
                logger.exception(
                    "Zone transition hook failed (%s -> %s)",
                    zone_objgroup_value,
                    old_zone_objgroup_value,
                    current_map,
                )

    def add_player_coord_zone(self, zone: PlayerCoordZone) -> None:

        self.player_coord_zones[zone.name] = zone

    def remove_player_coord_zone(self, zone_name: str) -> None:

        self.player_coord_zones.pop(zone_name, None)
        self.list_active_zones.discard(zone_name)

    def add_player_coord_transition(
        self, hook: PlayerCoordHook, name: str, trigger: Literal["enter", "leave", "active"]
    ) -> None:

        if trigger == "enter" and hook not in self.player_coord_enter_hooks:
            self.player_coord_enter_hooks[name] = hook
        elif trigger == "leave" and hook not in self.player_coord_leave_hooks:
            self.player_coord_leave_hooks[name] = hook
        elif trigger == "active" and hook not in self.player_active_coord_hooks:
            self.player_active_coord_hooks[name] = hook

    def remove_player_coord_transition(self, name: str) -> None:

        self.player_coord_enter_hooks.pop(name, None)
        self.player_coord_leave_hooks.pop(name, None)
        self.player_active_coord_hooks.pop(name, None)

    async def update_player_coord_transitions(
        self, x: float, y: float, z: float, map_id: int
    ) -> None:

        active_now, entered, left = ZoneTransitionEvaluator.evaluate(
            self.player_coord_zones,
            self.list_active_zones,
            x,
            y,
            z,
            map_id,
        )
        self.list_active_zones = active_now
        for zone_name in sorted(left):
            logger.debug("Player left zone: %s", zone_name)
            await self._run_player_coord_hooks(self.player_coord_leave_hooks, zone_name)
            if zone_name in self.running_tasks:
                self.running_tasks.pop(zone_name).cancel()
        for zone_name in sorted(entered):
            logger.debug("Player entered zone: %s", zone_name)
            await self._run_player_coord_hooks(self.player_coord_enter_hooks, zone_name)

            start_active = self.player_active_coord_hooks.get(zone_name)
            if start_active is not None:
                logger.debug("Starting active task: %s", start_active)
                result = start_active(self.ctx, zone_name)
                if asyncio.iscoroutine(result):
                    self.running_tasks[zone_name] = asyncio.create_task(result)

    async def _run_player_coord_hooks(
        self,
        hooks: dict[str, PlayerCoordHook],
        zone_name: str,
    ) -> None:

        try:
            hook = hooks.get(zone_name)
            logger.debug(f"Running player coord hook for zone: {zone_name}, hook: {hook}")
            if hook is not None:
                result = hook(self.ctx, zone_name)
                if asyncio.iscoroutine(result):
                    await result
        except Exception:
            logger.exception("Player coord transition hook failed for zone '%s'", zone_name)
