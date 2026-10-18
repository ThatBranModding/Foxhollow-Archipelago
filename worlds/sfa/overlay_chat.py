import copy
import json
import re
from pathlib import Path
from NetUtils import JSONtoTextParser
from urllib.parse import urlsplit, urlunsplit

COLORS = {
    "white": "FFFFFF",
    "black": "000000",
    "red": "EE0000",
    "green": "00FF7F",
    "yellow": "FAFAD2",
    "blue": "6495ED",
    "magenta": "EE00EE",
    "cyan": "00EEEE",
    "slateblue": "6D8BE8",
    "plum": "AF99EF",
    "salmon": "FA8072",
    "orange": "FF7700",
}


class OverlayJSONParser(JSONtoTextParser):
    def _handle_text(self, node):
        return str(node.get("text", "")).replace("\x1b", "")

    def _handle_color(self, node):
        color = COLORS.get(node.get("color", "").split(";")[0], "FFFFFF")
        return "\x1b#" + color + ";" + self._handle_text(node) + "\x1b#FFFFFF;"


def queue_line(ctx, text):
    text = re.sub(r"\x1b\[[0-9;]*m", "", str(text))
    text = re.sub(r"((?:wss?|archipelago)://)[^/@\s]+@", r"\1", text)
    for line in text.splitlines():
        chunk = ""
        active = ""
        for token in re.findall(r"\x1b#[0-9A-Fa-f]{6};|.", line):
            if len((chunk + token).encode("utf-8")) > 240:
                ctx.overlay_lines.append(chunk)
                chunk = active
            chunk += token
            if token.startswith("\x1b#"):
                active = token
        if chunk:
            ctx.overlay_lines.append(chunk)


def remember_server(ctx):
    if not getattr(ctx, "overlay_settings_path", None):
        return
    address = ctx.server_address or ""
    parsed = urlsplit(address if "://" in address else "ws://" + address)
    address = urlunsplit((parsed.scheme, parsed.netloc.rsplit("@", 1)[-1], parsed.path, "", ""))
    data = {"server": address, "slot": ctx.auth or ""}
    path = Path(ctx.overlay_settings_path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(".tmp")
    temporary.write_text(json.dumps(data), encoding="utf-8")
    temporary.replace(path)
    ctx.overlay_last_server = address
    ctx.overlay_last_slot = ctx.auth or ""


async def handle_input(ctx, text):
    if not text or len(text.encode("utf-8")) > 159:
        return
    if ctx.input_requests > 0 and not text.startswith("/"):
        ctx.input_requests -= 1
        ctx.input_queue.put_nowait(text)
        return
    if text.startswith("/"):
        ctx.command_processor(ctx)(text)
    elif ctx.server and ctx.server.socket.open and not ctx.server.socket.closed:
        message = ctx.on_user_say(text)
        if message:
            await ctx.send_msgs([{"cmd": "Say", "text": message}])
    else:
        queue_line(ctx, "Not connected. Use /connect host:port, or /connect for the last server.")


def render_json(ctx, args):
    return OverlayJSONParser(ctx)(copy.deepcopy(args.get("data", [])))
