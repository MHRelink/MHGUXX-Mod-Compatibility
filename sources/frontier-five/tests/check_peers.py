"""Read passive-peer replay logs from both load orders. No host or game is launched."""

from pathlib import Path
import argparse
import csv
import re
from collections import Counter
from peers import ROWS
from tools.controllers import require

IDS = (51002, 18, 50034, 51003, 50036)
PATTERN = re.compile(r"\[rm:peer-test-(\d+)\] peer ([0-9a-f]+) (-?\d+) count=(\d+) returned=(\d+)")
EXPECTED = {
    (str(n), f"{off:x}", str(priority)) for n, group in enumerate(ROWS, 1) for off, priority, *_ in group
}


def check(home, prefix, out=None, strict=True):
    results = []
    for side in ("before", "after"):
        calls = Counter()
        for sid in IDS:
            path = home / f"{prefix}_{sid}_{side}"
            log = path / "test.log"
            if not strict and not log.is_file():
                continue
            t = log.read_text("utf8", errors="replace")
            if not strict and "closed normally" not in t:
                continue
            require("[exit] code 0 (closed normally)" in t and "9 loaded, 0 failed" in t, log)
            require("8 source controllers bound, 36 requests at 36 sites" in t, log)
            require(
                not any(x in t for x in ("FATAL", "hook error", "wasm trap", "frame error", "stopped, line")),
                log,
            )
            loaded = re.findall(r"\[rm\] loaded ([^ ]+) ", t)
            require(len(loaded) == 9 and loaded[-1] == "fixture", loaded)
            require(loaded.index("frontier-five") == (7 if side == "before" else 0), loaded)
            # Reused caches can skip reporting merges. The hammer run must play its private bank.
            merged = re.findall(
                r"archives merged:.+? <- (\d+) entries changed by .*?/runtime_mods/([^/]+)/.+?w02\.arc", t
            )
            if merged:
                expected = [("1", "peer-test-1"), ("228", "frontier-five")]
                require(merged == (expected if side == "before" else expected[::-1]), merged)
            if sid == 51002:
                moves = re.findall(r"motion (80\w\w) player\\mot\\fz19_hammer/(\d+) ", t)
                require(("8055", "41") in moves and ("8069", "82") in moves, moves)
            latest = {}
            for owner, off, priority, n, returned in PATTERN.findall(t):
                key = owner, off, priority
                require(n == returned and int(n) >= latest.get(key, 0), (path, key, n, returned))
                latest[key] = int(n)
            require(set(latest) == EXPECTED, (EXPECTED - set(latest), set(latest) - EXPECTED))
            calls.update(latest)
            damage = re.findall(
                r"(?:settled: move=\w+ local=true|projectile: move=\w+) hp=([1-9]\d*) status=matched\b", t
            )
            print(
                path.name,
                "observed",
                sum(v > 0 for v in latest.values()),
                "merged",
                len(merged),
                "confirmed hits",
                len(damage),
                "damage",
                sum(map(int, damage)),
            )
        missing = sorted(k for k in EXPECTED if not calls[k])
        print(side, "untouched", missing)
        if strict:
            require(not missing, missing)
        for key in sorted(EXPECTED):
            results.append([side, key[0], "0x" + key[1], key[2], calls[key]])
    if out:
        with out.open("x", encoding="utf-8-sig", newline="") as f:
            w = csv.writer(f)
            w.writerow(["测试模块相对顺序", "模块序号", "偏移", "优先级", "五场记录的已返回次数下限"])
            w.writerows(results)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("home", type=Path)
    parser.add_argument("prefix")
    parser.add_argument("--out", type=Path)
    a = parser.parse_args()
    check(a.home, a.prefix, a.out)
