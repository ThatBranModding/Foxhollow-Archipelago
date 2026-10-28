from collections import deque

T0 = 0x803A4198
T1 = 0x803A380C
T2 = 0x803A32CC
T3 = 0x803A3880
ADDRESS_TO_BANK = {T0: 0, T1: 1, T2: 2, T3: 3}
BANK_SIZES = {0: 0x80, 1: 0x74, 2: 0x144, 3: 0xAC}
_enabled = False
banks = {b: bytearray(n) for b, n in BANK_SIZES.items()}
state = {"pending_map": -1, "runtime_map": -1, "map_loaded": 0, "seq": 0}
position = {}
refreshes = deque()
writes = deque()
raw_writes = deque()
PLAYER_BASE = 0x803A32B4
PLAYER_SIZE = 0x0B
player = bytearray(PLAYER_SIZE)
player_writes = deque()
player_actions = deque()
TRICKY_FOOD_ADDRESS = PLAYER_BASE + 12
tricky_food = 0
tricky_food_writes = deque()

GAMEBIT_ID_BY_FIELD = {
    (0, 0x01AA, 1): 0x0A4B,
    (2, 0x04C0, 1): 0x0E27,
    (2, 0x04D4, 1): 0x0632,
    (2, 0x04DC, 1): 0x0609,
    (2, 0x02B0, 1): 0x0057,
    (2, 0x0436, 1): 0x07F8,
    (2, 0x08CD, 1): 0x0713,
    (2, 0x090A, 1): 0x0750,
    (2, 0x0012, 1): 0x01B6,
    (2, 0x017F, 1): 0x007B,
    (1, 0x0138, 1): 0x0017,
    (2, 0x0008, 1): 0x0246,
    (2, 0x0009, 1): 0x028A,
    (2, 0x0030, 3): 0x0576,
    (2, 0x0033, 3): 0x0578,
    (2, 0x0077, 3): 0x066C,
    (2, 0x0080, 1): 0x018B,
    (2, 0x00A9, 3): 0x066D,
    (2, 0x00AD, 3): 0x00C2,
    (2, 0x00B0, 1): 0x0D20,
    (2, 0x017B, 1): 0x0611,
    (2, 0x0060, 1): 0x01A2,
    (2, 0x01C3, 1): 0x02E8,
    (2, 0x01FE, 3): 0x086A,
    (2, 0x023B, 3): 0x0AF7,
    (2, 0x023E, 3): 0x03F0,
    (2, 0x025A, 2): 0x00A9,
    (2, 0x0267, 1): 0x00F1,
    (2, 0x0269, 1): 0x00FE,
    (2, 0x02A4, 1): 0x0051,
    (2, 0x02A5, 1): 0x0052,
    (2, 0x02A6, 1): 0x0053,
    (2, 0x02BF, 1): 0x005F,
    (2, 0x02C0, 1): 0x0060,
    (2, 0x02DE, 1): 0x0953,
    (2, 0x035B, 1): 0x0919,
    (2, 0x035C, 1): 0x091A,
    (2, 0x035D, 1): 0x091B,
    (2, 0x035E, 1): 0x0C64,
    (2, 0x035F, 1): 0x0C7C,
    (2, 0x0365, 1): 0x002B,
    (2, 0x036C, 1): 0x0028,
    (2, 0x036D, 1): 0x016F,
    (2, 0x036E, 1): 0x017B,
    (2, 0x0371, 1): 0x0182,
    (2, 0x0373, 1): 0x0183,
    (2, 0x0375, 1): 0x0184,
    (2, 0x037E, 2): 0x0170,
    (2, 0x039E, 1): 0x0123,
    (2, 0x03A0, 1): 0x01EE,
    (2, 0x03DA, 1): 0x01F1,
    (2, 0x03DC, 1): 0x01F3,
    (2, 0x0455, 1): 0x0201,
    (2, 0x0456, 1): 0x0264,
    (2, 0x0537, 1): 0x0BFD,
    (2, 0x053A, 1): 0x00FF,
    (2, 0x0540, 1): 0x0C85,
    (2, 0x0543, 1): 0x0C6E,
    (2, 0x0544, 1): 0x0174,
    (2, 0x0626, 1): 0x083B,
    (2, 0x0627, 1): 0x083C,
    (2, 0x06FC, 1): 0x002D,
    (2, 0x06FD, 1): 0x0040,
    (2, 0x06FE, 1): 0x0107,
    (2, 0x0702, 1): 0x05BD,
    (2, 0x0703, 1): 0x05CE,
    (2, 0x0706, 1): 0x0957,
    (2, 0x0717, 1): 0x013E,
    (2, 0x071D, 5): 0x013D,
    (2, 0x0846, 1): 0x04E4,
    (2, 0x0847, 1): 0x04E5,
    (2, 0x0849, 1): 0x00DD,
    (2, 0x084B, 1): 0x0245,
    (2, 0x084C, 1): 0x0025,
    (2, 0x0930, 1): 0x0A63,
    (2, 0x0931, 1): 0x0A64,
    (2, 0x0932, 1): 0x0A65,
    (2, 0x0933, 1): 0x0A66,
    (2, 0x0934, 1): 0x0A67,
    (2, 0x0935, 8): 0x03F5,
    (2, 0x093D, 1): 0x03F9,
    (2, 0x093E, 1): 0x03FA,
    (2, 0x093F, 1): 0x03FB,
    (2, 0x0940, 1): 0x03FC,
    (2, 0x09EE, 1): 0x0EB2,
    (2, 0x36, 1): 0x000A,
    (2, 0x310, 1): 0x006E,
    (2, 0x312, 1): 0x0070,
    (2, 0x314, 1): 0x0072,
    (2, 0x178, 1): 0x007A,
    (2, 0x181, 1): 0x0085,
    (2, 0xD5, 1): 0x0088,
    (2, 0x93, 1): 0x00BF,
    (2, 0x84F, 1): 0x0119,
    (2, 0x106, 1): 0x015A,
    (2, 0x1F, 1): 0x0189,
    (2, 0x850, 1): 0x018A,
    (2, 0x853, 1): 0x018E,
    (2, 0x1E, 1): 0x0196,
    (2, 0x1C, 1): 0x01BD,
    (2, 0x229, 1): 0x01C5,
    (2, 0x341, 1): 0x0200,
    (2, 0x3ED, 1): 0x02C3,
    (2, 0x10E, 1): 0x02E7,
    (2, 0x323, 1): 0x0382,
    (2, 0x344, 1): 0x0383,
    (2, 0x345, 1): 0x0384,
    (2, 0x346, 1): 0x0385,
    (2, 0x347, 1): 0x0386,
    (2, 0x1C7, 1): 0x038A,
    (2, 0x67, 1): 0x0398,
    (2, 0x325, 1): 0x03AE,
    (2, 0x104, 1): 0x03E7,
    (2, 0x851, 1): 0x0587,
    (2, 0x177, 1): 0x061C,
    (2, 0x18D, 1): 0x0647,
    (2, 0x1CF, 1): 0x080C,
    (2, 0x528, 1): 0x0899,
    (2, 0x13, 1): 0x090D,
    (2, 0x14, 1): 0x090E,
    (2, 0x15, 1): 0x090F,
    (2, 0x16, 1): 0x0910,
    (2, 0x18, 1): 0x0912,
    (2, 0x19, 1): 0x0913,
    (1, 0x1DC, 1): 0x091C,
    (2, 0x1A, 1): 0x092A,
    (2, 0x1B, 1): 0x0930,
    (1, 0x93, 1): 0x0954,
    (2, 0x1D0, 1): 0x09A6,
    (2, 0x1FD, 1): 0x09A8,
    (2, 0x4FA, 1): 0x09AA,
    (2, 0x508, 1): 0x09AB,
    (2, 0x502, 1): 0x0A58,
    (2, 0x504, 1): 0x0A5A,
    (1, 0x356, 1): 0x0A7B,
    (2, 0x24, 1): 0x0AB9,
    (2, 0x35A, 1): 0x0AD3,
    (2, 0x4FB, 1): 0x0ADA,
    (2, 0x1D, 1): 0x0ADB,
    (1, 0x115, 1): 0x0B59,
    (2, 0x299, 1): 0x0B68,
    (2, 0x194, 1): 0x0BDE,
    (2, 0x19B, 1): 0x0BE5,
    (2, 0x1B3, 1): 0x0C4E,
    (2, 0x1BD, 1): 0x0C50,
    (2, 0x297, 1): 0x0C81,
    (2, 0x854, 1): 0x0CBE,
    (2, 0x20, 1): 0x0CC0,
    (2, 0x96, 1): 0x0D06,
    (2, 0x2FA, 1): 0x0D26,
    (2, 0x21, 1): 0x0D28,
    (2, 0x22, 1): 0x0D2A,
    (2, 0x218, 1): 0x0D45,
    (2, 0x39, 1): 0x0D83,
    (2, 0x1A7, 1): 0x0E87,
    (2, 0x9EC, 1): 0x0EAF,
    (2, 0x241, 1): 0x0F26,
    (2, 0x583, 1): 0x0F32,
    (2, 0x50D, 1): 0x0F45,
}


