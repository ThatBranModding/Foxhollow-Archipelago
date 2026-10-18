import argparse
import asyncio
import io
import json
import logging
import os
from pathlib import Path
import sys

runtime_dir = Path(os.environ.get("SFA_AP_RUNTIME", Path(__file__).resolve().parent / "runtime"))
sys.path.insert(0, str(runtime_dir))
if sys.stdout is None:
    sys.stdout = io.StringIO()
if sys.stderr is None:
    sys.stderr = io.StringIO()
import ModuleUpdate

ModuleUpdate.update_ran = True
import Utils

Utils.gui_enabled = False
state_dir = Path(
    os.environ.get("SFA_AP_STATE_DIR")
    or str(Path(os.environ.get("APPDATA") or Path.home()) / "SFA Archipelago")
)
state_dir.mkdir(parents=True, exist_ok=True)
os.chdir(state_dir)
Utils.user_path.cached_path = str(state_dir)
Utils.local_path.cached_path = str(runtime_dir)
from worlds.sfa import SFAClient as client
from worlds.sfa import overlay_chat

client.FOXHOLLOW_PORT = int(os.environ.get("SFA_AP_BRIDGE_PORT", client.FOXHOLLOW_PORT))


class OverlayLog(logging.Handler):
    def __init__(self, context):
        super().__init__()
        self.context = context

    def emit(self, record):
        if (
            record.levelno >= logging.INFO
            and record.filename == "CommonClient.py"
            and record.funcName in {"server_loop", "server_auth", "process_server_cmd"}
        ):
            overlay_chat.queue_line(self.context, record.getMessage())


def parent_alive(pid):
    if not pid:
        return True
    if os.name == "nt":
        import ctypes

        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.OpenProcess.restype = ctypes.c_void_p
        kernel.WaitForSingleObject.argtypes = (ctypes.c_void_p, ctypes.c_ulong)
        kernel.CloseHandle.argtypes = (ctypes.c_void_p,)
        handle = kernel.OpenProcess(0x100000, False, pid)
        if not handle:
            return False
        alive = kernel.WaitForSingleObject(handle, 0) == 258
        kernel.CloseHandle(handle)
        return alive
    try:
        os.kill(pid, 0)
        return True
    except ProcessLookupError:
        return False


async def run(parent):
    context = client.SFAContext(None, None)
    context.overlay_settings_path = str(state_dir / "connection.json")
    try:
        settings = json.loads(Path(context.overlay_settings_path).read_text())
    except (OSError, ValueError):
        settings = {}
    context.overlay_last_server = str(settings.get("server", ""))
    context.overlay_last_slot = str(settings.get("slot", ""))
    context.auth = context.overlay_last_slot or None
    context.overlay_log_forward = True
    handler = OverlayLog(context)
    client.logger.addHandler(handler)
    client.logger.setLevel(logging.DEBUG)
    overlay_chat.queue_line(
        context,
        "Archipelago ready. /slot Your Slot Name | /connect host:port | /disconnect | /help",
    )
    if context.overlay_last_server:
        overlay_chat.queue_line(
            context, f"Last server: {context.overlay_last_server}. /connect reconnects."
        )
    tasks = [
        asyncio.create_task(client.foxhollow_sync_task(context)),
        asyncio.create_task(client.game_watcher(context)),
    ]
    seen_bridge = False
    lost_at = None
    try:
        while not context.exit_event.is_set():
            if context.foxhollow_status == client.FOXHOLLOW_CONNECTED_STATUS:
                seen_bridge = True
                lost_at = None
            elif seen_bridge:
                lost_at = lost_at or asyncio.get_running_loop().time()
                if asyncio.get_running_loop().time() - lost_at > 10:
                    context.exit_event.set()
                    break
            if not parent_alive(parent):
                context.exit_event.set()
                break
            await asyncio.sleep(0.5)
    finally:
        client.logger.removeHandler(handler)
        context.exit_event.set()
        await context.shutdown()
        for task in tasks:
            task.cancel()
        await asyncio.gather(*tasks, return_exceptions=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--parent", type=int, default=0)
    arguments = parser.parse_args()
    logging.basicConfig(
        level=logging.DEBUG,
        filename=str(state_dir / "client.log"),
        format="%(asctime)s %(levelname)s %(message)s",
    )
    asyncio.run(run(arguments.parent))
