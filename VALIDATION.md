# Validation

Prepared on 19 October 2026 for native 0.0.102 and APWorld 0.2.14-dev291.

Windows x64 validation completed locally:

- 30 Python tests passed, including eight solo/two-player option combinations, filled and beatable worlds, well prerequisites, receipt persistence, deferred delivery and DeathLink deduplication.
- Three native suites passed five consecutive runs, covering the bridge, overlay chat, ground and Arwing deaths, remote-death echo prevention, scarab delivery, wallet limits and reconnect behaviour.
- A real local AP server with two SFA client contexts passed cross-slot well rewards and DeathLink delivery.
- The frozen companion passed an isolated AP server/native protocol session including purchase, scarab delivery, DeathLink, reconnect, restart, progression and shutdown.
- All 62 existing item IDs and 206 existing location IDs were preserved. Three scarab items and eight well checks were added without duplicate IDs.
- Foxhollow latest-stable verification confirmed 1.0.22. The new public native symbols were found in its official source.
- K5 fan regression coverage confirms the original 72-unit radius excludes the approach at 90 units and the boundary at 72, admits the player inside it, and preserves stale-fan ownership handling. Lift strength remains 280.

The release matrix is Windows x64, Linux x64 and macOS ARM64. macOS uses mod.so. Linux and macOS compilation and gameplay require their CI runners; neither is claimed as locally verified. The K5 radius correction still requires an in-game traversal check.

The README, installed game, local engine checkout and existing seeds/saves were not changed. Overlay and multiplayer provider implementations are excluded; their public interfaces remain. CrateSanity is excluded.

The subsequent Linux and macOS CI logs exposed a missing platformdirs dependency during AP authentication. requirements-build.txt now pins platformdirs, the companion explicitly bundles its platform backends, and packaging collects its MIT license. A new subprocess test exercises Archipelago cache-path initialization on every runner, including Windows where normal authentication can otherwise bypass it. All 31 Python tests passed in a fresh virtual environment installed exclusively from requirements-build.txt. The frozen companion build and dependency archive check passed locally. The GitHub workflow uses Node 24 action versions; a fresh hosted run is still needed to verify Linux and macOS execution.

Native 0.0.103 and APWorld dev292 correct the Portal Device cave trigger from map-file coordinates to the Hollow's placed world coordinates (offset -7680, -3200, confirmed from retail global map data). The cave and approach activate act 5 while leaving restores the previous act. Native tests cover cave/approach entry, unrelated areas, cave return, every previous act and no automatic reward. The obsolete release-K3 tracker alias is removed without changing location IDs. Super Ground Quake logic now requires normal Ground Quake: the Gold Tooth chest needs both, ordinary quake checks require normal quake, and Super Ground Quake alone cannot detonate bomb plants. The combined update passes 33 Python tests and all three native suites. In-game traversal remains to be checked.
