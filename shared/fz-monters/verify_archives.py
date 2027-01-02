"""Compare the registered FZ archive members with a unified or legacy local build."""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
sys.path.insert(0, str(HERE / "src/shared"))
from frontier_quest import members

ENEMIES = {
    "em074_01": "shiginryu/em074_01_audio.arc",
    "em074_02": "shiginryu/em074_02_audio_plus.arc",
    "em150_00": "toa/em150_00.arc",
}
QUEST = "assets/templates/loc/arc/quest/q0011408.arc"


def checked(root, relative, digests, *, key=None):
    data = (root / relative).read_bytes()
    if sha256(data).hexdigest() != digests[key or relative]:
        raise ValueError(f"Unexpected input or build revision: {relative}")
    return data


def index(raw):
    result = {}
    for path, kind, _, _, unpack in members(raw):
        key = path.replace("\\", "/"), kind
        if key in result:
            raise ValueError(f"Duplicate ARC record: {key}")
        result[key] = sha256(unpack()).digest()
    return result


def verify(workspace, unified=None):
    inputs = json.loads((HERE / "inputs.json").read_bytes())
    outputs = json.loads((HERE / "tests/expected-files.json").read_bytes())
    if unified:
        variants = {"unified WASM": unified}
        if (unified / "mhfz-em140/mod.ini").read_bytes() != (HERE / "src/combat/mod.ini").read_bytes():
            raise ValueError("Expected the unified mhfz-em140 manifest")
    else:
        variants = {v: workspace / "dist" / f"FZ-Monters-{v}" / "runtime_mods"
                    for v in ("WASM", "Windows-x64")}
    for owner in ("hypnoc-forest", "mhfz-em140", "mhfz-em150"):
        meta = json.loads((REPO / "mods" / owner / "mod.json").read_bytes())
        expected = {}
        for port in sorted((REPO / "sources" / owner / "ports").glob("*/port.json")):
            entry = json.loads(port.read_bytes())
            form, species = divmod(entry["species"], 256)
            tag = f"em{species:03}_{form:02}"
            arc = f"arc/enemy/{tag}.arc"
            expected[arc] = "assets/" + ENEMIES.get(tag, "hypnoc/romfs/nativeNX/" + arc)
            for quest in entry["quests"]:
                expected[f"loc/arc/quest/q{quest['id']}.arc"] = QUEST
        if meta["archives"].keys() != expected.keys():
            raise ValueError(f"{owner}: wrong set of annotated ARCs")
        count = 0
        for arc, source in expected.items():
            original = index(checked(workspace, source, inputs))
            key = f"{owner}/romfs/nativeNX/{arc}"
            path = f"mhfz-em140/romfs/nativeNX/{arc}" if unified else key
            for variant, root in variants.items():
                built = index(checked(root, path, outputs, key=key))
                # ARC distinguishes types. The compatibility registry owns member paths.
                changed = {name for (name, kind), digest in built.items()
                           if original.get((name, kind)) != digest}
                listed = set(meta["archives"][arc])
                if changed != listed:
                    raise ValueError(f"{variant} {arc}: member mismatch {sorted(changed ^ listed)}")
            count += len(listed)
        print(f"{owner} ({', '.join(variants)}): {len(expected)} ARCs, {count} changed member paths")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("workspace", type=Path, help="Local FZ project with assets/ and dist/")
    parser.add_argument("--unified", type=Path, help="Extracted ZIP root containing mhfz-em140/")
    args = parser.parse_args()
    verify(args.workspace, args.unified)
