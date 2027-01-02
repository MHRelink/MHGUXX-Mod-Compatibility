#!/usr/bin/env python3
"""Offline structural check for the official 1.0-preview Accel Axe content.

This does not replace registration by the game. It checks the constraints that
the stock content registry documents so accidental reintroduction of
unsupported host fields is caught before testing.
"""
from __future__ import annotations

import hashlib
import csv
import json
import re
import struct
import sys
import zlib
from pathlib import Path

# The verifier imports the manual exporter.  Do not leave __pycache__ inside
# the release package when the check is run from the extracted archive.
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import export_manual

PACKAGE = Path(__file__).resolve().parent.parent
MOD_DIR = PACKAGE / "runtime_mods" / "accel-axe-official"
CONTENT = MOD_DIR / "content.json"
MOD_INI = MOD_DIR / "mod.ini"
EXT_SAVE = MOD_DIR / "ext_save.lua"

ROOT_FIELDS = {
    "items", "armor", "weapons", "amulets", "effect_presets", "trait_presets",
    "quests", "maps", "monsters", "monster_overrides", "rewards", "icons",
    "resources", "styles", "controllers",
}
STYLE_FIELDS = {
    "id", "weapon", "name", "details", "controller", "art_slots", "arts",
    "moves", "hunter_arts", "motion_banks", "weapon_type", "sync",
}
MOVE_FIELDS = {
    "id", "motion", "end", "start", "blend", "rate", "stamina", "steer",
    "upright", "button", "replace", "hits", "branches", "next", "art_cancel",
    "air",
}
HIT_FIELDS = {
    "frame", "duration", "template", "power", "hitstop", "stun", "secondary",
    "sweep", "projectile",
}
BUTTONS = {"x", "a", "x+a", "b", "r", "zr"}


def fail(message: str) -> None:
    raise SystemExit("verify_content: " + message)


def is_int(value) -> bool:
    return isinstance(value, int) and not isinstance(value, bool)


