import argparse
import io
import json
from pathlib import Path
import shutil
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def fetch_source(entry, destination):
    marker = destination / ".source-revision"
    if marker.exists():
        if marker.read_text().strip() != entry["revision"]:
            raise ValueError(f"Dependency revision mismatch in {destination}")
        return destination
    destination.mkdir(parents=True, exist_ok=True)
    if any(destination.iterdir()):
        raise ValueError(f"Refusing to replace existing dependency files in {destination}")
    url = f"https://codeload.github.com/{entry['repository']}/zip/{entry['revision']}"
    request = urllib.request.Request(url, headers={"User-Agent": "Foxhollow-Archipelago"})
    with urllib.request.urlopen(request, timeout=90) as response:
        archive = zipfile.ZipFile(io.BytesIO(response.read()))
    for member in archive.infolist():
        relative = Path(*Path(member.filename).parts[1:])
        target = (destination / relative).resolve()
        if not target.is_relative_to(destination.resolve()):
            raise ValueError("Unsafe archive path")
        if member.is_dir() or not relative.parts:
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(archive.read(member))
    marker.write_text(entry["revision"] + "\n")
    print("Fetched", entry["repository"], entry["revision"])
    return destination


def prepare_runtime(archipelago_source=None):
    lock = json.loads((ROOT / "dependencies.json").read_text())
    source = (
        Path(archipelago_source).resolve()
        if archipelago_source
        else fetch_source(lock["archipelago"], ROOT / "build/dependencies/archipelago")
    )
    runtime = ROOT / "build/client-runtime"
    runtime.resolve().relative_to((ROOT / "build").resolve())
    if runtime.exists():
        shutil.rmtree(runtime)
    files = json.loads((ROOT / "client/runtime-files.json").read_text())
    for relative in files:
        target = runtime / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source / relative, target)
    shutil.copytree(ROOT / "client/runtime", runtime, dirs_exist_ok=True)
    shutil.copytree(
        ROOT / "worlds/sfa",
        runtime / "worlds/sfa",
        dirs_exist_ok=True,
        ignore=shutil.ignore_patterns("__pycache__", "*.pyc"),
    )
    return runtime


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--archipelago-source")
    args = parser.parse_args()
    print("Prepared client runtime:", prepare_runtime(args.archipelago_source))


if __name__ == "__main__":
    main()
