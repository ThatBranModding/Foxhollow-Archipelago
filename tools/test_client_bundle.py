import os
from pathlib import Path
import subprocess
import tempfile

from PyInstaller.archive.readers import CArchiveReader

ROOT = Path(__file__).resolve().parents[1]


def main():
    executable = (
        ROOT
        / "build/client-dist/sfa-client"
        / ("sfa-client.exe" if os.name == "nt" else "sfa-client")
    )
    archive = CArchiveReader(str(executable)).open_embedded_archive("PYZ.pyz")
    for module in (
        "platformdirs",
        "platformdirs.unix",
        "platformdirs.macos",
        "platformdirs.windows",
        "apmw.multiserver.gamespackagecache",
        "certifi",
    ):
        if module not in archive.toc:
            raise RuntimeError(f"Bundled runtime dependency is missing: {module}")
    if not (executable.parent / "_internal/certifi/cacert.pem").is_file():
        raise RuntimeError("Bundled secure WebSocket certificates are missing")
    with tempfile.TemporaryDirectory() as state:
        result = subprocess.run(
            [str(executable), "--help"],
            env=dict(os.environ, SFA_AP_STATE_DIR=state),
            timeout=45,
            capture_output=True,
            text=True,
        )
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)
    print("Bundled companion startup passed")


if __name__ == "__main__":
    main()
