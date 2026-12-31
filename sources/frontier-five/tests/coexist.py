"""Run both passive load orders in disposable Windows test homes."""

import argparse
from pathlib import Path
import subprocess
import sys
import re
from check_peers import check, IDS
from peers import make

PLANS = {
    51002: (16, 0, "X 5 10,X 5 205,X 5 242,X 5 304,R 42 520,ZR 5 540,X 5 702"),
    51003: (14, 610, "STICK_UP 25,X 6 10,X 5 195,R 226 245,X 6 506,R 224 555"),
}


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix")
    for key in ("exe", "seed", "game", "mod", "work", "cache"):
        parser.add_argument("--" + key, type=Path, required=key != "cache")
    a = parser.parse_args()
    if not re.fullmatch("[a-zA-Z0-9_-]+", a.prefix):
        parser.error("invalid run prefix")
    work = a.work.resolve()
    for source in (a.exe.parent, a.game, a.seed, a.mod, a.cache):
        if source and work.is_relative_to(source.resolve(strict=True)):
            parser.error("choose a dedicated --work outside input directories")
    group = work / (a.prefix + "_passive")
    make(group)
    args = [
        sys.executable,
        "-B",
        "-X",
        "utf8",
        Path(__file__).with_name("live.py"),
        "--peers",
        group,
        "--probe",
    ]
    for key in ("exe", "seed", "game", "mod", "work", "cache"):
        value = getattr(a, key)
        if value:
            args.extend(["--" + key, value])
    for sid in IDS:
        duration, distance, plan = PLANS[sid]
        for side in ("before", "after"):
            extra = ["--first"] if side == "before" else []
            if distance:
                extra.extend(["--hit", "--distance", str(distance)])
            subprocess.run(
                [
                    *args,
                    f"{a.prefix}_{sid}_{side}",
                    str(sid),
                    "--duration",
                    str(duration),
                    "--plan",
                    plan,
                    *extra,
                ],
                check=True,
            )
    check(work, a.prefix, work / (a.prefix + "-callbacks.csv"))


if __name__ == "__main__":
    run()
