# Wells, scarab rewards and DeathLink

Eight cheat-token wells are randomized checks. Each purchase costs 20 scarabs and retains its area and local access requirements. These checks require a newly generated seed; existing seeds are not modified.

Scarab Rewards and DeathLink are separate YAML options, both disabled by default. Scarab Rewards adds 10, 20 and 50 Scarabs to the filler pool. A player can receive these rewards even when their own pool option is disabled. Rewards respect the current wallet capacity; excess scarabs are lost.

DeathLink shares deaths on foot and in Arwing combat. Incoming deaths wait for safe gameplay, and remote deaths do not echo back. Loading, cutscenes and menus defer delivery. Pending remote deaths are coalesced.

The K5 wind lift size fix

# WarpStone spirit selection

Native 0.0.108 provides a controller menu when choosing Krazoa Palace from the WarpStone's hand. It lists owned, unreleased K2–K5. Use the control stick or D-pad Up/Down, A to travel and B to cancel. Choosing K5 works while another spirit is still waiting for its release prerequisites. The existing K2–K4 arrivals and K5 Arwing arrival remain in use. A separate return-for-General-Scales choice remains available after K5 release until that check is completed. K6 is excluded and retains its WC2 endgame requirements. This native-only change works with existing seeds and uses the Overlay API for a fixed, borderless panel with highlighted rows and no window title bar. The panel does not capture controller input.

The chooser temporarily wraps the active WarpStone callback during sequence updates, so it can coexist with Cutscene Skip without requiring the WarpStone callback to have an exported name. It restores both callbacks before returning to the engine.

# CloudRunner Fortress prison exit

The prison exit no longer needs its Fire Blaster target shot. The client keeps its opening switch active, including on existing saves after connection. The prison-to-main-area logic no longer requires Fire Blaster. Other fortress puzzles retain their own ability requirements.

The Ice Mountain cheat-token well shares the access requirements of the adjacent Cheat Well Fuel Cell, plus a scarab bag for the 20-scarab purchase. It does not require Bomb Plant, Fire Blaster or Ground Quake.
