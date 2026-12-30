# Wells, scarab rewards and DeathLink

Eight cheat-token wells are randomized checks. Each purchase costs 20 scarabs and retains its area and local access requirements. These checks require a newly generated seed; existing seeds are not modified.

Scarab Rewards and DeathLink are separate YAML options, both disabled by default. Scarab Rewards adds 10, 20 and 50 Scarabs to the filler pool. A player can receive these rewards even when their own pool option is disabled. Rewards respect the current wallet capacity; excess scarabs are lost.

DeathLink shares deaths on foot and in Arwing combat. Incoming deaths wait for safe gameplay, and remote deaths do not echo back. Loading, cutscenes and menus defer delivery. Pending remote deaths are coalesced.

The K5 wind lift size fix

# WarpStone spirit selection

Native 0.0.108 provides a controller menu when choosing Krazoa Palace from the WarpStone's hand. It lists owned, unreleased K2â€“K5. Use the control stick or D-pad Up/Down, A to travel and B to cancel. Choosing K5 works while another spirit is still waiting for its release prerequisites. The existing K2â€“K4 arrivals and K5 Arwing arrival remain in use. A separate return-for-General-Scales choice remains available after K5 release until that check is completed. K6 is excluded and retains its WC2 endgame requirements. This native-only change works with existing seeds and uses the Overlay API for a fixed, borderless panel with highlighted rows and no window title bar. The panel does not capture controller input.

The chooser temporarily wraps the active WarpStone callback during sequence updates, so it can coexist with Cutscene Skip without requiring the WarpStone callback to have an exported name. It restores both callbacks before returning to the engine.

# CloudRunner Fortress prison exit

The prison exit no longer needs its Fire Blaster target shot. The client keeps its opening switch active, including on existing saves after connection. The prison-to-main-area logic no longer requires Fire Blaster. Other fortress puzzles retain their own ability requirements.

The Ice Mountain cheat-token well shares the access requirements of the adjacent Cheat Well Fuel Cell, plus a scarab bag for the 20-scarab purchase. It does not require Bomb Plant, Fire Blaster or Ground Quake.

# Hollow connecting-area resources

Queen-cave actor refresh waits until the engine has loaded the cave terrain and has room for its associated resources. Loading the Hollow no longer preloads a separate cave resource pack. This leaves texture and model slots available for the shop and other neighbouring areas.

# Strength-gate fuel-cell isolation

The two SHW fuel cells behind the Strength Shrine gate use native pickup events tied to their placements. The retail flag shared with the Walled City Arwing BafomDad reveal no longer awards the SHW check or hides its fuel cell. Both checks retain their existing location IDs and access rules. Use native 0.0.111 with the rebuilt companion. Previously submitted checks and delivered rewards remain unchanged.

Walled City has a shared Across Bridge region requiring Ground Quake and two Progressive Tricky upgrades. The far-side BafomDads, both tooth chests, Super Ground Quake pedestal, boss and route to the Sun/Moon palaces inherit it. The Arwing-side dig spot retains its existing access rule.

APWorld dev297 separates the central temple from the far side of the bridge. Ground Quake and Tricky x2 open the central temple, where talking to Tricky's dad raises the bridge. RedEye King uses the central temple region. Act 2 stone placements and the raised shrine route use the act 2 central temple region; Sun/Moon stone collection remains in the palace region. WC2 goal conditions are unchanged.

Native 0.0.112 / APWorld dev298 adds CC: BribeClaw, SHW: Give SnowHorn Golden Alpine Root and TTH: Queen Cave Portal Device Door. The root hand-in requires SnowHorn Artifact after reaching SHW through its normal route, including Rock Candy. The portal door requires Portal Device. BribeClaw completion accepts the retail permanent paid/passed flag, including the game's Staff Booster bypass. Existing seeds keep their original locations; the three new checks require generation with dev298.

Vanilla LightFoot Village tree-code access is available to Universal Tracker's glitch state without weakening normal generation or AP-item-only entrance mode. Block-platform items remain progression because they unlock checks. Portal-cave routing completes the old NPC follow-up conversation before its sequence can replay, retains the egg-game skip and restores the previous act on leaving. Unused legacy cave-act and egg-sequence constants have been removed.

Release downloads contain one shared .fox mod package, a ZIP with the same mod files inside sfa-archipelago/, and a separate sfa.apworld. The mod manifest and lib/, client/, assets/ and licenses/ directories are directly at the package root. License and attribution files are retained under licenses/<platform>/. Release artifacts exclude checksum sidecars and private repository metadata. The separate --apworld-only command remains available for tracker-only packaging.

