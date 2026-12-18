# ID layout audit

Updated against main: native 0.0.177, APWorld 0.3.7, ID layout 2.

This intentionally changes all network item and location IDs. Generate a new seed and use the matching client/native mod. Existing seeds require their older release. YAML option names remain compatible with main.

Areas follow their first appearance in vanilla progression. Krazoa Palace is first because of the Krystal intro; its later Fox visits remain in the same block. Subsequent visits never receive separate area blocks. Within each subgroup, checks follow their vanilla route/progression order. Category boundaries take precedence over a single chronological ordering across unlike check types.

All empty slots remain reserved. Adding a new check must use an unused explicit ID; existing assignments must not move. New sanity options are not implemented by this pass.

## Area ranges

| Area | Range | Current checks |
|---|---:|---:|
| Krazoa Palace | 1000-1999 | 9 |
| ThornTail Hollow | 2000-2999 | 61 |
| SnowHorn Wastes | 3000-3999 | 29 |
| Ice Mountain | 4000-4999 | 4 |
| DarkIce Mines | 5000-5999 | 15 |
| Moon Mountain Pass | 6000-6999 | 14 |
| Volcano Force Point | 7000-7999 | 19 |
| Cape Claw | 8000-8999 | 22 |
| CloudRunner Fortress | 9000-9999 | 14 |
| Ocean Force Point | 10000-10999 | 10 |
| LightFoot Village | 11000-11999 | 18 |
| Walled City | 12000-12999 | 14 |
| Dragon Rock | 13000-13999 | 6 |

## Subgroups within every area

| Group | Offset within area |
|---|---:|
| Main progression | +0 through +99 |
| Other checks and shop | +100 through +199 |
| Fuel Cells | +200 through +299 |
| Bafomdads | +300 through +399 |
| Cheat Token wells | +400 through +499 |
| Crate sanity (reserved) | +500 through +599 |
| Tree sanity (reserved) | +600 through +699 |
| Rock sanity (reserved) | +700 through +799 |
| Plant sanity (reserved) | +800 through +899 |
| Additional checks (reserved) | +900 through +999 |

Existing assignments are retained. The thirteen checks added on main use unused IDs in their existing area and subgroup. WC1/WC2 labels and the OFP second-visit label retain the same IDs as their earlier names.

## Complete location list

### Krazoa Palace

**Main progression**

| ID | Location |
|---:|---|
| 1000 | KP: Release Spirit 2 |
| 1001 | KP: Release Spirit 3 |
| 1002 | KP: Release Spirit 4 |
| 1003 | KP: Release Spirit 5 |
| 1004 | KP: Obtain Spirit 6 |
| 1005 | KP: Release Spirit 6 |

**Bafomdads**

| ID | Location |
|---:|---|
| 1300 | KP: Krystal Intro Bafomdad Below |
| 1301 | KP: Dark Room BafomDad Crate |

### ThornTail Hollow

**Main progression**

| ID | Location |
|---:|---|
| 2000 | TTH: Fire Blaster Upgrade |
| 2001 | TTH Well: White GrubTub 1 |
| 2002 | TTH Well: White GrubTub 2 |
| 2003 | TTH Well: White GrubTub 3 |
| 2004 | TTH Well: White GrubTub 4 |
| 2005 | TTH Well: White GrubTub 5 |
| 2006 | TTH Well: White GrubTub 6 |
| 2007 | TTH: Feed Queen White GrubTubs |
| 2008 | TTH Well: Staff Booster Upgrade |
| 2009 | TTH: Portal Device Upgrade |
| 2010 | TTH: Queen Cave Portal Device Door |
| 2011 | TTH: WarpStone 100 Scarab Bag |

**Other checks and shop**

