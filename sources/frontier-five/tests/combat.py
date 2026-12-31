"""Run all 19 equipped style checks serially in different offline test homes."""

import argparse
from pathlib import Path
import re
import subprocess
import sys

# The hunter inputs only use game buttons. The optional position fixture is
# implemented in hit.lua and is never installed with the player distribution.
PLANS = {
    16: (12, 610, "STICK_UP 25,X 6 10,X 5 187,A 5 220,A 6 392,X 6 507,X 6 620"),
    17: (13, 610, "STICK_UP 25,X 6 10,X 5 190,X 6 268,A 6 355,R 6 463,A 6 463,MINUS 6 580,X 5 660"),
    18: (14, 610, "STICK_UP 25,X 6 10,X 5 195,X 6 258,A 6 384,A 6 445,R 6 613,B 6 613,X 6 654"),
    50034: (
        32,
        940,
        "X 6 10,X 6 185,X 6 366,A 10 557,A 7 650,A 7 745,ZR 249 894,A 7 1325,A 7 1410,X 6 1530,A 6 1734,A 6 1810",
    ),
    50036: (17, 510, "X 6 10,X 60 200,X 95 335,X 111 530,A 5 670,X 98 805"),
}
IDS = (*range(10, 18), 51002, 51003, 51212)


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", help="new test run prefix")
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--ids", default=",".join(map(str, IDS)), help="comma-separated subset")
    group.add_argument(
        "--max-gear", action="store_true", help="use the final level of each of the ten supplied items"
    )
    parser.add_argument("--catalog", action="store_true", help="check GU equipment and style for each quest")
    parser.add_argument("--llvm-bin", type=Path)
    for flag in ("exe", "seed", "game", "mod", "work", "cache"):
        parser.add_argument("--" + flag, required=flag != "cache", type=Path)
    parser.add_argument("--no-jit", action="store_true")
    args = parser.parse_args()
    ids = [int(s) for s in args.ids.split(",")]
    if not re.fullmatch("[a-zA-Z0-9_-]+", args.prefix) or not set(ids) <= set(IDS) or len(set(ids)) != len(ids):
        parser.error("invalid prefix or selection")
    base = [sys.executable, "-B", "-X", "utf8", Path(__file__).with_name("live.py")]
    for key in ("exe", "seed", "game", "mod", "work", "cache"):
        value = getattr(args, key)
        if value:
            base.extend(["--" + key, value])
    if args.no_jit:
        base.append("--no-jit")
    if args.catalog or args.max_gear:
        base.append("--catalog")
        if args.llvm_bin:
            base.extend(["--llvm-bin", args.llvm_bin])
    cases = [(sid, sid, []) for sid in ids]
    if args.max_gear:
        import json

        cases = []
        tables = args.mod / "romfs/nativeNX/table/equipment/weapon"
        for filename in sorted(tables.glob("*/*.json")):
            manifest = json.loads(filename.read_bytes())
            for eq in manifest["equipments"]:
                cases.append(
                    (
                        eq["id"],
                        manifest["weapon"],
                        ["--equip", str(eq["id"]), "--upgrade", str(len(eq["levels"]) - 1)],
                    )
                )
        if len(cases) != 10:
            parser.error("expected ten equipment rows under --mod")
    failed = []
    for label, sid, flags in cases:
        name = f"{args.prefix}_{label}"
        extra = ["--hit", "--require-hit", "--area", "6"]
        if sid in PLANS:
            duration, distance, plan = PLANS[sid]
            if args.max_gear:
                duration = 14
            extra += ["--duration", str(duration), "--distance", str(distance), "--plan", plan]
        print("Starting", name, flush=True)
        result = subprocess.run([*base, name, str(sid), *extra, *flags])
        if result.returncode:
            failed.append(label)
        print("Result", name, result.returncode, flush=True)
    if failed:
        sys.exit("Review logs for " + ", ".join(map(str, failed)))


if __name__ == "__main__":
    run()
