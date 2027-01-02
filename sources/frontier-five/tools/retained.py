"""Validate and stage the three retained 1.4.2 styles for the single mod."""

from hashlib import sha256
from pathlib import Path
import json, struct, zlib
from .banks import records, sounds, particles, u32
from .motions import private_bank, selected_bank, Motions

ROOT = Path(__file__).resolve().parents[1]
ARC = Path("romfs/nativeNX/arc/player/quest")
BANKS = {
    2: (398, "ad7647a0e403f03ba984c8a9f3bb930f87d2dfffd0703003be4b8a2d301db368"),
    3: (559, "eb9e600159145972835a376e974b64d8035806cacf16a875f36f419c1a4d2867"),
    12: (275, "7c2e8c50a12384d5dd7b4bf36100d49a29ac5323294735bc2dc9949b40433d93"),
}
PRIVATE = r"player\mot\fz19_hammer"
HORN = r"player\mot\fz19_horn"
# FZ W08 -> GU W12. The four holes and slots >=128 are retail data.
HORN_SLOTS = frozenset(range(20, 84)) - {51, 52, 61, 80}
LMT = 0x76820D81
ICONS = [
    {"slot": slot, "path": r"GUI\%s\icon" % key}
    for slot, key in ((255, "frontier_magnet_spike"), (254, "frontier_tonfa"))
]


def archive(entries):
    result = bytearray((12 + len(entries) * 80 + 32767) & ~32767)
    struct.pack_into("<4sHH", result, 0, b"ARC\0", 17, len(entries))
    for i, ((path, kind), blob) in enumerate(entries.items()):
        assert len(path) < 64 and blob
        payload = zlib.compress(blob, 9)
        struct.pack_into(
            "<64s4I",
            result,
            12 + i * 80,
            path.encode("ascii"),
            kind,
            len(payload),
            len(blob) | 0x40000000,
            len(result),
        )
        result += payload
    assert {(n, k): b for n, k, b, _ in records(result)} == entries
    return result


def private_hammer(original, base):
    # W02 is the one real overlap with rise-hammer. Retain the identifiers
    # that the PEL and sounds refer to. No retail LMT or hit-shape override.
    key = (r"player\mot\w02\w02", 0x76820D81)
    delta = {k: b for k, b in original.items() if base.get(k) != b}
    assert base.keys() <= original.keys()
    assert set(base).intersection(delta) == {key, (r"effect\pel\pl\w02_000", 0x5A525C16)}
    bank, slots = private_bank(base[key], delta.pop(key))
    assert len(slots) == 69 and max(slots) < 128
    delta[PRIVATE, key[1]] = bank
    assert key not in delta and all("hitsize" not in name for name, _ in delta)
    return archive(delta), bank


def private_horn(source):
    """Emit only the checked W12 delta and the private style 51212 LMT."""
    assert sha256(source).hexdigest() == BANKS[12][1]
    files = {(n, k): b for n, k, b, _ in records(source)}
    # Keep the Frontier effects and sounds, never forward the retail hitsize,
    # sound call table or shared W12 motion bank from the full input archive.
    prefixes = ("effect\\cn_horn\\", "effect\\twinsmod_hh\\", "sound\\se\\pl\\cn_horn\\")
    effects = {r"effect\pel\pl\w12_000", r"effect\psl\player\mot\w12\w12"}
    delta = {(name, kind): data for (name, kind), data in files.items()
             if name.startswith(prefixes) or name in effects}
    assert len(delta) == 153 and all(k != LMT for _, k in delta)
    bank = selected_bank(files[r"player\mot\w12\w12", LMT], HORN_SLOTS)
    delta[HORN, LMT] = bank
    return delta, bank


def prepare_assets(stock, asset_dir):
    """One-time extraction. Rebuilds subsequently use only the checked local inputs."""
    p = asset_dir / "w02.arc"
    source = p.read_bytes()
    assert sha256(source).hexdigest() == BANKS[2][1]
    retail = (stock / "w02.arc").read_bytes()
    assert sha256(retail).hexdigest() == "622f70d36530b26d3c04aa6d7cb6ffcefb32be85b5a14f3fd007d8f366a9f942"
    old = {(n, k): b for n, k, b, _ in records(source)}
    base = {(n, k): b for n, k, b, _ in records(retail)}
    blob, lmt = private_hammer(old, base)
    (asset_dir / "w02-private.arc").write_bytes(blob)
    print(
        "W02 delta",
        len(blob),
        sha256(blob).hexdigest(),
        "hit templates",
        u32(old[r"player\hit\pl_we02_hitdata", 0x4E2EF008], 8),
    )


