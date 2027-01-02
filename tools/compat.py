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
from checks import assess, classify, exclusive_pairs, scan
from ports import attach, snapshot
from registry import (MODULE_ID, ROOT, ensure, installed_build, load, manifest_build, read_manifest,
                      registry, same_field)


def markdown(mods, issues, pending, overlays=(), installed=False, exclusive=()):
    def row(*fields):
        cols = [str(s).replace("|", "\\|").replace("\n", " ").replace("<", "&lt;") for s in fields]
        out.append("| " + " | ".join(cols) + " |")

    def label(keys):
        return " + ".join(f"{k} {mods[k]['version']}" for k in keys)

    selected = {k: m for k, m in mods.items() if m["group"] != "ports"}
    counts = Counter(m["group"] for m in selected.values())
    severity = Counter(i["level"] for i in issues)
    pairs = {tuple(i["mods"]) for i in issues if i["level"] == "block"}
    rm_total = len(selected) - counts["engine"]
    engine_part = f" · 引擎模块 {counts['engine']}" if counts["engine"] else ""
    total_label = (
        f"合计 {len(selected)} 个项目（含 {rm_total} 个 Runtime MOD）"
        if counts["engine"]
        else f"合计 {len(selected)} 个 Runtime MOD"
    )
    out = [
        "# MOD 兼容检查 / Compatibility report",
        "",
        (
            f"自制 {counts['team']} · RM-API {counts['rm-api']}{engine_part} · {total_label}。"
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
    ]
    if overlays:
        scope = "安装声明检查 / Installed declarations" if installed else "补丁方案模拟 / Patch simulation"
        out[2:2] = [f"**{scope}** · {', '.join(overlays)} · [说明 / Guide](docs/fixes.md)", ""]
    else:
        out[2:2] = ["原包检查 / Base releases · [补丁方案 / Patches](docs/fixes.md) · [补丁后报告 / Patched report](PATCHED.md)", ""]
    if exclusive:
        out += [
            f"## 另有 {len(exclusive)} 组互斥，禁止同开 / Mutually exclusive pairs",
            "",
            "下列组合单独统计，未计入上方数字。补丁不会解除互斥。实际同开仍会阻断。"
            "详见 `--json` 的 `exclusive_pairs`。",
            "",
            "These pairs are counted separately. Do not enable both modules, even with overlays.",
            "",
            "| 模块和版本 | 同开阻断数 | 规则和数量 | 依据 | 建议 |",
            "|---|---:|---|---|---|",
        ]
        for entry in exclusive:
            counts = ", ".join(f"{rule} × {n}" for rule, n in entry["blockers_by_rule"].items())
            row(label(entry["mods"]), entry["blocks"], counts, entry["evidence"], entry["action"])
        out.append("")
    out += [
        "## 需要处理 / Blockers",
        "",
        "| 模块和版本 | 规则 | 位置或编号 | 依据 | 建议 |",
        "|---|---|---|---|---|",
    ]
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
            "wasm / native (Win64)" if "windows_native" in m and not installed else m["kind"],
            len(m["hooks"]),
            len(m["files"]),
        )
    variants = [m for m in selected.values() if "_unified_wasm" in m]
    if variants and not installed:
        out += [
            "", "## 合并版 / Unified WASM builds", "",
            "上表按独立模块统计。用 `--installed` 检查合并版，按实际版本合并占用。不要同时启用旧模块。",
            "Use `--installed` for the combined build. Its components are counted only once above.", "",
            "| 运行 ID | 版本 | 名称 | 入口 | 资源 | 禁止同开 |",
            "|---|---|---|---|---:|---|",
        ]
        for m in sorted(variants, key=lambda m: m["id"]):
            build = m["_unified_wasm"]
            row(m["id"], build["version"], build["name"], m["unified_wasm"]["entry"],
                len(build["files"]), ", ".join(build["conflicts"]))
    return "\n".join(out) + "\n"


