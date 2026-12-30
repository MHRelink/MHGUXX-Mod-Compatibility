"""Check the catalog, an enabled.txt profile or an explicit module set."""

import argparse
import configparser
import csv
import json
import re
import struct
import sys
import zlib
from collections import Counter, defaultdict
from pathlib import Path

import solutions
from checks import assess, scan
from ports import attach, snapshot
from registry import ID, ROOT, ensure, load, registry


def markdown(mods, issues, pending, overlays=(), installed=False):
    def row(*fields):
        cols = [str(s).replace("|", "\\|").replace("\n", " ").replace("<", "&lt;") for s in fields]
        out.append("| " + " | ".join(cols) + " |")

    def label(keys):
        return " + ".join(f"{k} {mods[k]['version']}" for k in keys)

    selected = {k: m for k, m in mods.items() if m["group"] != "ports"}
    counts = Counter(m["group"] for m in selected.values())
    severity = Counter(i["level"] for i in issues)
    pairs = {tuple(i["mods"]) for i in issues if i["level"] == "block"}
    out = [
        "# MOD 兼容检查 / Compatibility report",
        "",
        (
            f"自制 {counts['team']} · RM-API {counts['rm-api']} · 合计 {len(selected)} 个 Runtime MOD。"
            f"共 {sum(len(m['hooks']) for m in selected.values())} 条入口和补丁记录，"
            f"{sum(len(m['files']) for m in selected.values())} 条资源路径。"
        ),
        "",
        (
            f"**{len(pairs)} 组需要处理，共 {severity['block']} 条阻断规则命中，其中 {len(pending)} 条未登记。** "
            f"另有 {severity['review']} 条复核提示、{severity['info']} 条分范围共享记录。"
        ),
        "",
        "阻断项包含保守拦截，并非每项都在当前版本复现了故障。未报冲突的组合也可能未经实测。",
        "",
        "Blockers include reserved ranges. Review-only overlaps and missing observations do not establish compatibility.",
        "",
        "## 需要处理 / Blockers",
        "",
        "| 模块和版本 | 规则 | 位置或编号 | 依据 | 建议 |",
        "|---|---|---|---|---|",
    ]
    if overlays:
        scope = "安装声明检查 / Installed declarations" if installed else "补丁方案模拟 / Patch simulation"
        out[2:2] = [f"**{scope}** · {', '.join(overlays)} · [说明 / Guide](docs/fixes.md)", ""]
    else:
        out[2:2] = ["原包检查 / Base releases · [补丁方案 / Patches](docs/fixes.md) · [补丁后报告 / Patched report](PATCHED.md)", ""]
    grouped = defaultdict(list)
    for v in issues:
        if v["level"] == "block":
            row(
                label(v["mods"]),
                v["rule"],
                v["target"],
                v.get("evidence", v["reason"]),
                v.get("action", "新增 / New"),
            )
        else:
            grouped[(tuple(v["mods"]), v["rule"])].append(v["target"])
    if not pairs:
        row("—", "无命中 / None", "", "", "")
    out += [
        "",
        "## 复核摘要 / Review by pair",
        "",
        "完整位置与优先级见命令行 --json 或 --all。reserved 仅来自 Monster-Ports 预留，未计入自制或 RM-API 数量。",
        "",
        "| 模块 | 规则 | 数量 | 前三个位置 |",
        "|---|---|---:|---|",
    ]
    for (keys, rule), values in sorted(grouped.items()):
        row(label(keys), rule, len(values), ", ".join(values[:3]))
    out += [
        "",
        "## 登记表 / Inventory",
        "",
        "入口数含登记库链接的预留。0 只表示没有记录。各模块的 evidence 字段说明取证范围。",
        "",
        "| 来源 | 模块 | 名称 | 版本 | 后端 | Hook / 补丁 | 资源 |",
        "|---|---|---|---|---|---:|---:|",
    ]
    for k, m in sorted(selected.items(), key=lambda t: (t[1]["group"], t[0])):
        row(
            m["group"],
            f"[{k}](mods/{k}/mod.json)",
            m["name"],
            m["version"],
            m["kind"],
            len(m["hooks"]),
            len(m["files"]),
        )
    return "\n".join(out) + "\n"


