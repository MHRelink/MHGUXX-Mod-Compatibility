"""Input checks shared by the optional read-only FZ tests."""

from collections import defaultdict
from hashlib import sha256
from pathlib import Path
from struct import unpack_from as get, iter_unpack
import csv
import importlib.util
import sys
from tools.banks import u32, records, particles, EFL as EFL, PEL as PEL
from tools.inputs import PACKS, manifest, extract_newtype, digest
from tools.controllers import require

NAMES = ("磁斩锤", "穿龙棍")
TOKENS = ("ms", "tf")
ASSETS = ("magnet_spike", "tonfa")
EXTREME = ("great_sword", "dual_blades", "long_sword", "switch_axe", "sword_shield", "gunlance")
JKR_DIGEST = "7820857a4610fc6579ac5c3a06c2cc54051821e785236896baefd5c26e276ac1"
FZ = ARC = OUT = None
controllers = {}


def setup(root, jkr, arc, packs, tmp, output):
    global FZ, ARC, OUT, decompress
    FZ, ARC, OUT = root / "dat", arc, output
    require(digest(jkr) == JKR_DIGEST, "Incorrect reference decoder")
    spec = importlib.util.spec_from_file_location("fz_jkr_reader", jkr)
    reader = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = reader
    spec.loader.exec_module(reader)
    decompress = reader.decompress_jkr
    name, pin = PACKS["newtype"]
    archive = packs / name
    require(digest(archive) == pin, name)
    members = manifest()["newtype"]
    wanted = {f"plugins/{s}.nro" for s in ASSETS} | {f"plugins/{s}_extreme.nro" for s in EXTREME}
    which = [p for p, (rel, _, _) in members.items() if rel in wanted]
    require(len(which) == len(wanted), which)
    extract_newtype(archive, tmp, which)
    for p in which:
        controllers[Path(p).stem] = checked(tmp / p, members[p][2])


def csvout(name, header, rows):
    if OUT is not None:
        with (OUT / (name + ".csv")).open("x", encoding="utf-8-sig", newline="") as f:
            w = csv.writer(f)
            w.writerow(header.split())
            w.writerows(rows)


def checked(path, expected):
    data = path.read_bytes()
    require(sha256(data).hexdigest() == expected, path)
    return data


def contents(name):
    return {(n, k): v for n, k, v, _ in records((ARC / (name + ".arc")).read_bytes())}


def routes(t):
    """Read the Newtype route table and the TF timeline bank for each remapped selector."""
    name = ASSETS[t]
    raw = controllers[name]
    files = contents("frontier/" + name)
    route, count = [(0x702EB, 130), (0x48595, 126)][t]
    table = list(iter_unpack("<HH", raw[route : route + count * 4]))
    assert table[0][0] == 0 and all(a + b == c for (a, b), (c, _) in zip(table, table[1:]))
    assert sum(table[-1]) == len(particles(files)[rf"effect\frontier_{TOKENS[t]}\particles", 0])
    banks = defaultdict(set)
    if t:
        for clip, _, kind, bank, key, *_ in iter_unpack("<5HBB3h", raw[0x48798 : 0x48798 + 18 * 403]):
            assert 1000 <= clip < 1500 and kind < 8
            if kind > 1:
                assert key < count
                banks[key].add(bank)
    return files, raw, table, banks


def member(d, i):
    p, n = get("<II", d, 4 + 8 * i)
    assert i < u32(d, 0) and 0 < n <= len(d) - p
    v = d[p : p + n]
    return decompress(v) if v[:4] == b"JKR\x1a" else v


def particle_definitions(tables=None, banks=(4010, 4011, 4012, 4031, 4035, 4036, 4037, 4038)):
    # Repeated keys are separate layers in emitter order. The bank word at +6
    # is not part of the key. A dict of single definitions loses e.g. 4037:11.
    lib = member((FZ / "effect.bin").read_bytes(), 18)
    for i, (_, bank) in enumerate(iter_unpack("<HH", member(lib, 0))):
        if bank not in banks:
            continue
        g = member(lib, i)
        p = 28
        tabs = []
        for n, sz in zip(get("<6H", g, 2), (112, 24, 16, 16, 56, 140)):
            tabs.append([g[p + sz * j : p + sz * (j + 1)] for j in range(n)])
            p += n * sz
        assert p == len(g)
        if tables is not None:
            tables[bank] = tabs
        lookup = []
        for tab in tabs[4:]:
            keys = defaultdict(list)
            for v in tab:
                keys[get("<H", v, 4)[0]].append(v)
            lookup.append(keys)
        for j, row in enumerate(tabs[0]):
            key, wait, sub, _, bits, _, repeat = get("<7H", row, 76)
            defs = lookup[bits & 1].get(key)
            assert defs or key == 65535
            for v in defs or (None,):
                yield (bank, sub, j, wait, repeat, bits & 1, key), row, v