| ID | Location |
|---:|---|
| 2100 | TTH: Magic Upgrade above Store |
| 2101 | TTH Store: Rock Candy |
| 2102 | TTH Store: Hi-Tech Display Device |
| 2103 | TTH Store: Tricky Ball |
| 2104 | TTH Store: BafomDad Holder |
| 2105 | TTH Store: FireFly Lantern |
| 2106 | TTH Store: Snowhorn Artifact |
| 2107 | TTH Store: Map Cape Claw |
| 2108 | TTH Store: Map Ocean Force Point |
| 2109 | TTH Store: Map Krazoa Palace |
| 2110 | TTH Store: Map Dragon Rock |
| 2111 | TTH Store: Map ThornTail Hollow |
| 2112 | TTH Store: Map Moon Pass |
| 2113 | TTH Store: Map LightFoot Village |
| 2114 | TTH Store: Map DarkIce Mines |
| 2115 | TTH Store: Map CloudRunner Fortress |
| 2116 | TTH Store: Map Walled City |
| 2117 | TTH Store: Map SnowHorn Wastes |
| 2118 | TTH Store: Map Volcano Force Point |
| 2119 | TTH Store: Dumbledang Pod |
| 2120 | TTH Store: Dumbledang Pods (4) |
| 2121 | TTH Store: PukPuk Egg |
| 2122 | TTH Store: PukPuk Eggs (7) |
| 2123 | TTH Store: Bomb Spore |
| 2124 | TTH Store: GrubTub Fungus |
| 2125 | TTH Store: FireFly |
| 2126 | TTH Store: Fuel Cell |

**Fuel Cells**

| ID | Location |
|---:|---|
| 2200 | TTH: Queen Cave Fuel Cell |
| 2201 | TTH: Pillar Fuel Cell Left |
| 2202 | TTH: Pillar Fuel Cell Right |
| 2203 | TTH: Beside WarpStone Fuel Cell Left |
| 2204 | TTH: Beside WarpStone Fuel Cell Right |
| 2205 | TTH: Waterfall Cave Fuel Cell Center |
| 2206 | TTH: Waterfall Cave Fuel Cell Left |
| 2207 | TTH: Waterfall Cave Fuel Cell Right |
| 2208 | TTH: Waterfall Cave Fuel Cell Back |
| 2209 | TTH: South Cave Fuel Cell Center |
| 2210 | TTH: South Cave Fuel Cell Right |
| 2211 | TTH: South Cave Fuel Cell Left |
| 2212 | TTH: Above Store Fuel Cell Left |
| 2213 | TTH: Above Store Fuel Cell Right |
| 2214 | TTH: Entrance to LFV Fuel Cell Right |
| 2215 | TTH: Entrance to LFV Fuel Cell Left |
| 2216 | TTH Well: Fuel Cell Left |
| 2217 | TTH Well: Fuel Cell Right |

**Bafomdads**

| ID | Location |
|---:|---|
| 2300 | TTH: Dig BafomDad near Store |
| 2301 | TTH: Dig BafomDad near Queen Cave |
| 2302 | TTH: Dig BafomDad in Entrance to LFV |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 2400 | TTH Store: Cheat Token Well |

### SnowHorn Wastes

**Main progression**

| ID | Location |
|---:|---|
| 3000 | SHW: Feed Alpine Root 1 |
| 3001 | SHW: Feed Alpine Root 2 |
| 3002 | SHW: Rescue GateKeeper |
| 3003 | SHW: Give SnowHorn Golden Alpine Root |
| 3004 | SHW: Test of Strength |

**Other checks and shop**

| ID | Location |
|---:|---|
| 3100 | SHW: Magic Upgrade |
| 3101 | SHW: Dig Alpine Root near Campfire |
| 3102 | SHW: Dig Alpine Root near Fallen Tree |
| 3103 | SHW: Dig Egg near Water Spout |
| 3104 | SHW: Dig in Cave past Gate |

**Fuel Cells**

