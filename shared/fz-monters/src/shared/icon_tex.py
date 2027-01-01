"""128² RGBA8 quest icons for nativeNX. A single tiled surface, no lower levels."""
from pathlib import Path
from struct import Struct
from PIL import Image

SIDE = 128
HEADER = Struct('<4s5I')
LAYOUT = (b'TEX\0', 0x200080a0, (SIDE << 19) | (SIDE << 6) | 1, 0x10701)
BYTES = SIDE * SIDE * 4


def encode(rgba: bytes) -> bytes:
    if len(rgba) != BYTES:
        raise ValueError('Expected a 128×128 RGBA8 icon')
    # 8 columns of 16 GOBs. Each 64×8-byte GOB is arranged in 16-byte runs.
    surface = bytearray(BYTES)
    for y in range(SIDE):
        line = (y // 8) * 512 + ((y % 8) // 2) * 64 + (y % 2) * 16
        for x in range(0, SIDE * 4, 16):
            addr = line + (x // 64) * 8192 + ((x % 64) // 32) * 256 + ((x % 32) // 16) * 32
            start = y * SIDE * 4 + x
            surface[addr:addr + 16] = rgba[start:start + 16]
    # +0x10 is the length of all surfaces, +0x14 is the first relative offset.
    return HEADER.pack(*LAYOUT, len(surface), 0) + surface


def from_png(path: Path) -> bytes:
    with Image.open(path) as img:
        if img.format != 'PNG' or img.size != (SIDE, SIDE):
            raise ValueError(f'Invalid source icon {path}')
        return encode(img.convert('RGBA').tobytes())


def decode(data: bytes) -> bytes:
    """Read the tiled stream in storage order, independently of the row encoder."""
    if len(data) != HEADER.size + BYTES or HEADER.unpack_from(data) != (*LAYOUT, BYTES, 0):
        raise ValueError('Invalid nativeNX icon header or surface length')
    rgba = bytearray(BYTES)
    for start in range(0, BYTES, 16):
        gob, block = divmod(start, 512)
        col, row = divmod(gob, 16)
        x = 64 * col + ((block >> 8) & 1) * 32 + ((block >> 5) & 1) * 16
        y = 8 * row + ((block >> 6) & 3) * 2 + ((block >> 4) & 1)
        dst = y * SIDE * 4 + x
        off = HEADER.size + start
        rgba[dst:dst+16] = data[off:off+16]
    return bytes(rgba)
