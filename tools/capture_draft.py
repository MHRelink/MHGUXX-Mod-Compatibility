"""Build additive registration candidates in a new, isolated directory."""
from collections import Counter
from copy import deepcopy
from pathlib import Path
from tempfile import TemporaryDirectory

from observed import capture, compare
from ports import attach
from registry import (ROOT, ensure, installed_build, is_windows_build, load, registry, resource,
                      same_field, save, validate_data, write_hooks)


def extra_hooks(observed, existing):
    # Match an identical filter first. If an SDK filter differs at a known
    # site, leave its manual annotation intact and flag the delta for review.
    def key(h):
        return h.start, h.kind, h.phase, h.priority, h.size

    scopes = Counter((key(h), h.scope) for h in existing)
    sites = Counter(map(key, existing))
    unmatched = []
    for h in observed:
        pair = key(h), h.scope
        if scopes[pair]:
            scopes[pair] -= 1
            sites[key(h)] -= 1
        else:
            unmatched.append(h)
    for h in unmatched:
        if sites[key(h)]:
            sites[key(h)] -= 1
        else:
            yield h


def build(data, ident, registrations, ports, *, group=None, owner=None):
    host, modules, _ = data
    ensure(ident in modules and modules[ident]["state"] == "loaded", "select one loaded module")
    row = modules[ident]
    catalog = deepcopy(registrations)
    attach(catalog, ports)
    if ident in ports:
        ensure(ports[ident]["runtime"] == ident, "register the shared Monster-Ports runtime owner")
    old = catalog.get(ident, {})
    prior = deepcopy(registrations.get(ident, {}))
    prior_hooks = prior.pop("hooks", [])
    review = compare(row, old)
    warnings = ["单次采样可能不完整。仅导入 main 注册和 GU 已接受的内容，SDK 预留单列。"]
    if prior:
        ensure((group is None or prior["group"] == group) and (owner is None or prior["owner"] == owner),
               "review ownership changes separately")
        meta = prior
        warnings.append("保留了原有登记和人工标注。未见、作用域不同及版本变化的条目请逐项复核。")
        if "abi" in meta and row["kind"] != "native":
            review["previous_native_abi"] = meta.pop("abi")
            warnings.append("模块类型已变化，旧原生 ABI 约束保存在复核记录中。")
    else:
        ensure(group and owner, "new module needs --group and --owner")
        meta = dict(schema=1, id=ident, name=ident, owner=owner, group=group, files=[],
                    archives={}, claims=[], evidence={
                        "hooks": "Relink v1 capture of main registrations. Verify coverage and manual writes.",
                        "content": "Observed accepted GU notes only. Review IDs, batches and dynamic registrations.",
                        "resources": ("Local ROMFS paths only. Review archive members." if "files" in row
                                      else "No resource inventory supplied. Review installed files."),
                    })
        if ident in ports:
            meta["port"] = ident
        warnings.append("新登记需补齐名称、依赖、资源归属及适用的 ABI 范围。")
    # Combined observations cannot establish which component owns an addition.
    # Keep the component declarations intact and put all deltas in review.json.
    if "unified_wasm" in meta:
        if installed_build(old, row) is old.get("_unified_wasm"):
            warnings.append("合并版的增量请按来源分别复核，草稿保留各组件登记。")
            return meta, prior_hooks, dict(schema=1, mode="draft", host=host, review=review,
                                           warnings=warnings, new_module=False, appended_hooks=[])
        standalone = row["kind"] == "wasm" or is_windows_build(meta, row.get("_windows_entry"))
        if not standalone or not same_field("version", meta["version"], row["version"]):
            review["previous_unified_wasm"] = meta.pop("unified_wasm")
            warnings.append("组件版本或后端已变化，请复核合并版登记。")
    # Preserve the canonical WASM registration only for an identified, matching release.
    alternate = False
    if "windows_native" in meta:
        alternate = row["kind"] == "native" and is_windows_build(meta, row.get("_windows_entry"))
        if (row["kind"] != "wasm" and not alternate) or any(
                not same_field(k, meta[k], row[k]) for k in ("version", "game", "api")):
            review["previous_windows_native"] = meta.pop("windows_native")
            warnings.append("版本、入口或后端有变动，另行复核原 Windows 原生版登记。")
            alternate = False
    for field in ("kind", "version", "game", "api"):
        if field == "kind" and alternate:
            continue
        if not same_field(field, meta.get(field), row[field]):
            meta[field] = row[field]
    if row["batch"] not in {"registered", "none"} or row.get("notes_incomplete") or row["hooks_disabled"]:
        warnings.append("存在未完成、部分注册或回调停用情况。请核对批次结果后重新采样。")
    if row["other_sites"]:
        warnings.append("SDK 和匿名位置无法写入 main 相对地址表。")
    # Compare against the expanded view but persist only this module's own
    # declarations. Never copy the shared Monster-Ports projection into it.
    added = list(extra_hooks(row["hooks"], old.get("hooks", [])))
    for kind, lo, hi in review["claims"]["added"]:
        meta["claims"].append({"type": kind, "first": lo, **({"last": hi} if lo != hi else {})})
    for bank in review["motion_banks"]["added"]:
        meta.setdefault("motion_banks", []).append(bank)
    if "files" in row:
        existing = {resource(name) for name in old.get("files", [])}
        meta["files"].extend(name for name in row["files"] if resource(name) not in existing)
    note = "Relink v1 draft. Review captured additions, retained annotations and unobserved entries."
    if note not in meta.get("notes", []):
        meta.setdefault("notes", []).append(note)
    validate_data(meta)
    report = dict(schema=1, mode="draft", host=host, review=review, warnings=warnings,
                  new_module=not prior, appended_hooks=[h.record() for h in added])
    return meta, prior_hooks + added, report


def write_candidate(snapshot, ident, out, *, owner=None, group=None, folder=None):
    out = Path(out)
    destination = out.resolve()
    ensure(not any(destination.is_relative_to(ROOT / part) for part in ("mods", "catalog", "conflicts", ".git")),
           "use a separate draft directory outside the registry data")
    ensure(not out.exists() and not out.is_symlink(), "draft output already exists")
    data = capture(snapshot, folder, [ident])
    meta, hooks, report = build(data, ident, registry(), load(ROOT / "catalog/monster-ports.json"),
                                owner=owner, group=group)
    # Stage on the destination volume so failed writes leave no partial candidate.
    destination.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=destination.parent, prefix=".relink-") as stage:
        candidate = Path(stage) / "candidate"
        target = candidate / "mods" / ident
        target.mkdir(parents=True)
        save(target / "mod.json", meta)
        write_hooks(target / "hooks.csv", hooks)
        save(candidate / "review.json", report)
        ensure(not destination.exists() and not destination.is_symlink(), "draft output already exists")
        candidate.rename(destination)
    return report
