# Third-party notices

The SFA world derives from MichelFenouil's SFA Archipelago project under MIT. Its license is preserved in `worlds/sfa/LICENSE` and the root license.

The companion uses Archipelago core source under MIT. Its original notice is in `client/runtime/LICENSE`. Runtime preparation copies the required modules from the exact revision in `dependencies.json`.

The Foxhollow mod API originates in Foxhollow under CC0 1.0. Its license is preserved in `native/FOXHOLLOW-LICENSE` and included in packages.

The overlay and shared multiplayer-chat headers are interface consumers. The overlay provider and multiplayer implementation are separate projects and are not distributed here. Their own repositories and packages retain their implementation dependencies and licenses.

Python dependency licenses are collected in `licenses/python` when packaging. PyInstaller's bootloader exception allows the bundled companion to retain its own license; the applicable notice and exception are included.

Certifi provides Mozilla's CA certificate bundle for the companion's secure WebSocket connections. Its license is included under licenses/python/certifi in release packages.

The colour Archipelago icon is copyright 2022 Krista Corkos and Christopher Wilson, licensed under Creative Commons Attribution-NonCommercial 4.0 International (https://creativecommons.org/licenses/by-nc/4.0/). Original assets and the supplied licence are in native/assets. The in-game texture is a resized, padded GX RGBA8 conversion of color-icon.png.