APWorld dev299 removes the extra Tricky requirement from the SnowHorn Artifact hand-in while retaining its SHW entrance region requirements. CC BribeClaw requires paying 25 scarabs, without a Staff Booster alternative in normal logic. The HighTop hand-in requires all four Gold Bars plus either Staff Booster or the 25-scarab bribe (one Progressive Scarab Bag upgrade). The retail guard still opens normally after payment; no permanent closure is introduced. Regression coverage verifies the artifact hand-in needs no extra Tricky upgrade beyond the first Tricky item inherited from the SHW route and fails without Rock Candy; the bribe works without Booster; both Gold Bar access alternatives work and still require the fourth bar.

APWorld dev300 removes the inherited Tricky requirement from the Ice Mountain to SnowHorn Wastes route. From ThornTail Hollow, Rock Candy alone provides this route. The SnowHorn Artifact hand-in requires the artifact after reaching SHW, with no Tricky upgrade required. Individual Tricky actions, such as digging Alpine Roots, keep their own Tricky requirements. A minimal inventory regression verifies this route and hand-in without Tricky, confirms digging stays blocked, and confirms removing Rock Candy blocks the route.

Native 0.0.113 / APWorld dev301 keeps the midpoint KP return pad usable for Fox while AP routing is enabled, including visits before K2 has been released. Retail warlock Transporter placement 0x4977D is the K3/K4 arrival pad (warp 0x22) and returns to TTH via warp 0x0F. Its enable bit 0xF44 is read as enabled only in KP for AP Fox. No saved gate or spirit bit is written. Existing transporter prompt, outbound animation and return destination remain native. Tests cover acts 1 through 6, no spirits or release checks, native flag reset, Krystal, non-KP maps, disabled routing and unchanged final-release guards.

Native 0.0.114 / APWorld dev302 updates Archipelago support to 0.6.8. The APWorld now declares 0.6.8 as its minimum and the bundled client uses official release commit 54803be064fc7e80c4628777ed0b46a9390f255f. Runtime packaging includes the new apmw multiserver data-package cache and Launcher helper dependencies. Certifi 2026.2.25 and its certificate bundle are included for secure wss:// connections. No game requirements, location IDs, item IDs, native bridge protocol or standalone SFA launcher registration are changed.

Relevant upstream 0.6.8 changes include Rule Builder hash-collision and empty-conjunction fixes, an AtLeast combinator for future rule composition, batched restrictive fill, safer DeathLink handling, session-state reset when changing seeds or slots, manifest load diagnostics and a YAML quantity option for repeated player slots. These are upstream capabilities and fixes, rather than new SFA gameplay options. Official release notes: https://github.com/ArchipelagoMW/Archipelago/releases/tag/0.6.8

Native 0.0.116 / APWorld dev304 grants every map from the start in all shop modes. All Items retains six normal item checks and twelve map purchase checks, tracked independently from map ownership. No Maps retains six item checks; Nothing removes shop checks and precollects shop items. Shop stock and sale beams wait for AP settings before evaluating purchases, so owned maps do not hide unchecked map slots during connection. The legacy serialized All Items value "all" remains accepted by Universal Tracker.

Native 0.0.117 / APWorld dev305 previews scouted rewards on physical pickups and shop stock. Rewards for other players, including other SFA slots, use the colour Archipelago emblem. Local rewards use native game icons, including individual staff powers, the Tricky head and Sun/Moon Stones. Enabled shop descriptions show the reward and recipient. Scouting does not create hints. Pickup collision, prices, purchase checks and inventory ownership retain their existing rules. Native icon textures are released after they stop being used.

Item appearances share the renderer with Play as Krystal and use the current map transform, including parented objects and matrix overrides. HD text and texture packs remain supported.

# Force Point Temple act progression

After the post-placement exit teleport arrives outside a Force Point Temple, placing its first SpellStone prepares act 2 for the next visit. VFP handles its return teleport into its own exterior map and refreshes the act-specific objects there, so holding both Fire SpellStones supports immediate consecutive visits. Fire and Ocean use the same rule without changing the act during placement or awarding the second placement. Re-entering also repairs older saves left in act 1 after their first placement.

Force Point recovery also handles loading a save directly at the temple entrance, including when the AP client connects after the area has loaded. Previously completed first placements prepare act 2 and refresh the native entrance objects.