def args_for(argv):
    p = argparse.ArgumentParser(description=__doc__)
    group = p.add_mutually_exclusive_group()
    group.add_argument("--mods", nargs="+", action="extend", metavar="ID")
    group.add_argument("--enabled", type=Path, help="Relink enabled.txt with sibling module discovery")
    p.add_argument(
        "--installed", type=Path, help="compare selected versions with runtime_mods/*/mod.ini"
    )
    p.add_argument("--snapshot", type=Path, help="preview a Relink F1 compatibility.json capture")
    p.add_argument("--diagnose", type=Path, metavar="CAPTURE", help="diagnose a local Relink v1 report")
    p.add_argument("--compare-orders", nargs=2, type=Path, metavar=("A", "B"),
                   help="compare two Relink exports, including actual order and rejected batches")
    p.add_argument("--diff-installed", type=Path, metavar="DIR",
                   help="preview local manifest and resource changes without a capture")
    p.add_argument("--ports", type=Path, help="check a local Monster-Ports checkout with reviewed release supplements")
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
    if a.diagnose or a.compare_orders:
        ensure(not (a.compare_orders and (a.diagnose or a.installed)),
               "compare two standalone captures without --diagnose or --installed")
        ensure(not (a.snapshot or a.diff_installed or a.ci or a.check_report or a.patched or a.enabled
                    or a.options or a.ports or a.exports) and (a.game, a.api, a.abi) == ("1.4.0", 1, 17),
               "diagnostics accept --mods, --installed, --all, --json and --report")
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


def profile(path, installed=None):
    # Relink: this is an opt-out/order file, not an allowlist.
    folder = installed or path.parent
    available = {
        d.name
        for d in folder.iterdir()
        if d.is_dir() and MODULE_ID.fullmatch(d.name) and (d / "mod.ini").is_file()
    }
    # Only automatic discovery skips dot-prefixed names and the shared directory.
    discovered = {k for k in available if not k.startswith(".") and k != "shared"}
    if installed:
        ensure(available, f"no installed manifests found under {folder}")
    ensure(path.is_file() or available, f"missing enabled file and module directories: {path}")
    listed, off = [], set()
    if path.exists():
        for line in path.read_text("utf-8-sig").splitlines():
            line = line.strip()
            disabled = line.startswith("# off: ")
            name = re.split(r"(?:^|\s)[#;]", line.removeprefix("# off: ").strip(), maxsplit=1)[
                0
            ].strip()
            if not MODULE_ID.fullmatch(name) or available and name not in available:
                continue
            if disabled:
                off.add(name)
            elif name not in listed:
                listed.append(name)
    if not available:
        print("Only an order file was found. Unlisted mods cannot be detected.", file=sys.stderr)
    return [
        k for k in listed + sorted(discovered - set(listed)) if k not in off
    ], folder if available else None


def check_install(folder, selected):
    mismatches = []
    resolved = dict(selected)
    for k, m in selected.items():
        if m["group"] == "ports":
            continue
        cfg = read_manifest(folder / k / "mod.ini")
        pairs = cfg["mod"]
        m = resolved[k] = installed_build(m, {**pairs, **manifest_build(cfg)})
        for key in ("id", "version", "kind", "game", "api"):
            value = pairs.getint(key) if key == "api" else pairs.get(key)
            if not same_field(key, value, m[key]):
                mismatches.append(f"{k}: {key} {pairs.get(key)!r} differs from {m[key]!r}")
    ensure(not mismatches, "profile differs from catalog. " + " / ".join(mismatches))
    return resolved


