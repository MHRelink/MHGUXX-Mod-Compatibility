"""Read back the published mod and compare with a local Monster Hunter Fz install."""

from argparse import ArgumentParser
from collections import defaultdict
from pathlib import Path
from struct import unpack_from as get
from tempfile import TemporaryDirectory
import json
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.audit import inventory
from tools.controllers import ROOT, require
from fz import curves, horn, motion, particles, retained, reference as ref


def retained_tracks(styles):
    by_slot = defaultdict(list)
    for style in styles:
        for row in style["moves"]:
            by_slot[style["weapon"], row["motion"] % 1000].append(row["id"])
    results = []
    for name, src, gu, digest, lo, hi, exclude in motion.TRIO:
        records = motion.decode(src, digest)
        ids = sorted(k for k in records if k // 100 % 2 == 0)
        slots = [i for i in range(lo, hi + 1) if i not in exclude]
        bank = ref.contents("player/quest/" + gu)
        key = {"w02": "fz19_hammer", "w12": "fz19_horn"}.get(gu, gu)
        (lmt,) = (v for (p, k), v in bank.items() if v[:4] == b"LMT\0" and p.endswith(key))
        if gu == "w03":
            ids.extend((1435, 1421, 1429))
            slots.extend((87, 88, 89))
        assert {slot for w, slot in by_slot if w == int(gu[1:])} <= set(slots)
        rows = []
        for mid, slot in zip(ids, slots, strict=True):
            moves = by_slot[int(gu[1:]), slot]
            report = motion.compare(lmt, slot, motion.body(records, mid))
            rows.append((name, src, mid, mid + 100, gu, slot, " ".join(map(str, moves)), *report))
        print(
            name, len(rows), "slots,", sum(x[7] for x in rows), "frames, max angle", max(x[-1] for x in rows)
        )
        results.extend(rows)
    assert len(results) == 195 and sum(x[7] for x in results) == 18303
    ref.csvout(
        "保留武器动作采样",
        "武器 原版 主轨 副轨 目标 动作槽 动作ID 源帧数 目标帧数 循环起点 根位移最大分量差 骨盆位移最大分量差 最大旋转角误差度",
        results,
    )


def newtype_tracks():
    rigs = [motion.skeleton(sex) for sex in "mf"]
    shared = {1018: 1413, 1084: 1028}
    common = motion.decode("plcom", motion.COMMON, {k + j for k in shared.values() for j in (0, 100)})
    rows = []
    for t, (name, src, token, digest) in enumerate(motion.NEWTYPE):
        rec = motion.decode(src, digest)
        before = len(rows)
        for (path, kind), v in ref.contents("frontier/" + ref.ASSETS[t]).items():
            if not path.startswith("player\\mot\\"):
                continue
            group = int(path[-1])
            for slot, p in enumerate(get("<%dI" % get("<H", v, 6), v, 8)):
                if not p:
                    continue
                index = slot % 128
                ident = 1000 + 100 * group + index
                reuse = t == 0 and ident in shared
                code = shared[ident] if reuse else ident
                tracks = motion.body(common if reuse else rec, code, rigs[slot // 128])
                pad = tracks[1] >= 0 or (
                    group == 0 and index in ((6, 7, 10, 11, 21, 84), (11, 12, 13, 14))[t]
                )
                result = motion.compare(v, slot, tracks, pad)
                rows.append(
                    (name, "plcom" if reuse else src, code, code + 100, f"{token}/{group}", slot, *result)
                )
        samples = rows[before:]
        print(
            name,
            len(samples),
            "slots,",
            sum(x[6] for x in samples),
            "frames, max angle",
            max(x[-1] for x in samples),
        )
    assert len(rows) == 291 and sum(x[6] for x in rows) == 22985
    ref.csvout(
        "原包磁斩锤穿龙棍动作采样",
        "武器 原版 主轨 副轨 目标 动作槽 源帧数 目标帧数 循环起点 根位移最大分量差 骨盆位移最大分量差 最大旋转角误差度",
        rows,
    )


def run():
    drive = Path("INPUT_PATH" if os.name == "nt" else "INPUT_PATH")
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path, help="directory containing runtime_mods")
    parser.add_argument("--packs", type=Path, default=drive / "QQ")
    parser.add_argument("--fz", type=Path, default=drive / "Monster Hunter Fz")
    parser.add_argument(
        "--jkr",
        type=Path,
        default=ROOT.parent
        / "deps/MHGU/mod_work/边境极之形长枪/frontier_reference/external/FrontierTextHandler/jkr_decompress.py",
    )
    parser.add_argument(
        "--exported", type=Path, help="also check the independent GU LMT exports for styles 10-17"
    )
    parser.add_argument("--report", type=Path, help="optional new directory for CSV output")
    args = parser.parse_args()
    mod = (args.build / "runtime_mods/frontier-five").resolve(strict=True)
    inventory(mod)
    wasm = (mod / "mod.wasm").read_bytes()
    start = wasm.index(b'{"icons":')
    styles = json.loads(wasm[start : wasm.index(0, start)])["styles"]
    if args.report:
        for p in [mod, args.fz, args.packs, args.exported, args.jkr.parent]:
            if p is not None:
                require(
                    not args.report.resolve().is_relative_to(p.resolve()), "Select a separate report folder"
                )
        args.report.mkdir(parents=True)
    with TemporaryDirectory() as tmp:
        ref.setup(args.fz, args.jkr, mod / "romfs/nativeNX/arc", args.packs, Path(tmp), args.report)
        retained_tracks(styles)
        newtype_tracks()
        from fz import direct

        direct.check()
        retained.original()
        horn.verify()
        streams = particles.check()
        curves.check(streams + list(retained.streams()), retained.BANKS)
        from fz import banks

        banks.check()
        if args.exported:
            from fz import exports

            exports.check(args.exported, ref.ARC / "frontier")


if __name__ == "__main__":
    run()