def emit(out, mod, assets=ROOT / "assets"):
    (mod / ARC).mkdir(parents=True, exist_ok=True)
    data = json.loads((ROOT / "trio/styles.json").read_bytes())
    assert [(s["id"], s["weapon"], len(s["moves"])) for s in data["styles"]] == [
        (51002, 2, 30),
        (51003, 3, 28),
        (51212, 12, 41),
    ]
    data = {"icons": ICONS, "styles": data["styles"]}
    slots = {}
    for s in data["styles"]:
        w = s["weapon"]
        name = f"w{w:02}"
        path = assets / f"{name}.arc"
        src = path.read_bytes()
        assert sha256(src).hexdigest() == BANKS[w][1], path
        files = {(n, k): b for n, k, b, _ in records(src)}
        assert len(files) == BANKS[w][0]
        fx = particles(files)
        audio = sounds(files)
        assert audio and fx
        if w == 12:
            assert {6202, 6203, 6206, 6217} <= audio[r"sound\se\pl\cn_horn\we08"].keys()
            assert len(fx[r"effect\pel\pl\w12_000", 0]) == 93
        if w in (2, 3):
            assert len(fx[r"effect\twinsmod_%s\particles" % ("hm" if w == 2 else "la"), 0]) == (
                74 if w == 2 else 98
            )
        lmt = files[r"player\mot\%s\%s" % (name, name), 0x76820D81]
        (hdp,) = (b for b in files.values() if b[:3] == b"HDP")
        if w == 2:
            src = (assets / "w02-private.arc").read_bytes()
            assert sha256(src).hexdigest() == "4fba3187c4644c2fc446c7992e5ef6e130e69d80c739b24951c2816431cd3db9"
            private = {(n, k): b for n, k, b, _ in records(src)}
            base = Motions(lmt)
            lmt = private[PRIVATE, 0x76820D81]
            separated = Motions(lmt)
            active = [i for i, offset in enumerate(separated.slots) if offset]
            assert len(separated.slots) == len(base.slots) == 256 and len(active) == 69 and max(active) < 128
            assert all(base.clip(i) == separated.clip(i) for i in active)
            assert all(
                "hitsize" not in name and (name == PRIVATE or key != 0x76820D81) for name, key in private
            )
            assert len(private) == 228
            assert all(k == (PRIVATE, 0x76820D81) or b == files[k] for k, b in private.items())
            s["motion_banks"] = [PRIVATE]
        elif w == 12:
            delta, lmt = private_horn(src)
            src = archive(delta)
            s["motion_banks"] = [HORN]
        (mod / ARC / (name + ".arc")).write_bytes(src)
        ids = {m["id"] for m in s["moves"]}
        hits = 0
        for m in s["moves"]:
            i = m["id"]
            slot = m["motion"] - 5000
            assert 0 < i < 256 and i not in slots and 0 <= slot < 128
            start, end = m.get("start", 0), m["end"]
            offset = u32(lmt, 8 + 4 * slot)
            assert offset and 0 <= start < end < u32(lmt, offset + 8)
            if w in (2, 12):
                m["motion"] = 8000 + slot
            assert "next" not in m or m["next"] in ids
            for b in m.get("branches", []):
                assert b["move_id"] in ids and start <= b["from"] <= b["to"] < end
            last = start
            for h in m.get("hits", []):
                assert 0 <= h["template"] < u32(hdp, 8) and h["duration"] > 0
                assert last <= h["frame"] and h["frame"] + h["duration"] <= end
                last = h["frame"] + h["duration"]
                hits += 1
            slots[i] = w * 256 + slot
        print(f"{name}: {len(ids)} moves, {hits} hit windows")
    assert len(slots) == 99
    blob = json.dumps(data, separators=(",", ":"), ensure_ascii=False)
    assert len(blob.encode()) < 65536
    (out / "content.json").write_text(blob, encoding="utf8")
    (spin,) = (m["hits"] for m in data["styles"][-1]["moves"] if m["id"] == 206)
    assert len(spin) == 2 and all(h["frame"] >= 8 for h in spin)
    swishes = ",".join("{%d,%d}" % (h["frame"] - 8, h["frame"] + h["duration"]) for h in spin)
    entries = ",".join(f"[{i}]={v}" for i, v in sorted(slots.items()))
    (out / "content.h").write_text(
        f"#define HAMMER_BANK {json.dumps(PRIVATE)}\n"
        f"#define HORN_BANK {json.dumps(HORN)}\n"
        '#define STYLE_NOTICE "frontier-five: 51002 51003 51212 (99 moves) queued"\n'
        f"static const char content[] = {json.dumps(blob, ensure_ascii=False)};\n"
        f"static const unsigned short swishes[2][2] = {{{swishes}}};\n"
        f"static const unsigned short slots[256] = {{{entries}}};\n",
        encoding="utf8",
    )
