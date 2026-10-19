from .addresses import MMP_OBJGROUP_ADDRESS, T0_ADDRESS, T1_ADDRESS, T3_ADDRESS
from .bit_helper import GameBit, GameFlag

MAGIC_CAVE_ACT_GAMEBIT = GameBit(0x2, 0x803A3871, bit_size=4)
MAGIC_CAVE_FLAG_ADDRESS = 0x803A3905

CC_ACT_GAMEBIT = GameBit(0x072A, bit_size=4)
CC_OBJGROUP_VALUE = GameBit(0x00E8, T3_ADDRESS, bit_size=32)

CC_GOLD_BARS_HELD = GameBit(0x023B, bit_size=3)
CC_GOLD_BARS_USED = GameBit(0x023E, bit_size=3)
CC_HIGHTOP_GOLD_COMPLETE = GameFlag(0x0242)

OFP_ACT_GAMEBIT = GameBit(0x0326, T1_ADDRESS, bit_size=4)
OFP_OPENED = GameFlag(0x0273)
OFP_ENTERED = GameFlag(0x061B)

CC_OFP2_SHARPCLAW_DOOR = GameFlag(0x0071, T0_ADDRESS)
CC_OFP2_WALL_NEAR = GameFlag(0x0276)
CC_OFP2_WALL_FAR = GameFlag(0x0277)
CC_OFP2_PRESSURE = GameFlag(0x027A)
CC_OFP2_PORTAL_USED = GameFlag(0x0287)
LFV_ACT_GAMEBIT = GameBit(0x02E6, T1_ADDRESS, bit_size=4)
KP_ACT_GAMEBIT = GameBit(0x02DA, T1_ADDRESS, bit_size=4)
KP_OBJGROUP_VALUE = GameBit(0x0148, T3_ADDRESS, bit_size=32)
DIM_OBJGROUP_VALUE = GameBit(0x00A8, T3_ADDRESS, bit_size=32)
DIM_BOTTOM_OBJGROUP_VALUE = GameBit(0x0088, T3_ADDRESS, bit_size=32)

KRAZOA_SPIRIT_1 = GameFlag(0x053C)
KRAZOA_SPIRIT_1_DEPOSITED = GameFlag(0x0526)
DIM_OPEN_BLIZZARD = [
    GameFlag(0x03B3),
    GameFlag(0x0104, T0_ADDRESS),
    GameFlag(0x010F, T0_ADDRESS),
    GameFlag(0x03A1),
    GameFlag(0x03B2),
]
DIM_OPEN_BIKE = [
    GameFlag(0x0415),
    GameFlag(0x03E1),
    GameFlag(0x03D9),
]
DINO_CAVE = GameFlag(0x003E, T3_ADDRESS)
KRAZOA_STATUE_2 = GameFlag(0x0525)
CRF_ENTRANCE_RACE = GameFlag(0x02F9)
CRF_PRISON_WIND = GameFlag(0x02B1)
CRF_PRISON_EXIT_OPEN = GameFlag(0x02E0)
CRF_QUEEN_CHILDREN_CHECK = GameFlag(0x0298)
CRF_QUEEN_BROKEN_PILLAR = GameFlag(0x030C)
CRF_OPEN_BACK_PATH = [
    GameFlag(0x008F, T1_ADDRESS, True),
    GameFlag(0x0045, T1_ADDRESS, False),
    GameFlag(0x0035, T1_ADDRESS, False),
]
CRF_OPEN_POST_BOSS = [
    GameFlag(0x0130, T1_ADDRESS, False),
    GameFlag(0x012D, T1_ADDRESS, False),
]
LFV_GATE = GameFlag(0x017F)

TRICKY_FOOD_COUNT = GameBit(0x0, 0x803A32C0, bit_size=8, max_value=20)

FORCE_TRICKY = GameFlag(0x0847)
FORCE_TRICKY_CALL = GameFlag(0x0849)