def retail_gamebit_id(bank, offset, size):
    return GAMEBIT_ID_BY_FIELD.get((int(bank), int(offset), int(size)))


def _read_bank_bits(bank, offset, size):
    out = 0
    data = banks[int(bank)]
    for i in range(int(size)):
        pos = int(offset) + i
        if (data[pos >> 3] >> (pos & 7)) & 1:
            out |= 1 << i
    return out


def prepare_retail_gamebit_write(bank, offset, size, value):
    bank = int(bank)
    offset = int(offset)
    size = int(size)
    value = int(value)
    gid = retail_gamebit_id(bank, offset, size)
    if gid is not None:
        return gid, value

    if (bank, offset, size) == (3, 0x1D3, 1):
        base = 0x1C8
        whole = _read_bank_bits(3, base, 32)
        bit = offset - base
        whole = (whole | (1 << bit)) if value else (whole & ~(1 << bit))
        return 0x042E, whole

    return None


def enable(v=True):
    global _enabled
    _enabled = bool(v)


def enabled():
    return _enabled


def update_bank(bank, hexdata):
    if bank not in banks:
        raise ValueError("Unknown native save bank")
    data = bytes.fromhex(hexdata)
    if len(data) != BANK_SIZES[bank]:
        raise ValueError("Incomplete native save bank")
    banks[bank][:] = data


