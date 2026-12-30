import argparse
import importlib.metadata
import json
from pathlib import Path
import shutil
import sys
import zipfile
from check_foxhollow_release import check_manifests, read_json

ROOT = Path(__file__).resolve().parents[1]
PLATFORMS = ("windows-amd64", "linux-amd64", "macos-arm64")


def validate_package_members(names):
    for name in names:
        if name.endswith(".apworld"):
            raise ValueError("APWorld files must be distributed separately from the mod ZIP")
        if Path(name).name in {"AGENTS.md", "CONTRIBUTING.md"} or name.endswith(
            (".iso", ".gcm", ".apsave")
        ):
            raise ValueError(f"Unexpected private package member: {name}")
        if name.startswith("sfa-archipelago/lib/") and name.endswith(".dylib"):
            raise ValueError("Foxhollow native mods must use mod.so on macOS")


def collect_python_licenses(destination):
    names = {
        "pyinstaller",
        "pyinstaller-hooks-contrib",
        "altgraph",
        "packaging",
        "setuptools",
        "pefile",
        "pywin32-ctypes",
        "websockets",
        "PyYAML",
        "schema",
        "colorama",
        "jellyfish",
        "Jinja2",
        "MarkupSafe",
        "pathspec",
        "platformdirs",
        "certifi",
        "typing_extensions",
    }
    for name in sorted(names):
        try:
            distribution = importlib.metadata.distribution(name)
        except importlib.metadata.PackageNotFoundError:
            continue
        for relative in distribution.files or ():
            if not any(
                (
                    part.lower().startswith(("license", "copying", "notice", "copyright"))
                    for part in relative.parts
                )
            ):
                continue
            source = Path(distribution.locate_file(relative))
            if not source.is_file():
                continue
            target = destination / name / Path(*relative.parts[1:])
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)


def build_apworld(output):
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted((ROOT / "worlds/sfa").rglob("*")):
            if not path.is_file() or "__pycache__" in path.parts:
                continue
            if path.suffix not in {".py", ".json", ".png", ".md"} and path.name != "LICENSE":
                continue
            archive.write(path, "sfa/" + path.relative_to(ROOT / "worlds/sfa").as_posix())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--platform", choices=PLATFORMS)
    parser.add_argument("--apworld-only", action="store_true")
    parser.add_argument("--local-test-min")
    args = parser.parse_args()
    policy = read_json(ROOT / "foxhollow-compatibility.json")
    check_manifests(policy)
    versions = read_json(ROOT / "versions.json")
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    if args.apworld_only:
        apworld = dist / "sfa.apworld"
        build_apworld(apworld)
        print(apworld)
        return
    if not args.platform:
        parser.error("Select --platform or --apworld-only")
    extension = "dll" if args.platform == "windows-amd64" else "so"
    stage = ROOT / "build/packages" / args.platform
    if stage.exists():
        raise ValueError(f"Package staging directory already exists: {stage}")
    stage.mkdir(parents=True)
    library = ROOT / "build/native/sfa-archipelago/lib" / args.platform / f"mod.{extension}"
    target = stage / "sfa-archipelago/lib" / args.platform / library.name
    target.parent.mkdir(parents=True)
    shutil.copy2(library, target)
    manifest = read_json(ROOT / "native/mod.json")
    if args.local_test_min:
        manifest["compatibility"]["port"]["min"] = args.local_test_min
    (stage / "sfa-archipelago/mod.json").write_text(json.dumps(manifest, indent=2) + "\n")
    shutil.copytree(ROOT / "build/client-dist/sfa-client", stage / "sfa-archipelago/client")
    assets = stage / "sfa-archipelago/assets"
    assets.mkdir()
    shutil.copy2(ROOT / "native/assets/ap-color.rgba8", assets / "ap-color.rgba8")
    shutil.copy2(ROOT / "native/assets/dim-return-pad.patch", assets / "dim-return-pad.patch")
    executable = (
        stage
        / "sfa-archipelago/client"
        / ("sfa-client.exe" if extension == "dll" else "sfa-client")
    )
    if not executable.is_file():
        raise ValueError("The bundled client executable is missing")
    build_apworld(dist / "sfa.apworld")
    licenses = stage / "sfa-archipelago/licenses"
    licenses.mkdir()
    for name in ("LICENSE", "THIRD-PARTY-NOTICES.md"):
        shutil.copy2(ROOT / name, licenses / name)
    shutil.copy2(ROOT / "client/runtime/LICENSE", licenses / "Archipelago-LICENSE")
    shutil.copy2(ROOT / "native/FOXHOLLOW-LICENSE", licenses / "Foxhollow-LICENSE")
    shutil.copy2(ROOT / "native/assets/LICENSE.txt", licenses / "Archipelago-artwork-LICENSE.txt")
    collect_python_licenses(licenses / "python")
    for filename in ("LICENSE.txt", "LICENSE"):
        python_license = Path(sys.base_prefix) / filename
        if python_license.is_file():
            shutil.copy2(python_license, licenses / "Python-LICENSE.txt")
            break
    prefix = "local-test-" if args.local_test_min else ""
    output = dist / f"{prefix}foxhollow-archipelago-{versions['native']}-{args.platform}.zip"
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(stage.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(stage).as_posix())
    with zipfile.ZipFile(output) as archive:
        if archive.testzip() is not None:
            raise ValueError("Archive integrity check failed")
        validate_package_members(archive.namelist())
    print(output)


if __name__ == "__main__":
    main()