SAW_ITEM_FLAGS: list[GameFlag] = [
    GameFlag(0x0015),
    GameFlag(0x0020),
    GameFlag(0x001D),
    GameFlag(0x0014),
    GameFlag(0x001F),
    GameFlag(0x001E),
    GameFlag(0x0853),
    GameFlag(0x001B),
    GameFlag(0x0854),
    GameFlag(0x0024),
    GameFlag(0x0013),
    GameFlag(0x0016),
    GameFlag(0x0022),
    GameFlag(0x0018),
    GameFlag(0x084F),
    GameFlag(0x0851),
    GameFlag(0x035A),
    GameFlag(0x0019),
    GameFlag(0x0345),
    GameFlag(0x0346),
    GameFlag(0x0347),
    GameFlag(0x001C),
    GameFlag(0x0021),
    GameFlag(0x0850),
    GameFlag(0x0104),
    GameFlag(0x001A),
    GameFlag(0x01FD),
]

SH_RESCUED_EGGS = GameFlag(0x0016, T1_ADDRESS)
SH_CAVE_OPENED_BESIDE_WARPSTONE = GameFlag(0x00DA)

SH_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x00D5),
]

IM_OPENED_FLAGS: list[GameFlag] = [
    GameFlag(0x0341),
    GameFlag(0x0344),
    GameFlag(0x0036),
    GameFlag(0x0067),
    GameFlag(0x0039),
]

INTRO_OPENED_FLAGS: list[GameFlag] = [
    GameFlag(0x0356, T1_ADDRESS),
    GameFlag(0x01DC, T1_ADDRESS),
    GameFlag(0x04FB),
    GameFlag(0x0502),
    GameFlag(0x0504),
    GameFlag(0x050D),
    GameFlag(0x0508),
]

DIM_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x03ED),
]

MMP_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x01D0),
    GameFlag(0x0218),
    GameFlag(0x01CF),
    GameFlag(11, MMP_OBJGROUP_ADDRESS),
    GameFlag(0x01C7),
]

VFP_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x0583),
]

CC_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x0229),
    GameFlag(0x0241),
]

CRF_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x02FA),
    GameFlag(0x0115, T1_ADDRESS),
    GameFlag(0x0299),
    GameFlag(0x0297),
    GameFlag(0x0093, T1_ADDRESS),
]

LFV_STATE_FLAGS: list[GameFlag] = [
    GameFlag(0x0178),
    GameFlag(0x0177),
    GameFlag(0x01A7),
    GameFlag(0x010E),
    GameFlag(0x0181),
    GameFlag(0x01BD),
    GameFlag(0x01B3),
    GameFlag(0x019B),
    GameFlag(0x018D),
    GameFlag(0x0194),
]

CUTSCENE_SKIP_FLAGS: list[GameFlag] = [
    GameFlag(0x0106),
    GameFlag(0x0096),
    GameFlag(0x0093),
    GameFlag(0x0310),
    GameFlag(0x0312),
    GameFlag(0x0314),
    GameFlag(0x0325),
    GameFlag(0x0323),
    GameFlag(0x0528),
    GameFlag(0x09EC),
]

STARTING_FLAGS: list[GameFlag] = [
    *SAW_ITEM_FLAGS,
    *CUTSCENE_SKIP_FLAGS,
    *SH_STATE_FLAGS,
    *IM_OPENED_FLAGS,
    *INTRO_OPENED_FLAGS,
    *DIM_STATE_FLAGS,
    *MMP_STATE_FLAGS,
    *VFP_STATE_FLAGS,
    *CC_STATE_FLAGS,
    *CRF_STATE_FLAGS,
    *LFV_STATE_FLAGS,
]

CONSTANT_FLAGS: list[GameFlag] = [
    CRF_PRISON_EXIT_OPEN,
    FORCE_TRICKY,
    FORCE_TRICKY_CALL,
    GameFlag(0x0008, state=False),
    GameFlag(0x0009, state=False),
    GameFlag(0x0138, T1_ADDRESS, False),
]
