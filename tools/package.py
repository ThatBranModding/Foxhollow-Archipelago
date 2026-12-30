import argparse
from copy import copy
import importlib.metadata
import json
from pathlib import Path, PurePosixPath
import shutil
import sys
import zipfile
from check_foxhollow_release import check_manifests, read_json

ROOT = Path(__file__).resolve().parents[1]
PLATFORMS = ("windows-amd64", "linux-amd64", "macos-arm64")


def validate_package_members(names):
    for name in names:
        path = PurePosixPath(name)
        if path.is_absolute() or ".." in path.parts or "\\" in name or ":" in name:
            raise ValueError(f"Unsafe package member: {name}")
        if name.endswith(".apworld"):
            raise ValueError("APWorld files must be distributed separately from the mod package")
        if Path(name).name in {"AGENTS.md", "CONTRIBUTING.md"} or name.endswith(
            (".iso", ".gcm", ".apsave")
        ):
            raise ValueError(f"Unexpected private package member: {name}")
        if name.startswith(("sfa-archipelago/lib/", "lib/")) and name.endswith(".dylib"):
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


def assemble_packages(parts, output, version):
    members = {}
    manifest = None
    for platform in PLATFORMS:
        source = parts / f"{platform}.zip"
        with zipfile.ZipFile(source) as archive:
            if archive.testzip() is not None:
                raise ValueError(f"Invalid build input: {source}")
            names = archive.namelist()
            validate_package_members(names)
            suffix = "dll" if platform == "windows-amd64" else "so"
            executable = "sfa-client.exe" if platform == "windows-amd64" else "sfa-client"
            for required in (
                "sfa-archipelago/mod.json",
                f"sfa-archipelago/lib/{platform}/mod.{suffix}",
                f"sfa-archipelago/client/{platform}/{executable}",
            ):
                if required not in names:
                    raise ValueError(f"Missing {required} in {source}")
            current = json.loads(archive.read("sfa-archipelago/mod.json"))
            if current.get("id") != "com.thatbran.sfa-archipelago" or current.get("version") != version:
                raise ValueError(f"Build input version mismatch: {source}")
            if manifest is not None and current != manifest:
                raise ValueError(f"Build input manifests differ: {source}")
            manifest = current
            for member in archive.infolist():
                if member.is_dir():
                    continue
                name = member.filename
                if not name.startswith("sfa-archipelago/"):
                    raise ValueError(f"Unexpected package root: {name}")
                for directory in ("lib", "client", "licenses"):
                    prefix = f"sfa-archipelago/{directory}/"
                    if name.startswith(prefix) and not name.startswith(prefix + platform + "/"):
                        raise ValueError(f"Wrong platform content in {source}: {name}")
                data = archive.read(member)
                if name == "sfa-archipelago/mod.json":
                    data = (json.dumps(current, indent=2, sort_keys=True) + "\n").encode("utf-8")
                if name in members and members[name][1] != data:
                    raise ValueError(f"Conflicting shared file: {name}")
                members[name] = (member, data)
    output.mkdir(parents=True, exist_ok=True)
    destination = output / f"foxhollow-archipelago-{version}.fox"
    for suffix in (".fox", ".zip"):
        target = destination.with_suffix(suffix)
        with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED) as archive:
            for name in sorted(members):
                member, data = members[name]
                member = copy(member)
                if suffix == ".fox":
                    member.filename = PurePosixPath(name).relative_to("sfa-archipelago").as_posix()
                archive.writestr(member, data)
        with zipfile.ZipFile(target) as archive:
            validate_package_members(archive.namelist())
            if archive.testzip() is not None:
                raise ValueError(f"Universal package integrity check failed: {target}")
        print(target)
    return destination


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--platform", choices=PLATFORMS)
    parser.add_argument("--apworld-only", action="store_true")
    parser.add_argument("--assemble", action="store_true")
    parser.add_argument("--parts-directory", type=Path)
    parser.add_argument("--local-test-min")
    args = parser.parse_args()
    policy = read_json(ROOT / "foxhollow-compatibility.json")
    check_manifests(policy)
    versions = read_json(ROOT / "versions.json")
    dist = ROOT / "dist"
    dist.mkdir(exist_ok=True)
    if sum((bool(args.platform), args.apworld_only, args.assemble)) != 1:
        parser.error("Select exactly one of --platform, --apworld-only or --assemble")
    if args.assemble:
        if args.local_test_min:
            parser.error("Universal release assembly requires the public compatibility minimum")
        assemble_packages(args.parts_directory or ROOT / "build/parts", dist, versions["native"])
        build_apworld(dist / "sfa.apworld")
        return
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
    (stage / "sfa-archipelago/mod.json").write_text(
        json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n"
    )
    shutil.copytree(ROOT / "build/client-dist/sfa-client", stage / "sfa-archipelago/client" / args.platform)
    assets = stage / "sfa-archipelago/assets"
    assets.mkdir()
    shutil.copy2(ROOT / "native/assets/ap-color.rgba8", assets / "ap-color.rgba8")
    shutil.copy2(ROOT / "native/assets/dim-return-pad.patch", assets / "dim-return-pad.patch")
    executable = (
        stage
        / "sfa-archipelago/client"
        / args.platform
        / ("sfa-client.exe" if extension == "dll" else "sfa-client")
    )
    if not executable.is_file():
        raise ValueError("The bundled client executable is missing")
    build_apworld(dist / "sfa.apworld")
    licenses = stage / "sfa-archipelago/licenses" / args.platform
    licenses.mkdir(parents=True)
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
    parts = ROOT / "build/parts"
    parts.mkdir(parents=True, exist_ok=True)
    output = parts / f"{prefix}{args.platform}.zip"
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