# Cape Claw main and temporary acts

Cape Claw starts in act 2. After the first Ocean SpellStone placement, leaving Cape Claw prepares act 3 for the next visit; the second placement keeps that later state. Its local act-1 zones capture and restore the interrupted act instead of forcing act 2. The former act-2 Ocean entrance workaround is removed. The waterfall Fire Gem check retains its own water-level event and is never completed by this routing.

# Reusable Ocean entrance and Cape Claw water state

Cape Claw now keeps act 2 as its main act for both Ocean visits. Existing local act-1 zones still restore their interrupted act. Once the original Ocean entrance is opened and Water SpellStone 1 is placed, it can be reused for the second visit. Return entry restores the three temple object groups disabled by the exit sequence without clearing other groups or puzzle progress. The waterfall Fire Gem check controls its normal water event: premature flood/completion flags are suppressed and repaired while that check remains incomplete. No check or Fire Gem is granted by the repair.

# Permanent Force Point entrance access

Once opened, both Force Point entrance gates stay open after either SpellStone hand-in. Older saves with completed hand-ins recover their entrance gate. Returning after the second placement restores the usable second temple act and its entry object groups without resetting puzzle completion or granting another SpellStone. Initial unopened entrances retain their normal opening requirements.

Cape Claw water height stays at its pre-check state until the waterfall Fire Gem check is completed. The saved water flag remains available outside Cape Claw for Krazoa Palace act 6; completing the check restores normal water animation behavior.

After the first Fire SpellStone placement, the Volcano Force Point entrance uses the standard A interaction without consuming another stone. Ocean Force Point reuses its original automatic entrance after the first Water SpellStone placement. Revisits keep the first interior act until the second SpellStone is held; completed second placements retain access to act 2.

Each Volcano Force Point entrance displays the A-button marker only after its matching Fire SpellStone placement. The second-visit entrance retains its Fire SpellStone 2 interaction until that stone is placed, while the first placement removes the completed orb-lock requirement from both entrance variants. The second-visit center pedestal accepts activation only through its nearby act-2 interaction while Fire SpellStone 2 is held; unrelated writes cannot pre-arm its cutscene. Crossing the doorway restores the interior or exterior object groups directly, including the interior group containing the second-visit fuel cells, instead of relying on repeatable toggles. Before either Fire SpellStone placement, VFP restores act 1 so the entrance orb-lock sequences can run even when both stones are already owned. Existing orb hits are retained. First entry still requires the original lock-completion flag and the matching carried stone.

Crossing the Volcano Force Point doorway explicitly restores the exterior object group on the outside and unloads it on the inside, independent of its previous saved or streamed state.

Returning outside VFP restores doorway groups 1, 2 and 22 and disables interior group 3, correcting the reported 0x40000C state to exterior 0x400006 while preserving unrelated groups.

VFP exterior groups also recover during ordinary safe gameplay updates near the outer doorway, without relying on a trigger crossing. The doorway position is retained if its anchor object unloads.
# Fuel-free Arwing travel

Flights require only the matching area access item. Fuel Cells have filler classification and no travel or progression requirement. The usual 42 Fuel Cells remain in the item pool and retain their inventory display. Dinosaur Planet Access remains a starting item; no random starting-area option is added. Existing item and location IDs are unchanged. New seeds use the new access-only rules with existing YAML files.


# LightFoot test completion

Tracking Test and Test of Strength read their full 16-bit saved results. Tracking requires a nonzero time below 2 minutes 30 seconds; Strength requires a recorded win time. Saved passing results are recognised after reconnecting without replaying either challenge. IDs and generation requirements are unchanged.

# DIM cage return warp and cell access

A cyan floor ring marks the return point beside the DIM cages at the selected corner. Approach it and press A to open a borderless Yes/No confirmation for returning to the DIM entrance. No is selected first; B cancels. The warp uses the existing DIM Arwing return loading sequence and does not complete checks or consume keys.

Access to DIM Bottom no longer requires Fire Blaster or the DIM Gold Key. Existing route requirements remain: DarkIce Mines Access, Entrance Bridge Cog, two DIM Alpine Roots, two Progressive Tricky items, Dinosaur Horn and Staff Booster. The Gold Key Chest is available there without Fire Blaster. The Silver and Gold cells additionally require their respective keys. Galdon and the Silver Key Chest retain their own Fire Blaster requirements.

