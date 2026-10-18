import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    executable = (
        ROOT
        / "build/client-dist/sfa-client"
        / ("sfa-client.exe" if os.name == "nt" else "sfa-client")
    )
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
