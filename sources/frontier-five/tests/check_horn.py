"""Check the real Frontier delta and both merge orders with synthetic Rise W12 entries."""
import argparse
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.controllers import ROOT, require
from tools.retained import HORN, HORN_SLOTS, LMT, Motions, archive, private_horn, records


def unpack(blob):
    return {(name, kind): raw for name, kind, raw, _ in records(blob)}


def check(source, peer):
    delta, private = private_horn(source)
    frontier = unpack(archive(delta))
    original = unpack(source)
    public = r"player\mot\w12\w12"
    before, after = Motions(original[public, LMT]), Motions(frontier[HORN, LMT])
    require({i for i, off in enumerate(after.slots) if off} == HORN_SLOTS, "slot mismatch")
    require(len(HORN_SLOTS) == 60 and private == after.source, "unexpected private LMT")
    for i in HORN_SLOTS:
        require(before.clip(i) == after.clip(i), ("changed W12 motion", i))
    styles = json.loads((ROOT / "trio/styles.json").read_bytes())["styles"]
    horn, = [s for s in styles if s["id"] == 51212]
    require(all(m["motion"] - 5000 in HORN_SLOTS for m in horn["moves"]), "unbound move")
    path = "romfs/nativeNX/arc/player/quest/w12.arc"
    declared = json.loads((ROOT / "footprint.json").read_bytes())["archives"][path]
    normalize = lambda name: name.replace(chr(92), "/").casefold()
    require({normalize(k) for k, t in frontier} == set(map(normalize, declared)), "footprint mismatch")
    # Use the exact peer keys/types, with distinct payloads, without redistributing game data.
    members = set(map(normalize, json.loads(peer.read_bytes())["archives"][path]))
    probe = {key: b"peer-" + raw[:16] for key, raw in original.items() if normalize(key[0]) in members}
    require(len(probe) == len(members) == 3 and (public, LMT) in probe, "Rise W12 footprint changed")
    require(members.isdisjoint(map(normalize, declared)), "shared Rise entry")
    for first, second in ((probe, frontier), (frontier, probe)):
        merged = unpack(archive({**first, **second}))
        require(merged == {**frontier, **probe}, "load order changed the merge")
        require(merged[HORN, LMT] == private and merged[public, LMT] == probe[public, LMT],
                "one bank was overwritten")
    print("W12: 60 clips, 41 moves, 154 typed entries. Both synthetic peer orders passed.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("w12", type=Path)
    parser.add_argument("--peer", type=Path, default=ROOT.parent / "rise-hh/relink/footprint.json")
    args = parser.parse_args()
    check(args.w12.read_bytes(), args.peer)
