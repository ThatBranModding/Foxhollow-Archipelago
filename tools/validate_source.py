import ast
import re
from pathlib import Path

from check_foxhollow_release import check_manifests, read_json

ROOT = Path(__file__).resolve().parents[1]


def main():
    check_manifests(read_json(ROOT / "foxhollow-compatibility.json"))
    versions = read_json(ROOT / "versions.json")
    if read_json(ROOT / "native/mod.json")["version"] != versions["native"]:
        raise ValueError("Native version mismatch")
    if read_json(ROOT / "worlds/sfa/archipelago.json")["world_version"] != versions["apworld"]:
        raise ValueError("APWorld version mismatch")
    if not re.fullmatch(r"\d+\.\d+\.\d+", versions["apworld"]):
        raise ValueError("Archipelago requires a numeric three-part APWorld version")
    initializer = ast.parse((ROOT / "worlds/sfa/__init__.py").read_text())
    if len(initializer.body) != 1 or not isinstance(initializer.body[0], ast.ImportFrom):
        raise ValueError("The APWorld initializer must register only its world")
    if initializer.body[0].module != "world":
        raise ValueError("The SFA world import is missing")
    cmake = (ROOT / "native/CMakeLists.txt").read_text()
    if 'SUFFIX ".so"' not in cmake:
        raise ValueError("macOS must produce mod.so")
    if (ROOT / "overlay").exists():
        raise ValueError("The overlay provider belongs in its separate repository")
    for name in ("sfa_chat_api.h", "sfa_chat_client.h", "fh_overlay_api.h", "fh_overlay_client.h"):
        if not (ROOT / "native/include" / name).is_file():
            raise ValueError(f"Missing optional integration interface: {name}")
    for directory in ("native", "worlds", "client", "tools", "tests"):
        for path in (ROOT / directory).rglob("*.py"):
            if "vendor" not in path.parts:
                tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
                for node in ast.walk(tree):
                    modules = []
                    if isinstance(node, ast.Import):
                        modules = [alias.name for alias in node.names]
                    elif isinstance(node, ast.ImportFrom):
                        modules = [node.module or ""]
                    if any("dolphin" in module.lower() for module in modules):
                        raise ValueError(f"Obsolete emulator dependency: {path}")
    print("Versions, compatibility, launcher registration and Python syntax passed")


if __name__ == "__main__":
    main()
