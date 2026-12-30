"""Console and local Markdown outputs for runtime checks."""
import json
from collections import defaultdict

from diagnose import LEVELS, location
from registry import ensure


def summary(result, details):
    host = result["host"]
    yield (f"{host['platform']} · Relink {host['launcher']} · GU {host['game']} · "
           f"API {host['api']} · ABI {host['native_abi']} · Hook 计数{'开' if host['hook_stats'] else '关'}")
    yield " · ".join(f"{name} {result['counts'][key]}" for key, name in LEVELS.items())
    active = [m for m in result["modules"] if m["state"] == "loaded"]
    order = [f"{m['order']}. {m['id']}" for m in active]
    yield "加载顺序  " + (" → ".join(order) or "所选范围无已加载模块")
    yield (f"GU 已接受的编号记录 {sum(m['accepted_content'] for m in active)} 条 · "
           f"SDK 预留 {sum(len(m['reservations']) for m in active)} 条，分别统计。")
    if not result["blocks"]:
        yield "本次未发现明确阻断，仍需核对风险项与采样范围。"
    yield result["notice"]
    if details:
        yield "## 采样模块"
        for m in result["modules"]:
            line = f"- {m['id']} {m['version']} · {m['kind']} · {m['state']} · {m['batch']}"
            if "reservations" in m:
                line += f" · GU {m['accepted_content']} · SDK {len(m['reservations'])}"
            yield line
        yield "## 诊断明细"
    grouped = defaultdict(list)
    for issue in result["findings"]:
        grouped[(issue["level"], tuple(issue["mods"]), issue["source"], issue["rule"])].append(issue)
    for (level, actors, source, rule), rows in grouped.items():
        yield f"### {LEVELS[level]} · {' + '.join(actors)} · {source}/{rule}"
        for row in rows if details else rows[:3]:
            yield f"- {row['target']}  {row['reason']}  {row['action']}"
        if not details and len(rows) > 3:
            yield f"- 另有 {len(rows) - 3} 条，用 --all 或 --json 展开。"


def render(result, details):
    if result["mode"] == "diagnose":
        yield "# Relink 运行时兼容诊断"
        yield from summary(result, details)
        return
    yield "# Relink 双向加载顺序对比"
    yield "A  " + (" → ".join(result["order_a"]) or "无已加载模块")
    yield "B  " + (" → ".join(result["order_b"]) or "无已加载模块")
    swaps = result["reversed_pairs"]
    if not swaps:
        yield "未确认所选模块的相对顺序发生反转。加载失败的模块没有顺序记录。"
    else:
        yield f"相对顺序反转 {len(swaps)} 对，按 A 的先后顺序列出。"
        yield "、".join(f"{x} → {y}" for x, y in (swaps if details else swaps[:12]))
    if result["host_changes"] or result["changed_inputs"]:
        yield "宿主或模块输入有变化，无法单独判断加载顺序的影响。"
        for key, (a, b) in result["host_changes"].items():
            yield f"- {key}  {a} → {b}"
        if result["changed_inputs"]:
            yield "启用项、版本或类型不同  " + "、".join(result["changed_inputs"])
    if not result["stats_compared"]:
        yield "至少一份报告未开启 Hook 计数，已跳过计数差异。"
    yield "采样阶段和操作路径也会影响结果。只在一侧出现的记录不能证明另一侧已删除或失效。"
    yield "## 模块和事件差异"
    if not result["modules"] and not result["events"]:
        yield "所选范围内未观察到模块状态、注册或事件差异。"
    for row in result["modules"]:
        yield f"### {row['id']}"
        for key, change in row["changes"].items():
            if isinstance(change, dict):
                for side, label in (("only_a", "仅 A"), ("only_b", "仅 B")):
                    items = change[side]
                    if items:
                        yield f"- {key} · {label} {len(items)} 条"
                        if details:
                            for item in items:
                                yield "  - " + json.dumps(item, ensure_ascii=False)
            else:
                yield f"- {key}  {change[0]} → {change[1]}"
    for row in result["events"]:
        event = row["event"]
        owners = " → ".join(event[k] for k in ("earlier", "owner") if k in event)
        yield f"- {event['kind']} · {owners} · {location(event)} · {row['count_a']} → {row['count_b']}"
    for side in ("a", "b"):
        yield f"## {side.upper()} 的诊断"
        yield from summary(result[side], details)


def output(result, args):
    if args.report:
        path = args.report
        ensure(path.suffix.lower() == ".md" and not path.is_symlink(), "expected a new .md file")
        text = "\n\n".join(render(result, True)) + "\n"
        with path.open("x", encoding="utf8", newline="\n") as stream:
            stream.write(text)
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print("\n".join(render(result, args.all)))
    return int(bool(result["blocks"]))
