"""Compare the seven actual menu deltas in an isolated Relink data root."""
import hashlib
from pathlib import Path
import struct
import zlib

from registry import ensure, read_manifest, resource

FOLDERS = {"rise-hammer": "RiseHammer", "rise-hh": "RiseHuntingHorn", "rise-ig": "RiseInsectGlaive"}
LANGS = ("chS", "chT", "eng", "fre", "ger", "ita", "spa")
LIMIT = 2 ** 20


def digest(blob, member):
    # These deltas contain exactly one zlib-compressed GUI entry. Never infer
    # equivalence for an unknown container or a partial/ambiguous member list.
    ensure(92 <= len(blob) <= LIMIT and blob[:8] == b"ARC\0\x11\0\1\0", "unexpected menu delta")
    name, kind, size, flags, pos = struct.unpack_from("<64sIIII", blob, 12)
    ensure(resource(name.split(b"\0", 1)[0].decode("ascii")) == member and kind == 0x22948394,
           "unexpected menu member or type")
    n = flags & 0x3fffffff
    ensure(flags >> 30 == 1, "unexpected menu encoding")
    ensure(pos >= 92 and pos + size == len(blob) and 0 < n <= LIMIT, "invalid menu extent")
    stream = zlib.decompressobj()
    payload = stream.decompress(blob[pos:], n + 1)
    ensure(stream.eof and not stream.unused_data and len(payload) == n, "invalid menu payload")
    return flags, hashlib.sha256(payload).hexdigest()


def inspect(stage, versions):
    stage = Path(stage).resolve(strict=True)
    evidence = {}
    for key, folder in FOLDERS.items():
        ini = read_manifest(stage / "runtime_mods" / key / "mod.ini")["mod"]
        ensure((ini["id"], ini["version"], ini["kind"], ini["game"]) ==
               (key, versions[key], "native", "1.4.0"), f"{key}: wrong development build")
        root = stage / "mods" / folder / "romfs/nativeNX"
        for lang in LANGS:
            path = f"{lang}/arc/village/common_{lang}.arc"
            prefix = "eng" if lang in ("chS", "chT") else lang
            member = f"{prefix}/gui/04_lobby/home/item_box/menu_style"
            arc = root / path
            ensure(arc.resolve(strict=True) == arc and arc.stat().st_size <= LIMIT, f"invalid menu: {path}")
            evidence[key, resource(path) + "#" + member] = digest(arc.read_bytes(), member)
    return evidence


def compare(findings, evidence):
    for issue in findings:
        if issue["rule"] != "arc-entry" or issue["level"] != "block":
            continue
        a, b = issue["mods"]
        if a == b or not all(f"|{key}@planned|" in issue["key"] for key in (a, b)):
            continue
        target = issue["target"]
        first = evidence.get((a, target))
        if first and first == evidence.get((b, target)):
            issue.update(level="info", reason="identical decoded menu member in both staged deltas",
                         sha256=first[1])