DIM: Open Gold Cell is a new check for Belina Te's cell, using its actual opening flag rather than its animation latch. It is included in newly generated seeds. Existing seeds can use the return warp immediately; adding a check to an existing server seed is not supported. Existing location IDs and YAML options are unchanged.

Native 0.0.137 corrects the DIM return marker to use map-relative rendering coordinates and adds a raised cyan ring above the ground ring. The existing A-button confirmation and return destination are unchanged.

Native 0.0.138 replaces the DIM return rings with a solid, textured pad copied from the player’s editor extraction. Stand on the pad and press A for the existing Yes/No return confirmation. The copy has independent return handling; the original pad remains unchanged.

Native 0.0.139 fixes the DIM pad’s compatibility with Play As Krystal’s asset-loader hook. Confirming the pad now places the player beside the DIM Arwing without its landing cutscene. The post-Galdon return and other Arwing arrivals retain their existing behaviour.

Native 0.0.145 matches Bafomdad appearances against collection and activation flags, including the Dragon Rock crate checks. Existing check IDs are unchanged. OFP: Second Visit Upper Ledge BafomDad uses its collection flag and the same item appearance system.

APWorld 0.2.23 generates four HP Upgrades, increasing the normal three-heart start to seven hearts when all four are received. Existing generated seeds keep their original item pools.

Native 0.0.146 moves the DIM cage return pad 20 units away from the wall and eight units from the ledge without changing its height or scale. On the pad, the Warp A prompt takes priority over Tricky; his floating marker is hidden until you step off. A opens the native Arwing confirmation menu with "Teleport to the start of Darkice Mines?", A teleports and B cancels. The return lands beside the DIM Arwing without its arrival cutscene.

Native 0.0.148 lowers the pad's floating native A marker to 35 units above the interaction origin. Its complete pose is applied after target feedback and before rendering, preserving the normal spin. The return has no departure or arrival animation and lands directly beside the DIM Arwing after confirmation. The source KP pad, teleport IDs and APWorld 0.2.23 are unchanged.

Native 0.0.150 fixes left-stick navigation in the WarpStone Krazoa spirit chooser. The game supplies processed menu direction events (-1, 0 or +1); the chooser now uses those events directly, retaining the game's dead zone and repeat timing alongside D-pad controls. The on-screen hint names both input methods. Existing item/location IDs, APWorld 0.2.23 and seed logic are unchanged.


# Walled City visits and final Palace flight

Native 0.0.158 / APWorld 0.2.25 makes both Walled City visits available with Walled City Access. Selecting Walled City on the world map opens a native destination list. Left stick or D-pad changes the highlighted visit, A selects it and continues to the normal briefing, and B returns to the world map. Each visit retains its own local check requirements.

The Sun Stone check requires Ground Quake, Portal Device, Fire Blaster, Freeze Blast, Hi-Tech Display Device and two Progressive Tricky items. The Moon Stone check requires Ground Quake, Portal Device, Fire Blaster and Hi-Tech Display Device. Neither requires central-temple access. The full Krazoa Spirit 5 Test of Knowledge check requires Walled City Access, Sun Stone, Moon Stone, two Progressive Tricky items, Freeze Blast and Fire Blaster. It has no final-goal or Spirit 6 prerequisite.

When the configured SpellStone and Krazoa Spirit goals are met and Spirit 6 is owned, selecting Dinosaur Planet offers Krazoa Palace or Thorntail Hollow in the same native destination-list style. A selects the highlighted destination; B returns to the world map. Both choices retain the normal Dinosaur Planet flight. Palace arrives in act 6; Thorntail Hollow retains its normal arrival even when Spirit 6 is owned.

The Spirit 6 release pedestal itself remains disabled until the configured goals are met, including an early act-6 arrival after Shrine 6. Reconnecting or obtaining the final required item enables it without requiring another Test of Knowledge completion. For a release-mode Spirit goal, the final release supplies the final required spirit. Existing generated seeds retain their generated access rules; the new logic applies to newly generated seeds. Item and location IDs are unchanged.


Native 0.0.159 / APWorld 0.2.26 labels act-specific Walled City checks WC1 or WC2. The two tooth checks and RedEye King use WC1; Sun/Moon collection and placement and Test of Knowledge use WC2. Super Ground Quake and all four Bafomdads keep WC because they are shared. All location IDs and access rules are unchanged.

Each Walled City arrival clears pending Ground Quake button requests and their temporary puzzle-running flags before the native controller reads them. A button hit in act 2 cannot start an act-1 tooth timer after changing visits. Completed tooth puzzles, collected checks and ordinary button presses during the current visit are preserved.


