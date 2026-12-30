# Building

Use Python 3.12, CMake 3.25 or newer, and a C11/C++17 compiler. Windows requires Visual Studio 2022 or newer with x64 C++ tools. Build Linux and macOS packages on their native architecture.

## Prepare

```sh
python -m venv .venv
```

Activate with `.venv\Scripts\Activate.ps1` in PowerShell or `source .venv/bin/activate` in a Unix shell.

```sh
python -m pip install -r requirements-build.txt
python tools/check_foxhollow_release.py --check-latest
python tools/fetch_dependencies.py
```

Only the pinned Archipelago core is fetched.

## Windows x64

```powershell
cmake -S native -B build/native -A x64
cmake --build build/native --config Release
ctest --test-dir build/native -C Release --output-on-failure
```

## Linux x64

```sh
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```

## macOS ARM64

```sh
cmake -S native -B build/native -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
```

The Mach-O output must remain named `mod.so` under `lib/macos-arm64`.

## Companion and packages

```sh
python tools/validate_source.py
python -m unittest discover -s tests -v
python tools/build_client.py
python tools/test_client_bundle.py
python tools/package.py --platform windows-amd64
```

Use `linux-amd64` or `macos-arm64` on those hosts. PyInstaller builds a native executable, so each platform must be compiled on its target operating system. The platform packaging command writes an intermediate `build/parts/<platform>.zip`. Collect all three intermediate ZIPs in `build/parts`, then run `python tools/package.py --assemble`. The final downloads are `dist/foxhollow-archipelago-1.0.0.fox`, `dist/foxhollow-archipelago-1.0.0.zip` and `dist/sfa.apworld`. The shared .fox package contains all three native libraries, platform-specific companions and licenses. The separate `dist/sfa.apworld` download belongs in Archipelago's `custom_worlds` folder. Install the optional multiplayer mod separately.

To build only the APWorld:

```sh
python tools/package.py --apworld-only
```

Packaging refuses to overwrite `build/packages/<platform>`. Use a clean package staging directory for another build.

## Compatibility policy

Before every public update:

```sh
python tools/check_foxhollow_release.py --update
python tools/check_foxhollow_release.py --check-latest
```

This records the official latest stable release and updates the public mod manifest. CI rejects an older recorded minimum. Local developer tests may deliberately override only a generated package:

```sh
python tools/package.py --platform windows-amd64 --local-test-min 1.0.21
```

That produces a `local-test-` archive without changing source manifests or installed mods. GitHub builds do not use this override.

An existing Archipelago checkout can supply the runtime:

```sh
python tools/build_client.py --archipelago-source /path/to/Archipelago
```

GitHub Actions uploads the .fox package, mod ZIP and `sfa.apworld` directly, without an additional archive wrapper. Publishing a GitHub release triggers the tested platform builds and attaches all three files as separate release assets.

The .fox file is a ZIP-compatible archive with mod.json, lib/, client/, assets/ and licenses/ directly at its root, without a wrapping mod directory, for uploading to the Foxhollow mod launcher. The ZIP contains the same files inside a sfa-archipelago/ folder for manual installation. Both mod archives contain all three platforms and exclude the separately supplied APWorld. The shared mod keeps native libraries in `lib/windows-amd64`, `lib/linux-amd64` and `lib/macos-arm64`. Bundled clients and their dependencies live under `client/<platform>`; the mod chooses the current platform automatically. CI removes its temporary platform-input artifacts after the shared downloads have uploaded successfully.
