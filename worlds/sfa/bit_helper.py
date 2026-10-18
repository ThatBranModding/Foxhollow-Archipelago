from dataclasses import dataclass
from typing import Literal
from .addresses import T2_ADDRESS
from . import foxhollow_backend as fhb


class GameBit:
    offset: int
    address: int
    bit_size: int
    max_value: int

    def __init__(self, offset: int, address: int = T2_ADDRESS, bit_size=1, max_value=1) -> None:
        self.offset = offset
        self.address = address
        self.bit_size = bit_size
        self.max_value = max_value

    def get_bit(self) -> bool:
        return bool(fhb.get_value(self.address, self.offset, 1))

    def set_bit(self, value: bool) -> None:
        fhb.set_value(self.address, self.offset, int(bool(value)), 1)
        return

    def get_value(self) -> int:
        return fhb.get_value(self.address, self.offset, self.bit_size)

    def set_value(self, value: int):
        fhb.set_value(self.address, self.offset, value, self.bit_size)
        return


@dataclass
class GameFlag(GameBit):
    offset: int
    address: int = T2_ADDRESS
    state: bool = True


def get_bit(value, n):
    return value >> n & 1 != 0


def set_bit(value, n):
    return value | 1 << n


def clear_bit(value, n):
    return value & ~(1 << n)


def n_lsb(x):
    return (1 << x) - 1


def n_to_m(n, m):
    return n_lsb(n) & ~n_lsb(m)


def set_bits(input, n, m, value):
    return input & ~n_to_m(n, m) | value << m


def extract_bitflag_list(input_bytes: int) -> list[int]:
    string_bytes = padded_string_byte(input_bytes)
    return [len(string_bytes) - 1 - i for i in range(len(string_bytes)) if string_bytes[i] == "1"]


def extract_bits_value(input_bytes: int, offset: int = 0, size: int = 8) -> int:
    value = input_bytes >> offset
    return value & 2**size - 1


def swap_endian(bytes: int, nb_bytes: int = 4) -> int:
    return int.from_bytes(bytes.to_bytes(nb_bytes, byteorder="little"), byteorder="big")


def get_bit_address(table: int, offset: int) -> tuple[int, int]:
    return (table + int(offset / 8), offset % 8)


def padded_string_byte(input_byte: int | bool, padding_size: int = 8) -> str:
    temp_str = str(bin(input_byte)).removeprefix("0b")
    while len(temp_str) % padding_size != 0:
        temp_str = "0" + temp_str
    return temp_str


def update_bits(input_byte: int, start_offset: int, value: int | bool, size: int = 1) -> int:
    input_str = padded_string_byte(input_byte)
    value_str = padded_string_byte(value, size)
    if len(value_str) > size:
        raise ValueError("Value overflowing bits size")
    reverse_pos = len(input_str) - start_offset
    output_str = input_str[: reverse_pos - size] + value_str + input_str[reverse_pos:]
    return int(output_str, 2)


def set_on_or_bytes(address: int, value: int, nb_bytes: int) -> None:
    cache_byte = fhb.read_bytes(address, nb_bytes)
    updated_byte = int.from_bytes(cache_byte, "big") | value
    fhb.write_bytes(address, updated_byte.to_bytes(nb_bytes, "big"))
    return


def read_value_bytes(
    address: int,
    offset: int,
    value_size: int = 1,
    nb_bytes: int = 1,
    endian: Literal["little", "big"] = "little",
) -> int:
    return fhb.get_value(address, offset, value_size)


def set_value_bytes(
    address: int,
    offset: int,
    value: int,
    value_size: int = 1,
    nb_bytes: int = 1,
    endian: Literal["little", "big"] = "little",
) -> None:
    fhb.set_value(address, offset, value, value_size)
    return


def set_flag_bit(address: int, offset: int, value: bool) -> None:
    fhb.set_value(address, offset, int(bool(value)), 1)
    return
