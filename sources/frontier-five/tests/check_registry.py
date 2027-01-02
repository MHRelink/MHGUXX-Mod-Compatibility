"""Read a local Compatibility checkout as data. No registry code or network access."""

from collections import Counter
from configparser import ConfigParser
from pathlib import Path
from argparse import ArgumentParser
import csv
import json
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.audit import inventory
from tools.controllers import require, ROOT
from tools.banks import records


MOD = "frontier-five"

# GU publishes the first three services as needed. The final two are observed
# GU data writes during service setup. None is a patch owned by this RM.
OBSERVED = [(0x177290, 8), (0x177334, 8), (0x16C2F4, 8), (0x212670C, 4), (0x21241CC, 4)]


def read_sites(path, measured=False):
    with path.open(encoding="utf-8-sig", newline="") as f:
        table = csv.reader(f)
        header = next(table)
        if not measured:
            require(header[:5] == ["offset", "kind", "phase", "priority", "size"], (path, header))
        return Counter(
            (int(at, 0), kind, phase, int(priority), int(size))
            for at, kind, phase, priority, size, *_ in table
        )


def owned(settings):
    result = {}
    for row in settings["claims"]:
        first = row["first"]
        end = row.get("last", first)
        require(0 <= first <= end <= 65535, row)
        result.setdefault(row["type"], set()).update(range(first, end + 1))
    return result


def check(build, registry, native=None, actual=None):
    settings = ROOT
    package = json.loads((settings / "footprint.json").read_bytes())
    registered = registry / "mods" / MOD
    previous = json.loads((registered / "mod.json").read_bytes())
    # Only the four obsolete standalone packages lost their manifest exclusions.
    retired = {"mhfz-harudo-zx", "frontier-trio", "frontier-twins", "frontier-styles"}
    removed = set(previous.get("conflicts", ())) - set(package.get("conflicts", ()))
    require(removed <= retired, ("removed conflict", removed - retired))
    for key in ("claims", "files", "motion_banks"):
        require(all(x in package[key] for x in previous[key]), ("removed ownership", key))
    for path, members in previous["archives"].items():
        require(set(members) <= set(package["archives"][path]), path)
    require(read_sites(registered / "hooks.csv") <= read_sites(settings / "hooks.csv"), "lost registrations")
    mod = build / "runtime_mods" / MOD
    if actual is None:
        actual = inventory(mod)
    config = ConfigParser()
    config.read(mod / "mod.ini", encoding="utf-8")
    for key in ["id", "name", "version", "kind", "api", "game"]:
        require(config["mod"][key] == str(package[key]), ("mod.ini", key))
    require(config["load_order"]["after"] == "gu-levels", "jewel load order")
    require("conflicts" not in config and not package.get("conflicts"), "unexpected conflict declaration")
    require(set(package["files"]) == {p for p in actual["files"] if p.startswith("romfs/")}, "resource names")
    for w, n in ((2, 228), (12, 154)):
        path = f"romfs/nativeNX/arc/player/quest/w{w:02}.arc"
        members = [(name.replace(chr(92), "/").casefold(), kind)
                   for name, kind, *_ in records((mod / path).read_bytes())]
        declared = {name.replace(chr(92), "/").casefold() for name in package["archives"][path]}
        require(len(members) == n and {k for k, _ in members} == declared, ("private ARC", path))
    require(set(actual["motion_banks"]) == set(package["motion_banks"]), "motion bank names")
    armor = json.loads((build / "audit/armor.json").read_bytes())["armor"]
    ids = {
        "style": set(actual["controllers"].values()) | {s[0] for s in actual["retained"]},
        "weapon_type": set(actual["equipment"]),
        "weapon_icon": {x["slot"] for x in actual["icons"]},
        "equipment": {i for group in actual["equipment"].values() for i in group} | {r["id"] for r in armor},
        "trait": {671, 672},
    }
    require(ids == owned(package), "claimed IDs differ")
    if native:
        for w in (2, 3, 12):
            arc = f"arc/player/quest/w{w:02}.arc"
            path = "romfs/nativeNX/" + arc
            base = {(k, t): data for k, t, data, _ in records((native / arc).read_bytes())}
            names = [
                k.replace("\\", "/").casefold()
                for k, t, data, _ in records((mod / path).read_bytes())
                if data != base.get((k, t))
            ]
            changed = set(names)
            require(len(names) == {2: 228, 3: 387, 12: 154}[w], ("ARC typed count", arc, len(names)))
            require(
                changed == {k.replace("\\", "/").casefold() for k in package["archives"][path]},
                ("ARC entries", arc),
            )
            print(arc, len(names), "changed or new members,", len(changed), "registered paths")
    raw = subprocess.check_output(["node", ROOT / "tests/check_runtime.js", build, "--sites", "--full"], text=True)
    sites = Counter(map(tuple, json.loads(raw.splitlines()[0])))
    require(sites.total() == 57, "Unexpected retained registration count")
    registered = read_sites(settings / "hooks.csv")
    require(sites == registered, ("registry vs WASM sites", registered - sites, sites - registered))
    print(raw.splitlines()[-1])
    count = 0
    for path in sorted((registry / "mods").glob("*/mod.json")):
        data = json.loads(path.read_bytes())
        if data["id"] == MOD:
            continue
        count += 1
        for claim in data["claims"]:
            lo = claim["first"]
            hi = claim.get("last", lo)
            require(
                not any(lo <= key <= hi for key in ids.get(claim["type"], ())),
                (path.parent.name, "ID overlap", claim),
            )
        other = path.with_name("hooks.csv")
        if not other.exists():
            continue
        for at, kind, phase, priority, length in read_sites(other).elements():
            end = at + length
            require(
                not any(at < pos + n and pos < end for pos, n in OBSERVED),
                (path.parent.name, "GU setup", hex(at)),
            )
    print("Matched", sites.total(), "runtime registrations,", len(ids["style"]), "styles,",
          len(armor), "armor entries and", count, "other declarations.")
    return sites

if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("registry", type=Path)
    parser.add_argument(
        "--native", type=Path, help="read-only GU 1.4.0 romfs/nativeNX (optional ARC comparison)"
    )
    args = parser.parse_args()
    check(args.build, args.registry, args.native)