| ID | Location |
|---:|---|
| 3200 | SHW: Ice Block Fuel Cell Left |
| 3201 | SHW: Ice Block Fuel Cell Right |
| 3202 | SHW: Water Platform Fuel Cell Left |
| 3203 | SHW: Water Platform Fuel Cell Right |
| 3204 | SHW: Dig Cave near Entrance Fuel Cell |
| 3205 | SHW: Path to TTH Booster Fuel Cell Left |
| 3206 | SHW: Path to TTH Booster Fuel Cell Right |
| 3207 | SHW: Blast Tree past Gate Fuel Cell Left |
| 3208 | SHW: Blast Tree past Gate Fuel Cell Right |
| 3209 | SHW: River past Gate Cheat Well Fuel Cell |
| 3210 | SHW: River Ledge past Gate Fuel Cell Center |
| 3211 | SHW: River Ledge past Gate Fuel Cell Right |
| 3212 | SHW: River Ledge past Gate Fuel Cell Left |
| 3213 | SHW: Behind Strength Shrine Gate Fuel Cell Left |
| 3214 | SHW: Behind Strength Shrine Gate Fuel Cell Right |

**Bafomdads**

| ID | Location |
|---:|---|
| 3300 | SHW: Dig BafomDad near Entrance |
| 3301 | SHW: Dig Cave BafomDad near Entrance |
| 3302 | SHW: Blast Tree past Gate BafomDad |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 3400 | SHW: Frozen Lake Underwater Cheat Token Well |

### Ice Mountain

**Fuel Cells**

| ID | Location |
|---:|---|
| 4200 | IM: Cheat Well Fuel Cell |
| 4201 | IM: Race Cave Fuel Cell Front |
| 4202 | IM: Race Cave Fuel Cell Back |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 4400 | IM: Bomb Wall Near Cannon Cheat Token Well |

### DarkIce Mines

**Main progression**

| ID | Location |
|---:|---|
| 5000 | DIM: Release Entrance SnowHorn |
| 5001 | DIM: Rescue Injured SnowHorn |
| 5002 | DIM: Feed Injured SnowHorn |
| 5003 | DIM: Shackle Key Chest |
| 5004 | DIM: Enemy Gate Cog Chest |
| 5005 | DIM: Hut Cog Chest |
| 5006 | DIM: Ice Cog Chest |
| 5007 | DIM: Fire Puzzle Reward |
| 5008 | DIM: Silver Key Chest |
| 5009 | DIM: Gold Key Chest |
| 5010 | DIM: Open Silver Cell |
| 5011 | DIM: Open Gold Cell |
| 5012 | DIM: Defeat Boss Galdon |

**Other checks and shop**

| ID | Location |
|---:|---|
| 5100 | DIM: Dig Alpine Root in Entrance Hut |
| 5101 | DIM: Dig Alpine Root in Boulder Path |

### Moon Mountain Pass

**Main progression**

| ID | Location |
|---:|---|
| 6000 | MMP: Ground Quake Upgrade |
| 6001 | MMP: Test of Combat |

**Fuel Cells**

| ID | Location |
|---:|---|
| 6200 | MMP: Entrance Wind Draft North Fuel Cell |
| 6201 | MMP: Entrance Wind Draft South Fuel Cell |
| 6202 | MMP: Barrel Hill Fuel Cell |
| 6203 | MMP: Behind Fort Fuel Cell |
| 6204 | MMP: Meteorite Area Fuel Cell |
| 6205 | MMP: Cheat Well near Combat Shrine Fuel Cell |
| 6206 | MMP: Beside Combat Shrine Fuel Cell |

**Bafomdads**

| ID | Location |
|---:|---|
| 6300 | MMP: BafomDad Ledge near Fort |
| 6301 | MMP: BafomDad in Moon Seed Zone |
| 6302 | MMP: Meteorite Area BafomDad |
| 6303 | MMP: Cheat Well BafomDad |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 6400 | MMP: Krazoa Shrine Moon Seed Ledge Cheat Token Well |

### Volcano Force Point

**Main progression**

