import unicodedata

from . import foxhollow_backend as backend
from .items import ALL_ITEMS_TABLE
from .locations import LOCATION_TABLE

ITEM_TEXTURES = {
    "FireFly": 0xBD9,
    "Staff": 0xC7A,
    "Fire Blaster": 0xC7A,
    "Staff Booster": 0xC07,
    "Freeze Blast": 0xC7B,
    "Ground Quake": 0xC08,
    "SharpClaw Disguise": 0xC7C,
    "Portal Device": 0xC7D,
    "Super Ground Quake": 0xC1A,
    "Tricky (Progressive)": 0xBDB,
    "Dinosaur Planet Access": 0xC72,
    "DarkIce Mines Access": 0xC72,
    "CloudRunner Fortress Access": 0xC72,
    "Walled City Access": 0xC72,
    "Dragon Rock Access": 0xC72,
    "Scarab Bag (Progressive)": 0xC20,
    "Bomb Plant": 0xC93,
    "SHW Alpine Root": 0x1A3,
    "White GrubTub": 0x497,
    "Gate Key": 0xC6F,
    "Entrance Bridge Cog": 0x479,
    "DIM Alpine Root": 0x1A3,
    "SharpClaw Fort Bridge Cogs": 0x479,
    "DIM Shackle Key": 0x175,
    "Dinosaur Horn": 0xC8A,
    "DIM Silver Key": 0x41C,
    "DIM Gold Key": 0x41B,
    "Fire SpellStone 1": 0xC1C,
    "Moon Pass Key": 0x568,
    "Moon Seed": 0x40D,
    "Krazoa Spirit 2": 0xC1E,
    "Gold Bars": 0xBFD,
    "CRF Power Key": 0x176,
    "CRF Light Gem (Progressive)": 0x180,
    "CloudRunner Flute": 0xC87,
    "Water SpellStone 1": 0xC1D,
    "Fire Gem": 0xC29,
    "LightFoot Village Gate": 0xC6F,
    "Triangle Block Platforms": 0xC16,
    "Square Block Platforms": 0xC17,
    "Circle Block Platforms": 0xC15,
    "Krazoa Spirit 3": 0xC1E,
    "Fire SpellStone 2": 0xC1C,
    "Water SpellStone 2": 0xC1D,
    "SnowHorn Artifact": 0xC1F,
    "Krazoa Spirit 4": 0xC1E,
    "Krazoa Spirit 5": 0xC1E,
    "Krazoa Spirit 6": 0xC1E,
    "Sun Stone": 0x3A8,
    "Moon Stone": 0x3D6,
    "Gold Tooth": 0x52A,
    "Silver Tooth": 0x52B,
    "Rock Candy": 0xC9C,
    "Hi-Tech Display Device": 0xC05,
    "Tricky Ball": 0xC84,
    "BafomDad Holder": 0xC0C,
    "FireFly Lantern": 0xC06,
    "MP Upgrade": 0x7FFE,
    "HP Upgrade": 0xBD1,
    "Fuel Cell": 0xC19,
    "Health Refill": 0xBD1,
    "Magic Refill": 0xC0E,
    "10 Scarabs": 0xC88,
    "20 Scarabs": 0xC88,
    "50 Scarabs": 0xC88,
    "Victory": 0xC1E,
}


ITEMS_BY_ID = {item.id: item for item in ALL_ITEMS_TABLE.values()}
LOCATIONS_BY_ID = {location.id: location for location in LOCATION_TABLE.values()}


def display_text(value, limit):
    text = unicodedata.normalize("NFC", str(value))
    text = " ".join("".join(c for c in text if not unicodedata.category(c).startswith("C")).split())
    return text.encode("utf-8")[:limit].decode("utf-8", "ignore") or "Unknown"


def appearance_command(ctx, reward):
    location = LOCATIONS_BY_ID.get(reward.location)
    if location is None or reward.location not in ctx.server_locations:
        return None
    concerns_self = getattr(ctx, "slot_concerns_self", lambda slot: slot == ctx.slot)
    local = concerns_self(reward.player)
    item = ITEMS_BY_ID.get(reward.item) if local else None
    texture = ITEM_TEXTURES[item.name] if item is not None else -1
    if item is not None and item.name == "MP Upgrade" and not getattr(ctx, "_mp_hud_icon", False):
        texture = ITEM_TEXTURES["Magic Refill"]
    name = ctx.item_names.lookup_in_slot(reward.item, reward.player)
    recipient = ctx.player_names.get(reward.player, f"Player {reward.player}")
    bit = location.game_bit
    return (
        f"appearance {location.id} {backend.ADDRESS_TO_BANK[bit.address]} "
        f"{bit.offset} {bit.bit_size} {texture} "
        f"{display_text(name, 255).encode('utf-8').hex()} "
        f"{display_text(recipient, 95).encode('utf-8').hex()}"
    )


async def request_scouts(ctx):
    identity = (getattr(ctx, "server_seed_name", None), ctx.team, ctx.slot)
    if ctx.slot is None or not getattr(ctx, "_native_policy_ready", False):
        return
    if getattr(ctx, "_appearance_scout_identity", None) == identity:
        return
    locations = sorted(set(ctx.server_locations) & LOCATIONS_BY_ID.keys())
    if locations:
        await ctx.send_msgs(
            [{"cmd": "LocationScouts", "locations": locations, "create_as_hint": 0}]
        )
    ctx._appearance_scout_identity = identity


def pending_appearances(ctx):
    sent = getattr(ctx, "_appearance_sent", {})
    for location, reward in sorted(ctx.locations_info.items()):
        command = appearance_command(ctx, reward)
        if command is not None and sent.get(location) != command:
            yield location, command
