import asyncio
import hashlib
import json
from pathlib import Path

from .items import ALL_ITEMS_TABLE, SCARAB_REWARDS


def _path(ctx):
    settings = getattr(ctx, "overlay_settings_path", None)
    identity = getattr(ctx, "_sfa_session_identity", None)
    if not settings or identity is None:
        return None
    token = hashlib.sha256(json.dumps(identity).encode()).hexdigest()
    return Path(settings).parent / "runtime_features" / f"{token}.json"


def _save(ctx):
    path = _path(ctx)
    if path is None:
        return
    text = json.dumps(ctx._extension_journal, sort_keys=True)
    if text == getattr(ctx, "_extension_snapshot", None):
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(".tmp")
    temporary.write_text(text, encoding="utf-8")
    temporary.replace(path)
    ctx._extension_snapshot = text


def connected(ctx):
    identity = ctx._sfa_session_identity
    if getattr(ctx, "_extension_identity", None) != identity:
        journal = {"scarabs": [], "remote_serial": 0}
        path = _path(ctx)
        if path and path.exists():
            data = json.loads(path.read_text(encoding="utf-8"))
            if not isinstance(data, dict) or not isinstance(data.get("scarabs"), list):
                raise ValueError("Invalid SFA scarab receipt journal")
            if any(type(index) is not int or index < 0 for index in data["scarabs"]):
                raise ValueError("Invalid SFA scarab receipt index")
            if type(data.get("remote_serial")) is not int or data["remote_serial"] < 0:
                raise ValueError("Invalid DeathLink receipt counter")
            journal = data
        ctx._extension_identity = identity
        ctx._extension_journal = journal
        ctx._extension_snapshot = None
        ctx._extension_pending_death = None
        ctx._extension_received_deaths = set()
        ctx._extension_bridge_seen = None
    if not ctx.options.get("death_link", False):
        ctx._extension_pending_death = None
    asyncio.create_task(ctx.update_death_link(bool(ctx.options.get("death_link", False))))


def receive_death(ctx, data):
    if not ctx.options.get("death_link", False):
        return
    event = (data["time"], data.get("source", ""))
    if event in ctx._extension_received_deaths:
        return
    ctx._extension_received_deaths.add(event)
    ctx._extension_journal["remote_serial"] += 1
    ctx._extension_pending_death = ctx._extension_journal["remote_serial"]
    _save(ctx)


async def _exchange(reader, writer, command):
    writer.write((command + "\n").encode("ascii"))
    await writer.drain()
    line = await asyncio.wait_for(reader.readline(), 3.0)
    if not line:
        raise ConnectionError("Native runtime feature bridge disconnected")
    reply = json.loads(line)
    if not isinstance(reply, dict):
        raise ConnectionError("Invalid native runtime feature reply")
    return reply


async def sync(ctx, reader, writer):
    if not hasattr(ctx, "_extension_journal"):
        return
    scarab_ids = {ALL_ITEMS_TABLE[name].id: amount for name, amount in SCARAB_REWARDS.items()}
    death_link = bool(ctx.options.get("death_link", False))
    needs_scarabs = bool(ctx.options.get("scarab_rewards", False)) or any(
        item.item in scarab_ids for item in ctx.items_received
    )
    try:
        version = tuple(int(part) for part in ctx.foxhollow_version.split(".")[:3])
    except (AttributeError, ValueError):
        version = ()
    if version < (0, 0, 102):
        if death_link or needs_scarabs:
            raise ConnectionError(
                "DeathLink and scarab rewards require native mod 0.0.102 or newer"
            )
        return
    state = await _exchange(reader, writer, "extension_state")
    if state.get("protocol") != 1:
        raise ConnectionError("Native runtime feature protocol mismatch")
    if death_link and state.get("death_link") is not True:
        raise ConnectionError("Native DeathLink hooks unavailable")
    if needs_scarabs and state.get("scarab_rewards") is not True:
        raise ConnectionError("Native scarab reward API unavailable")
    token = hashlib.sha256(json.dumps(ctx._sfa_session_identity).encode()).hexdigest()
    reply = await _exchange(reader, writer, f"sync_extensions {token} 0 {int(death_link)}")
    if reply.get("ok") is not True:
        raise ConnectionError("Native runtime feature policy rejected")
    state = await _exchange(reader, writer, "extension_state")
    deaths = state.get("local_deaths")
    if state.get("protocol") != 1 or type(deaths) is not int or deaths < 0:
        raise ConnectionError("Invalid native DeathLink event counter")
    previous = getattr(ctx, "_extension_bridge_seen", None)
    ctx._extension_bridge_seen = deaths
    if death_link and previous is not None and deaths > previous:
        name = ctx.player_names.get(ctx.slot, ctx.auth or "SFA player")
        await ctx.send_death(f"{name} died in Star Fox Adventures.")
    pending = getattr(ctx, "_extension_pending_death", None)
    if death_link and pending is not None:
        reply = await _exchange(reader, writer, f"deathlink {pending}")
        if reply.get("ok") is True:
            ctx._extension_pending_death = None
        elif reply.get("deferred") is not True:
            raise ConnectionError("Native DeathLink rejected")
    applied = set(ctx._extension_journal["scarabs"])
    for index, item in enumerate(ctx.items_received):
        if item.item not in scarab_ids or index in applied:
            continue
        reply = await _exchange(reader, writer, f"grant_scarabs {index} {scarab_ids[item.item]}")
        if reply.get("ok") is not True:
            if reply.get("deferred") is True:
                break
            raise ConnectionError("Native scarab receipt rejected")
        applied.add(index)
        ctx._extension_journal["scarabs"] = sorted(applied)
        _save(ctx)