def update_state(s):
    state.update(s)


def _player_bit_address(address, offset=0, size=1):
    rel = int(address) - PLAYER_BASE
    bit_offset = rel * 8 + int(offset)
    if rel >= 0 and bit_offset >= 0 and bit_offset + int(size) <= PLAYER_SIZE * 8:
        return bit_offset
    return None


def update_player(hexdata):
    data = bytes.fromhex(hexdata)
    if len(data) != PLAYER_SIZE:
        raise ValueError("Incomplete native player state")
    player[:] = data


def resolve_bit_address(address, offset=0, size=1):

    address = int(address)
    offset = int(offset)
    size = int(size)
    for base, bank in ADDRESS_TO_BANK.items():
        rel = address - base
        bit_offset = rel * 8 + offset
        if rel >= 0 and bit_offset >= 0 and bit_offset + size <= BANK_SIZES[bank] * 8:
            return bank, bit_offset
    raise RuntimeError(f"Foxhollow backend has no native bank for {address:#x} bit {offset}+{size}")


def get_value(address, offset, size=1):
    if address == TRICKY_FOOD_ADDRESS and offset == 0 and size == 8:
        return tricky_food
    poff = _player_bit_address(address, offset, size)
    if poff is not None:

        if int(size) == 16 and poff in (0x04 * 8, 0x06 * 8):
            byte_off = poff >> 3
            return (int(player[byte_off]) << 8) | int(player[byte_off + 1])
        data = player
        offset = poff
    else:
        bank, offset = resolve_bit_address(address, offset, size)
        data = banks[bank]
    result = 0
    for i in range(size):
        p = offset + i
        if data[p >> 3] & (1 << (p & 7)):
            result |= 1 << i
    return result