| ID | Location |
|---:|---|
| 7000 | VFP: Freeze Blast Upgrade |
| 7001 | VFP: Insert Fire SpellStone 1 |
| 7002 | VFP: Insert Fire SpellStone 2 |

**Fuel Cells**

| ID | Location |
|---:|---|
| 7200 | VFP: Freeze Blast Alcove Fuel Cell Left |
| 7201 | VFP: Freeze Blast Alcove Fuel Cell Right |
| 7202 | VFP: Disguise Alcove Fuel Cell Left |
| 7203 | VFP: Disguise Alcove Fuel Cell Right |
| 7204 | VFP: Below Bridge Fuel Cell |
| 7205 | VFP: Cheat Well Fuel Cell Left |
| 7206 | VFP: Cheat Well Fuel Cell Right |
| 7207 | VFP: Round Room Ledge Fuel Cell |
| 7208 | VFP: Warp Room Fuel Cell |
| 7209 | VFP: Second Visit Fuel Cell 1 |
| 7210 | VFP: Second Visit Fuel Cell 2 |
| 7211 | VFP: Second Visit Fuel Cell 3 |

**Bafomdads**

| ID | Location |
|---:|---|
| 7300 | VFP: BafomDad Cell |
| 7301 | VFP: BafomDad Disguise Cell |
| 7302 | VFP: BafomDad Cheat Well |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 7400 | VFP: Moon Seed Ledge Cheat Token Well |

### Cape Claw

**Main progression**

| ID | Location |
|---:|---|
| 8000 | CC: BribeClaw |
| 8001 | CC: Give HighTop Gold Bars |
| 8002 | CC: Rescue CloudRunner |
| 8003 | CC: Fire Gem from LightFoot |
| 8004 | CC: Fire Gem behind Waterfall |

**Other checks and shop**

| ID | Location |
|---:|---|
| 8100 | CC: Dig Gold Bar near HighTop |
| 8101 | CC: Dig Gold Bar behind Bramble |
| 8102 | CC: Dig Gold Bar before Bramble |
| 8103 | CC: Dig Gold Bar near CloudRunner Cell |
| 8104 | CC: Magic Upgrade |

**Fuel Cells**

| ID | Location |
|---:|---|
| 8200 | CC: Transition Bottom Platform Fuel Cell |
| 8201 | CC: Transition Bottom Waterfall Fuel Cell |
| 8202 | CC: Transition Bottom Weeds Fuel Cell |
| 8203 | CC: Drop from Bridge Fuel Cell |
| 8204 | CC: Drop from Deck Fuel Cell |
| 8205 | CC: Dig in Back Cave Fuel Cell |
| 8206 | CC: Poison Room Fuel Cell Left |
| 8207 | CC: Poison Room Fuel Cell Right |

**Bafomdads**

| ID | Location |
|---:|---|
| 8300 | CC: Dig BafomDad middle of Water |
| 8301 | CC: Poison Room BafomDad |
| 8302 | CC: Magic Cave Rock BafomDad |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 8400 | CC: Cannon Wall Under Wooden Walkway Cheat Token Well |

### CloudRunner Fortress

**Main progression**

| ID | Location |
|---:|---|
| 9000 | CRF: Entrance Platform Race |
| 9001 | CRF: Explode Prison Ceiling |
| 9002 | CRF: Rescue Gradabug |
| 9003 | CRF: Red Crystal Chest |
| 9004 | CRF: Green Crystal Chest |
| 9005 | CRF: Blue Crystal Chest |
| 9006 | CRF: Rescue Queen CloudRunner |
| 9007 | CRF: Defeat Boss SharpClaw Race |
| 9008 | CRF: Reactivate Wind Lifts |

**Bafomdads**

| ID | Location |
|---:|---|
| 9300 | CRF: Cage BafomDad |
| 9301 | CRF: Cell BafomDad |
| 9302 | CRF: BafomDad on Back Crates |
| 9303 | CRF: BafomDad near Boss Door |
| 9304 | CRF: BafomDad in Dark Room |

