import os
from pathlib import Path

root = Path(SPECPATH).parent
runtime = Path(os.environ["SFA_BUILD_RUNTIME"])
a = Analysis(
    [str(root / "client/headless_client.py")],
    pathex=[str(runtime)],
    binaries=[],
    datas=[
        (str(runtime / "worlds/sfa/archipelago.json"), "runtime/worlds/sfa"),
        (str(runtime / "worlds/sfa/assets/icon.png"), "runtime/worlds/sfa/assets"),
    ],
    hiddenimports=["platformdirs.unix", "platformdirs.macos", "platformdirs.windows"],
    hookspath=[],
    hooksconfig={},
    runtime_hooks=[],
    excludes=["kivy", "tkinter", "matplotlib"],
    noarchive=False,
    optimize=0,
)
pyz = PYZ(a.pure)
exe = EXE(
    pyz,
    a.scripts,
    [],
    exclude_binaries=True,
    name="sfa-client",
    debug=False,
    bootloader_ignore_signals=False,
    strip=False,
    upx=False,
    console=False,
    disable_windowed_traceback=False,
    argv_emulation=False,
    target_arch=None,
    codesign_identity=None,
    entitlements_file=None,
)
coll = COLLECT(exe, a.binaries, a.datas, strip=False, upx=False, name="sfa-client")
