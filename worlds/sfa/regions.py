from __future__ import annotations

from enum import Enum
from typing import TYPE_CHECKING

from BaseClasses import Region
from rule_builder.options import OptionFilter
from rule_builder.rules import CanReachLocation, Has, HasAll, HasAllCounts, HasAny, True_

from .constants import SFAEvent, SFAFullGameEvent
from .items import UT_GLITCH_LOGIC
from .options import LightfootEntrance
from .rules import CanBuy, CanExplodeBombPlant, CanGoDarkRoom, CanGrowMoonSeed, GoalRequirements

if TYPE_CHECKING:
    from .world import SFAWorld


class SFARegion(Enum):

    WORLDMAP = "World Map"
    TH = "ThornTail Hollow"
    IM = "Ice Mountain"
    SW_WATERSPOUT = "SnowHorn Wastes - Water Spout"
    SW_ENTRANCE = "SnowHorn Wastes - Entrance"
    SW_GATE = "SnowHorn Wastes - Behind Gate"
    TH_WELL = "ThornTail Hollow - Well"
    TH_WELL_BOTTOM = "ThornTail Hollow - Dark Well Bottom"
    LFV_ENTRANCE = "LightFoot Village - Entrance"
    LFV_MAIN = "LightFoot Village - Main Area"
    MMP = "Moon Mountain Pass"
    MMP_METEORITE = "Moon Mountain Pass - Meteorite Area"
    MMP_SHRINE = "Moon Mountain Pass - Krazoa Shrine"
    DIM_ENTRANCE = "DarkIce Mines - Entrance"
    DIM_FORT = "DarkIce Mines - SharpClaw Fort"
    DIM_BOTTOM = "DarkIce Mines - Bottom"
    VFP = "Volcano Force Point"
    VFP_PAST_BRIDGE = "Volcano Force Point - Past Bridge"
    VFP_WARP_ROOM = "Volcano Force Point - Warp Room"
    KP_ENTRANCE = "Krazoa Palace - Entrance"
    KP_MAIN = "Krazoa Palace - Main Area"
    CC_TRANSITION = "Cape Claw Transition"
    CC_OPEN = "Cape Claw Open Area"
    CC_POST_QUEST = "Cape Claw Post Gold Bar Quest"
    CRF_LANDING = "CloudRunner Fortress - Landing Pad"
    CRF_PRISON = "CloudRunner Fortress - Prison"
    CRF_MAIN = "CloudRunner Fortress - Central Area"
    CRF_POWERED = "CloudRunner Fortress - With Power"
    OFP_ENTRANCE = "Ocean Force Point - Entrance"
    WC = "Walled City"
    WC_CENTRAL_TEMPLE = "Walled City - Central Temple"
    WC_SECOND_TEMPLE = "Walled City - Act 2 Central Temple"
    WC_ACROSS_BRIDGE = "Walled City - Across Bridge"
    WC_PALACES = "Walled City - Sun and Moon Palaces"
    WC_MOON_PALACE = "Walled City - Moon Palace"
    SHW_KRAZOA4 = "SnowHorn Wastes - Krazoa Shrine 4"
    VFP_SECOND = "Volcano Force Point - Second SpellStone"
    DR = "Dragon Rock"
    OFP_SECOND = "Ocean Force Point - Second SpellStone"
    WC_KRAZOA5 = "Walled City - Krazoa Shrine 5"
    KP_ENDGAME = "Krazoa Palace - Endgame"
    FINAL_BATTLE = "Final Battle"


def create_all_regions(world: SFAWorld) -> None:

    sfa_region_list = [Region(region.value, world.player, world.multiworld) for region in SFARegion]
    world.multiworld.regions += sfa_region_list


