"""Explain a local Relink v1 capture without promoting observations to catalog facts."""

from collections import Counter

from checks import assess, scan
from observed import enabled_exclusions, groups, summarize
from registry import check_claim, same_field
from solutions import DIANSHU_PAIR, MATERIAL_IDS


LEVELS = {"block": "阻断", "risk": "高风险", "review": "需复核", "change": "登记差异"}
EVENTS = {
    "content_claim": ("block", "宿主拒绝重复的内容预留", "核对编号归属，停用其中一个提供方。"),
    "hook_write": ("risk", "同次调用发生写入冲突", "核对写入槽位、先后顺序和最终生效值。"),
    "patch_bytes": ("risk", "宿主记录了补丁字节冲突", "核对双方修改的字节范围并隔离复测。"),
    "replace_multiple": ("risk", "多个替换回调竞争同一入口", "检查实际生效的回调。"),
    "replace_detour": ("risk", "替换回调与既有跳转冲突", "检查入口归属和被跳过的处理逻辑。"),
    "short_circuit": ("review", "调用链发生短路", "主动截断可能符合设计，请结合计数和实际效果判断。"),
}
NOTICE = "仅反映本次采样。未观察到的条目仍可能延迟注册，静态重叠需要复核。"


def location(event):
    if event["kind"] == "content_claim":
        return f"{event['type']}:{event['id']}"
    where = f"{event['region']}+{event['offset']}" if event["offset"] else "other"
    if "slot" in event:
        where += f" {event['slot']}"
        if "occurrences" in event:
            where += f" × {event['occurrences']}"
    return where


def exclusion_findings(rows, pairs, emit):
    for pair, row, matched in enabled_exclusions(rows, pairs):
        if not matched:
            emit("review", "catalog", "exclusive_version", pair, "互斥版本待核",
                 "登记的互斥组合与本次版本不同或版本未知。", "核对两个提供方的版本与声明。")
            continue
        failed = [k for k in pair if rows[k]["state"] == "failed"]
        reason = row["evidence"]
        if failed:
            reason = (f"已启用登记的互斥组合，{'、'.join(failed)} 加载失败。"
                      "快照未提供失败原因，请在 F1 核对。")
        emit("block", "catalog", "exclusive", pair, "禁止同开", reason, row["action"])


def observed_yield(issue, exact, active, events):
    """Confirm only this session's item split, never recipes or future loads."""
    if (issue["rule"] != "id" or set(issue["mods"]) != DIANSHU_PAIR.keys()
            or issue["target"] != f"item:{MATERIAL_IDS.start}-{MATERIAL_IDS[-1]}"
            or any(exact[k]["version"] != v for k, v in DIANSHU_PAIR.items())):
        return False
    for k in DIANSHU_PAIR:
        row = active[k]
        if row["batch"] != "registered" or row["notes_incomplete"]:
            return False
    if any(e["kind"] == "content_claim" and e["type"] == "item" and e["id"] in MATERIAL_IDS
           and (e["owner"] in DIANSHU_PAIR or e.get("earlier") in DIANSHU_PAIR) for e in events):
        return False
    jewel = active["dianshu-rm"]
    if any(("item", n) in jewel["reservations"] for n in MATERIAL_IDS):
        return False
    kept = {n for kind, n in jewel["claims"] if kind == "item"}
    materials = {n for kind, n in active["anjanath-lab"]["claims"] if kind == "item"}
    if materials != set(MATERIAL_IDS) or len(kept) != 256 or kept & materials:
        return False
    # An unrelated ID can replace a missing item without changing the count.
    expected = groups(check_claim(c) for c in exact["dianshu-rm"]["claims"] if c["type"] == "item")
    return groups(("item", n, n) for n in kept | materials) == expected


def catalog_findings(catalog, pairs, known, host, active, events, emit):
    # Never apply a different release's declarations. Installed overlays may
    # keep the same version. Only direct evidence can resolve a static warning.
    exact = {k: catalog[k] for k, m in active.items()
             if k in catalog and catalog[k]["group"] != "ports"
             and all(same_field(field, m[field], catalog[k][field]) for field in ("version", "kind"))}
    found = scan(exact, game=host["game"], api=host["api"], abi=host["native_abi"])
    assess(found, known, full=False)
    for i in found:
        if i["level"] != "block" or tuple(i["mods"]) in pairs:
            continue
        rule, target = i["rule"], i["target"]
        if rule == "requires" and target in active:
            continue
        if observed_yield(i, exact, active, events):
            emit("change", "snapshot", "dianshu-yield", i["mods"], target,
                 "本次蛮颚龙登记了 8 个素材编号，秘传珠登记了其余 256 个物品。",
                 "仅确认本次物品分配。锻造配方和另一加载顺序需分别核对。")
            continue
        emit("block" if rule == "declared" else "risk", "catalog", rule, i["mods"], target,
             i.get("evidence", "命中原包登记规则，尚未核对补丁或运行条件。"),
             i.get("action", "核对依赖、声明和对应版本的安装情况。"))