# Rescue, power and chamber checks

Native 0.0.160 / APWorld 0.2.27 adds DR: Free EarthWalker, DR: Free HighTop, DR: Free CloudRunner, CRF: Reactivate Wind Lifts and WC1: Open Central Chamber. These use the saved rescue, restored-power and completed-beacon flags rather than conversation, button or animation latches. Earlier progress is recognised when a seed contains the checks. Existing location IDs are unchanged. New checks require a newly generated seed.

EarthWalker freeing requires Dragon Rock Access and the Staff. HighTop additionally requires Fire Blaster and Staff Booster. CloudRunner additionally requires Freeze Blast and two Progressive Tricky items. Restoring the fortress wind lifts requires CloudRunner Fortress Access, the Power Key, SharpClaw Disguise, three Progressive Light Gems and the Staff. Opening the WC1 central chamber requires Walled City Access, Ground Quake and two Progressive Tricky items.

# Optional food-room shop checks

Shop Locations: All Items includes eight one-time food-room shop slots: Dumbledang Pod, Dumbledang Pods (4), PukPuk Egg, PukPuk Eggs (7), Bomb Spore, GrubTub Fungus, FireFly and Fuel Cell. Each purchase charges its negotiated price, gives its randomized check reward and sells out. The food's original healing or consumable reward is suppressed. The No Map and Nothing shop modes retain normal repeatable food purchases. The unused Moon Seed shop row is not added.

Food stock uses the existing scouted-reward appearance system: local rewards show their native item icons and foreign rewards show the Archipelago emblem, with the recipient shown in its description. The first eighteen shop slots keep their original ordering and masks; older seeds retain their existing stock and check IDs. Native mod 0.0.160 or newer is required for seeds with food-room checks.

Native 0.0.161 / APWorld 0.2.28 includes the food-room slots under Shop Locations: All Items. The separate food-room toggle is removed. When approaching a loaded randomized item, the native PDA help display identifies the nearest reward within range, including its recipient. Hidden, purchased and unloaded item displays are excluded. Menus and cutscenes retain their normal UI.

Native 0.0.162 / APWorld 0.2.29 uses standard numeric choice definitions throughout the SFA options. Shop Locations defaults to All Items in both Options Creator and exported YAML. Existing named YAML choices and saved seed options retain their meanings. Spirit-count help states the actual 0-5 range, and endgame help describes the Spirit 6 pedestal gate rather than an obsolete WC2 gate.

Native 0.0.162 / APWorld 0.2.29 uses standard numeric choice definitions throughout the SFA options. Shop Locations defaults to All Items in both Options Creator and exported YAML. Existing named YAML choices and saved seed options retain their meanings. Spirit-count help states the actual 0-5 range, and endgame help describes the Spirit 6 pedestal gate rather than an obsolete WC2 gate.

Native 0.0.164 / APWorld 0.3.1 limits automatic reward identification to enabled shop stock using the native Buy interaction range. PDA descriptions replace the separate help-text definition requested by the minimap renderer, including the item name and recipient. The general nearby-item scanner is removed, so normal world pickups retain their original PDA behavior.

Native 0.0.165 keeps the sixteen regional inventory icon textures resident across areas. The native inventory, equipped-item HUD, item popups and randomized world/shop displays share the same texture-loading override. Icon data is read from the running game's own files, without loading a different map or replacing its active texture banks.

The intro galleon gold key below deck is a location check, not an item. The below-deck doors and Krazoa Palace gold-key door are opened independently. Collecting the key sends the check, and starting Fox sweeps it if missed. Escape closes Archipelago chat even when its input is not focused.

Purchase logic uses the starting 10-scarab wallet without a bag upgrade, then the 50, 100 and 200-scarab capacities. Cheap shop checks therefore appear as reachable in Universal Tracker once Thorntail Hollow is accessible.

Randomized shop FireFly purchases keep their original interaction identity and native purchase sequence while showing the randomized reward icon without FireFly particles. This prevents the purchase from placing Fox below the shop floor.

Area-access rewards use the parchment map sprite from the Thorntail shop. Fuel Cell rewards retain the Fuel Cell icon.


# Resident reward icons

Native 0.0.170 and APWorld 0.3.5 keep every mapped reward icon resident across map changes and inventory loads. Dungeon access rewards use the shop map sprite. FireFly uses the glowing FireFly sprite, while FireFly Lantern keeps its lantern sprite. MP Upgrade uses a bar assembled at runtime from the game's HUD textures; Magic Refill retains its magic sprite. The client negotiates the new MP icon with the native bridge and uses the previous sprite with older native builds. Missing HUD components also fall back safely.


