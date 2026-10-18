import argparse
import datetime
import json
import os
from pathlib import Path
import re
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
POLICY = ROOT / "foxhollow-compatibility.json"
MANIFESTS = (ROOT / "native/mod.json",)


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def latest_release(repository):
    headers = {"User-Agent": "Foxhollow-Archipelago", "Accept": "application/vnd.github+json"}
    if os.environ.get("GITHUB_TOKEN"):
        headers["Authorization"] = "Bearer " + os.environ["GITHUB_TOKEN"]
    request = urllib.request.Request(
        f"https://api.github.com/repos/{repository}/releases/latest", headers=headers
    )
    with urllib.request.urlopen(request, timeout=30) as response:
        release = json.load(response)
    if release.get("draft") or release.get("prerelease"):
        raise ValueError("The latest endpoint did not return a stable release")
    if not re.fullmatch(r"v?\d+\.\d+\.\d+", release["tag_name"]):
        raise ValueError("Unsupported stable release version: " + release["tag_name"])
    return release


def check_manifests(policy):
    for path in MANIFESTS:
        manifest = read_json(path)
        if manifest["compatibility"]["port"]["min"] != policy["minimum_version"]:
            raise ValueError(f"{path.relative_to(ROOT)} does not match the recorded minimum")
        if manifest["compatibility"]["abi"] != policy["abi"]:
            raise ValueError(f"{path.relative_to(ROOT)} does not match the recorded ABI")


def main():
    parser = argparse.ArgumentParser()
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--check-latest", action="store_true")
    modes.add_argument("--update", action="store_true")
    args = parser.parse_args()
    policy = read_json(POLICY)
    if args.check_latest or args.update:
        release = latest_release(policy["repository"])
        version = release["tag_name"].removeprefix("v")
        if args.update:
            policy.update(
                minimum_version=version,
                release_tag=release["tag_name"],
                release_url=release["html_url"],
                published_at=release["published_at"],
                checked_at=datetime.date.today().isoformat(),
            )
            POLICY.write_text(json.dumps(policy, indent=2) + "\n", encoding="utf-8")
            for path in MANIFESTS:
                manifest = read_json(path)
                manifest["compatibility"]["port"]["min"] = version
                path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
        elif version != policy["minimum_version"]:
            raise ValueError(
                f"Latest stable Foxhollow is {version}; recorded minimum is "
                f"{policy['minimum_version']}. Run python tools/check_foxhollow_release.py --update."
            )
    check_manifests(policy)
    print("Foxhollow minimum:", policy["minimum_version"], policy["release_url"])


if __name__ == "__main__":
    main()
