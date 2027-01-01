#!/usr/bin/env python3
"""Build, verify or select from a private Frontier source library. Python 3.10+."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
from frontier import TARGETS, collect, require


EXTRA = {"unbound": "有珠名无参数", "tower": "天廊石与印", "excluded": "占位与硬币", "related": "原料与同名相关物品"}
LABELS = {**{k: v[0] for k, v in TARGETS.items()}, **EXTRA}
FIELDS = ["FZ物品ID", "简体名称", "原名", "归属", "类别", "FZ参数ID", "原孔数", "技能与点数",
          "辿异效果", "同参数物品ID", "核对提示", "稀有度索引", "图标", "颜色", "持有上限",
          "卖价", "买价", "获取提示", "原服说明", "原物品偏移", "原参数偏移"]
PLAN_FIELDS = ["FZ物品ID", "简体名称", "目标", "原孔数", "原服效果", "核对提示",
               "GU物品ID", "GU孔数", "GU技能", "点数制", "等级制", "自定义素材与数量", "自定义费用", "备注"]


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8", newline="\n")


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write_csv(path, header, records):
    with path.open("x", encoding="utf-8-sig", newline="") as file:
        out = csv.writer(file)
        out.writerow(header)
        out.writerows(records)


def effects(row):
    return " / ".join(f"{s['name_cn']} {s['points']:+d}" for s in row["skills"])


def zenith(row):
    return row["zenith"]["name_cn"] if row["zenith"] else ""


def csv_line(r):
    return [r["item_id"], r["name_cn"], r["name"], LABELS[r["kind"]], r["family"],
            r["param_id"] or "", r["source_slots"], effects(r), zenith(r),
            " ".join(map(str, r["shared_with"])), " / ".join(r["notes"]), r["rarity_index"],
            r["icon_index"], r["color_index"], r["max_carry"], r["sell_price"], r["buy_price"],
            r["acquisition"], r["description"], hex(r["record_offset"]),
            hex(r["param_offset"]) if r["param_offset"] is not None else ""]


def plan_line(r):
    return [r["item_id"], r["name_cn"], LABELS[r["kind"]], r["source_slots"],
            " / ".join(filter(None, [effects(r), zenith(r)])), " / ".join(r["notes"])] + [""] * 8


def fingerprint(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def inventory(folder):
    return {p.relative_to(folder).as_posix(): fingerprint(p)
            for p in sorted(folder.rglob("*")) if p.is_file()}


def render_view(path, data):
    # Embed only the readable subset. No HTTP server is needed.
    fields = ("item_id", "name", "name_cn", "kind", "family", "param_id", "source_slots",
              "description", "acquisition", "notes", "shared_with", "sell_price", "buy_price")
    rows = []
    for group in data["groups"].values():
        for r in group:
            obj = {k: r[k] for k in fields}
            obj["skills"] = [[s["domain"], s["id"], s["points"]] for s in r["skills"]]
            obj["zenith"] = r["zenith"]["id"] if r["zenith"] else 0
            rows.append(obj)
    payload = json.dumps(dict(rows=rows, skills=data["skills"], labels=LABELS),
                         ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c")
    template = Path(__file__).with_name("viewer.html.in").read_text(encoding="utf-8")
    require(template.count("@@PAYLOAD@@") == 1, "浏览模板占位符有误")
    path.write_text(template.replace("@@PAYLOAD@@", payload), encoding="utf-8", newline="\n")


def build(plain, names, out):
    mapping = read_json(names) if names else {}
    require(isinstance(mapping, dict) and all(isinstance(x, str) for x in mapping.values()), "简体对照格式错误")
    data = collect(plain, lambda s: mapping.get(s, s))
    groups = data["groups"]
    primary = sorted((r for k in TARGETS for r in groups[k]), key=lambda r: r["item_id"])
    require(len({r["item_id"] for r in primary}) == len(primary), "主表同一物品出现多次")
    audit = out / "audit"
    reference = out / "reference"
    audit.mkdir(parents=True)
    reference.mkdir()
    for kind, group in groups.items():
        folder = out if kind in TARGETS else audit
        write_json(folder / f"{kind}.json", group)
        write_csv(folder / f"{LABELS[kind]}.csv", FIELDS, map(csv_line, group))
    write_csv(out / "全珠子.csv", FIELDS, map(csv_line, primary))
    write_json(out / "skills.json", data["skills"])
    write_json(audit / "parameters.json", data["params"])
    by_id = {r["item_id"]: r["name"] for rows in groups.values() for r in rows}
    write_csv(audit / "共用与未引用参数.csv", ["参数ID", "引用数量", "物品ID与原名", "参数偏移"],
              ([p["param_id"], len(p["item_ids"]), " / ".join(
                  f"{i} {by_id[i]}" for i in p["item_ids"]), hex(p["offset"])]
               for p in data["params"] if len(p["item_ids"]) != 1))
    write_csv(out / "技能点数.csv", ["FZ物品ID", "简体名称", "类别", "原始位置", "技能表", "技能ID",
                                  "原技能名", "简体技能名", "原点数"],
              ([r["item_id"], r["name_cn"], r["kind"], s.get("position"), s.get("domain", "zenith"),
                s["id"], s["name"], s["name_cn"], s.get("points")]
               for r in primary for s in r["skills"] + ([r["zenith"]] if r["zenith"] else [])))
    # No references to these files from plans, selections or the GU build.
    for key in ("recipes", "materials", "armor"):
        write_json(reference / (key + ".json"), data[key])
    mat = {r["item_id"]: r["name_cn"] for r in data["materials"]}
    write_csv(reference / "原服配方记录.csv", ["FZ物品ID", "来源表", "行号", "原服素材ID与数量字节", "原偏移"],
              ([r["item_id"], r["table"], r["index"], " / ".join(
                f"{p['item_id']} {mat[p['item_id']]} ×{p['quantity_byte']}" for p in r["ingredients"]),
                hex(r["offset"])] for r in data["recipes"]))
    write_csv(reference / "防具精炼.csv", ["FZ物品ID", "部位", "防具ID", "简体防具名", "防具原名", "防具偏移"],
              ([a["item_id"], a["group"], a["armor_id"], a["name_cn"], a["name"], hex(a["record_offset"])]
               for a in data["armor"]))
    render_view(out / "珠子查询.html", data)
    info = data["info"]
    info["simplified_map_sha256"] = fingerprint(names) if names else None
    info["files"] = inventory(out)
    write_json(out / "manifest.json", info)
    return info


def check_library(path):
    manifest = read_json(path / "manifest.json")
    actual = inventory(path)
    actual.pop("manifest.json")
    require(manifest["schema"] == 1 and manifest["files"] == actual, "文件或摘要不匹配，请先复核资料库")
    return manifest


def selection(library, target, ids):
    require(target in TARGETS and ids and len(ids) == len(set(ids)), "请提供一类下不重复的物品编号")
    label, owner, slot = TARGETS[target]
    index = {r["item_id"]: r for r in read_json(library / (target + ".json"))}
    selected = []
    for i in ids:
        require(i in index, f"FZ #{i} 不属于{label}，请核对类别及原服物品编号")
        row = index[i]
        require(row["kind"] == target and row["destination"] == slot, f"#{i} 归属错误")
        require(all(s["domain"] == owner for s in row["skills"]), f"#{i} 技能表错误")
        selected.append(dict(source=row, target=dict(owner=owner, slot=slot, item_id=None, slots=None,
                              skills=None, recipe=None, cost=None, status="pending")))
    return selected


def generate(args):
    require(not args.out.exists() and not args.out.is_symlink(), "输出路径已存在，请指定新目录")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.out.parent) as tmp:
        dest = Path(tmp) / "new"
        if args.cmd == "build":
            info = build(args.plain, args.names, dest)
            check_library(dest)
            print(f"收录 {info['primary']} 条，原服装饰参数 {info['param_count']} 行")
        else:
            check_library(args.library)
            if args.cmd == "pick":
                rows = selection(args.library, args.target, args.ids)
                write_json(dest, rows)
                print(f"已选 {len(rows)} 条，只供开发参考")
            else:
                dest.mkdir()
                for k in TARGETS:
                    group = read_json(args.library / f"{k}.json")
                    write_csv(dest / f"{LABELS[k]}.csv", PLAN_FIELDS, map(plan_line, group))
                print("已创建三个独立的待移植清单，GU 字段留空")
        dest.rename(args.out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="cmd", required=True)
    for cmd in ("build", "verify", "plan", "pick"):
        p = subs.add_parser(cmd)
        if cmd in ("build", "verify"):
            p.add_argument("--plain", type=Path, required=True)
            p.add_argument("--names", type=Path, help="可选的原名到简体名 JSON 字典")
        if cmd != "build":
            p.add_argument("--library", type=Path, required=True)
        if cmd != "verify":
            p.add_argument("--out", type=Path, required=True, help="新的输出路径")
        if cmd == "pick":
            p.add_argument("--target", choices=TARGETS, required=True)
            p.add_argument("ids", type=int, nargs="+")
    args = parser.parse_args()
    if args.cmd != "verify":
        generate(args)
        return
    info = check_library(args.library)
    with tempfile.TemporaryDirectory() as tmp:
        rebuilt = Path(tmp) / "check"
        build(args.plain, args.names, rebuilt)
        require(inventory(args.library) == inventory(rebuilt), "原始输入重建结果不一致")
    print(f"已逐字节复核 {len(info['files']) + 1} 份资料，{info['primary']} 个主表编号")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, KeyError) as exc:
        sys.exit(str(exc))
