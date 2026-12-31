"""Verify a complete emission/release run from the optional W16 test fixture."""

from pathlib import Path
from argparse import ArgumentParser
import re


def check(text, require_arena=False):
    if not __debug__:
        raise RuntimeError("Assertions required")
    assert "[exit] code 0 (closed normally)" in text
    assert "8 source controllers bound, 36 requests at 36 sites" in text
    for line in ("duplicate selector", "out of command memory", "FATAL", "hook error", "frontier-five stopped"):
        assert line not in text, line
    assert "ordered quest 11914002" in text
    assert "em140: active" in text
    rows = re.findall(
        r"MS test f=(\d+) flight=(\d+) mark=(\d+) released=(\d+) active=(\d+) peak=(\d+) "
        r"moved=(\d+) draws=(\d+) peakDraws=(\d+) per=(\d+),(\d+),(\d+),(\d+)",
        text,
    )
    assert rows, "no MS test counts"
    last = [0] * 13
    for row in rows:
        values = list(map(int, row))
        frame, flight, mark, released, active, peak, moved, draws, burst, *models = values
        assert all(x >= y for i, (x, y) in enumerate(zip(values, last)) if i != 4)
        assert active <= peak and flight + mark == released + active
        assert sum(models) == draws
        last = values
    shots = len(re.findall(r"MS selector=7 ", text))
    attached = len(re.findall(r"MS selector=12 ", text.split("em140: active", 1)[1]))
    assert shots and shots * 8 == flight, "incomplete flight or sampling"
    assert attached and attached * 5 == mark, "no arena mark or incomplete sampling"
    assert moved and draws and peak and burst
    assert active == 0 and flight + mark == released, "continue until the final mark has retired"
    print(
        f"{frame} frames, {shots} flights, {attached} marks, {released} released, {active} active, "
        f"peak active {peak}, peak four-model submissions {burst}"
    )
    events = re.findall(
        r"MS selector=(7|12) time=([0-9]+) flight=\d+ mark=\d+ active=\d+ zone=(\d+) target=(\d+) hp=(\d+)",
        text,
    )
    if require_arena or events:
        assert len(events) == shots + attached, "missing zone sample"
        combat = [(sel, t) for sel, t, z, target, hp in events if z == target == "1" and int(hp)]
        hits = [int(t) for sel, t in combat if sel == "12"]
        arena = [int(t) for sel, t in combat if sel == "7"]
        assert len(hits) == attached and all(any(0 <= t - s <= 120 for s in arena) for t in hits)
        print(f"Area 1 with a live hunter and target: {len(arena)} flights and {len(hits)} marks")
        if require_arena:
            assert len(arena) > 0 and len(hits) >= 2, "not enough arena marks"
    return shots, attached, released, peak, burst


if __name__ == "__main__":
    arg = ArgumentParser(description=__doc__)
    arg.add_argument("log", type=Path, nargs="+")
    for path in arg.parse_args().log:
        print(path.name, end=" ")
        check(path.read_text("utf-8", errors="replace"))
