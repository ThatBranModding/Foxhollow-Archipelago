from . import foxhollow_backend as backend
from .addresses import ITEM_MAP_ADDRESS, ITEM_MAP_INIT_VALUE, T2_ADDRESS
from .locations import LOCATION_SHOP, SFALocationTags


def sync_shop_maps(ctx):
    previous = backend.read_bytes(ITEM_MAP_ADDRESS, 3)
    defaults = ITEM_MAP_INIT_VALUE.to_bytes(3, "big")
    maps = bytearray(before | default for before, default in zip(previous, defaults))
    first_bit = (ITEM_MAP_ADDRESS - T2_ADDRESS) * 8
    for location in LOCATION_SHOP.values():
        if SFALocationTags.MAP not in location.tags:
            continue
        relative_bit = location.game_bit.offset - first_bit
        byte, bit = divmod(relative_bit, 8)
        if not 0 <= byte < len(maps):
            raise ValueError("Shop map flag is outside the map inventory")
        maps[byte] |= 1 << bit
    if maps != previous:
        backend.write_bytes(ITEM_MAP_ADDRESS, maps)
