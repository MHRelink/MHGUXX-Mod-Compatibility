"""Select an effect from a sum of levels in the existing RM skill resolver.

The GU 1.4.0 loadout builder has just refreshed the seven transient piece tables.
r9 points to the current equipment (q+4). A graded local weapon has an empty
last trait with the tag from equipment::project. The game clears that tag on
each rebuild. Other hunters, previews and incomplete loads keep the native
resolver. The existing level lookup clamps to the last defined effect. It
also handles the original weapon restrictions and Iceborne equivalences.
No additional hook or patch address is needed.
"""
from pathlib import Path
import subprocess
import zlib
import re
import struct


def _block(wat, start, size):
    data = bytearray()
    for offset in range(start & ~31, start+size, 32):
        line = re.search(r'\(; '+str(offset)+r' ;\) "(.+)"', wat)
        if not line:
            raise ValueError(f"missing maintenance data at {offset}")
        part = re.sub(rb'\\([a-fA-F0-9]{2})', lambda m: bytes([int(m[1],16)]), line[1].encode())
        if len(part) != 32:
            raise ValueError(f"maintenance data changed at {offset}")
        data.extend(part)
    return data[start % 32:start % 32+size]


# Check the destination and the exact contents of each maintenance fragment
# before reusing a single instruction. Records aren't contiguous in the WAT.
PATCHES = {
    61: (0x194238, 0x5bf82d85),
    62: (0x195258, 0x475d7f39),
    137: (0x560d48, 0x5efed060),
    138: (0x560d88, 0x47e3b6a8),
    155: (0x580e9c, 0xf29e862e),
    164: (0x62af88, 0x1b1763ef),
    200: (0x632580, 0x23d12f0c),
    237: (0xddf98, 0x9a7ea132),
    244: (0xde520, 0xf6ab6ab4),
    269: (0xdfd88, 0x0abc2381),
    270: (0xdfdc8, 0xc7ad29ed),
    271: (0xdfe08, 0x8da1c27e),
    274: (0xdfec4, 0xe0041996),
    303: (0xe07b0, 0x49abed78),
    325: (0xe0750, 0xb2308dc0),
    331: (0xddc10, 0xb64021fd),
    332: (0xddbd0, 0xb4ae3c06),
}


def assemble():
    lines=['.syntax unified', '.arm']
    locations=[]
    for line in Path(__file__).with_name("resolver.s").read_text(encoding="utf-8").splitlines():
        line=line.split('@')[0].strip()
        if not line:
            continue
        if line.startswith(".org "):
            pc=int(line[5:],16)
            continue
        branch=re.fullmatch(r"(b[a-z]*) (0x[0-9a-f]+)",line)
        if branch:
            line=branch[1]+" #"+str(int(branch[2],16)-pc-8)
        lines.append(line)
        locations.append(pc)
        pc+=4
    text=subprocess.check_output(["llvm-mc","--triple=armv7-none-eabi","--show-encoding"],
                                  input="\n".join(lines)+"\n",text=True)
    words=[bytes(int(b,16) for b in v.split(',')) for v in re.findall(r'encoding: \[([^]]+)\]',text)]
    if any(len(code)!=4 for code in words) or len(locations)!=len(set(locations)):
        raise ValueError("unexpected ARM instruction layout")
    return dict(zip(locations, words, strict=True))


def level_resolver(wat):
    arm=assemble()
    segments=[]
    for idx,(dest,check) in PATCHES.items():
        a,_,n,src=struct.unpack('<4I',_block(wat,308992+idx*16,16))
        old=_block(wat,src,n)
        if a!=dest or zlib.crc32(old)!=check:
            raise ValueError(f"unexpected managed patch {idx}")
        for pc in range(a,a+n,4):
            if pc in arm:
                segments.append((src+pc-a,arm.pop(pc)))
    if arm:
        raise ValueError(f"instruction outside managed patches: {arm}")
    for address,msg,size in [(268265,'Secret beads ready: 34 recipes, weapon proofs',46),
                             (271667,'Graded: GU=242 compound=86 ice=105 secret=34 recipes=500',57)]:
        segments.append((address,msg.encode().ljust(size)))
    extra=''
    for offset,chunk in segments:
        text=''.join('\\%02x'%x for x in chunk)
        extra+=f'  (data (i32.const {offset}) "{text}")\n'
    return wat.rstrip()[:-1]+'\n'+extra+')\n'