### Ocean Force Point

**Main progression**

| ID | Location |
|---:|---|
| 10000 | OFP: Insert Water SpellStone 1 |
| 10001 | OFP: Insert Water SpellStone 2 |

**Fuel Cells**

| ID | Location |
|---:|---|
| 10200 | OFP: Small Platform Fuel Cell Left |
| 10201 | OFP: Small Platform Fuel Cell Right |
| 10202 | OFP: Warp Platform Fuel Cell Left |
| 10203 | OFP: Warp Platform Fuel Cell Right |
| 10204 | OFP: Booster Ledge Fuel Cell Left |
| 10205 | OFP: Booster Ledge Fuel Cell Right |

**Bafomdads**

| ID | Location |
|---:|---|
| 10300 | OFP: Second Visit Upper Ledge BafomDad |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 10400 | OFP: Electric Floor Portal Room Cheat Token Well |

### LightFoot Village

**Main progression**

| ID | Location |
|---:|---|
| 11000 | LFV: Entrance Baby Quest |
| 11001 | LFV: Forest Baby Quest |
| 11002 | LFV: Underground Baby Quest |
| 11003 | LFV: Tracking Test |
| 11004 | LFV: Test of Strength |
| 11005 | LFV: Test of Fear |

**Other checks and shop**

| ID | Location |
|---:|---|
| 11100 | LFV: Dig Triangle Block |
| 11101 | LFV: Dig Square Block |
| 11102 | LFV: Dig Circle Block |

**Fuel Cells**

| ID | Location |
|---:|---|
| 11200 | LFV: Entrance Booster Ledge Right |
| 11201 | LFV: Entrance Booster Ledge Left |
| 11202 | LFV: Forest near Chief Fuel Cell |
| 11203 | LFV: Forest Cheat Well Fuel Cell |
| 11204 | LFV: Lone Hut Fuel Cell Left |
| 11205 | LFV: Lone Hut Fuel Cell Right |

**Bafomdads**

| ID | Location |
|---:|---|
| 11300 | LFV: BafomDad Entrance Booster Ledge |
| 11301 | LFV: Forest Cheat Well BafomDad |

**Cheat Token wells**

| ID | Location |
|---:|---|
| 11400 | LFV: Forest Booster Ledge Cheat Token Well |

### Walled City

**Main progression**

| ID | Location |
|---:|---|
| 12000 | WC1: Gold Tooth Chest |
| 12001 | WC1: Silver Tooth Chest |
| 12002 | WC1: Defeat Boss RedEye King |
| 12003 | WC: Super Ground Quake Upgrade |
| 12004 | WC2: Collect Sun Stone |
| 12005 | WC2: Collect Moon Stone |
| 12006 | WC2: Place Sun Stone |
| 12007 | WC2: Place Moon Stone |
| 12008 | WC2: Test of Knowledge |
| 12009 | WC1: Open Central Chamber |

**Bafomdads**

| ID | Location |
|---:|---|
| 12300 | WC: BafomDad Near Arwing Dig Spot |
| 12301 | WC: BafomDad Across Bridge Dig Spot |
| 12302 | WC: BafomDad Behind Sun Temple Cave |
| 12303 | WC: BafomDad Near Bomb Plant Cave |

### Dragon Rock

**Main progression**

| ID | Location |
|---:|---|
| 13000 | DR: Defeat Boss Drakor |
| 13001 | DR: Free EarthWalker |
| 13002 | DR: Free HighTop |
| 13003 | DR: Free CloudRunner |

**Bafomdads**

| ID | Location |
|---:|---|
| 13300 | DR: BafomDad HighTop Cage Bottom |
| 13301 | DR: BafomDad Near CloudRunner Cage |

## Complete item list

Item types remain at 14000-14999, after all area blocks. Reserved item groups remain empty.

### Staff powers and abilities (14000-14099)