def args_for(argv):
    p = argparse.ArgumentParser(description=__doc__)
    group = p.add_mutually_exclusive_group()
    group.add_argument("--mods", nargs="+", metavar="ID")
    group.add_argument("--enabled", type=Path, help="Relink enabled.txt with sibling module discovery")
    p.add_argument(
        "--installed", type=Path, help="compare selected versions with runtime_mods/*/mod.ini"
    )
    p.add_argument("--snapshot", type=Path, help="preview a Relink F1 compatibility.json capture")
    p.add_argument("--diff-installed", type=Path, metavar="DIR",
                   help="preview local manifest and resource changes without a capture")
    p.add_argument("--ports", type=Path, help="use a local Monster-Ports checkout instead of snapshot")
    p.add_argument("--game", default="1.4.0")
    p.add_argument("--api", type=int, default=1)
    p.add_argument("--abi", type=int, default=17)
    p.add_argument("--exports", type=Path, help="plain list of available host symbols")
    p.add_argument(
        "--set", dest="options", action="append", default=[], metavar="ID:Section.Option=value"
    )
    p.add_argument(
        "--ci", action="store_true", help="full scan, only new blockers or stale records fail"
    )
    p.add_argument("--patched", action="store_true",
                   help="project the local overlays, or inspect their declarations with --installed")
    p.add_argument("--json", action="store_true")
    p.add_argument("--all", action="store_true", help="print review and scoped locations")
    p.add_argument("--report", type=Path, help="write a Markdown report")
    p.add_argument(
        "--check-report", action="store_true", help="require committed REPORT.md to be current"
    )
    a = p.parse_args(argv)
    if a.snapshot or a.diff_installed:
        ensure(not (a.diff_installed and (a.snapshot or a.installed)), "choose one preview source")
        ensure(not (a.ci or a.check_report or a.patched or a.report or a.enabled or a.options
                    or a.ports or a.exports) and (a.game, a.api, a.abi) == ("1.4.0", 1, 17),
               "preview accepts only --mods, --json, --all and a matching --installed with --snapshot")
    if a.ci or a.check_report:
        ensure(
            not (a.patched or a.mods or a.enabled or a.options or a.installed or a.ports or a.exports)
            and (a.game, a.api, a.abi) == ("1.4.0", 1, 17),
            "CI needs the complete default scan",
        )
    return a


def lines(path):
    return [
        x for row in path.read_text("utf-8-sig").splitlines() if (x := row.partition("#")[0].strip())
    ]


def profile(path, installed=None, *, valid_id=ID.fullmatch):
    # Relink: this is an opt-out/order file, not an allowlist.
    folder = installed or path.parent
    discovered = {
        d.name
        for d in folder.iterdir()
        if d.is_dir() and valid_id(d.name) and d.name != "shared" and (d / "mod.ini").is_file()
    }
    if installed:
        ensure(discovered, f"no installed manifests found under {folder}")
    ensure(path.is_file() or discovered, f"missing enabled file and module directories: {path}")
    listed, off = [], set()
    if path.exists():
        for line in path.read_text("utf-8-sig").splitlines():
            line = line.strip()
            disabled = line.startswith("# off: ")
            name = re.split(r"(?:^|\s)[#;]", line.removeprefix("# off: ").strip(), maxsplit=1)[
                0
            ].strip()
            if not name or not valid_id(name) or discovered and name not in discovered:
                continue
            if disabled:
                off.add(name)
            elif name not in listed:
                listed.append(name)
    if not discovered:
        print("Only an order file was found. Unlisted mods cannot be detected.", file=sys.stderr)
    return [
        k for k in listed + sorted(discovered - set(listed)) if k not in off
    ], folder if discovered else None


def check_install(folder, selected):
    mismatches = []
    for k, m in selected.items():
        if m["group"] == "ports":
            continue
        ini = folder / k / "mod.ini"
        pairs = {}
        active = False
        for line in lines(ini):
            if line.startswith("["):
                active = line.lower() == "[mod]"
            elif active and "=" in line:
                key, val = map(str.strip, line.split("=", 1))
                val = re.split(r"\s;", val, maxsplit=1)[0].strip()
                ensure(key not in pairs, f"duplicate {key} in {k}/mod.ini")
                pairs[key] = val
        for key in ("id", "version", "kind", "game", "api"):
            if pairs.get(key) != str(m[key]):
                mismatches.append(f"{k}: {key} {pairs.get(key)!r} differs from {m[key]!r}")
    ensure(not mismatches, "profile differs from catalog. " + " / ".join(mismatches))