def module_findings(m, emit):
    ident = m["id"]
    if m["state"] == "disabled":
        return
    if m["state"] == "failed":
        emit("block", "runtime", "load_failed", [ident], "加载失败",
             "宿主未加载该模块，快照不含原始错误文本。", "检查 F1 诊断及依赖。")
        return
    if m["batch"] in {"rejected", "unavailable"}:
        emit("block", "runtime", "batch_" + m["batch"], [ident], f"rc={m['batch_rc']}",
             ("内容注册被拒绝" if m["batch"] == "rejected" else "内容适配器不可用")
             + f"，此前成功批次 {m['accepted_batches']} 个。",
             "保留已接受的内容，检查宿主诊断和编号冲突。")
    if m["batch"] == "pending":
        emit("review", "runtime", "pending", [ident], "注册未完成", "当前采样早于注册结果。", "稍后重新导出。")
    if m.get("notes_incomplete"):
        emit("review", "runtime", "incomplete", [ident], "记录不完整", "内容记录已截断。", "不要据此删除登记。")
    if m["hooks_disabled"]:
        emit("risk", "runtime", "hooks_disabled", [ident], "回调已禁用",
             "已登记的回调可能未生效，补丁独立处理。", "检查 F1 诊断和回调错误。")
    if m["catalog_version"] is None:
        emit("change", "catalog", "unregistered", [ident], m["version"], "尚未登记。", "生成草稿并人工复核。")
    elif m["changes"]:
        target = ", ".join(f"{k} {a} → {b}" for k, (a, b) in m["changes"].items())
        emit("change", "catalog", "identity", [ident], target, "本次身份信息与登记不同。", "按准确版本复核。")
    for key in ("hooks", "scopes", "claims", "motion_banks", "files"):
        if key not in m:
            continue
        added, missing = len(m[key]["added"]), len(m[key]["not_seen"])
        if added or missing:
            emit("change", "snapshot", key, [ident], f"新增 {added} · 未见 {missing}",
                 "对照本次采样的条目或区间。", "核对延迟注册、配置分支和采样范围。")


def counter_findings(active, emit):
    # A selected module can block a callback owned by an unselected module.
    for ident, row in active.items():
        for stat in row["observed"]:
            actors = [ident]
            target = f"{ident} · {stat['region']} {stat['offset'] or '—'} {stat['phase']}"
            counts = " · ".join(f"{k}={stat[k]}" for k in ("errors", "missed", "skip", "no_next") if stat[k])
            if "last" in stat:
                actors.append(stat["last"]["owner"])
                counts += f" · 末次拦截 {stat['last']['owner']}"
            emit("risk" if stat["errors"] or stat["missed"] else "review", "stats", "hook_stats",
                 actors, target, counts, "检查末次拦截者与回调设计，计数只覆盖本次运行。")


def diagnose(catalog, pairs, known, data, ids=None):
    host, rows, events = data
    result = summarize(catalog, data, pairs, ids)
    active = {k: m for k, m in rows.items() if m["state"] == "loaded"}
    selected = set(rows if ids is None else ids)
    findings = []

    def emit(level, source, rule, actors, target, reason, action):
        if selected.intersection(actors):
            findings.append(dict(level=level, source=source, rule=rule, mods=sorted(set(actors)),
                                 target=target, reason=reason, action=action))

    exclusion_findings(rows, pairs, emit)
    catalog_findings(catalog, pairs, known, host, active, events, emit)
    counter_findings(active, emit)
    for m in result["modules"]:
        module_findings(m, emit)
    for event in result["events"]:
        kind = event["kind"]
        level, reason, action = EVENTS[kind]
        actors = [event[k] for k in ("earlier", "owner") if k in event]
        if "earlier" in event:
            reason += f"（{event['earlier']} → {event['owner']}）"
        emit(level, "runtime", kind, actors, location(event), reason, action)
    for overlap in result["overlaps"]:
        rule = overlap["rule"]
        if rule == "scoped":
            continue
        if rule == "id":
            level, reason = "block", "两个已接受批次记录了同一内容编号。"
        elif rule in {"patch", "exclusive", "file"}:
            level, reason = "risk", "可见声明存在独占范围或文件重叠。"
        else:
            level, reason = "review", "存在共享入口或资源，尚不能确认覆盖。"
        emit(level, "snapshot", rule, overlap["mods"], overlap["target"], reason,
             "核对加载顺序及双方实际效果。")
    findings.sort(key=lambda i: (list(LEVELS).index(i["level"]), i["mods"], i["rule"], i["target"]))
    counts = Counter(i["level"] for i in findings)
    result.update(mode="diagnose", notice=NOTICE, findings=findings, blocks=counts["block"],
                  counts={key: counts[key] for key in LEVELS})
    return result
