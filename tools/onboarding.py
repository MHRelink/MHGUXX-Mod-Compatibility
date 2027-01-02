"""Read-only registration guidance from the current checkout. No remote access."""

from collections import defaultdict

from checks import scan
from ports import attach
from registry import MODULE_ID, ensure, registry
from reservations import check_plans
from sources import location


def related_modules(ident, plans, ports, root):
    """Keep planning overlaps separate from comparisons of playable releases."""
    live = registry(root)
    attach(live, ports)  # Unlike the ownership view, exclude retired content.
    related = defaultdict(set)
    if ident in live:
        for issue in scan(live):
            if ident not in issue["mods"]:
                continue
            for other in set(issue["mods"]) - {ident}:
                if live[other]["group"] == "ports":
                    related[other].add("port:" + issue["rule"])
                else:
                    related[other].add(issue["level"] + ":" + issue["rule"])
        for key, mod in live.items():
            if ident in mod.get("requires", []):
                related[key].add("dependent")
        for key in live[ident].get("requires", []):
            related[key].add("requires")
    for issue in check_plans(plans, root, ports=ports):
        if ident in issue["mods"]:
            for other in set(issue["mods"]) - {ident}:
                related[other].add("plan:" + issue["level"] + ":" + issue["rule"])
    return {key: sorted(related[key]) for key in sorted(related)}


def plan_registration(ident, mods, plans, ports, catalog, root):
    ensure(MODULE_ID.fullmatch(ident), "invalid runtime ID")
    retired = {p.name for p in (root / "retired").glob("*") if p.is_dir()}
    owners = mods.keys() | plans.keys()
    for key in sorted(retired | owners | ports.keys()):
        if key.casefold() == ident.casefold():
            ensure(key not in retired, f"{key}: retired ID, see CONTRIBUTING.md#retirement")
            ensure(ident == key, f"use the exact runtime ID: {key}")
    if ident in ports:
        runtime = ports[ident]["runtime"]
        ensure(ident == runtime, f"{ident}: use Monster-Ports runtime ID {runtime}")
        ensure(any(p["state"] != "retired" for p in mods[ident]["port_members"].values()),
               f"{ident}: all Monster-Ports members retired, review upstream first")

    mod, reservation = mods.get(ident), plans.get(ident)
    release = mod if mod and mod["group"] != "ports" else None
    source = catalog["sources"].get(ident)
    steps = []
    result = dict(id=ident, release=None, reservation=None, ports={}, source=None, related={},
                  steps=steps, guide="docs/ai-registration.md")
    if ident in catalog["shared"]:
        consumers = sorted(key for key, record in catalog["sources"].items() if ident in record.get("uses", []))
        result["shared_library"] = dict(path=f"shared/{ident}/source.json", consumers=consumers)
        steps.append("同名公共库只需核对直接使用者。For library edits review consumers, no runtime registration.")
        if ident not in owners:
            return result
    if ident in ports:
        result["ports"] = {k: v["state"] for k, v in mod["port_members"].items()}
        steps.append("沿用 Monster-Ports 归属，只登记增量。Reuse port ownership, set port on release.")
    if reservation:
        result["reservation"] = dict(path=f"reservations/{ident}.json", owner=reservation["owner"])
        steps.append("编辑已有预留，转正只移除已兑现项。Edit the plan in place, keep unfinished claims.")
    else:
        steps.append("有新增占用先用 team.py reserve --dry-run 查重。Preview new claims before reserving.")
    if release:
        result["release"] = dict(path=f"mods/{ident}/", version=release["version"],
                                 owner=release["owner"], group=release["group"])
        steps.append("更新正式版时原位核对 mod.json 和 hooks.csv。Review release files in place.")
    else:
        steps.append("仅首次正式交付用 register.py 从清单起草。Draft from manifest only on first release.")
    if source:
        result["source"] = dict(path=f"sources/{ident}/source.json", visibility=source.get("visibility", "in-tree"),
                                entry=location(source), build=location(source, "build"), uses=source.get("uses", []))
        if "repo" in source:
            steps.append("在上游修改，只核对获准披露的引用与路径。Verify upstream ref and paths, no copy.")
        else:
            steps.append("核对实际构建版本，增量更新授权源码和构建说明。Review in-tree code and build guide.")
    else:
        if ident not in owners:
            steps.append("关联源码前先完成有效预留或正式登记。Reserve or register before adding source.")
        steps.append("获授权后用 team.py source --dry-run 预览导入或外链。Preview approved files or pointer.")
    if ident in owners:
        result["related"] = related_modules(ident, plans, ports, root)
    steps.append("运行 team.py check，正式登记变化时重建两份报告。Check plans and verify both reports.")
    return result


def show_plan(result):
    print(result["id"], "·", result["guide"])
    for key in ("release", "reservation", "ports", "source", "shared_library"):
        if result.get(key):
            print(key, " · ".join(f"{k}={v}" for k, v in result[key].items()))
    for n, step in enumerate(result["steps"], 1):
        print(f"{n}. {step}")
    if result["related"]:
        print("相关登记，先看阻断和互斥 / Review before testing. Do not co-enable blocked pairs.")
        for key, reasons in result["related"].items():
            print(" ", key, ", ".join(reasons))