def connect_regions(world: SFAWorld) -> None:

    world_map = world.get_region(SFARegion.WORLDMAP.value)
    thorntail_hollow = world.get_region(SFARegion.TH.value)
    ice_mountain = world.get_region(SFARegion.IM.value)
    sw_water_spout = world.get_region(SFARegion.SW_WATERSPOUT.value)
    sw_entrance = world.get_region(SFARegion.SW_ENTRANCE.value)
    sh_well = world.get_region(SFARegion.TH_WELL.value)
    sh_well_bottom = world.get_region(SFARegion.TH_WELL_BOTTOM.value)
    sw_gate = world.get_region(SFARegion.SW_GATE.value)
    lfv_entrance = world.get_region(SFARegion.LFV_ENTRANCE.value)
    lfv_main = world.get_region(SFARegion.LFV_MAIN.value)
    moon_mountain_pass = world.get_region(SFARegion.MMP.value)
    mmp_meteorite = world.get_region(SFARegion.MMP_METEORITE.value)
    mmp_shrine = world.get_region(SFARegion.MMP_SHRINE.value)
    dim_entrance = world.get_region(SFARegion.DIM_ENTRANCE.value)
    dim_fort = world.get_region(SFARegion.DIM_FORT.value)
    dim_bottom = world.get_region(SFARegion.DIM_BOTTOM.value)
    vfp = world.get_region(SFARegion.VFP.value)
    vfp_past_bridge = world.get_region(SFARegion.VFP_PAST_BRIDGE.value)
    vfp_warp_room = world.get_region(SFARegion.VFP_WARP_ROOM.value)
    krazoa_palace_entrance = world.get_region(SFARegion.KP_ENTRANCE.value)
    krazoa_palace_main = world.get_region(SFARegion.KP_MAIN.value)
    cc_transition = world.get_region(SFARegion.CC_TRANSITION.value)
    cc_open = world.get_region(SFARegion.CC_OPEN.value)
    cc_post_quest = world.get_region(SFARegion.CC_POST_QUEST.value)
    cloudrunner_fortress_landing = world.get_region(SFARegion.CRF_LANDING.value)
    cloudrunner_fortress_prison = world.get_region(SFARegion.CRF_PRISON.value)
    cloudrunner_fortress_main = world.get_region(SFARegion.CRF_MAIN.value)
    cloudrunner_fortress_powered = world.get_region(SFARegion.CRF_POWERED.value)
    ofp_entrance = world.get_region(SFARegion.OFP_ENTRANCE.value)
    walled_city = world.get_region(SFARegion.WC.value)
    wc_central_temple = world.get_region(SFARegion.WC_CENTRAL_TEMPLE.value)
    wc_second_temple = world.get_region(SFARegion.WC_SECOND_TEMPLE.value)
    wc_across_bridge = world.get_region(SFARegion.WC_ACROSS_BRIDGE.value)
    wc_palaces = world.get_region(SFARegion.WC_PALACES.value)
    wc_moon_palace = world.get_region(SFARegion.WC_MOON_PALACE.value)
    shw_krazoa4 = world.get_region(SFARegion.SHW_KRAZOA4.value)
    vfp_second = world.get_region(SFARegion.VFP_SECOND.value)
    dragon_rock = world.get_region(SFARegion.DR.value)
    ofp_second = world.get_region(SFARegion.OFP_SECOND.value)
    wc_krazoa5 = world.get_region(SFARegion.WC_KRAZOA5.value)
    kp_endgame = world.get_region(SFARegion.KP_ENDGAME.value)
    final_battle = world.get_region(SFARegion.FINAL_BATTLE.value)

    world_map.connect(thorntail_hollow, "Fly to Planet", Has("Dinosaur Planet Access"))
    thorntail_hollow.connect(
        ice_mountain,
        "WarpStone to Ice Mountain",
        Has("Rock Candy"),
    )
    ice_mountain.connect(
        sw_water_spout,
        "Race down to SnowHorn Wastes",
        True_(),
    )

    sw_water_spout.connect(
        sw_entrance,
        "SW - Water Spout to Entrance",
        True_(),
    )
    thorntail_hollow.connect(
        sw_entrance,
        "Return to SnowHorn Wastes through Current Tunnel",
        Has("Staff") & Has("Rock Candy"),
    )
    sw_entrance.connect(sw_water_spout, "SW - Entrance to Water Spout", True_())
    thorntail_hollow.connect(sh_well, "Tunnel to Well", Has("Tricky (Progressive)"))
    sh_well.connect(
        sh_well_bottom,
        "Descend to Well Bottom",
        Has("Staff Booster") & CanExplodeBombPlant() & CanGoDarkRoom(),
    )
    sw_entrance.connect(sw_gate, "Pass SnowHorn Gate", Has("Gate Key"))
    thorntail_hollow.connect(lfv_entrance, "Access to LightFoot Village", Has("Staff"))
    lfv_entrance.connect(
        lfv_main,
        "Enter LightFoot Village",
        Has("LightFoot Village Gate")
        | OptionFilter(LightfootEntrance, "always_open")
        | Has(UT_GLITCH_LOGIC, options=[OptionFilter(LightfootEntrance, "vanilla")]),
    )
    thorntail_hollow.connect(
        moon_mountain_pass,
        "Entrance to Moon Mountain Pass",
        CanExplodeBombPlant(),
    )

    world_map.connect(
        dim_entrance,
        "Fly to DarkIce Mines",
        Has("DarkIce Mines Access"),
    )

    dim_entrance.connect(
        dim_fort,
        "Enter SharpClaw Fort",
        HasAllCounts({"Entrance Bridge Cog": 1, "DIM Alpine Root": 2, "Tricky (Progressive)": 2}),
    )
    dim_fort.connect(
        dim_bottom,
        "Descend to DarkIce Mines Bottom",
        HasAll("Dinosaur Horn", "Staff Booster")
        & Has("Tricky (Progressive)", 2),
    )
    moon_mountain_pass.connect(vfp, "Access Volcano Force Point", Has("Moon Pass Key"))
    moon_mountain_pass.connect(
        mmp_meteorite,
        "Access Meteorite Area",
        Has("Moon Pass Key") & CanGrowMoonSeed() & CanExplodeBombPlant(),
    )
    mmp_meteorite.connect(
        mmp_shrine,
        "Access behind Meteorite to Krazoa Shrine",
        Has("Tricky (Progressive)", 2) & Has("Freeze Blast"),
    )
    vfp.connect(vfp_past_bridge, "Cross VFP Bridge", Has("Fire SpellStone 1"))
    vfp_past_bridge.connect(
        vfp_warp_room,
        "Access VFP Past Puzzles",
        Has("Fire Blaster") & Has("Tricky (Progressive)", 2) & Has("Freeze Blast"),
    )
    thorntail_hollow.connect(
        krazoa_palace_entrance,
        "Warp to Krazoa Palace with Spirit 2",
        Has("Rock Candy") & Has("Krazoa Spirit 2"),
    )
    thorntail_hollow.connect(
        krazoa_palace_main,
        "Warp to Krazoa Palace Main Room with any other Spirit",
        Has("Rock Candy") & HasAny("Krazoa Spirit 3", "Krazoa Spirit 4", "Krazoa Spirit 5"),
    )
    krazoa_palace_entrance.connect(
        krazoa_palace_main,
        "Enter Krazoa Palace Main Area",
        Has("Fire Blaster") & CanGoDarkRoom(),
    )

    lfv_entrance.connect(cc_transition, "Access Cape Claw Transition", CanBuy(60))
    cc_transition.connect(cc_open, "Access Cape Claw Open Area", True_())
    cc_open.connect(
        cc_post_quest, "Access Cape Claw Post Gold Bar Quest", Has(SFAEvent.HIGHTOP_GOLD_BARS)
    )
    world_map.connect(
        cloudrunner_fortress_landing,
        "Fly to CloudRunner Fortress",
        Has("CloudRunner Fortress Access"),
    )
    cloudrunner_fortress_landing.connect(
        cloudrunner_fortress_prison, "Enter CloudRunner Fortress Prison", True_()
    )
    cloudrunner_fortress_prison.connect(
        cloudrunner_fortress_main, "Enter CloudRunner Fortress Main Area", True_()
    )
    cloudrunner_fortress_main.connect(
        cloudrunner_fortress_powered,
        "Access CloudRunner Fortress Powered Area",
        HasAll("CRF Power Key", "SharpClaw Disguise") & Has("CRF Light Gem (Progressive)", 3),
    )
    cc_post_quest.connect(
        ofp_entrance,
        "Access Ocean Force Point",
        CanReachLocation("CC: Fire Gem behind Waterfall")
        & HasAllCounts(
            {
                "Tricky (Progressive)": 2,
                "Fire Gem": 2,
                "Fire Blaster": 1,
                "Freeze Blast": 1,
                "SharpClaw Disguise": 1,
                "Water SpellStone 1": 1,
            }
        ),
    )

    world_map.connect(
        walled_city,
        "Fly to Walled City",
        Has("Walled City Access"),
    )
    sw_gate.connect(
        shw_krazoa4,
        "Reach Krazoa Shrine 4",
        HasAll("Dinosaur Horn", "Fire Blaster", "Gate Key", "SnowHorn Artifact")
        & Has("Tricky (Progressive)", 2),
    )
    vfp_warp_room.connect(
        vfp_second,
        "Return Fire SpellStone 2",
        Has("Fire SpellStone 2")
        & Has("Fire Blaster")
        & Has("Freeze Blast")
        & Has("Tricky (Progressive)", 2),
    )
    world_map.connect(
        dragon_rock,
        "Fly to Dragon Rock",
        Has("Dragon Rock Access"),
    )
    ofp_entrance.connect(
        ofp_second,
        "Return Water SpellStone 2",
        Has("Water SpellStone 2")
        & Has(SFAEvent.WATER_SPELLSTONE_1)
        & Has("Portal Device")
        & Has("Freeze Blast"),
    )
    walled_city.connect(
        wc_central_temple,
        "Open Walled City Central Temple",
        Has("Ground Quake") & Has("Tricky (Progressive)", 2),
    )
    wc_central_temple.connect(
        wc_across_bridge,
        "Raise Walled City Bridge by Talking to Tricky's Dad",
        True_(),
    )
    walled_city.connect(
        wc_second_temple,
        "Enter Walled City Act 2 Central Temple",
        Has("Ground Quake") & Has("Tricky (Progressive)", 2),
    )
    walled_city.connect(
        wc_palaces,
        "Open Walled City Sun Palace",
        True_(),
    )
    walled_city.connect(
        wc_moon_palace,
        "Open Walled City Moon Palace",
        True_(),
    )
    wc_second_temple.connect(
        wc_krazoa5,
        "Reach Krazoa Shrine 5",
        HasAll("Sun Stone", "Moon Stone") & Has("Tricky (Progressive)", 2),
    )
    krazoa_palace_main.connect(
        kp_endgame,
        "Open Krazoa Palace Endgame",
        GoalRequirements(releasing_final_spirit=True),
    )
    world_map.connect(
        kp_endgame,
        "Fly Directly to Krazoa Palace Endgame",
        Has("Dinosaur Planet Access") & GoalRequirements(releasing_final_spirit=True),
    )
    kp_endgame.connect(
        final_battle,
        "Confront General Scales and Andross",
        Has(SFAFullGameEvent.RELEASE_SPIRIT_6),
    )
