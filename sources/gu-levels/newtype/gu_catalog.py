"""Read GU 1.4.0 source tables. A GU counterpart has only a private GJD1 id."""
from pathlib import Path
import os
import struct
from collections import Counter, defaultdict

FIRST = 2638
LAST = 2888
BANK_ID = 0x4000


def native_root():
    path = os.getenv("MHGU_DATA_DIR") or os.getenv("DATA")
    if not path:
        raise ValueError("Set MHGU_DATA_DIR to a local GU 1.4.0 data directory containing romfs")
    return Path(path).expanduser().resolve() / "romfs/nativeNX"


def native_data(name, count, stride):
    raw = (native_root()/"table"/name).read_bytes()
    if len(raw) != 8+stride*count or struct.unpack_from("<I", raw, 4)[0] != count:
        raise ValueError("Unexpected GU table " + name)
    return raw[8:]


def item_text(lang):
    data = (native_root()/lang/"table"/f"itemData_{lang}.gmd").read_bytes()
    size = struct.unpack_from("<I", data, 32)[0]
    lines = data[-size:].decode().split("\0")
    if data[:4] != b'GMD\0' or len(lines) != 2991*2+1:
        raise ValueError("Unexpected GU item descriptions")
    return lines


def gu_products(trees, expected):
    items = native_data("itemData.itm", 2991, 44)
    deco = list(struct.iter_unpack('<BBbBb', native_data("decoData.deco",251,5)))
    recipes = native_data("decoCreate.dcd",275,16)
    text = item_text('chS')
    by_id = defaultdict(list)
    for idx, (item, order, *parts) in enumerate(struct.iter_unpack("<HHHBHBHBHB", recipes)):
        mats = [(k,n) for k,n in zip(parts[::2],parts[1::2]) if k and n]
        if not mats or any(k>=FIRST for k,n in mats) or len(dict(mats)) != len(mats):
            raise ValueError(f"Bad GU ingredients at {idx}")
        by_id[item].append((idx, mats))
    if set(by_id) != set(expected) or Counter(map(len,by_id.values())) != {1:209, 2:33}:
        raise ValueError("GU recipe identities changed")
    for item, choices in by_id.items():
        delta = item - FIRST
        grade, t, pts, sub, penalty = deco[delta]
        fee, = struct.unpack_from("<I",items,44*item+23)
        # A decoration gives one whole level per slot of its native width,
        # clamped to the highest defined positive effect. The original signed
        # traits stay on the GU side and are never used as live level totals.
        level = min(grade, len(trees[t]))
        name = text[2*item]
        if not (1<=level<=grade<=3 and pts>0 and 0<fee<65536 and name):
            raise ValueError(f"Bad GU decoration {item}")
        yield dict(id=BANK_ID+delta, item=item, name=name, grade=grade, tree=t, level=level,
                   fee=fee, choices=choices, primary=pts, secondary=sub, penalty=penalty)