def run(argv=None):
    a = args_for(argv)
    mods = registry()
    port_data = snapshot(a.ports) if a.ports else load(ROOT / "catalog/monster-ports.json")
    attach(mods, port_data)
    if a.snapshot or a.diff_installed:
        from observed import discovery_id, preview, regular, show

        ids = a.mods
        if a.diff_installed and ids is None:
            regular(a.diff_installed)
            order = a.diff_installed / "enabled.txt"
            if order.exists() or order.is_symlink():
                regular(order)
            ids, _ = profile(order, a.diff_installed, valid_id=discovery_id)
        result = preview(mods, snapshot=a.snapshot, folder=a.installed or a.diff_installed, ids=ids)
        show(result, a.json, a.all)
        return 0  # completed preview, not a verdict
    ids, folder = a.mods, a.installed
    if a.enabled or (folder and ids is None):
        ids, folder = profile(a.enabled or folder / "enabled.txt", folder)
    enabled = ids or []
    if a.patched and ids is not None:
        if a.mods and folder:
            enabled, _ = profile(folder / "enabled.txt", folder)
            ensure(set(ids) <= set(enabled), "selected modules must be enabled")
        ids = solutions.selected(ids)
    if ids is not None:
        ensure((ids or folder) and len(ids) == len(set(ids)), "empty selection or duplicate ID")
        ensure(set(ids) <= mods.keys(), f"unknown modules: {sorted(set(ids) - mods.keys())}")
        mods = {k: mods[k] for k in ids}
    if folder:
        check_install(folder, mods)
    overlays = solutions.apply(mods, folder, enabled) if a.patched else []
    options = {}
    for s in a.options:
        k, field = s.split(":", 1)
        name, v = field.split("=", 1)
        ensure(v and (k, name) not in options, "empty or duplicate setting")
        options[k, name] = v
    issues = scan(
        mods,
        options,
        game=a.game,
        api=a.api,
        abi=a.abi,
        exports=set(lines(a.exports)) if a.exports else None,
    )
    known = load(ROOT / "conflicts/known.json")
    pending = assess(issues, known, full=False)
    report = markdown(mods, issues, pending, overlays, bool(folder))
    if a.report:
        ensure(a.report.suffix.lower() == ".md" and not a.report.is_symlink(), "expected .md report")
        ensure(a.report.resolve() != ROOT / "REPORT.md" or a.ci, "use --ci to write the full REPORT.md")
        if a.report.resolve() == ROOT / "PATCHED.md":
            ensure(a.patched and not (a.mods or a.enabled or a.installed or a.ports or a.options or a.exports)
                   and (a.game, a.api, a.abi) == ("1.4.0", 1, 17), "expected complete overlay projection")
        a.report.write_bytes(report.encode())
    blocked = [v for v in issues if v["level"] == "block"]
    members = [k for k, m in mods.items() if m["group"] != "ports"]
    if a.json:
        print(
            json.dumps(
                {
                    "modules": members,
                    "overlays": overlays,
                    "installed": bool(folder),
                    "reserved": [k for k in mods if k not in members],
                    "blocks": len(blocked),
                    "new": len(pending),
                    "findings": issues,
                },
                ensure_ascii=False,
                indent=2,
            )
        )
    else:
        if overlays:
            print("Installed declarations" if folder else "Patch simulation", ", ".join(overlays))
        print(
            f"{len(members)} modules | {len(blocked)} blockers ({len(pending)} new) | "
            f"{sum(i['level'] == 'review' for i in issues)} for review"
        )
        for v in issues if a.all else blocked:
            print(v["level"].upper(), v["key"], v["reason"])
            if v.get("action"):
                print("   ", v["action"])
        if not blocked:
            print("No registered blocker. This is not proof of compatibility.")
        if a.ci:
            print("CI compares exact versioned blockers. Known conflicts remain visible.")
    if a.ci or a.check_report:
        assess(issues, known)
    if a.check_report:
        ensure(
            (ROOT / "REPORT.md").read_text("utf8") == report,
            "REPORT.md is stale. Run python tools/compat.py --ci --report REPORT.md",
        )
    return int(bool(pending if a.ci else blocked))


def main():
    try:
        return run()
    except (ValueError, KeyError, TypeError, AttributeError, OSError, csv.Error, struct.error, zlib.error, configparser.Error, IndexError) as e:
        print(f"invalid registry or input: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
