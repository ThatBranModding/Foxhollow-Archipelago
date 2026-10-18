import argparse
import os
import subprocess
import sys

from fetch_dependencies import ROOT, prepare_runtime


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--archipelago-source")
    parser.add_argument("--prepare-only", action="store_true")
    args = parser.parse_args()
    runtime = prepare_runtime(args.archipelago_source)
    if args.prepare_only:
        print(runtime)
        return
    environment = dict(os.environ, SFA_BUILD_RUNTIME=str(runtime))
    subprocess.run(
        [
            sys.executable,
            "-m",
            "PyInstaller",
            "--noconfirm",
            "--clean",
            "--distpath",
            str(ROOT / "build/client-dist"),
            "--workpath",
            str(ROOT / "build/pyinstaller"),
            str(ROOT / "client/sfa-client.spec"),
        ],
        cwd=ROOT,
        env=environment,
        check=True,
    )


if __name__ == "__main__":
    main()