def run(argv=None):
    a = args_for(argv)
    mods = registry()
    port_data = (snapshot(a.ports, include_releases=True) if a.ports
                 else load(ROOT / "catalog/monster-ports.json"))
    attach(mods, port_data)
    if (a.ci or a.check_report) and any(e.get("state") == "retired" for e in port_data.values()):
        from ports_diff import retired_conflicts
        conflicts = retired_conflicts(port_data)
        ensure(not conflicts, f"retired ownership collision: {sorted(conflicts)}")
    retired = {p["runtime"] for p in port_data.values() if p.get("state") == "retired"} - mods.keys()
    pairs = exclusive_pairs(mods, [r for r in load(ROOT / "conflicts/exclusive.json")
                                   if not retired.intersection(r["versions"])])
    if a.diagnose or a.compare_orders:
        from diagnose import diagnose
        from observed import capture
        from runtime_report import output

        known = load(ROOT / "conflicts/known.json")
        if a.compare_orders:
            from order_diff import compare_orders

            first, second = map(capture, a.compare_orders)
            result = compare_orders(mods, pairs, known, first, second, a.mods)
        else:
            # A resource collision can be owned by an unselected counterpart.
            data = capture(a.diagnose, a.installed)
            result = diagnose(mods, pairs, known, data, a.mods)
        return output(result, a)
    if a.snapshot or a.diff_installed:
        from observed import preview, regular, show

        enabled = None
        if a.diff_installed:
            regular(a.diff_installed)
            order = a.diff_installed / "enabled.txt"
            if order.exists() or order.is_symlink():
                regular(order)
            enabled, _ = profile(order, a.diff_installed)
        result = preview(mods, snapshot=a.snapshot, folder=a.installed or a.diff_installed,
                         ids=a.mods, pairs=pairs, enabled=enabled)
        show(result, a.json, a.all)
        return 0  # completed preview, not a verdict
    ids, folder = a.mods, a.installed
    if a.enabled or (folder and ids is None):
        ids, folder = profile(a.enabled or folder / "enabled.txt", folder)
    if a.patched and a.mods and folder:
        enabled, _ = profile(folder / "enabled.txt", folder)
        ensure(set(ids) <= set(enabled), "selected modules must be enabled")
    if ids is not None:
        ensure((ids or folder) and len(ids) == len(set(ids)), "empty selection or duplicate ID")
        missing = set(ids) - mods.keys()
        if missing:
            from reservations import read_plans

            # Keep the release check strict. A development plan can explain a
            # missing release, but cannot attest to the installed runtime.
            planned = sorted(missing.intersection(read_plans(ROOT)))
            message = f"unknown modules: {sorted(missing)}"
            if planned:
                message += f". Development reservations only: {planned}. Run tools/team.py check for planned overlaps."
            raise ValueError(message)
        mods = {k: mods[k] for k in ids}
        # Never interpret a planning record as an installed runtime.
        ensure(not any(m["group"] == "ports" and all(
            p["state"] == "reserved" for p in m.get("port_members", {}).values()
        ) for m in mods.values()), "unreleased port reservation selected")
    if folder:
        mods = check_install(folder, mods)
    # Even with no applicable overlay, an explicitly selected exclusive pair
    # must produce a conflict diagnosis rather than an unsupported-patch error.
    active_pair = ids is not None and any(a_id in mods and b_id in mods for a_id, b_id in pairs)
    overlays = solutions.apply(mods, folder, allow_empty=active_pair) if a.patched else []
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
    issues, exclusive = classify(issues, pairs, catalog=ids is None)
    known = load(ROOT / "conflicts/known.json")
    pending = assess(issues, known, full=False)
    if active_pair:
        # Already documented in the catalog. The exit status still uses every blocker.
        pending = [i for i in pending if tuple(i["mods"]) not in pairs]
    report = markdown(mods, issues, pending, overlays, bool(folder), exclusive)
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
                    "scope": "catalog" if ids is None else "selection",
                    "exclusive_pairs": exclusive,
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
        for entry in exclusive:
            print("MUTUALLY EXCLUSIVE", " + ".join(entry["mods"]),
                  f"| {entry['blocks']} blockers counted separately |", entry["action"])
            if a.all:
                for finding in entry["findings"]:
                    print("   ", finding["level"].upper(), finding["key"], finding["reason"])
        for v in issues if a.all else blocked:
            print(v["level"].upper(), v["key"], v["reason"])
            if v.get("action"):
                print("   ", v["action"])
        if not blocked and exclusive:
            print("No other registered blocker. Never enable both members of an exclusive pair.")
        elif not blocked:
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
