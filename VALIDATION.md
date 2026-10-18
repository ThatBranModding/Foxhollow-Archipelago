# Validation

Prepared on 18 October 2026 from native 0.0.101 and APWorld 0.2.14-dev290.

Windows x64 checks completed locally:

- Native mod and bridge/chat tests: 2/2 passed, including optional multiplayer chat integration and fallback.
- Distribution, world registration, native save-field and inventory reconciliation checks: 14/14 passed.
- Native backend and retained runtime hook regression checks: 31/31 passed.
- Frozen companion startup and an isolated AP server/native bridge session passed, covering connection, chat, inventory policy, checks, reconnect, progression conditions and shutdown.
- Public minimum-version check confirmed Foxhollow 1.0.22 against its official latest-stable endpoint.
- APWorld and Windows package integrity passed. Provider implementations and emulator clients are excluded.

The public release matrix matches Foxhollow's published targets: Windows x64, Linux x64 and macOS ARM64. The extra Linux ARM64 target has been removed.

The first Actions run reached Python tests on Windows and Linux but failed when test imports activated Archipelago's interactive dependency updater. The tests now disable the updater before importing CommonClient, and CI also sets SKIP_REQUIREMENTS_UPDATE. A subprocess regression passed with pkg_resources blocked, no inherited skip setting and closed stdin.

The macOS native bridge test failed because it expected a partial TCP message to arrive in one immediate nonblocking poll. Socket tests now use bounded polling with a short scheduling delay. Both native tests passed twenty consecutive runs on Windows after this change. A fresh Actions run is still needed to verify the fixes on Mac and Linux; gameplay on those platforms is not represented as locally verified.

The overlay provider is maintained separately. Its Windows x64 build and five tests passed during this source update. Archipelago retains matching overlay API headers and the optional multiplayer chat API headers, without either provider implementation.

Native 0.0.101 removes numbered development labels from logs, exposes every unspent Cape Claw gold bar, and uses a bounded act-5 override around the Portal Device cave. It restores the previous Hollow act after leaving, including after a cave return. The egg game and opening sequence are marked complete without granting the Portal Device or its check. The cave is available on the first Hollow visit without releasing K3.

APWorld dev290 removes the Portal Device check's K3 release rule and standardizes boss check names as Defeat Boss followed by the boss name. Numeric location and item identifiers remain unchanged.

The local game installation and developer engine checkout were not updated. The new cave route passed simulated native and client tests; it still requires an in-game traversal check. Linux and macOS gameplay have not been tested.

Cross-platform packaging permits the macOS companion's Python dynamic libraries while rejecting mod.dylib in Foxhollow's native library directory. These archive checks passed on Windows; they do not establish Mac or Linux runtime compatibility.
