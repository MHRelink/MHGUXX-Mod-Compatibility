"""Verify draw and command counts during the four seconds following each mark.

Input is the local NVN diagnostic build's log. The normal client lacks the
per-frame counters. Windows timestamps locate a window, not an animation frame.
"""
from argparse import ArgumentParser
from pathlib import Path
from collections import namedtuple
import csv
import re
from check_marks import check

DELAY = 3227
WINDOW = 4000
SAMPLE = re.compile(
    r"\[nvn-check\] used=(\d+) walked=(\d+) draws=(\d+) ms=(\d+) "
    r"m343=(\d+) m84=(\d+) m59=(\d+) m66=(\d+) em140=(\d+)"
)
STAMP = re.compile(r"^\[(\d+):(\d+):(\d+)\.(\d{3})\]")
Point = namedtuple("Point", "at used draws models")
HEADER = (
    "诊断场次 场内挂标顺序 挂标帧号 记录时长毫秒 采样帧数 窗口内后续挂标 "
    "峰值命令字节 峰值绘制 峰值四模型绘制 最邻近采样毫秒 该帧命令字节 该帧总绘制 该帧四模型绘制"
).split()


def sample(text):
    _, count, *_ = check(text)
    assert "3D 3168x1440" in text and "FXAA off" in text
    assert "a frame filled" not in text
    arena = text.split("em140: active", 1)[1]
    marks, points = [], []
    day = 0
    previous = 0
    for line in arena.splitlines():
        if "[nvn-check] used=" not in line and "MS selector=12 " not in line:
            continue
        hour, minute, second, ms = map(int, STAMP.match(line).groups())
        at = ((hour * 60 + minute) * 60 + second) * 1000 + ms + day
        if previous - at > 43200000:
            day += 86400000
            at += 86400000
        previous = at
        if "MS selector=12 " in line:
            marks.append((at, int(re.search(r" time=(\d+) ", line)[1])))
            continue
        used, walked, draws, size, *models, enemy = map(int, SAMPLE.search(line).groups())
        assert used == walked and 0 <= size <= used and sum(models) + enemy <= draws
        assert (size > 0) == (sum(models) > 0)
        points.append(Point(at, used, draws, sum(models)))
    assert count == len(marks) and points and any(p.models for p in points)
    assert all(a.at <= b.at for a, b in zip(points, points[1:]))
    return marks, points


def windows(marks, points):
    for i, (at, frame) in enumerate(marks):
        block = [p for p in points if 0 <= p.at - at < WINDOW]
        assert block and points[-1].at >= at + WINDOW, "incomplete window"
        closest = min(block, key=lambda p: abs(p.at - at - DELAY))
        assert abs(closest.at - at - DELAY) <= 50, "missing diagnostic samples"
        later = sum(0 <= t - at < WINDOW for t, _ in marks[i + 1:])
        yield [
            i + 1, frame, WINDOW, len(block), later, max(p.used for p in block),
            max(p.draws for p in block), max(p.models for p in block), closest.at - at,
            closest.used, closest.draws, closest.models,
        ]


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    rows = []
    for i, path in enumerate(args.logs, 1):
        marks, points = sample(path.read_text("utf-8", errors="replace"))
        print("diagnostic", i, "arena records", len(points), "peaks",
              max(p.used for p in points), max(p.draws for p in points), max(p.models for p in points))
        for row in windows(marks, points):
            print(*row)
            rows.append([i, *row])
    if args.report:
        with args.report.open("x", newline="", encoding="utf-8-sig") as f:
            out = csv.writer(f)
            out.writerow(HEADER)
            out.writerows(rows)


if __name__ == "__main__":
    main()
