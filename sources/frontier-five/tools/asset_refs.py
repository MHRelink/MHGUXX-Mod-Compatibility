"""Cross-check the supplied effect tables, equipment models and sound references.

Source archives share sound assets. The W02/W03/W12 one-bank parser is too
narrow here: the Hagyoku lance selects two banks, different requests may share
a zone, and the great sword includes explicit stop rows.
"""

from collections import Counter
from struct import unpack_from
from .banks import DSP, EFL, SBKR, SRQR, particles, u32
from .controllers import require

MODEL = 0x58A15856


def program_zones(data, name, assets):
    require(data[:8] == b"SBKR\x04\0\0\0", name)
    programs, count, mixes = unpack_from("<III", data, 8)
    pos = 20 + programs * 12
    zones = []
    for _ in range(count):
        end = data.index(0, pos)
        wave = data[pos:end].decode()
        require(0 < end - pos < 64 and (wave, DSP) in assets, wave)
        params = data[end + 1 : end + 81]
        require(len(params) == 80 and u32(params, 0) == DSP, wave)
        lo, hi = params[76:78]
        require(lo <= hi, wave)
        zones.append((lo, hi))
        pos = end + 81
    require(pos + 8 * mixes == len(data), name)
    bank = {}
    for i in range(programs):
        flags, first = unpack_from("<II", data, 20 + 12 * i)
        size = (flags >> 17) & 1023
        pid = flags & 65535
        require(first + size <= count and pid not in bank, (name, pid))
        bank[pid] = zones[first : first + size]
    return bank, count


def sound_routes(data, name, programs, counts):
    require(data[:8] == b"SRQR\x05\0\0\0", name)
    n, table = u32(data, 8), u32(data, 32)
    require(table == 52 + 132 * n, name)
    names = []
    for i in range(table, u32(data, table), 4):
        p = u32(data, i)
        bank = data[p : data.index(0, p)].decode()
        require(bank in programs, bank)
        names.append(bank)
    refs = {}
    for j in range(n):
        off = 52 + 132 * j
        key, note = unpack_from("<HB", data, off)
        link, program = unpack_from("<HH", data, off + 28)
        mode = data[off + 8]
        require(mode in (1, 2) and key not in refs, (name, key))
        refs[key] = link
        if mode == 2:
            counts["stop"] += 1
            continue
        bank = u32(data, off + 84)
        require(bank < len(names), (name, bank))
        zones = programs[names[bank]].get(program, ())
        require(any(note == 255 or lo <= note <= hi for lo, hi in zones), (name, key, note))
        counts["play"] += 1
    for key in refs:
        seen = set()
        while key != 65535:
            require(key in refs and key not in seen, (name, key))
            seen.add(key)
            key = refs[key]
    return names


def check(assets, equipment):
    counts = Counter()
    tables = particles(assets)
    counts["selectors"] = sum(len(block) for block in tables.values())
    programs = {}
    used = set()
    for (name, kind), raw in assets.items():
        if kind == SBKR:
            programs[name], size = program_zones(raw, name, assets)
            counts["zones"] += size
        elif kind == DSP:
            counts["waves"] += 1
        elif kind == EFL:
            counts["effects"] += 1
    for (name, kind), raw in assets.items():
        if kind == SRQR:
            used.update(sound_routes(raw, name, programs, counts))
            counts["request_tables"] += 1
    require(used == set(programs), used ^ set(programs))
    counts["sound_banks"] = len(programs)
    for table in equipment:
        for e in table["equipments"]:
            counts["levels"] += len(e["levels"])
            for key in ("model", "offhand_model"):
                if key == "offhand_model" and table["weapon"] != 17:
                    continue
                require((e[key], MODEL) in assets, e[key])
                counts[key] += 1
    require(
        counts
        == dict(
            selectors=9348,
            effects=8218,
            request_tables=41,
            sound_banks=42,
            play=525,
            stop=32,
            waves=423,
            zones=515,
            levels=42,
            model=10,
            offhand_model=2,
        ),
        counts,
    )
    return dict(sorted(counts.items()))
