"""Model helpers used by the guild medal asset build."""
from pathlib import Path
import struct
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / path) for path in (
    "06_tools/appearance_studio", "06_tools/appearance_studio/vendor", "06_tools",
    ".tools/frontier-weapon-sdk/tools",
)]
from arc_tool import read_entries, unpack_one
from exporter import write_mod
from package_release import KINDS, write_arc
from readback import read_mod
from texwrite import encode_tex

ROM = ROOT / "04_assets/MHGU_romfs/romfs/nativeNX"


def append_bones(raw, parents):
    """Add identity joints and preserve the existing GU function table."""
    count = struct.unpack_from("<H", raw, 6)[0]
    start, groups = struct.unpack_from("<II", raw, 36)
    nodes_end = start+24*count
    local_end = nodes_end+64*count
    inverse_end = local_end+64*count
    table = bytearray(raw[inverse_end:groups])
    new_nodes = bytearray()
    for slot,parent in enumerate(parents,count):
        if not 0 <= parent < slot or table[slot] != 255:
            raise ValueError(f"Invalid new bone {slot} with parent {parent}")
        table[slot] = slot
        new_nodes.extend(struct.pack("<4B5f",slot,parent,slot,0,0.,0.,0.,0.,0.))
    identity = np.eye(4,dtype="<f4").tobytes()*len(parents)
    extra = (len(parents)*152+15)//16*16
    data = bytearray(raw[:nodes_end]+new_nodes+raw[nodes_end:local_end]+identity
                     +raw[local_end:inverse_end]+identity+table+bytes(extra-len(parents)*152)+raw[groups:])
    struct.pack_into("<H",data,6,count+len(parents))
    for off in range(40,64,4):
        old = struct.unpack_from("<I",raw,off)[0]
        struct.pack_into("<I",data,off,old+extra if old else 0)
    return bytes(data)


def members(path):
    raw, _, entries = read_entries(ROM / path)
    return {(e["name"], e["hash"]): unpack_one(raw, e)[0] for e in entries}
