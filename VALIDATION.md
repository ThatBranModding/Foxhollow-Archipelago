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
