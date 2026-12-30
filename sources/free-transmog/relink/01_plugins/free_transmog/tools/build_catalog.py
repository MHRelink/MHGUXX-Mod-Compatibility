"""Build named appearance entries from the local GU 1.4.0 Atlas."""

import argparse
import json
from pathlib import Path
import sqlite3


PROJECT = Path(__file__).resolve().parents[1]
ROOT = PROJECT.parents[1]
ARMOR = ("helm", "body", "arm", "wst", "leg")
ARMOR_ENABLED = ("头部启用", "身体启用", "手臂启用", "腰部启用", "腿部启用")
SERIES_RECORD_SIZE = 127
PLACEHOLDERS = {"dummy", "无装备", "無裝備", "(none)", "1234567890"}
FULLWIDTH = {0x3000: " ", **{code: chr(code - 0xFEE0) for code in range(0xFF01, 0xFF5F)}}


def english(aliases):
    return next((name for name in aliases.split(" / ")
                 if name.isascii() and name.casefold() not in PLACEHOLDERS
                 and any(c.isalpha() for c in name)), "")


def rust_string(value):
    return json.dumps(value, ensure_ascii=False).replace("\\u0000", "")


def main(db_path):
    optional_files = {}
    with sqlite3.connect(db_path.as_uri() + "?mode=ro", uri=True) as db:
        files = {row[0] for row in db.execute(
            "SELECT path FROM files WHERE path LIKE 'nativeNX/arc/weapon/%/%.arc' "
            "OR path LIKE 'nativeNX/arc/player/com/_/%/%.arc' "
            "OR path LIKE 'nativeNX/arc/otomo/mod/%/_.arc'"
        )}
        entries = db.execute(
            "SELECT kind, record_key, name, aliases, fields_json, source, record_offset FROM game_records "
            "WHERE kind IN ('武器', '防具', '随从武器', '随从防具', '猎虫') ORDER BY game_id, record_key"
        ).fetchall()

    series_path = ROOT / next(entry[5] for entry in entries if entry[0] == "防具")
    series_table = series_path.read_bytes()
    color_table = series_path.with_name("ArmorColorData.acd").read_bytes()
    series_count = int.from_bytes(series_table[4:8], "little")
    assert len(series_table) == 8 + series_count * SERIES_RECORD_SIZE
    assert len(color_table) == 8 + int.from_bytes(color_table[4:8], "little") * 5
    series_models = [0] * series_count
    weapon_models = [{} for _ in range(15)]
    groups = [{} for _ in range(23)]
    armor_sets = {}
    for kind, key, name, aliases, fields_json, _, offset in entries:
        name = name.strip()
        if not name or name.casefold() in PLACEHOLDERS:
            continue
        first, _, second = key.partition("/")
        fields = json.loads(fields_json)
        by_name = {field["name"]: field["value"] for field in fields if "name" in field}
        by_label = {field["label"]: field["value"] for field in fields if "label" in field}
        if kind == "防具":
            order = by_label["显示顺序"]
        elif kind == "猎虫":
            order = by_name["mIndex"]
        else:
            order = by_name["mSortID"]
        selection = None
        palettes = (0, 0)
        if kind == "武器":
            model = by_name["mModelID"]
            group = int(first[1:])
            paths = {3: f"nativeNX/arc/weapon/{first}/{model:03}.arc"}
            selection = int(second)
            weapon_models[group][selection] = model
            palettes = (by_name["mColorIndex"],) * 2
        elif kind == "猎虫":
            # Hunter profile field 5 was reserved for the unused w05 category.
            group = 5
            model = by_name["mModelId"]
            paths = {3: f"nativeNX/arc/weapon/bug/{model:03}.arc"}
        elif kind == "防具":
            model = by_label["模型 ID"]
            part = int(second)
            if not by_label[ARMOR_ENABLED[part]]:
                continue
            group = 15 + part
            series = int(first)
            row = series_table[offset:offset + SERIES_RECORD_SIZE]
            assert int.from_bytes(row[:4], "little") == series
            series_models[series] = model
            palette = []
            for index in (114, 117):
                unique, palette_row, default = row[index:index + 3]
                palette.append(color_table[8 + 5 * palette_row + part] if unique else default)
            selection = series
            palettes = tuple(palette)
            paths = {}
            for index, (sex, label) in enumerate(zip("mf", ("男性可用", "女性可用"))):
                if by_label[label]:
                    paths[1 << index] = f"nativeNX/arc/player/com/{sex}/{model:03}/{ARMOR[part]}.arc"
        else:
            part = 0 if kind == "随从武器" else 1 + int(second)
            model = by_name["mModelID"]
            if part and not by_name[f"mEnableParts[{part - 1}]"]:
                continue
            group = 20 + part
            paths = {3: f"nativeNX/arc/otomo/mod/{model:03}/{'whb'[part]}.arc"}
            if part:
                palettes = (by_name[("mBaseColHelm", "mBaseColBody")[part - 1]],) * 2
        if not model or not paths:
            continue
        genders = sum(paths)
        for mask, path in paths.items():
            if path not in files:
                optional_files.setdefault((group, model), {})[mask] = path
        if kind == "武器" and (group, model) in optional_files:
            # The GU records for these MHXX weapons use the category code in their aliases.
            aliases = " / ".join(alias for alias in aliases.split(" / ") if alias != first)
        en = english(aliases) or name
        key = (model, name, en)
        if kind == "防具":
            armor_sets.setdefault(series, {})[part] = key
        old = groups[group].get(key)
        search = {value.translate(FULLWIDTH) for value in (name, en, *aliases.split(" / "))
                  if value and value.casefold() not in PLACEHOLDERS}
        if old:
            old_genders, old_order, old_search, old_selection, old_palettes = old
            order = min(order, old_order)
            search.update(old_search)
            for index in range(2):
                if genders & old_genders & (1 << index):
                    assert palettes[index] == old_palettes[index], key
            palettes = tuple(
                old_palettes[index] if old_genders & (1 << index) else palettes[index]
                for index in range(2)
            )
            if selection is not None:
                selection = min(selection, old_selection)
            genders |= old_genders
        groups[group][key] = (genders, order, search, selection, palettes)

    optional_indices = {key: i for i, key in enumerate(sorted(optional_files))}
    lines = ["// Generated by tools/build_catalog.py from the local GU Atlas.",
             f"static OPTIONAL_MODELS: [&[(u8, &str)]; {len(optional_indices)}] = ["]
    for key in optional_indices:
        paths = optional_files[key]
        lines.append("    &[" + ", ".join(f"({mask}, {rust_string(path)})"
                                          for mask, path in sorted(paths.items())) + "],")
    lines.extend(["];", f"static ARMOR_MODELS: [u16; {len(series_models)}] = ["])
    for start in range(0, len(series_models), 20):
        lines.append("    " + ", ".join(map(str, series_models[start:start + 20])) + ",")
    lines.extend(["];", f"static WEAPON_MODELS: [&[u16]; {len(weapon_models)}] = ["])
    for records in weapon_models:
        lines.append("    &[")
        weapons = [records.get(i, 0) for i in range(max(records, default=-1) + 1)]
        for start in range(0, len(weapons), 20):
            lines.append("        " + ", ".join(map(str, weapons[start:start + 20])) + ",")
        lines.append("    ],")
    lines.extend(["];", f"pub(crate) static MODELS: [&[Appearance]; {len(groups)}] = ["])
    for category, group in enumerate(groups):
        lines.append("    &[")
        for (model, name, en), (genders, order, search, selection, palettes) in sorted(group.items()):
            fields = ("c" + rust_string(value) for value in (name, en))
            keywords = rust_string("\n".join(sorted(search)))
            key = (category, model)
            constructor = "new"
            optional = ""
            if key in optional_indices:
                constructor = "with_optional_model"
                stock = 3 & ~sum(optional_files[key])
                optional = f", ({stock}, {optional_indices[key]})"
            palette_values = f"[{palettes[0]}, {palettes[1]}]"
            appearance = ""
            if selection is not None:
                appearance = f".variant({selection}, {palette_values})"
            elif category >= 21:
                appearance = f".palettes({palette_values})"
            lines.append(
                f"        Appearance::{constructor}({model}, {genders}, {order}, "
                f"{', '.join(fields)}, {keywords}{optional}){appearance},"
            )
        lines.append("    ],")
    lines.append("];")
    lines.append("static ARMOR_SETS: &[ArmorSet] = &[")
    for series, pieces in sorted(armor_sets.items(), key=lambda pair: (
            min(groups[15 + part][key][1] for part, key in pair[1].items()), pair[0])):
        if len(pieces) < 2:
            continue
        _, name, en = pieces.get(1, next(iter(pieces.values())))
        selections = [0] * 5
        search = set()
        for part, key in pieces.items():
            _, _, keywords, selection, _ = groups[15 + part][key]
            selections[part] = selection | 0x8000
            search.update(keywords)
        labels = ', '.join('c' + rust_string(value) for value in (name, en))
        keywords = rust_string("\n".join(sorted(search)))
        lines.append(f"    ArmorSet {{ series: {series}, pieces: {selections}, "
                     f"labels: ({labels}), search: {keywords} }},")
    lines.append("];")
    out = PROJECT / "src/catalog_data.rs"
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("Named entries per category:", *(len(group) for group in groups))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--atlas", type=Path, default=ROOT / "05_reference/MHGU数据图鉴/atlas.sqlite")
    main(parser.parse_args().atlas.resolve())