def set_value(address, offset, value, size=1):
    global tricky_food
    if address == TRICKY_FOOD_ADDRESS and offset == 0 and size == 8:
        value = int(value)
        if not 0 <= value <= 20:
            raise ValueError("Tricky food must be between 0 and 20")
        if tricky_food == value:
            return False
        tricky_food = value
        tricky_food_writes.clear()
        tricky_food_writes.append(value)
        return True
    poff = _player_bit_address(address, offset, size)
    if poff is not None:
        data = player
        offset = poff
        is_player = True
    else:
        bank, offset = resolve_bit_address(address, offset, size)
        data = banks[bank]
        is_player = False

    value = int(value) & ((1 << int(size)) - 1)

    if is_player and int(size) == 16 and offset in (0x04 * 8, 0x06 * 8):
        byte_off = offset >> 3
        value &= 0xFFFF
        new_bytes = bytes(((value >> 8) & 0xFF, value & 0xFF))
        if bytes(player[byte_off : byte_off + 2]) == new_bytes:
            return False
        player[byte_off : byte_off + 2] = new_bytes
        player_writes.append((byte_off, new_bytes.hex()))
        return True

    current = 0
    for i in range(size):
        p = offset + i
        if data[p >> 3] & (1 << (p & 7)):
            current |= 1 << i
    if current == value:
        return False

    for i in range(size):
        p = offset + i
        mask = 1 << (p & 7)
        if value & (1 << i):
            data[p >> 3] |= mask
        else:
            data[p >> 3] &= ~mask
    if is_player:
        first = offset >> 3
        last = (offset + size - 1) >> 3
        player_writes.append((first, bytes(data[first : last + 1]).hex()))
    else:

        pending = list(writes)
        writes.clear()
        for w in pending:
            if w[:3] != (bank, offset, size):
                writes.append(w)
        writes.append((bank, offset, size, value))
    return True


def queue_player_action(action, amount):
    player_actions.append((str(action), int(amount)))


def pop_player_actions():
    out = []
    while player_actions:
        out.append(player_actions.popleft())
    return out


def pop_player_writes():
    out = []
    while player_writes:
        out.append(player_writes.popleft())
    return out


def pop_writes():
    out = []
    while writes:
        out.append(writes.popleft())
    return out


def current_map():
    return int(state.get("runtime_map", state.get("pending_map", -1)))


def runtime_map():
    return int(state.get("runtime_map", state.get("pending_map", 0)))


def current_seq():
    return int(state.get("seq", 0))


def queue_refresh(map_id, act):
    refreshes.append((int(map_id), int(act)))


def pop_refreshes():
    result = list(refreshes)
    refreshes.clear()
    return result


def update_position(message):
    position.clear()
    if message.get("ok"):
        position.update(message)


def reset_connection():
    state.clear()
    state.update(pending_map=-1, runtime_map=-1, map_loaded=0, gameplay_ready=False, seq=0)
    position.clear()


def native_write_command(bank, offset, size, value):
    value = int(value) & ((1 << int(size)) - 1)
    if value >= 1 << 31:
        value -= 1 << 32
    prepared = prepare_retail_gamebit_write(bank, offset, size, value)
    if prepared is not None:
        gamebit, value = prepared
        if value >= 1 << 31:
            value -= 1 << 32
        return f"set_bit {gamebit} {value}"
    return f"set_field {bank} {offset} {size} {value}"


def update_player_stats(stats):
    for name, offset in (("cur_hp", 0), ("max_hp", 1), ("cur_baf", 9), ("max_baf", 10)):
        if name in stats:
            player[offset] = int(stats[name]) & 255
    for name, offset in (("cur_magic", 4), ("max_magic", 6)):
        value = int(stats.get(name, -1))
        if value >= 0:
            player[offset : offset + 2] = min(value, 65535).to_bytes(2, "big")


def locate_address(address, length=1):
    for base, bank in ADDRESS_TO_BANK.items():
        rel = int(address) - base
        if 0 <= rel and rel + int(length) <= BANK_SIZES[bank]:
            return bank, rel
    return None


def read_bytes(address, length):
    loc = locate_address(address, length)
    if loc is None:
        raise RuntimeError(
            f"Foxhollow backend address {address:#x}+{length} is outside mirrored save banks"
        )
    bank, rel = loc
    return bytes(banks[bank][rel : rel + length])


def write_bytes(address, data):
    data = bytes(data)
    loc = locate_address(address, len(data))
    if loc is None:
        raise RuntimeError(
            f"Foxhollow backend address {address:#x}+{len(data)} is outside mirrored save banks"
        )
    bank, rel = loc
    banks[bank][rel : rel + len(data)] = data
    raw_writes.append((bank, rel, data.hex()))


def pop_raw_writes():
    out = []
    while raw_writes:
        out.append(raw_writes.popleft())
    return out


def update_tricky_food(value):
    global tricky_food
    tricky_food = int(value)
