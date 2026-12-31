"""Compare two isolated --record-media runs. Both input logs are read-only."""

from argparse import ArgumentParser
from collections import Counter
from dataclasses import dataclass
from decimal import Decimal
from pathlib import Path
import csv
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.controllers import STYLES

CONTROLLER = {item[0]: name for name, item in STYLES.items()}
VOICE_BANK = dict(zip(range(10, 18), "gs db ls sa sns gl ms tf".split(), strict=True))
# The live observer samples the animation cursor at event dispatch. Fail
# paired tests on a shift of a tenth of a frame or more, even if IDs match.
MAX_DRIFT = Decimal("0.100")

EVENT = re.compile(r"trace (PEL|SFX) (\S+) action=(\d+) clip=(\d+) frame=([.0-9]+)")
ACTION = re.compile(r"sample cmd=16 action=(\d+) clip=(\d+) take=(\d+) frame=([.0-9]+) name=(.*)")
HEADING = "风格ID 动作段 原包特效 新版特效 原包回收 新版回收 两边模型名数 原包音效 新版音效 原包多选语音 新版多选语音 相同固定请求数 固定请求最大采样帧差 动作首帧最大采样差".split()


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


@dataclass
class Samples:
    actions: list
    events: list
    meshes: set
    freed: Counter
    banks: dict
    sequence: list
    plugins: set
    bound: bool


def read(path):
    text = path.read_text("utf-8", errors="replace")
    require("[exit] code 0 (closed normally)" in text, path)
    for error in (
        "PEL invalid",
        "FATAL",
        "hook error",
        "frame error",
        "wasm trap",
        "frontier-five stopped",
        "error: [string",
    ):
        require(error not in text, (path, error))
    actions = ACTION.findall(text)
    require(actions, ("no equipped actions", path))
    events = [
        (kind, key, int(act), int(clip), Decimal(frame))
        for kind, key, act, clip, frame in EVENT.findall(text)
    ]
    require(len(events) == text.count("trace PEL ") + text.count("trace SFX "), (path, "unparsed events"))
    require(len(actions) == text.count("sample cmd=16 "), (path, "unparsed actions"))
    meshes = set(re.findall(r"PEL drawn (\S+)", text))
    freed = Counter(map(int, re.findall(r"PEL freed (\d+)", text)))
    counts = Counter(int(k.rsplit("/", 1)[1]) for t, k, *_ in events if t == "PEL")
    require(freed <= counts, (path, "more releases than submissions"))
    banks = {}
    for clip, group in re.findall(
        r"sample cmd=\d+ action=\d+ clip=(\d+) .*name=player\\mot\\frontier_\w+\\([024])\b", text
    ):
        index = int(clip) >> 8
        require(banks.setdefault(index, int(group)) == int(group), path)
    control = path.with_name("test.ctl")
    keys = (
        [ln for ln in control.read_text("ascii").splitlines() if not ln.startswith(("shot ", "sdlquit"))]
        if control.is_file()
        else []
    )
    plugins = set(re.findall(r"loaded ([\w-]+)\.nro at ", text))
    bound = "16 source controllers bound, 71 requests at 53 sites" in text
    return Samples(actions, events, meshes, freed, banks, keys, plugins, bound)


def choices(path):
    result = {}
    with path.open(encoding="utf-8-sig", newline="") as f:
        for sid, _, clip, frame, bank, options, _, _ in list(csv.reader(f))[1:]:
            if bank != "2":
                continue
            pitches = {int(key) for key in re.findall(r"(\d+)×", options)}
            if 255 in pitches:
                result.setdefault((int(sid), int(clip), int(frame)), set()).update(
                    4096 + x for x in pitches if x != 255
                )
    return result


def split_optional(events, banks, sid, voice):
    fixed = []
    variable = []
    for event in events:
        kind, key, action, clip, frame = event
        bank = re.fullmatch(r"sound\\se\\pl\\frontier_(\w+)\\voice_[fm]/\d+", key)
        if kind == "SFX" and bank and bank[1] == VOICE_BANK.get(sid) and clip >> 8 in banks:
            track = 1000 + 100 * banks[clip >> 8] + (clip & 127)
            cue = int(key.rsplit("/", 1)[1])
            # Sound sampling reads the frame before the step. Only treat a
            # positively identified cue with an authored silent option as optional.
            marker = [
                (sid, track, pos)
                for pos in (int(frame), int(frame) + 1)
                if cue in voice.get((sid, track, pos), ())
            ]
            if len(marker) == 1:
                variable.append((event, marker[0]))
                continue
        fixed.append(event)
    return fixed, variable


def compare(sid, first, second, voice):
    a, b = read(first), read(second)
    require(CONTROLLER.get(sid) in a.plugins and not a.bound, (sid, "expected the original plugin first"))
    require(not b.plugins and b.bound, (sid, "expected the standalone Relink mod second"))
    require(a.sequence and a.sequence == b.sequence, (sid, "input plans differ"))
    require(a.banks == b.banks, (sid, "motion banks", a.banks, b.banks))
    require(
        [(m, c, t, n) for m, c, t, _, n in a.actions] == [(m, c, t, n) for m, c, t, _, n in b.actions],
        (sid, "actions differ"),
    )
    first_delta = max(abs(Decimal(x[3]) - Decimal(y[3])) for x, y in zip(a.actions, b.actions, strict=True))
    require(first_delta < MAX_DRIFT, (sid, "action frame drift", first_delta))
    require(a.meshes == b.meshes, (sid, "drawn mesh names", a.meshes ^ b.meshes))
    require(a.freed == b.freed, (sid, "retirement", a.freed - b.freed, b.freed - a.freed))
    l, u = split_optional(a.events, a.banks, sid, voice)
    r, v = split_optional(b.events, b.banks, sid, voice)
    require(len(l) == len(r), (sid, "nonoptional count", len(l), len(r)))
    delta = Decimal(0)
    for i, (x, y) in enumerate(zip(l, r, strict=True)):
        require(x[:-1] == y[:-1], (sid, i, x, y))
        delta = max(delta, abs(x[-1] - y[-1]))
    require(delta < MAX_DRIFT, (sid, "fixed event frame drift", delta))
    pa, pb = [sum(row[0] == "PEL" for row in run.events) for run in (a, b)]
    return [
        sid,
        len(a.actions),
        pa,
        pb,
        a.freed.total(),
        b.freed.total(),
        len(a.meshes),
        len(a.events) - pa,
        len(b.events) - pb,
        len(u),
        len(v),
        len(l),
        str(delta),
        str(first_delta),
    ]


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("style", type=int)
    parser.add_argument("source_log", type=Path)
    parser.add_argument("wasm_log", type=Path)
    args = parser.parse_args()
    voice = choices(args.build / "audit/原包随机声轨.csv")
    row = compare(args.style, args.source_log, args.wasm_log, voice)
    for key, value in zip(HEADING, row, strict=True):
        print(key, value)