def main() -> int:
    data = json.loads(CONTENT.read_text(encoding="utf-8"))
    ini = MOD_INI.read_text(encoding="utf-8")
    if "version = 0.13.9" not in ini:
        fail("mod.ini version is not 0.13.9")
    if "author = 艾欧迪奥 / MHRelink项目组" not in ini:
        fail("mod.ini author attribution is missing or changed")
    if "kind = lua" not in ini or "api = 1" not in ini \
            or "game = 1.4.0" not in ini:
        fail("mod.ini must declare kind=lua, api=1 and game=1.4.0")
    if not EXT_SAVE.is_file():
        fail("ext_save.lua missing")
    unknown_root = set(data) - ROOT_FIELDS
    if unknown_root:
        fail(f"unknown root fields: {sorted(unknown_root)}")
    styles = data.get("styles", [])
    if len(styles) != 1:
        fail(f"expected one style, found {len(styles)}")
    style = styles[0]
    unknown_style = set(style) - STYLE_FIELDS
    if unknown_style:
        fail(f"unknown style fields: {sorted(unknown_style)}")
    if style.get("id") != 18 or style.get("weapon") != 18:
        fail("unexpected style/weapon ID")
    if style.get("controller") not in ("stock", "swap_x_a", "registered"):
        fail("controller must be stock, swap_x_a or registered")
    if not (10 <= style["id"] <= 65535):
        fail("style id outside custom range")
    if not (0 <= style.get("art_slots", -1) <= 3):
        fail("art_slots out of range")

    moves = style.get("moves", [])
    if not (1 <= len(moves) <= 256):
        fail("invalid move count")
    by_id = {}
    for move in moves:
        mid = move.get("id")
        if not is_int(mid) or not (0 <= mid <= 255) or mid in by_id:
            fail(f"invalid or duplicate move id {mid!r}")
        by_id[mid] = move
    for move in moves:
        unknown_move = set(move) - MOVE_FIELDS
        if unknown_move:
            fail(f"move {move.get('id')} has custom fields: {sorted(unknown_move)}")
        mid = move.get("id")
        for key in ("motion", "end"):
            if not is_int(move.get(key)):
                fail(f"move {mid}: {key} must be an integer")
        start = move.get("start", 0)
        end = move["end"]
        if not is_int(start) or not (0 <= start < end <= 3600):
            fail(f"move {mid}: invalid start/end")
        blend = move.get("blend", 0)
        rate = move.get("rate", 100)
        if not is_int(blend) or not (0 <= blend <= 60):
            fail(f"move {mid}: invalid blend")
        if not is_int(rate) or not (10 <= rate <= 400):
            fail(f"move {mid}: invalid rate")
        if "button" in move and move["button"] not in BUTTONS:
            fail(f"move {mid}: invalid button")
        hits = move.get("hits", [])
        by_hand = {}
        last_frame = -1
        for hit in hits:
            unknown_hit = set(hit) - HIT_FIELDS
            if unknown_hit:
                fail(f"move {mid} hit has custom fields: {sorted(unknown_hit)}")
            frame = hit.get("frame")
            duration = hit.get("duration")
            power = hit.get("power")
            for key, value in (("frame", frame), ("duration", duration),
                               ("template", hit.get("template")),
                               ("power", power)):
                if not is_int(value):
                    fail(f"move {mid}: hit {key} must be an integer")
            if not (start <= frame < end) or duration < 1 or not (1 <= power <= 32767):
                fail(f"move {mid}: invalid hit frame/duration/power")
            if hit.get("projectile") is None and frame + duration > end:
                fail(f"move {mid}: hit extends past move end")
            if hit.get("projectile") is None:
                if frame < last_frame:
                    fail(f"move {mid}: hits are not sorted by frame")
                last_frame = frame
                hand = bool(hit.get("secondary", False))
                windows = by_hand.setdefault(hand, [])
                if windows and frame < windows[-1][1]:
                    fail(f"move {mid}: overlapping hit windows on one hand")
                windows.append((frame, frame + duration))
            if "hitstop" in hit and not (0 <= hit["hitstop"] <= 255):
                fail(f"move {mid}: hitstop out of range")
            if "stun" in hit and not (0 <= hit["stun"] <= 127):
                fail(f"move {mid}: stun out of range")

        branch_windows = {}
        for branch in move.get("branches", []):
            if set(branch) != {"from", "to", "button", "move_id"}:
                fail(f"move {mid}: invalid branch fields")
            frm, to, button, target = (branch["from"], branch["to"],
                                       branch["button"], branch["move_id"])
            for value in (frm, to, target):
                if not is_int(value):
                    fail(f"move {mid}: branch numbers must be integers")
            if button not in BUTTONS:
                fail(f"move {mid}: invalid branch button")
            if not (start <= frm <= to < end):
                fail(f"move {mid}: branch window outside move")
            windows = branch_windows.setdefault(button, [])
            if windows and frm <= windows[-1][1]:
                fail(f"move {mid}: overlapping {button} branch windows")
            windows.append((frm, to))
            if target not in by_id:
                fail(f"move {mid}: branch target {target} does not exist")
        if "next" in move and move["next"] not in by_id:
            fail(f"move {mid}: next target {move['next']} does not exist")

    # Motion bank validation: both declared private banks must be used.
    # Bank 0 (`xr_ax\4`) carries the ground moves; bank 1 (`xr_ax\0`) carries
    # the 1021/1022/1023 jet jump clips 9021..9023.
    banks = style.get("motion_banks", [])
    if banks != ["player\\mot\\xr_ax\\4", "player\\mot\\xr_ax\\0"]:
        fail("unexpected motion_banks")
    used_banks = set()
    for move in moves:
        motion = move["motion"]
        bank, slot = divmod(motion, 1000)
        if 8 <= bank < 8 + len(banks):
            used_banks.add(bank - 8)
            if slot >= 128:
                fail(f"move {move['id']}: private bank slot out of range")
        elif bank < 8:
            if slot >= 256:
                fail(f"move {move['id']}: native bank slot out of range")
        else:
            fail(f"move {move['id']}: undeclared motion bank {bank}")
    if used_banks != set(range(len(banks))):
        fail("every declared private motion bank must be used")

    # Root buttons must be unique; all moves must be reachable through
    # button/branches/next edges.
    roots = [m["id"] for m in moves if "button" in m or "replace" in m]
    root_buttons = {}
    for mid in roots:
        move = by_id[mid]
        if "replace" in move:
            key = ("replace", move["replace"])
        else:
            from_air = bool((move.get("air") or {}).get("from_air", False))
            key = ("button", move.get("button"), from_air)
        if key in root_buttons:
            fail(f"duplicate root input {key}")
        root_buttons[key] = mid
    reachable = set(roots)
    changed = True
    while changed:
        changed = False
        for mid in list(reachable):
            move = by_id[mid]
            targets = {b["move_id"] for b in move.get("branches", [])}
            if "next" in move:
                targets.add(move["next"])
            for target in targets - reachable:
                reachable.add(target)
                changed = True
    if reachable != set(by_id):
        fail(f"unreachable moves: {sorted(set(by_id) - reachable)}")

    # Reject pure next cycles (cycles that require no further key press).
    state = {}

    def visit(node, stack):
        if state.get(node) == 1:
            fail("pure next cycle: " + " -> ".join(stack + [node]))
        if state.get(node) == 2:
            return
        state[node] = 1
        nxt = by_id[node].get("next")
        if nxt is not None:
            visit(nxt, stack + [node])
        state[node] = 2

    for mid in by_id:
        visit(mid, [])

    # Basic content sanity.
    if not data.get("weapons") or not data.get("icons"):
        fail("weapons/icons missing")
    weapon_groups = [w for w in data.get("weapons", []) if w.get("weapon") == 18]
    if len(weapon_groups) != 1:
        fail("expected exactly one weapon type 18 group")
    equipments = weapon_groups[0].get("equipments", [])
    ids = [e.get("id") for e in equipments]
    legacy_ids = [4609, 4610, 4611, 4613, 4865, 4866, 4867]
    imported_ids = list(range(5002, 5080))
    expected_ids = legacy_ids + imported_ids
    if ids != expected_ids:
        fail(f"weapon IDs differ from expected list: {ids!r}")

    # Validate the official ExtendedWeaponJson / RecipeJson constraints for
    # every row, including fixed materials and category points.
    for eq in equipments:
        imported = eq.get("id") in imported_ids
        if imported:
            # The 78 MHXR pre-registrations are intentionally data-only. They
            # must not acquire shop, smithy or upgrade entries accidentally.
            if set(eq) - {
                "id", "rarity", "name", "details", "model", "price",
                "levels", "element",
            }:
                fail(f"weapon {eq.get('id')}: unexpected imported fields")
            if any(key in eq for key in (
                "shop", "forge_recipe", "upgrade_recipe", "derivations",
            )):
                fail(f"weapon {eq.get('id')}: imported weapon is offered or upgradeable")
            for key in ("default", "eng", "jpn"):
                if not isinstance(eq.get("name", {}).get(key), str):
                    fail(f"weapon {eq.get('id')}: missing {key} name")
            if not isinstance(eq.get("details"), str) or "mIndex" not in eq["details"]:
                fail(f"weapon {eq.get('id')}: missing MHXR source details")
            model = eq.get("model", "")
            if not re.fullmatch(
                r"weapon\\xr\\accel_axe\\acaxe(?:001|002|003|005|006|007)", model
            ):
                fail(f"weapon {eq.get('id')}: unsupported imported model {model!r}")
            if "acaxe001" not in eq["details"] and not model:
                fail(f"weapon {eq.get('id')}: model fallback is undocumented")
        levels = eq.get("levels", [])
        if not (1 <= len(levels) <= 255):
            fail(f"weapon {eq.get('id')}: invalid level count")
        limit = eq.get("limit_level", 0)
        if not is_int(limit) or not (0 <= limit < len(levels)):
            fail(f"weapon {eq.get('id')}: invalid limit_level")
        if eq.get("price_change_level", 0) == 1:
            fail(f"weapon {eq.get('id')}: price_change_level 1 is rejected")
        if "shop" in eq and not isinstance(eq["shop"], (bool, dict)):
            fail(f"weapon {eq.get('id')}: invalid shop field")
        forge = eq.get("forge_recipe")
        if forge is not None:
            mats = forge.get("materials", [])
            if not (1 <= len(mats) <= 4) or len(mats) != len(set(tuple(x) for x in mats)):
                fail(f"weapon {eq.get('id')}: invalid forge materials")
            if set(forge) - {"materials", "items", "nums"}:
                fail(f"weapon {eq.get('id')}: fields outside RecipeJson")
        for i, lvl in enumerate(levels):
            if set(lvl) - {
                "sharpness", "attack", "sharpness_type", "sharpness_level", "slots",
                "defense", "affinity", "element_value", "element_value2",
                "upgrade_recipe", "upgrade_points",
            }:
                fail(f"weapon {eq.get('id')} level {i + 1}: fields outside ExtendedLevelJson")
            if not is_int(lvl.get("attack")) or lvl["attack"] < 0:
                fail(f"weapon {eq.get('id')} level {i + 1}: invalid attack")
            if not (0 <= lvl.get("sharpness_type", 0) < 164):
                fail(f"weapon {eq.get('id')} level {i + 1}: invalid sharpness_type")
            if not (0 <= lvl.get("sharpness_level", 0) <= 12):
                fail(f"weapon {eq.get('id')} level {i + 1}: invalid sharpness_level")
            if not (0 <= lvl.get("slots", 0) <= 3):
                fail(f"weapon {eq.get('id')} level {i + 1}: invalid slots")
            recipe = lvl.get("upgrade_recipe")
            points = lvl.get("upgrade_points")
            if recipe is None and points is not None:
                fail(f"weapon {eq.get('id')} level {i + 1}: points without recipe")
            if recipe is not None:
                if i + 1 == len(levels):
                    fail(f"weapon {eq.get('id')}: upgrade recipe on final level")
                if set(recipe) - {"materials", "items", "nums"}:
                    fail(f"weapon {eq.get('id')} level {i + 1}: fields outside RecipeJson")
                mats = recipe.get("materials", [])
                if not (1 <= len(mats) <= 4) or len(mats) != len(set(tuple(x) for x in mats)):
                    fail(f"weapon {eq.get('id')} level {i + 1}: invalid upgrade materials")
                if points is not None:
                    if (not isinstance(points, list) or len(points) != 2
                            or not all(is_int(v) for v in points)):
                        fail(f"weapon {eq.get('id')} level {i + 1}: invalid upgrade_points")
                    category, required = points
                    if not (1 <= category <= 337 and 1 <= required <= 255):
                        fail(f"weapon {eq.get('id')} level {i + 1}: upgrade_points out of range")
                    if len(mats) == 4:
                        fail(f"weapon {eq.get('id')} level {i + 1}: no free material slot for points")
            elif not imported and i + 1 != len(levels):
                fail(f"weapon {eq.get('id')} level {i + 1}: missing upgrade recipe")

        if imported:
            if len(levels) != 2:
                fail(f"weapon {eq.get('id')}: expected two imported placeholder levels")
            for i, lvl in enumerate(levels):
                if set(lvl) != {"attack", "sharpness_type", "sharpness_level", "slots"}:
                    fail(f"weapon {eq.get('id')} level {i + 1}: non-placeholder fields")
                if (lvl.get("sharpness_type"), lvl.get("sharpness_level"),
                        lvl.get("slots")) != (129, 10, 0):
                    fail(f"weapon {eq.get('id')} level {i + 1}: placeholder panel changed")
            if not levels[0]["attack"] <= levels[1]["attack"]:
                fail(f"weapon {eq.get('id')}: imported attack endpoints are reversed")

    bone = next((e for e in equipments if e.get("id") == 4613), None)
    if bone is None:
        fail("4613 bone Accel Axe missing")
    if bone.get("name") != "骨质爆速斧" or bone.get("rarity") != 1:
        fail("4613: unexpected name/rarity")
    if (bone.get("price"), bone.get("price_change_level"), bone.get("limit_level")) != (1100, 6, 3):
        fail("4613: unexpected price/limit fields")
    if bone.get("forge_recipe") != {"materials": [[407, 3], [589, 1], [2164, 2]]}:
        fail("4613: forge recipe differs from GU Bone Cleaver")
    expected_attacks = [80, 100, 110, 130, 140, 170, 210, 240, 270, 330, 360]
    expected_types = [9, 2, 53, 55, 50, 77, 4, 37, 75, 71, 127]
    expected_levels = [0, 0, 2, 2, 4, 4, 4, 6, 8, 8, 8]
    expected_slots = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2]
    got = bone.get("levels", [])
    if len(got) != 11:
        fail("4613: expected 11 levels")
    for i, lvl in enumerate(got):
        if (lvl.get("attack"), lvl.get("sharpness_type"), lvl.get("sharpness_level"),
                lvl.get("slots")) != (expected_attacks[i], expected_types[i],
                                       expected_levels[i], expected_slots[i]):
            fail(f"4613: GU panel mismatch at level {i + 1}")
    expected_upgrades = [
        ([[408, 3], [586, 5]], None),
        ([[409, 2]], [38, 6]),
        ([[393, 3]], [10, 8]),
        ([[413, 2], [571, 10]], [10, 10]),
        ([[587, 5], [2181, 2]], [38, 12]),
        ([[415, 2], [420, 6]], [39, 10]),
        ([[1669, 4], [485, 2], [2495, 2]], [11, 10]),
        ([[416, 3], [420, 8], [2166, 2]], [39, 12]),
        ([[417, 2], [421, 6]], [40, 10]),
        ([[419, 2], [486, 2], [1779, 1]], [12, 10]),
    ]
    for i, (materials, points) in enumerate(expected_upgrades):
        lvl = got[i]
        if lvl.get("upgrade_recipe", {}).get("materials") != materials:
            fail(f"4613: GU upgrade materials mismatch at Lv.{i + 2}")
        if lvl.get("upgrade_points") != points:
            fail(f"4613: GU upgrade_points mismatch at Lv.{i + 2}")
    if "upgrade_recipe" in got[-1] or "upgrade_points" in got[-1]:
        fail("4613: final level must not have an upgrade")

    # The six earlier Accel Axes stay registered for save compatibility but
    # must not be offered by the shop or smithy. Only the bone axe has a
    # production recipe; none of the seven has a shop entry.
    for eq in equipments:
        if eq["id"] == 4613:
            if "forge_recipe" not in eq or "shop" in eq:
                fail("4613 must be forge-only")
        elif "forge_recipe" in eq or "shop" in eq:
            fail(f"weapon {eq['id']} is not hidden from shop/forge offers")
    forge_ids = [eq["id"] for eq in equipments if "forge_recipe" in eq]
    shop_ids = [eq["id"] for eq in equipments if "shop" in eq]
    if forge_ids != [4613] or shop_ids:
        fail(f"unexpected offered weapons: forge={forge_ids!r} shop={shop_ids!r}")

    # The extension save is mod-owned; guard the integration and filename.
    main = (MOD_DIR / "main.lua").read_text(encoding="utf-8")
    if "rm.save_write" not in EXT_SAVE.read_text(encoding="utf-8"):
        fail("ext_save.lua must write through the official rm.save_write API")
    if "accel-axe-official-ext.json" not in EXT_SAVE.read_text(encoding="utf-8"):
        fail("ext_save.lua: unexpected extension save filename")
    ext_save = EXT_SAVE.read_text(encoding="utf-8")
    allow_block = re.search(
        r"local OUR_EQUIPMENT = \{(.*?)\n\}", ext_save, re.S
    )
    if not allow_block:
        fail("ext_save.lua: OUR_EQUIPMENT table not found")
    allow_ids = [int(value) for value in re.findall(r"\[(\d+)\]\s*=\s*true", allow_block.group(1))]
    if allow_ids != expected_ids:
        fail("ext_save.lua: OUR_EQUIPMENT differs from content weapon IDs")
    if "ext_save.lua" not in main:
        fail("main.lua does not load the extension save")
    if "0x54fec0" not in main or "content.json" not in main:
        fail("main.lua does not inspect the cheat site and use content.json")
    if "content-nomaterial" in main:
        fail("main.lua still selects the obsolete material-free content variant")
    if "trade_compat.lua" not in main:
        fail("main.lua does not load the scoped trade compatibility adapter")
    if (MOD_DIR / "content-nomaterial.json").exists():
        fail("obsolete content-nomaterial.json is still bundled")

    gauge = (MOD_DIR / "gauge.lua").read_text(encoding="utf-8")
    fx = (MOD_DIR / "native_fx.lua").read_text(encoding="utf-8")
    part = (MOD_DIR / "weapon_part.lua").read_text(encoding="utf-8")
    sound = (MOD_DIR / "sound_fx.lua").read_text(encoding="utf-8")
    trade = (MOD_DIR / "trade_compat.lua").read_text(encoding="utf-8")
    hud = (MOD_DIR / "hud_layout.lua").read_text(encoding="utf-8")
    manual = (MOD_DIR / "manual.lua").read_text(encoding="utf-8")

    # 0.13.7 appends a real Hunter's Notes book.  Keep the four stock UI
    # hooks, the host's page grammar (up to nine input<TAB>action rows) and
    # the exported standalone tables on one shared source.
    if "rm.asset_read('manual.lua')" not in main or "Hunter's Notes" not in main:
        fail("main.lua does not load the Hunter's Notes manual module")
    for required in (
        "0x5b1294", "0x5b0f70", "0x646a3c", "0x646ad0",
        "FIRST_EXTENSION = 15", "rm.AROUND", "rm.call_skip(call",
        "rm.guest_alloc", "rm.guest_call", "rm.guest_read_bytes",
    ):
        if required not in manual:
            fail(f"manual.lua: missing required UI/flight component {required!r}")
    if re.search(r"gu\(0x56e538,\s*panel,\s*row,\s*1,", manual):
        fail("manual.lua: list label calls must use the three-argument host form")
    try:
        manual_pages = export_manual.parse_manual()
    except (OSError, UnicodeError, ValueError) as error:
        fail(f"manual.txt invalid: {error}")
    manual_rows = sum(len(rows) for _, rows in manual_pages)
    if len(manual_pages) != 6 or manual_rows != 50:
        fail(f"unexpected manual shape: {len(manual_pages)} pages, {manual_rows} rows")
    manual_md = PACKAGE / export_manual.MARKDOWN.name
    manual_csv = PACKAGE / export_manual.CSV_OUT.name
    if not manual_md.is_file() or manual_md.read_text(encoding="utf-8") != export_manual.markdown(manual_pages):
        fail("the standalone Markdown guide is missing or differs from manual.txt")
    if not manual_csv.is_file():
        fail("the standalone CSV guide is missing")
    with manual_csv.open(encoding="utf-8-sig", newline="") as handle:
        csv_rows = list(csv.reader(handle))
    expected_csv = [["页码", "标题", "输入", "动作"]]
    for number, (heading, rows) in enumerate(manual_pages, 1):
        expected_csv.extend([str(number), heading, input_text, action_text]
                            for input_text, action_text in rows)
    if csv_rows != expected_csv:
        fail("the standalone CSV guide differs from manual.txt")
    for guide_name in (export_manual.MARKDOWN.name, export_manual.CSV_OUT.name):
        runtime_copy = MOD_DIR / guide_name
        if not runtime_copy.is_file() or runtime_copy.read_bytes() != (PACKAGE / guide_name).read_bytes():
            fail(f"runtime copy of guide table missing or differs: {guide_name}")

    # 0.13.5 adapts the host's "全生产制造列表无需素材" cheat without
    # replacing the real recipes. Keep the adapter on the official hook/call
    # API and make its exact transaction scope explicit.
    for required in (
        "0x54fe8c", "0x54ff80", "0x6fb224", "0x702d9c",
        "rm.call_result(call)", "rm.call_set_result(call, remaining)",
        "session = nil", "material-free trade compatibility active",
        "rm.guest_read_u32", "rm.event('host.frame'", "cheat_is_active()",
        "waiting for a runtime F1 toggle", "runtime cheat enabled",
    ):
        if required not in trade:
            fail(f"trade_compat.lua missing required material-free adapter logic: {required}")
    if "trade_compat.lua" not in main or re.search(
            r"^if\s+material_free\s+then", main, re.M):
        fail("main.lua must always load the runtime-toggle trade adapter")
    for forbidden in ("content-nomaterial", "guest_write", "guest_exec",
                      "asset_read"):
        if forbidden in trade:
            fail(f"trade_compat.lua must not replace recipes or write guest code: {forbidden}")
    if re.search(r"\b(?:4609|4610|4611|4613|4865|4866|4867)\b", trade):
        fail("trade_compat.lua must stay equipment-ID agnostic for future content")

    # The energy gauge is draggable through the launcher's touch interface and
    # is drawn by the official foreground custom HUD.  It must not create or
    # draw native GU HUD sprites/groups: those would be classified as item-bar
    # pieces by the host's UI layout pass and move with that HUD.
    if "hud_layout.lua" not in gauge or "HUD_LAYOUT.set_gauge" not in gauge:
        fail("gauge.lua does not load/use the draggable HUD layout module")
    if "origin_x + hud_dx" not in gauge or "origin_y + hud_dy" not in gauge:
        fail("gauge.lua does not apply the persisted HUD offset to the gauge sprites")
    for required in (
        "rm.register_controller_v1(update, draw_hud, nil)",
        "rm.ui_texture", "rm.hud_image", "assets/gauge_atlas.png",
        "foreground HUD atlas ready", "HUD_LAYOUT.to_window",
        "HUD_LAYOUT.set_viewport_aspect", "HUD_LAYOUT.visible",
    ):
        if required not in gauge:
            fail(f"gauge.lua missing foreground HUD rendering logic: {required!r}")
    for forbidden in (
        "0x54501c", "0x545bcc", "0xa4f550", "0xa4fb58", "0xa4fbf4",
        "art_create_overlay_sprite", "art_apply_slot", "native HUD ready",
    ):
        if forbidden in gauge:
            fail(f"gauge.lua still reaches the native HUD sprite path: {forbidden!r}")
    for required in (
        "rm.touch_button_add", "rm.touch_button_set", "rm.touch_button_state",
        "rm.touch_points", "rm.event('host.frame'", "rm.data_read",
        "rm.data_write", "hud_layout.json", "accel-axe-official-hud-layout",
        "visible = false", "touch drag zones created",
    ):
        if required not in hud:
            fail(f"hud_layout.lua missing required touch/layout logic: {required}")
    for forbidden in ("guest_write", "guest_call", "guest_exec", "rm.hook"):
        if forbidden in hud:
            fail(f"hud_layout.lua must use the official touch/data APIs only: {forbidden}")

    # 0.13.3 protection restoration.  Base invulnerability follows the port's
    # values; GU's effective Evasion level extends it by 10/20 frames.  The
    # native timers and guard entries must remain explicit so a future content
    # cleanup cannot silently drop the restored protection again.
    required_protection = [
        "PROTECT.INVULN = 11072",
        "PROTECT.PUSH = 5292",
        "PROTECT.SUPER_ARMOR = 10288",
        "PROTECT.EVADE_STEP = 10.0",
        "PROTECT.EVADE_STEP2 = 20.0",
        "[13] = { base = 28.0, push = 37.0 }",
        "[18] = { base = 30.0, push = 0.0, fixed = true }",
        "[68] = { base = 0.0, push = 145.0 }",
        "[10] = { from = 18.0, to = 88.0, divisor = 2 }",
        "[74] = { from = 18.0, to = 88.0, divisor = 2 }",
        "[52] = { from = 0.0, to = 20.0, divisor = 2 }",
        "[62] = { from = 0.0, to = 165.0, divisor = 5 }",
        "[68] = { from = 0.0, to = 145.0, divisor = 5 }",
        "base + 0x2a69dc",
        "base + 0x2f2ba0",
        "base + 0x2f0670",
        "base + 0x2864e0",
        "base + 0x2864c4",
        "accel-axe-gauge: PROTECT ENTRY",
        "accel-axe-gauge: STRONG ARMOR HIT",
        "accel-axe-gauge: STRONG ARMOR QUERY",
        "refresh_armor(g, move, actor, frame)",
        "armor=%d",
        "stamina_sharpness=skipped",
        "if invuln > 0.0 then return nil end",
    ]
    for needle in required_protection:
        if needle not in gauge:
            fail(f"gauge.lua: missing protection invariant {needle!r}")
    for needle in (
        "Air Dash Slash may repeat up to two times",
        "GATE DENIED action=%d",
        "reason=air-dash-limit",
        "air_dash_limit_lockout",
        "JET JUMP BLOCKED reason=air-dash-limit",
        "AIR R IGNORED",
  "if g.air_dash_count >= 2 then",
  "if pad.r_p and not pad.b_down and in_air_dash",
  "and not g.air_dash_limit_lockout",
  "accel-axe-gauge: LEDGE AIR BUFFERED",
  "accel-axe-gauge: LEDGE AIR REPLAYED",
  "ledge_air_attack",
  "read_u8(actor + 9477) == 2",
  "GU_BTN_R + GU_BTN_X",
  "GU_BTN_A + GU_BTN_B",
  ):
        if needle not in gauge:
            fail(f"gauge.lua: missing Air R repeat-limit invariant {needle!r}")

    # Core gameplay data follows the MIT upstream action tables.  The local
    # content IDs are a Lua-integration layer over those actions.
    def H(frame, duration, power, stun=0, hitstop=0, secondary=False):
        return (frame, duration, power, stun, hitstop, secondary)

    burst = [H(26, 10, 21, 15, 3, True), H(34, 14, 27, 10, 4),
             H(50, 14, 25, 15, 4)]
    rising = [H(16, 14, 24, 8, 3), H(28, 10, 17, 10, 3, True)]
    hyper = [H(18, 10, 17, 0, 2), H(18, 8, 14, 8, 2, True),
             H(38, 10, 20, 0, 2), H(50, 8, 17, 10, 2, True),
             H(68, 10, 22, 0, 2), H(88, 14, 34, 18, 4)]
    air_slash = [H(18, 16, 27, 10, 3), H(24, 12, 18, 12, 3, True)]
    combo3 = [H(72, 16, 48, 15, 5)]
    expected_hits = {
        0: [H(26, 12, 18, 0, 2)],
        100: [H(26, 12, 20, 0, 2)],
        1: [H(35, 13, 21, 0, 3)],
        102: [H(35, 13, 21, 0, 3)],
        103: [H(35, 13, 21, 0, 3)],
        2: combo3, 29: combo3, 67: combo3, 121: combo3, 122: combo3,
        4: burst, 101: burst, 111: burst,
        5: rising, 116: rising, 117: rising, 118: rising,
        123: rising, 124: rising,
        10: hyper, 74: hyper,
        13: [H(14, 12, 22, 10, 3), H(16, 12, 18, 10, 3, True)],
        18: [H(24, 12, 17, 15, 2, True)],
        26: air_slash, 110: air_slash, 27: air_slash, 119: air_slash,
        30: [H(18, 16, 29, 12, 4)],
        31: [H(40, 14, 29, 12, 4)],
        51: [H(0, 3, 17, 10, 2, True), H(3, 3, 17, 10, 2, True),
             H(6, 3, 17, 10, 2, True)],
        52: [H(4, 14, 38, 20, 5), H(6, 14, 50, 30, 6, True)],
        62: [H(18, 14, 25, 10, 3), H(98, 16, 50, 25, 6),
             H(104, 18, 67, 35, 7, True)],
        68: ([H(22, 8, 17, 10, 3)]
             + [H(f, 3 if f == 111 else 5, 8, 4, 1)
                for f in (61, 66, 72, 78, 85, 91, 97, 105, 111, 114, 120, 125)]
             + [H(140, 15, 36, 25, 5), H(143, 16, 60, 40, 8, True)]),
        75: [H(30, 16, 25, 0, 3)], 79: [H(30, 16, 25, 0, 3)],
        105: [H(30, 16, 25, 0, 3)], 106: [H(30, 16, 25, 0, 3)],
        115: [H(14, 8, 13, 8, 1, True)],
    }
    hit_ids = {m["id"] for m in moves if m.get("hits")}
    if hit_ids != set(expected_hits):
        fail(f"hit-table coverage differs: {sorted(hit_ids ^ set(expected_hits))}")
    for mid, expected in expected_hits.items():
        actual = [
            (h["frame"], h["duration"], h["power"], h.get("stun", 0),
             h.get("hitstop", 0), bool(h.get("secondary")))
            for h in by_id[mid].get("hits", [])
        ]
        if actual != expected:
            fail(f"move {mid}: hit table differs from MIT upstream: {actual!r}")

    # Charge and dash extensions remain available, but with the port's own
    # parameters rather than copied balance values.
    for mid in (60, 61, 64, 108, 113):
        if by_id[mid].get("rate") != 80:
            fail(f"move {mid}: standard charge rate must be 80%")
    for mid in (65, 125, 126):
        if by_id[mid].get("rate") != 120:
            fail(f"move {mid}: accelerated charge rate must be 120%")
    for mid in (66, 112, 114):
        if by_id[mid].get("rate") != 75:
            fail(f"move {mid}: special-charge rate must be the port's 75%")
    if by_id[65].get("next") != 125 or by_id[125].get("next") != 126 \
            or by_id[126].get("next") != 62:
        fail("accelerated charge chain must be 65 -> 125 -> 126 -> 62")
    if by_id[125].get("motion") != 8019 or by_id[126].get("motion") != 8019:
        fail("accelerated charge loops must use the 1419 motion")
    if [by_id[i]["air"]["vertical"] for i in (40, 41, 42, 43)] != \
            [31.773, 32.382, 33.128, 34.580]:
        fail("Jet Jump height tiers differ from the port's documented values")
    # A drawn ledge drop uses GU 4:14/4:23 (actor+9477 == 2).  The same three
    # XR aerial attacks as a Jet Jump must be usable as native-fall roots:
    # X -> Air Slash (30), A -> Air Burst hover (115), R+X -> Air Dash Slash (26).
    air_slash_root = by_id[30]
    if air_slash_root.get("button") != "x" \
            or not (air_slash_root.get("air") or {}).get("from_air"):
        fail("Air Slash move 30 must be an X root usable from native falling")
    if by_id[115].get("button") != "a" \
            or not (by_id[115].get("air") or {}).get("from_air"):
        fail("Air Burst hover move 115 must be an A root usable from native falling")
    if by_id[26].get("button") != "r" \
            or not (by_id[26].get("air") or {}).get("from_air"):
        fail("Air Dash Slash move 26 must be an R root usable from native falling")

    # MIT core constants and hit-recovery profiles.
    required_gauge = [
        "local ACCEL_DECAY_NORMAL = 0.8 / 60.0",
        "local ACCEL_HOLD_FRAMES = 20.0 * 60.0",
        "local FA_DECAY_PAUSE_FRAMES = 6.0 * 60.0",
        "return g.full_accel and 15 or 0",
        "return g.full_accel and 1.10 or 1.0",
        "return 1.6 / 60.0",
        "[4] = 5.0 / 3.0", "[68] = 10.0 / 15.0",
        "[5] = 5.0, [116] = 5.0", "[62] = 10.0", "[68] = 2.0",
        "local function dash_rate_for(g, frame)",
        "g.charge_zr_convert = true",
        "g.roll_a_hold + 0.001 >= 12.0",
        "g.xa_hold + 0.001 >= 12.0",
    ]
    for needle in required_gauge:
        if needle not in gauge:
            fail(f"gauge.lua: missing MIT-aligned invariant {needle!r}")
    forbidden_gauge = [
        "ACCEL_DECAY_NORMAL = 1.65", "CHARGE_STAGE_1 = 20.0",
        "DASH_CHARGE_A2_MULT = { 100, 150", "DASH_CHARGE_SPIN_MULT = { 100, 130",
        "g.cost * 0.8", "SPIN_COST",
        "finisher-a1", "x3-left", "soft-charge", "a1-queued-back-avoid",
        "charge stage=3 special=%s timer=%.1f actor=%08x ",
    ]
    for needle in forbidden_gauge:
        if needle in gauge:
            fail(f"gauge.lua: stale non-MIT rule remains: {needle!r}")
    if "cost * 0.8" in gauge or "and cost * 0.8" in gauge:
        fail("gauge.lua: Full Accel must not discount attack fuel")

    # MIT-generated cue events: selected continuation and variant rows.
    required_sounds = [
        "[0] = { { 0, 24.0, 0, 1, 12 }",
        "[62] = { { 0, 0.0, 1, 17, 2 }",
        "local SOUND_CUES_UPPERCUT = {",
        "local NATIVE_SOUND_CUES = {",
        "local SOUND_START = {",
    ]
    for needle in required_sounds:
        if needle not in gauge:
            fail(f"gauge.lua: missing MIT sound event {needle!r}")

    # MIT route selectors plus the local-XR selector 7 / blue 48..54 extension.
    required_fx = [
        "emit_tracked(1, actor, 8, false)",
        "emit_tracked(1, actor, 9, false)",
        "emit_tracked(1, actor, 10, false)",
        "emit_tracked(1, actor, 33, false)",
        "emit_tracked(1, actor, 32, false)",
        "emit_tracked(1, actor, 31, false)",
        "emit_tracked(1, actor, 25, false)",
        "actor, 7, false)",
        "full_accel and 12 or 11",
        "full_accel and 35 or 34",
        "full_accel and 22 or 21",
        "emit_tracked(2, actor, 26, false)",
        "selector = (stage or 0) >= 3 and 29 or 28",
        "local flame_selector = full_accel and 1 or 0",
        "local wake_layers = {",
        "if age <= 48.0 then return 7 end",
        "if age <= 84.0 then return 3 end",
        "set_wake(actor, dash_wake_mask(0.0))",
        "function FX.sync_dash_wake(actor, age)",
    ]
    for needle in required_fx:
        if needle not in fx:
            fail(f"native_fx.lua: missing route selector / wake invariant {needle!r}")
    # The standalone Lua port must preserve GU's particle draw state, just as
    # the MIT SDK/runtime registrar does for its native XR effects.  Without
    # this guard, lit maps can reuse the particle fog bindings and turn the
    # whole 3D view pale blue.
    required_guard = [
        "local function is_accel_model_draw",
        "read_u8(generator + 70) ~= 5",
        "params + 80, 13",
        "base + 0xa956d8",
        "base + 0x87a7ac",
        "base + 0x87b778",
        "STATE_STACK_CAPACITY = 5",
        "render_state_guard_ok",
        "if not render_state_guard_ok then",
        "accel-axe-fx: particle draw state guard installed",
    ]
    for needle in required_guard:
        if needle not in fx:
            fail(f"native_fx.lua: missing GU particle draw-state guard {needle!r}")
    if "fx.sync_dash_wake(state.actor, state.dash_age)" not in gauge:
        fail("gauge.lua: dash wake age updates are not wired to native_fx")
    # Supported action-entry contract and MIT derivation windows.
    required_source = [
        "rm.register_controller_v1",
        "g.full_accel and cmd == 'xa'",
        "frame < 72.0", "frame < 88.0",
        "g.xa_hold + 0.001 >= 12.0",
        "move == 125 or move == 126",
        "A short A tap in the 1026 loop",
    ]
    for needle in required_source:
        if needle not in gauge:
            fail(f"gauge.lua: missing MIT-aligned action rule {needle!r}")
    if "local held = read_u16(actor + 5116)" not in gauge \
            or "pressed = read_u16(actor + 5124)" not in gauge:
        fail("gauge.lua: input is not read from GU's native game-logical button banks")
    if "input_pressed('Pad" in gauge or "input_down('Pad" in gauge:
        fail("gauge.lua: physical host Pad names remain in the controller input path")
    if "return (read_u16(actor + 5116) & 0x10) ~= 0" not in gauge:
        fail("gauge.lua: Y modifier is not read from GU's native logical Y bit")
    if "if pad.minus_p and not pad.zl_down then" not in gauge:
        fail("gauge.lua: Full Accel neutral toggle does not use the GU special-attack edge")
    if "return (pad.zl_down and pad.zr_p) or (pad.zr_down and pad.zl_p)" not in gauge:
        fail("gauge.lua: special charge is not the ZL+ZR chord")
    if "if pad.r_p and not pad.zl_down then" not in gauge:
        fail("gauge.lua: charge-cancel R entry is missing")
    if "if g.move == 3 and frame < 10.0 and pad.x_down and pad.a_down then" not in gauge:
        fail("gauge.lua: draw-slash completion window is missing")
    steer_ids = {move.get("id") for move in moves if move.get("steer") is True}
    expected_steer = {70, 71, 73, 76, 77, 78, 80, 81, 104, 109, 120}
    if steer_ids != expected_steer:
        fail(f"content.json: drawn/air Dash steer IDs differ: {sorted(steer_ids)!r}")
    if "local function steer_jet_dash" not in gauge \
            or "write_u32(actor + 4076, yaw)" not in gauge:
        fail("gauge.lua: drawn Jet Dash steering or GU yaw update is missing")

    # Draw and sheathe visual integration.
    required_part = [
        "local function start_drawn_locomotion",
        "local function play_sheathe_clip",
        "local native_request_handle",
        "shared.roll_request_slot",
    ]
    for needle in required_part:
        if needle not in part:
            fail(f"weapon_part.lua: missing stock/XR motion integration {needle!r}")

    # Positional cues and owner-qualified hit recovery.
    for needle in ("local function joint_position", "local function sound_position",
                   "base + JOINT_LOOKUP", "base + AUDIO_QUEUE"):
        if needle not in sound:
            fail(f"sound_fx.lua: positional cue support is missing: {needle!r}")
    if "sfx.play(g.actor, cue[3], cue[4], cue[5])" not in gauge:
        fail("gauge.lua: source cue joint metadata is not passed to the sound module")
    if "local function on_contact(call)" not in gauge \
            or "rm.hook('game.hit', rm.BEFORE, 0, on_contact)" not in gauge:
        fail("gauge.lua: hit recovery is not on the owner-qualified contact stage")
    if "rm.hook('game.hit.damage', rm.BEFORE, 0, on_damage)" not in gauge:
        fail("gauge.lua: damage multiplier stage is missing")
    if "0xFE" not in gauge or "0xfe" not in gauge.lower():
        fail("gauge.lua: native hit-effect/SE class restoration is missing")

    # Dependency audit: official runtime APIs only, no dynamic module loader,
    # no cross-mod state, no host extension ABI.
    allowed_rm = {
        "AFTER", "AROUND", "BEFORE", "asset_read", "call_arg", "call_next",
        "call_result", "call_set_arg", "call_set_result", "call_skip",
        "data_exists", "data_read", "data_write", "event", "game_base", "guest_",
        "guest_alloc", "guest_call", "guest_call_fp", "guest_read_bytes",
        "guest_read_u32", "guest_write_bytes", "guest_write_u32",
        "hit_context", "hook", "hud_image", "input_sticks", "log",
        "register_content", "register_controller_v1", "save_", "save_exists", "save_read",
        "save_write", "touch_button_add", "touch_button_remove",
        "touch_button_set", "touch_button_state", "touch_points", "ui_texture",
    }
    used_rm = set()
    local_sources = [gauge, fx, part, sound, main, trade, hud, manual]
    for text in local_sources:
        used_rm.update(re.findall(r"\brm\.([A-Za-z_][A-Za-z0-9_]*)", text))
        for forbidden in (r"\brequire\s*\(", r"\bdofile\s*\(", r"\bloadfile\s*\(",
                          r"\bio\.", r"\bos\.", r"\bpackage\.",
                          r"rm\.mod_loaded", r"rm\.mod_version", r"rm\.shared_get"):
            if re.search(forbidden, text):
                fail(f"runtime source uses unsupported loader/state access: {forbidden}")
    if used_rm - allowed_rm:
        fail(f"runtime uses APIs outside the official RM allowlist: {sorted(used_rm - allowed_rm)}")
    if re.search(r"^\s*\[(optional_)?dependencies\]", ini, re.M):
        fail("mod.ini declares an external dependency")
    if "mhgu" in "".join(local_sources).lower() and "mhgu::" in "".join(local_sources).lower():
        fail("runtime references an external SDK namespace")

    # The package is self-contained: only the two local game-resource files
    # are embedded; every effect, sound, model and animation comes from them.
    if "rm.asset_read('native_fx.lua')" not in gauge:
        fail("gauge.lua does not load its own bundled native_fx module")
    if "effect\\\\xr_ax\\\\particles" not in fx:
        fail("native_fx.lua: bundled PEL path changed")

    allowed_runtime_files = {
        "mod.ini", "main.lua", "ext_save.lua", "content.json",
        "gauge.lua", "weapon_part.lua", "native_fx.lua", "sound_fx.lua",
        "trade_compat.lua", "hud_layout.lua", "manual.lua", "manual.txt",
        "爆速斧武器操作指南.md", "爆速斧武器操作指南.csv",
    }
    resource_arc = (MOD_DIR / "romfs" / "nativeNX" / "arc" / "xr" /
                    "accel_axe_resources.arc")
    resource_icon = (MOD_DIR / "romfs" / "nativeNX" / "GUI" /
                     "xr_accel_axe" / "icon.tex")
    foreground_atlas = MOD_DIR / "assets" / "gauge_atlas.png"
    allowed_asset_files = {
        "assets/gauge_atlas.png",
        "romfs/nativeNX/arc/xr/accel_axe_resources.arc",
        "romfs/nativeNX/GUI/xr_accel_axe/icon.tex",
    }
    actual_runtime_tree = {
        p.relative_to(MOD_DIR).as_posix()
        for p in MOD_DIR.rglob("*") if p.is_file()
    }
    actual_runtime_files = {p.name for p in MOD_DIR.iterdir() if p.is_file()}
    if actual_runtime_files != allowed_runtime_files:
        fail(f"unexpected runtime files: "
             f"{sorted(actual_runtime_files ^ allowed_runtime_files)}")
    if actual_runtime_tree != allowed_runtime_files | allowed_asset_files:
        fail(f"unexpected bundled asset files: "
             f"{sorted(actual_runtime_tree ^ (allowed_runtime_files | allowed_asset_files))}")

    if data["weapons"][0].get("archive") != "arc\\xr\\accel_axe_resources":
        fail("weapon archive is not the bundled local MHXR resource archive")
    if data.get("icons") != [{"slot": 253, "path": "GUI\\xr_accel_axe\\icon"}]:
        fail("smithy icon path is not the bundled local icon")
    if not resource_arc.is_file() or not resource_icon.is_file():
        fail("bundled resource archive or icon.tex missing")
    arc_sha = hashlib.sha256(resource_arc.read_bytes()).hexdigest()
    icon_sha = hashlib.sha256(resource_icon.read_bytes()).hexdigest()
    if resource_arc.stat().st_size != 3_783_707 or \
            arc_sha != "80660125ed906efe5eef84155fc04869a9a5226011a49f173bc94d4d4b8e4ccf":
        fail("bundled resource archive differs from the locally generated MHXR build")
    if resource_icon.stat().st_size != 16_408 or \
            icon_sha != "111994aa673b9c8c48144e46b794bfe2a5f6827c46229fdb64176081f3d4d0a9":
        fail("bundled icon differs from the locally generated MHXR 64x64 icon")
    if not foreground_atlas.is_file():
        fail("foreground HUD atlas asset missing")
    atlas_sha = hashlib.sha256(foreground_atlas.read_bytes()).hexdigest()
    if foreground_atlas.stat().st_size != 123_040 or \
            atlas_sha != "b0ebc976ac5d06c95c026b546d0dfdefd59a560772850bad24ddda2cd8647de5":
        fail("foreground HUD atlas differs from the upstream-MIT 1280x1024 gauge atlas")
    atlas_png = foreground_atlas.read_bytes()
    if atlas_png[:8] != b"\x89PNG\r\n\x1a\n" or \
            struct.unpack_from(">II", atlas_png, 16) != (1280, 1024):
        fail("foreground HUD atlas is not a 1280x1024 PNG")
    arc_bytes = resource_arc.read_bytes()
    if arc_bytes[:4] != b"ARC\x00":
        fail("bundled resource archive has no ARC header")
    ver, count = struct.unpack_from("<HH", arc_bytes, 4)
    if ver != 17 or count != 250:
        fail("bundled resource archive must contain version 17 and exactly 250 entries")
    arc_names = []
    groups = {"weapon": 0, "motions": 0, "hits": 0, "effects": 0,
              "sounds": 0, "hud": 0}
    for i in range(count):
        off = 12 + 80 * i
        name = arc_bytes[off:off + 64].split(b"\x00", 1)[0].decode("utf-8", "replace")
        kind, csize, flags, data_off = struct.unpack_from("<4I", arc_bytes, off + 64)
        if name.startswith("weapon\\xr\\accel_axe\\"):
            groups["weapon"] += 1
        elif name.startswith("player\\mot\\xr_ax\\"):
            groups["motions"] += 1
        elif name.startswith("player\\hit\\xr_ax\\"):
            groups["hits"] += 1
        elif name.startswith("effect\\xr_ax\\"):
            groups["effects"] += 1
        elif name.startswith("sound\\se\\pl\\xr_ax\\"):
            groups["sounds"] += 1
        elif name == "GUI\\xr_ax\\gauge":
            groups["hud"] += 1
        else:
            fail(f"bundled resource archive contains an unexpected entry {name!r}")
        if data_off + csize > len(arc_bytes):
            fail("bundled resource archive contains an out-of-range entry")
        arc_names.append(name)
    if groups != {"weapon": 25, "motions": 3, "hits": 16, "effects": 176,
                  "sounds": 29, "hud": 1}:
        fail(f"bundled resource archive categories differ from the local MHXR build: {groups}")
    if sorted(name for name in arc_names if name.startswith("weapon\\")) != sorted([
        f"weapon\\xr\\accel_axe\\acaxe{n:03d}{suffix}"
        for n in (1, 2, 3, 5, 6, 7)
        for suffix in ("_BM", "_spec", "", "")
    ] + ["weapon\\xr\\accel_axe\\mot\\0"]):
        fail("bundled resource archive weapon entries differ from the local MHXR build")

    # The MIT resource build has only 37 routes.  The local unpacked XR data
    # supplies selector 7 and the blue 48..54 rows plus their exact asset
    # closure.  Verify the PEL selector set, every EFL reference and the cloned
    # dependency resources so a partial resource restore cannot be packaged.
    effect_kind = 0x6d5ae854
    pel_record = None
    effect_records = {}
    all_effect_names = set()
    all_effect_data = []
    for i in range(count):
        off = 12 + 80 * i
        name = arc_bytes[off:off + 64].split(b"\x00", 1)[0].decode("ascii")
        kind, csize, flags, data_off = struct.unpack_from("<4I", arc_bytes, off + 64)
        if not name.startswith("effect\\xr_ax\\"):
            continue
        try:
            decoded = zlib.decompress(arc_bytes[data_off:data_off + csize])
        except zlib.error:
            fail(f"effect resource is not zlib-compressed: {name}")
        if len(decoded) != flags & 0x1fffffff:
            fail(f"effect resource uncompressed size differs: {name}")
        all_effect_names.add(name)
        all_effect_data.append((name, decoded))
        if name == "effect\\xr_ax\\particles":
            pel_record = decoded
        elif kind == effect_kind:
            effect_records[name] = decoded
    if pel_record is None:
        fail("bundled PEL record is missing")
    if pel_record[:8] != b"PEL\x00\x0f\x00\x00\x00" \
            or struct.unpack_from("<I", pel_record, 12)[0] != 45:
        fail("bundled PEL is not PEL v15 with 45 routes")
    off = 16
    selectors = []
    for _ in range(45):
        plen = pel_record[off]
        ref = pel_record[off + 1:off + 1 + plen].decode("ascii")
        off += 1 + plen
        slen = pel_record[off]
        off += 1 + slen
        proof = pel_record[off:off + 160]
        off += 160
        if len(proof) != 160:
            fail("bundled PEL has a truncated proof")
        selector = struct.unpack_from("<H", proof, 48)[0]
        mask = struct.unpack_from("<I", proof, 72)[0]
        selectors.append(selector)
        if mask == 0:
            fail(f"PEL selector {selector} has an empty generator mask")
        if ref not in effect_records:
            fail(f"PEL selector {selector} references missing EFL {ref}")
    expected_selectors = list(range(36)) + list(range(46, 55))
    if selectors != expected_selectors:
        fail(f"PEL selector set differs from MIT + local XR: {selectors}")
    if len(pel_record) - off != 4:
        fail("bundled PEL has an unexpected trailing layout")
    for name in (
        "effect\\xr_ax\\e30",
        *[f"effect\\xr_ax\\e{i}" for i in range(31, 38)],
        *[f"effect\\xr_ax\\mb{i}" for i in range(6)],
        *[f"effect\\xr_ax\\tb{i}" for i in range(21)],
        *[f"effect\\xr_ax\\q{i}" for i in (0, 4, *range(18, 29), 30)],
        *[f"effect\\xr_ax\\n{i}" for i in (0, 1, 3, 6)],
    ):
        if name not in all_effect_names:
            fail(f"local XR FX dependency missing from archive: {name}")
    ref_pattern = re.compile(rb"effect\\xr_ax\\[A-Za-z0-9_]+")
    for name, blob in all_effect_data:
        for match in ref_pattern.finditer(blob):
            ref = match.group().decode("ascii")
            if ref not in all_effect_names:
                fail(f"{name} references missing effect resource {ref}")
    size = CONTENT.stat().st_size
    if not (1 <= size <= 1_048_576):
        fail(f"content size {size} outside the host batch limit (1048576 bytes)")

    # The cheat must use the same real content.json recipes as normal play.
    # The scoped adapter carries the expected material transition during a
    # commit; it must not empty or replace any production/upgrade material.
    # This deliberately covers every equipment row, not a fixed weapon ID, so
    # later content additions stay compatible without adapter edits.
    equipments = data["weapons"][0]["equipments"]
    for eq in equipments:
        if "forge_recipe" in eq and not eq["forge_recipe"].get("materials"):
            fail(f"weapon {eq['id']}: forge material was emptied")
        for i, lvl in enumerate(eq["levels"]):
            if "upgrade_recipe" in lvl and not lvl["upgrade_recipe"].get("materials"):
                fail(f"weapon {eq['id']} level {i + 1}: upgrade material was emptied")

    print(f"content: {CONTENT}")
    print(f"bytes: {size}")
    print(f"style: {style['id']} weapon {style['weapon']} controller {style['controller']}")
    print(f"moves: {len(moves)} ids {sorted(by_id)}")
    print(f"roots: {sorted(roots)}")
    print(f"motion banks: {banks}")
    print("official schema / windows / reachability: OK")
    print(f"content.json sha256: {hashlib.sha256(CONTENT.read_bytes()).hexdigest()}")
    print("material-free cheat compatibility: scoped real-recipe adapter OK")
    print("energy gauge: foreground custom HUD only OK")
    print("draggable HUD layout: touch/data adapter OK")
    print(f"Hunter's Notes manual: {len(manual_pages)} pages, {manual_rows} rows; "
          "standalone Markdown/CSV OK")
    print("runtime-toggle material-free trade adapter: startup-off watcher OK")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except ValueError as error:
        raise SystemExit(f"verify_content: {error}")