These changes retain ID layout 2 and do not alter item pools, location IDs, progression rules, or seed settings.


# SnowHorn return route

The two pressure gates guarding the TTH/SnowHorn water-current lever stay open during Archipelago play, allowing the Staff lever to be reached without Progressive Tricky. The lever still reverses the current normally. The Fire Blaster passage is unchanged. Logic includes the Staff route from TTH to SnowHorn Wastes and its water-spout area without relying on repeat Ice Mountain races. Native 0.0.171 and APWorld 0.3.6 keep the existing item and location IDs.

WC: BafomDad Across Bridge Dig Spot requires Walled City Access, Ground Quake and two Progressive Tricky upgrades through its region route. It does not require Bomb Plant ownership; the check is a Tricky dig spot.

Native 0.0.172 corrects the SnowHorn tunnel pressure-gate signal from 0.0.171. Both request and pose flags read as activated during AP play; the native model sequence raises the gates rather than leaving them down. Current reversal and the separate Fire Blaster gate remain native.


Native 0.0.175 narrows the SnowHorn gate collision bypass to the two barrier lines. It preserves the separate ledge and wall-climb lines that share the same controller parameters. The broad collision override from 0.0.174 is replaced.

Native 0.0.176 attempted a loading-plane workaround for the SnowHorn shortcut. It is superseded by 0.0.177 because the actual shortcut bypasses those planes. APWorld 0.3.7 requires at least one Progressive Tricky for WC: BafomDad Near Arwing Dig Spot, in addition to its existing area and local requirements. Item and location IDs are unchanged.

Native 0.0.177 replaces the 0.0.176 loading-plane workaround with a resource handoff at the actual gap between the two opened SnowHorn tunnel gates. Going north preloads Thorntail Hollow; going south preloads SnowHorn Wastes. The normal water-route triggers remain native. The handoff also requests terrain and actor streaming refresh.

APWorld 0.3.8 and the bundled client in native 0.0.178 require one Progressive Tricky for DR: BafomDad Near CloudRunner Cage. Dragon Rock Access, Fire Blaster, Freeze Blast and Staff Booster remain required. Item and location IDs are unchanged.

Native 0.0.179 keeps VFP entrance-door object group 2 enabled on the interior side while retaining interior group 3. Exterior groups 1 and 22 still follow the doorway side. The return-door sequence retains its door actors instead of targeting an unloaded doorway.

Native 0.0.180 adds a local-only "Press T to open chat" message on each main-menu entry. It appears in the existing chat notification display, is retained when the internal shared chat attaches later, and never enters either outgoing chat queue. It includes the VFP return-door fix from 0.0.179.

Native 0.0.181 restores the VFP return-door fanfare when the native exit stream1481 is unavailable, using the working VFP entry stream1409. The fallback runs only inside an accepted return-door update after a Fire SpellStone placement; successful native playback and other audio requests remain untouched. Cutscene Skip continues to suppress the fanfare; no cue is queued after a skipped sequence.

VFP return visits after placing Fire SpellStone 2 rebuild the first-room object group once, after loading settles and while the player is on the entrance floor. This refreshes both upper moving platforms without changing placement, puzzle or collected-check flags.

SnowHorn Wastes first-visit logic now requires Rock Candy for access through the Thorntail Hollow current tunnel, alongside Staff. This accounts for the tunnel entrance gate remaining closed until the initial Ice Mountain and SnowHorn visit. Dig checks continue to require one Progressive Tricky.

Walled City Act 2 underground entry requires Ground Quake and two Progressive Tricky upgrades. Both stone-placement checks and the route onward to Krazoa Shrine 5 inherit this entry rule. Each placement still requires only its own stone, and collecting the stones retains its separate palace rules.

Distribution downloads are separate: one shared .fox package contains all three platforms with mod.json at its root, a ZIP provides the same contents inside sfa-archipelago/, and sfa.apworld is supplied independently. CI uploads all three files directly without another ZIP wrapper. Publishing a GitHub release runs the tested builds and attaches the .fox, ZIP and standalone APWorld.

Mod version 1.0.0 packages Windows, Linux and macOS in one shared archive. Platform-specific client folders prevent Linux and macOS executables from overwriting each other. The client launcher also accepts the previous single-client layout for existing local installations.