| ID | Item |
|---:|---|
| 14000 | Staff |
| 14001 | Fire Blaster |
| 14002 | Staff Booster |
| 14003 | Freeze Blast |
| 14004 | Ground Quake |
| 14005 | SharpClaw Disguise |
| 14006 | Portal Device |
| 14007 | Super Ground Quake |
| 14008 | Tricky (Progressive) |

### Krazoa Spirits (14100-14199)

| ID | Item |
|---:|---|
| 14100 | Krazoa Spirit 2 |
| 14101 | Krazoa Spirit 3 |
| 14102 | Krazoa Spirit 4 |
| 14103 | Krazoa Spirit 5 |
| 14104 | Krazoa Spirit 6 |

### SpellStones (14200-14299)

| ID | Item |
|---:|---|
| 14200 | Fire SpellStone 1 |
| 14201 | Water SpellStone 1 |
| 14202 | Fire SpellStone 2 |
| 14203 | Water SpellStone 2 |

### Access and key items (14300-14399)

| ID | Item |
|---:|---|
| 14300 | Dinosaur Planet Access |
| 14301 | DarkIce Mines Access |
| 14302 | CloudRunner Fortress Access |
| 14303 | Walled City Access |
| 14304 | Dragon Rock Access |
| 14305 | Rock Candy |
| 14306 | Hi-Tech Display Device |
| 14307 | Tricky Ball |
| 14308 | BafomDad Holder |
| 14309 | FireFly Lantern |
| 14310 | SHW Alpine Root |
| 14311 | SnowHorn Artifact |
| 14312 | Gate Key |
| 14313 | Entrance Bridge Cog |
| 14314 | White GrubTub |
| 14315 | Bomb Plant |
| 14316 | Scarab Bag (Progressive) |
| 14317 | DIM Alpine Root |
| 14318 | SharpClaw Fort Bridge Cogs |
| 14319 | DIM Shackle Key |
| 14320 | Dinosaur Horn |
| 14321 | DIM Silver Key |
| 14322 | DIM Gold Key |
| 14323 | Moon Pass Key |
| 14324 | Moon Seed |
| 14325 | Gold Bars |
| 14326 | Fire Gem |
| 14327 | CRF Power Key |
| 14328 | CRF Light Gem (Progressive) |
| 14329 | CloudRunner Flute |
| 14330 | LightFoot Village Gate |
| 14331 | Triangle Block Platforms |
| 14332 | Square Block Platforms |
| 14333 | Circle Block Platforms |
| 14334 | Gold Tooth |
| 14335 | Silver Tooth |
| 14336 | Sun Stone |
| 14337 | Moon Stone |
| 14338 | FireFly |

### Useful upgrades (14400-14499)

| ID | Item |
|---:|---|
| 14400 | HP Upgrade |
| 14401 | MP Upgrade |

### Filler and refills (14500-14599)

| ID | Item |
|---:|---|
| 14500 | Fuel Cell |
| 14501 | Health Refill |
| 14502 | Magic Refill |
| 14503 | 10 Scarabs |
| 14504 | 20 Scarabs |
| 14505 | 50 Scarabs |

### Traps (reserved) (14600-14699)

Reserved; no current item types.

### Internal and event items (14700-14799)

| ID | Item |
|---:|---|
| 14700 | Victory |

### Item expansion (reserved) (14800-14899)

Reserved; no current item types.

### Future item types (reserved) (14900-14999)

Reserved; no current item types.

## Machine-readable audit

- [Location old-to-new IDs](audit/location-id-migration.csv)
- [Item old-to-new IDs](audit/item-id-migration.csv)
- [Explicit grouped layout](worlds/sfa/id_layout.py)

The client requires ID layout 2 and native 0.0.163 or newer. APWorld 0.2.x seeds remain incompatible with this branch. Main gameplay changes, native Foxhollow UI, check rules, food-room purchases and nearby PDA identification are retained.

The galleon intro gold-key check uses unused ID 1100 in the intro/Krazoa Palace block. Every existing item and location ID is retained.
