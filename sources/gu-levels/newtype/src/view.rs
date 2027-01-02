use crate::{
    abi::*,
    bank::*,
    catalog::*,
    controller::*,
    equipment::{GROUPS, PARTS, Piece, sheet},
    forge::bench,
    icons::*,
};
use alloc::{format, string::String};
use mhgu_ui::{
    canvas::{Align, Canvas, Rect},
    pointer::Target,
};
const BORDER: u32 = 0xff8e774a;
const LINE: u32 = 0x477c6d4c;
const LEFT_BOX: Rect = Rect(24, 75, 392, 573);
const CENTER: Rect = Rect(428, 75, 450, 573);
const RIGHT_BOX: Rect = Rect(890, 75, 366, 573);
fn button(c: &mut Canvas, r: Rect, key: u32) {
    c.hits.add(r, Target::Button(key))
}
fn label(c: &mut Canvas, r: Rect, s: i32, color: u32, text: &str) {
    c.label(r, s, color, Align::Left, text)
}
fn right(c: &mut Canvas, r: Rect, s: i32, color: u32, text: &str) {
    c.label(r, s, color, Align::Right, text)
}
fn center(c: &mut Canvas, r: Rect, s: i32, color: u32, text: &str) {
    c.label(r, s, color, Align::Center, text)
}
fn para(c: &mut Canvas, r: Rect, size: i32, color: u32, text: &str) {
    let Rect(x, y, w, h) = r;
    let dy = size + 7;
    let lines = Canvas::lines(text, w, size);
    let n = (h / dy).max(1) as usize;
    for (i, &line) in lines.iter().take(n).enumerate() {
        let mut s = String::new();
        if i + 1 == n && lines.len() > n {
            s.push_str(line);
            s.push('…')
        }
        label(
            c,
            Rect(x, y + i as i32 * dy, w, dy),
            size,
            color,
            if s.is_empty() { line } else { &s },
        );
    }
}
fn line(c: &mut Canvas, x: i32, y: i32, w: i32) {
    c.fill(Rect(x, y, w, 1), LINE)
}
fn panel(c: &mut Canvas, r: Rect) {
    let Rect(x, y, w, h) = r;
    c.fill(Rect(x - 3, y - 3, w + 6, h + 7), 0x91060302);
    c.gradient(r, 0xf8151411, 0xf5211d17);
    c.border(r, BORDER, 1.3);
    c.border(Rect(x + 3, y + 3, w - 6, h - 6), 0x705c492b, 1.);
    for (cx, cy, dx, dy) in [
        (x + 4, y + 4, 1, 1),
        (x + w - 4, y + 4, -1, 1),
        (x + 4, y + h - 4, 1, -1),
        (x + w - 4, y + h - 4, -1, -1),
    ] {
        c.fill(Rect(cx + if dx < 0 { -16 } else { 0 }, cy, 16, 1), GOLD);
        c.fill(Rect(cx, cy + if dy < 0 { -16 } else { 0 }, 1, 16), GOLD);
        diamond(c, cx + dx * 5, cy + dy * 5, 2, GOLD)
    }
}
fn heading(c: &mut Canvas, r: Rect, title: &str, small: &str) {
    panel(c, r);
    let Rect(x, y, w, _) = r;
    c.gradient(Rect(x + 6, y + 6, w - 12, 45), 0xab483b20, 0x29241e10);
    diamond(c, x + 23, y + 28, 5, GOLD);
    label(c, Rect(x + 38, y + 8, w - 140, 39), 22, GOLD, title);
    right(c, Rect(x + w - 159, y + 8, 138, 39), 16, GREY, small);
    line(c, x + 9, y + 51, w - 18)
}
fn focus(c: &mut Canvas, r: Rect) {
    let Rect(x, y, w, h) = r;
    c.gradient(r, 0xe7666629, 0x98353616);
    c.fill(Rect(x, y, 3, h), LIME);
    c.fill(Rect(x, y, w, 1), 0xffeeeb87);
    c.fill(Rect(x, y + h - 1, w, 1), 0xdddacd65);
    diamond(c, x + 5, y + h / 2, 7, 0x788e9240);
    diamond(c, x + 5, y + h / 2, 4, LIME)
}
fn tag(c: &mut Canvas, r: Rect, text: &str, color: u32) {
    c.fill(r, 0x66080705);
    c.border(r, (color & 0xffffff) | 0x77000000, 1.);
    center(c, r, 15, color, text)
}
fn header(c: &mut Canvas, u: &State) {
    c.gradient(Rect(0, 0, 1280, 64), 0xf0100c07, 0xd01a160e);
    line(c, 24, 61, 1232);
    diamond(c, 38, 31, 12, GOLD);
    diamond(c, 38, 31, 8, INK);
    diamond(c, 38, 31, 4, LIME);
    let title = match u.home {
        SMITH => "分级装饰品制作",
        SALE => "出售纹章",
        STATS => "能力值",
        DETAIL => "装备详情",
        _ => "分级装饰品",
    };
    label(c, Rect(65, 9, 208, 44), 25, GOLD, title);
    if u.view == SALE {
        return;
    }
    if matches!(u.view, GEMS | SMITH) {
        let x = 316;
        label(c, Rect(x, 13, 35, 37), 17, GOLD, "L");
        for (k, &name) in FILTER.iter().enumerate() {
            let r = Rect(x + 23 + k as i32 * 108, 11, 102, 42);
            if k == u.filter {
                c.fill(Rect(r.0 + 2, 51, 102, 2), LIME)
            }
            center(c, r, 19, if k == u.filter { LIME } else { GREY }, name);
            button(c, r, ACTION_FILTER + k as u32)
        }
        label(c, Rect(x + 570, 13, 35, 37), 17, GOLD, "R");
        if u.view == SMITH {
            right(
                c,
                Rect(935, 11, 302, 40),
                22,
                GOLD,
                &format!("所持金   {} z", bench().money),
            )
        } else {
            right(
                c,
                Rect(932, 11, 305, 40),
                20,
                MINT,
                &format!(
                    "{}    第 {} 孔    Lv.{}",
                    PARTS[u.part],
                    u.socket + 1,
                    u.cap()
                ),
            );
        }
        return;
    }
    let tabs = if u.readonly() {
        &TAB_ORDER[1..4]
    } else {
        &TAB_ORDER[..]
    };
    let w = 133;
    let mut x = 397;
    for &tab in tabs {
        let title = match tab {
            GEAR => "镶嵌",
            DETAIL => "装备详情",
            STATS => "能力值",
            TREE => "技能树",
            _ => "护石鉴定",
        };
        let r = Rect(x, 9, w - 5, 44);
        let sel = u.view == tab;
        if sel {
            c.fill(Rect(x + 4, 55, w - 13, 2), LIME);
            c.gradient(r, 0x09595c26, 0x55626621)
        }
        center(c, r, 19, if sel { LIME } else { GREY }, title);
        button(c, r, ACTION_TAB + tab as u32);
        x += w
    }
    right(c, Rect(1062, 10, 178, 42), 17, MINT, "分级装备  ·  生效中");
}
fn footer(c: &mut Canvas, u: &State) {
    c.fill(Rect(0, 660, 1280, 60), 0xeb100e0b);
    line(c, 24, 660, 1232);
    if u.timer != 0 && u.modal == 0 {
        let r = Rect(357, 9, 570, 46);
        c.fill(r, 0xff19201c);
        c.border(r, 0xff6b9376, 1.3);
        center(c, r, 19, MINT, u.msg)
    }
    // Keep directions and actions available above the game HUD, including
    // on phones with the stock virtual pad drawn behind this canvas.
    for (i, key) in [LEFT, UP, DOWN, RIGHT].into_iter().enumerate() {
        let x = 20 + i as i32 * 66;
        let r = Rect(x, 666, 61, 48);
        c.gradient(r, 0xff2c281c, 0xff211e15);
        c.border(r, BORDER, 1.2);
        let (dx, dy) = match key {
            LEFT => (-1, 0),
            RIGHT => (1, 0),
            UP => (0, -1),
            _ => (0, 1),
        };
        let point = |d: i32, w: i32| {
            [
                (x + 30 + dx * d - dy * w) as f32,
                (690 + dy * d + dx * w) as f32,
            ]
        };
        c.path(
            &[point(10, 0), point(-6, 10), point(-6, -10)],
            GOLD,
            0.,
            true,
        );
        button(c, Rect(x - 2, 661, 65, 59), key);
    }
    let items: &[(&str, &str, u32, u32)] = if u.modal != 0 {
        &[("A", "选择", A, LIME), ("B", "取消", B, RED)]
    } else {
        match u.view {
            SALE => &[
                ("A", "出售", A, LIME),
                ("L", "上类", L, GREY),
                ("R", "下类", R, GREY),
                ("B", "返回", B, RED),
            ],
            SMITH => &[
                ("A", "制作", A, LIME),
                ("X", "筛选", X, SKY),
                ("Y", "孔级", Y, GOLD),
                ("L", "上类", L, GREY),
                ("R", "下类", R, GREY),
                ("B", "返回", B, RED),
            ],
            GEMS => &[
                ("A", "镶嵌", A, LIME),
                ("X", "筛选", X, SKY),
                ("Y", "卸下 / 取回", Y, GOLD),
                ("ZL", "孔级", ZL, GREY),
                ("B", "取消试装", B, RED),
            ],
            GEAR => &[
                ("A", "选珠", A, LIME),
                ("Y", "卸下", Y, GOLD),
                ("X", "能力值", X, SKY),
                ("L", "上栏", L, GREY),
                ("R", "下栏", R, GREY),
                ("ZR", "技能翻页", ZR, SKY),
                ("B", "返回", B, RED),
            ],
            TREE => &[
                ("A", "定位来源", A, LIME),
                ("X", "切换范围", X, SKY),
                ("ZL", "上页", ZL, GREY),
                ("ZR", "下页", ZR, GREY),
                ("B", "返回", B, RED),
            ],
            CHARMS => &[
                ("A", "查看穿戴", A, LIME),
                ("L", "上栏", L, GREY),
                ("R", "下栏", R, GREY),
                ("B", "返回", B, RED),
            ],
            _ => &[
                ("A", "技能树", A, LIME),
                (
                    "X",
                    if u.view == STATS {
                        "装备详情"
                    } else {
                        "能力值"
                    },
                    X,
                    SKY,
                ),
                ("L", "上栏", L, GREY),
                ("R", "下栏", R, GREY),
                ("ZR", "技能翻页", ZR, SKY),
                ("B", "返回", B, RED),
            ],
        }
    };
    let stride = 966 / items.len() as i32;
    for (i, &(key, action, code, col)) in items.iter().enumerate() {
        let x = 298 + i as i32 * stride;
        let w = if key.len() == 2 { 40 } else { 30 };
        let r = Rect(x, 675, w, 28);
        c.gradient(Rect(x - 4, 666, stride - 5, 48), 0xdd26241d, 0x7f1c1a14);
        c.border(r, col, 1.4);
        center(c, r, 17, col, key);
        label(
            c,
            Rect(x + w + 9, 669, stride - w - 14, 40),
            17,
            WHITE,
            action,
        );
        button(c, Rect(x - 4, 662, stride - 3, 54), code)
    }
}
fn equipment_rows(c: &mut Canvas, u: &State) {
    heading(c, LEFT_BOX, "穿戴装备", "部位  /  孔位");
    for (i, p) in sheet().pieces.iter().copied().enumerate() {
        let sel = i == u.part;
        let y = 134 + 71 * i as i32;
        if sel {
            focus(c, Rect(33, y, 374, 68))
        } else {
            line(c, 40, y + 68, 358)
        }
        let filled = p.m.key.id != 0;
        let fg = if filled { WHITE } else { MUTED };
        let color = if filled {
            RARITY[p.rarity.min(11) as usize]
        } else {
            0xff655e4e
        };
        equipment(c, 62, y + 33, i, color);
        label(
            c,
            Rect(90, y + 4, 293, 29),
            19,
            if sel { LIME } else { fg },
            p.title(),
        );
        label(
            c,
            Rect(90, y + 33, 60, 30),
            16,
            if sel { GOLD } else { GREY },
            PARTS[i],
        );
        if p.m.key.kind == 6 {
            tag(
                c,
                Rect(210, y + 7, 72, 24),
                if p.m.graded() { "新版" } else { "原版" },
                if p.m.graded() { MINT } else { GOLD },
            );
        }
        if filled {
            tag(
                c,
                Rect(142, y + 37, 53, 21),
                &format!("R {}", p.rarity),
                color,
            );
        }
        button(c, Rect(34, y, 367, 69), ACTION_SOCKET + (i * 3) as u32);
        for (k, &cap) in p.m.grades.iter().enumerate() {
            let x = 247 + 60 * k as i32;
            if filled && cap > 0 {
                socket(c, x, y + 44, 44, cap, p.m.gems[k], sel && k == u.socket)
            } else {
                c.fill(Rect(x - 6, y + 43, 12, 2), 0xff605a4a)
            }
            button(
                c,
                Rect(x - 28, y + 23, 57, 45),
                ACTION_SOCKET + (i * 3 + k) as u32,
            )
        }
    }
}
fn benefit(level: u8) -> String {
    format!("Lv.{}", level)
}
// Show each level against this tree's own limit. The smithy has room
// for a second line on short lists, and for five compact rows otherwise.
fn skill_row(c: &mut Canvas, Rect(x, y, w, h): Rect, t: u16, n: usize, name: &str) {
    let max = cap(t) as usize;
    let n = n.min(max);
    let stacked = h >= 40;
    let title_h = if stacked { 24 } else { h };
    let right_edge = x + w;
    let meter_w = max as i32 * 14;
    let label_w = if stacked { w - 81 } else { w - 88 - meter_w };
    badge(c, x + 12, y + title_h / 2, t, n != 0);
    label(c, Rect(x + 32, y, label_w, title_h), 17, WHITE, name);
    if n == 0 {
        return;
    }
    right(
        c,
        Rect(right_edge - 45, y, 45, title_h),
        16,
        MINT,
        &benefit(n as u8),
    );
    if stacked {
        let bar_y = y + title_h;
        level_bar(c, Rect(x + 2, bar_y, meter_w, h - title_h), n, max);
    } else {
        level_bar(c, Rect(right_edge - 50 - meter_w, y, meter_w, h), n, max);
    }
}
fn comparison_name(c: &mut Canvas, Rect(x, y, w, h): Rect, t: u16, active: bool) {
    badge(c, x + 13, y + h / 2, t, active);
    label(c, Rect(x + 34, y, w - 34, h), 18, WHITE, tree(t).name);
}
fn branch_name(t: u16, r: usize) -> &'static str {
    if r == 0 {
        tree(t).name
    } else {
        tree(t).effects.get(r - 1).map_or(tree(t).name, |e| e.name)
    }
}
fn ability(c: &mut Canvas, y: i32, k: &str, v: &str, color: u32) {
    label(c, Rect(452, y, 166, 32), 18, GREY, k);
    right(c, Rect(634, y, 218, 32), 20, color, v);
    line(c, 450, y + 34, 403)
}
fn stats(c: &mut Canvas) {
    let vals = sheet().stats;
    heading(c, CENTER, "猎人能力值", "当前装备");
    for (i, (name, v, color)) in [
        ("体力", format!("{}", vals[12]), MINT),
        ("耐力", format!("{}", vals[13] / 6), GOLD),
        ("攻击力", format!("{}", vals[15]), WHITE),
        ("会心率", format!("{}%", vals[16]), SKY),
        ("防御力", format!("{}", vals[21]), WHITE),
    ]
    .iter()
    .enumerate()
    {
        ability(c, 141 + 39 * i as i32, name, v, *color)
    }
    label(c, Rect(452, 348, 260, 36), 20, GOLD, "属性耐性");
    for (i, title) in ["火耐性", "水耐性", "雷耐性", "冰耐性", "龙耐性"]
        .iter()
        .enumerate()
    {
        let y = 391 + 39 * i as i32;
        let val = vals[22 + i];
        let color = [0xfff28166, 0xff80b2f7, 0xffebd96d, 0xff9be9e9, 0xffd494f3][i];
        diamond(c, 462, y + 15, 7, color);
        diamond(c, 462, y + 15, 4, INK);
        label(c, Rect(482, y, 180, 33), 18, GREY, title);
        right(
            c,
            Rect(660, y, 190, 33),
            20,
            if val < 0 {
                RED
            } else if val > 0 {
                MINT
            } else {
                WHITE
            },
            &format!("{val:+}"),
        );
        line(c, 450, y + 34, 403)
    }
    center(
        c,
        Rect(444, 598, 416, 34),
        16,
        MUTED,
        "显示当前猎人的游戏结算值",
    )
}
fn traits(c: &mut Canvas, p: Piece, top: i32) {
    let mut row = 0;
    for s in p.inherent.into_iter().filter(|s| s.tree > 0) {
        let y = top + 30 * row;
        skill_row(
            c,
            Rect(455, y, 395, 30),
            s.tree,
            s.level as usize,
            tree(s.tree).name,
        );
        row += 1
    }
    if row == 0 {
        label(c, Rect(456, top + 2, 370, 30), 17, MUTED, "无固有技能")
    }
}
fn sockets(c: &mut Canvas, u: &State, p: Piece, top: i32, active: bool) {
    for k in 0..3 {
        let y = top + 55 * k as i32;
        let r = Rect(443, y, 420, 51);
        if active && k == u.socket {
            focus(c, r)
        }
        let grade = p.m.grades[k];
        let n = p.m.gems[k];
        if active {
            button(c, r, ACTION_SOCKET + (u.part * 3 + k) as u32)
        }
        if grade == 0 {
            center(c, Rect(454, y, 54, 48), 19, MUTED, "—");
            label(c, Rect(518, y, 250, 48), 17, MUTED, "无孔");
            continue;
        }
        socket(c, 481, y + 28, 50, grade, n, false);
        label(
            c,
            Rect(518, y + 1, 68, 48),
            17,
            GOLD,
            &format!("Lv.{grade}"),
        );
        if let Some(j) = jewel(n) {
            label(c, Rect(582, y + 1, 265, 26), 18, WHITE, j.name);
            label(
                c,
                Rect(582, y + 25, 267, 24),
                15,
                MINT,
                &format!("{}  {}", tree(j.tree).name, benefit(j.level)),
            );
        } else {
            label(
                c,
                Rect(582, y + 1, 258, 49),
                17,
                if active && k == u.socket { LIME } else { MUTED },
                "空孔",
            )
        }
    }
}
fn piece(c: &mut Canvas, u: &State, p: Piece, active: bool) {
    let charm = p.m.key.kind == 6;
    let info = if charm {
        if p.m.graded() {
            "新版护石"
        } else {
            "原版护石"
        }
    } else if u.view == GEAR {
        "分级孔位"
    } else {
        "装备详情"
    };
    heading(
        c,
        CENTER,
        info,
        if u.view == CHARMS {
            "入箱绑定"
        } else {
            PARTS[u.part]
        },
    );
    if p.m.key.id == 0 {
        center(c, Rect(450, 284, 400, 46), 24, GREY, "当前部位未穿戴装备");
        center(
            c,
            Rect(448, 339, 407, 40),
            17,
            MUTED,
            "请先从原版「更换装备」穿戴装备",
        );
        return;
    }
    equipment(
        c,
        473,
        161,
        if charm { 6 } else { u.part },
        RARITY[p.rarity.min(11) as usize],
    );
    label(c, Rect(503, 139, 344, 42), 22, WHITE, p.title());
    let extra = if charm {
        format!("装备箱  {:04}    ·    稀有度 {}", p.idx + 1, p.rarity)
    } else if (1..=5).contains(&p.m.key.kind) {
        format!("强化等级  {}    ·    稀有度 {}", p.level + 1, p.rarity)
    } else {
        format!(
            "基础攻击  {}    ·    会心率  {}%",
            sheet().stats[0],
            sheet().stats[16]
        )
    };
    label(c, Rect(457, 182, 390, 29), 16, GREY, &extra);
    line(c, 450, 218, 400);
    label(c, Rect(453, 225, 399, 30), 18, GOLD, "装饰孔");
    if !charm {
        right(c, Rect(556, 225, 289, 30), 16, MINT, p.definition_label())
    }
    if p.m.original() {
        center(
            c,
            Rect(450, 267, 406, 41),
            18,
            GOLD,
            &format!("原版护石    ·    {} 个原版插槽", p.m.key.holes),
        );
        center(
            c,
            Rect(450, 314, 406, 39),
            17,
            GREY,
            "原版护石不能镶嵌分级珠",
        );
        center(
            c,
            Rect(450, 354, 406, 39),
            16,
            GREY,
            "请从「选择护石」穿戴新版护石",
        );
    } else {
        sockets(c, u, p, 258, active);
    }
    line(c, 450, 428, 400);
    label(
        c,
        Rect(453, 436, 397, 28),
        18,
        GOLD,
        if charm {
            "鉴定技能"
        } else {
            "固有技能"
        },
    );
    traits(c, p, 470);
    if u.view == GEAR && p.inherent[4].tree == 0 {
        let r = Rect(452, 598, 391, 31);
        if active {
            tag(c, r, "卸下当前配装的全部分级珠", GREY);
            button(c, r, ACTION_CLEAR)
        }
    }
    if charm && !p.m.original() && u.view != GEAR {
        para(
            c,
            Rect(455, 568, 392, 62),
            16,
            MUTED,
            "孔位和技能随护石保存。使用新版护石炼化可获得新版护石。",
        )
    }
}
fn skill_line(c: &mut Canvas, u: &State, t: u16, k: usize, sel: bool) {
    let y = 135 + k as i32 * 56;
    let r = u.current_rank(t);
    let (v, n) = candidate(u, t);
    let cap = cap(t) as usize;
    if sel {
        focus(c, Rect(899, y, 348, 54))
    } else {
        line(c, 906, y + 54, 333)
    }
    let col = if n > r {
        MINT
    } else if n < r {
        RED
    } else if n > 0 {
        WHITE
    } else {
        GREY
    };
    badge(c, 926, y + 25, t, n > 0);
    label(c, Rect(949, y + 1, 194, 28), 18, col, branch_name(t, n));
    let new = if n == 0 {
        String::new()
    } else if t == TORSO {
        format!("{} 件", v)
    } else if n != r && r > 0 {
        format!("Lv.{} → {}", r, n)
    } else {
        format!("Lv.{}", n)
    };
    right(
        c,
        Rect(1144, y + 1, 88, 28),
        16,
        if r == n && n == cap && n > 0 {
            LIME
        } else {
            col
        },
        &new,
    );
    meter(c, 949, y + 34, n, r, cap);
    let sub = if t == TORSO && v > 0 {
        format!("身体技能 ×{}", v + 1)
    } else if n == 0 && v > 0 {
        let primary = equivalent(t, matches!(sheet().weapon_kind, 4 | 6 | 10));
        if primary != 0 && sheet().totals[primary as usize] > 0 {
            format!("Lv.{v}  同类优先")
        } else if t >= 332 {
            format!("Lv.{v}  武器不符")
        } else {
            format!("已装备 Lv.{v}")
        }
    } else {
        String::new()
    };
    right(c, Rect(1056, y + 26, 176, 25), 15, GREY, &sub);
    if u.view != GEMS {
        button(c, Rect(898, y, 350, 54), ACTION_SKILL + k as u32)
    }
}
fn skills(c: &mut Canvas, u: &State) {
    let preview = u.view == GEMS;
    let mut list = u.skills;
    let mut len = u.skill_len;
    if preview {
        if let Some(old) = jewel(u.gem()) {
            if let Some(i) = list[..len].iter().position(|&t| t == old.tree) {
                list[..=i].rotate_right(1);
            }
        }
        if let Some(j) = jewel(u.entry()) {
            if !list[..len].contains(&j.tree) {
                list.copy_within(0..len, 1);
                list[0] = j.tree;
                len += 1;
            } else if let Some(i) = list[..len].iter().position(|&t| t == j.tree) {
                list[..=i].rotate_right(1)
            }
        }
    }
    let active = list[..len]
        .iter()
        .filter(|&&t| u.current_rank(t) > 0)
        .count();
    let title = if preview {
        "试装前后"
    } else if u.view == TREE && u.all_trees {
        "全部技能树"
    } else {
        "发动技能"
    };
    heading(
        c,
        RIGHT_BOX,
        title,
        &if preview {
            "等级变化".into()
        } else if u.view == TREE && u.all_trees {
            format!("{} 棵", len)
        } else if active < len {
            format!("{active} / {len} 项")
        } else {
            format!("{} 项", active)
        },
    );
    let base = if preview { 0 } else { u.skill_page * SKILLS };
    for (i, &t) in list[..len].iter().skip(base).take(SKILLS).enumerate() {
        skill_line(c, u, t, i, u.view == TREE && t == u.selected_tree());
    }
    if len == 0 {
        center(c, Rect(904, 313, 334, 38), 20, GREY, "没有装备技能");
        center(
            c,
            Rect(904, 353, 334, 35),
            16,
            MUTED,
            "穿戴装备或镶嵌珠子后显示",
        )
    }
    if preview {
        center(
            c,
            Rect(907, 598, 330, 32),
            15,
            GREY,
            "预览技能等级，确认后检查发动条件",
        )
    } else {
        line(c, 908, 595, 330);
        let pages = len.div_ceil(SKILLS).max(1);
        center(
            c,
            Rect(937, 600, 266, 31),
            16,
            GOLD,
            &format!("第 {} / {} 页", u.skill_page + 1, pages),
        );
        center(c, Rect(905, 596, 66, 37), 18, SKY, "◀");
        center(c, Rect(1177, 596, 64, 37), 18, SKY, "▶");
        button(c, Rect(900, 593, 88, 48), ACTION_PREV);
        button(c, Rect(1154, 593, 93, 48), ACTION_NEXT);
        button(c, Rect(989, 595, 164, 44), ACTION_TREE)
    }
}
fn tree_view(c: &mut Canvas, u: &State) {
    let t = u.selected_tree();
    let skill = tree(t);
    heading(c, LEFT_BOX, "技能来源", "固有  /  装饰品");
    heading(
        c,
        CENTER,
        "技能树",
        if t == 0 {
            "未选择"
        } else if t == TORSO {
            "部位加成"
        } else {
            "同名技能等级累加"
        },
    );
    if t == 0 {
        center(c, Rect(447, 300, 412, 39), 20, GREY, "没有装备技能");
        center(c, Rect(447, 344, 412, 32), 17, MUTED, "按 X 浏览全部技能树");
        return;
    }
    let active_rank = u.current_rank(t);
    let v = sheet().totals[t as usize];
    let rank = v as usize;
    let copies = sheet().totals[TORSO as usize];
    let boost = sheet().applied.contains(&327);
    let has_bonus =
        sheet().applied.contains(&326) && !matches!(t, TORSO | SECRET_ARTS | CHARM_BOOST) && v > 0;
    for (i, p) in sheet().pieces.iter().copied().enumerate() {
        let y = 137 + i as i32 * 66;
        let (base, gems) = source_levels(p, t);
        let factor = if t == TORSO {
            1
        } else {
            multiplier(i, copies, boost)
        };
        let total = (base + gems) * factor;
        let capped = total.min(cap(t) as i16);
        let active = total > 0;
        if active {
            c.gradient(Rect(34, y, 371, 60), 0x80456650, 0x11223321);
            c.fill(Rect(34, y, 3, 60), MINT)
        }
        line(c, 38, y + 62, 362);
        equipment(c, 62, y + 29, i, if active { MINT } else { 0xff827b6b });
        label(
            c,
            Rect(88, y + 3, 232, 28),
            17,
            if active { WHITE } else { GREY },
            p.title(),
        );
        let s = if t == TORSO || !active {
            PARTS[i].into()
        } else {
            let mut parts = match (base, gems) {
                (0, _) => format!("装饰品 Lv.{gems}"),
                (_, 0) => format!("固有 Lv.{base}"),
                _ => format!("固有 Lv.{base}   珠 Lv.{gems}"),
            };
            if factor > 1 {
                parts.push_str(&format!("  ×{factor}"));
            }
            parts
        };
        label(
            c,
            Rect(90, y + 30, 232, 24),
            15,
            if active { MINT } else { MUTED },
            &s,
        );
        right(
            c,
            Rect(315, y + 6, 75, 43),
            18,
            if active { MINT } else { MUTED },
            &if t == TORSO && active {
                "复制".into()
            } else if active {
                format!("Lv.{capped}")
            } else {
                "—".into()
            },
        );
    }
    right(
        c,
        Rect(54, 601, 339, 32),
        18,
        GOLD,
        &if v == 0 {
            String::new()
        } else if t == TORSO {
            format!("身体技能  ×{}", v + 1)
        } else if has_bonus {
            format!("含秘术提升 2 级     合计 Lv.{v}")
        } else {
            format!("装备合计    Lv.{v}")
        },
    );
    badge(c, 473, 163, t, true);
    label(c, Rect(500, 138, 280, 48), 23, WHITE, skill.name);
    right(
        c,
        Rect(756, 142, 95, 38),
        18,
        MINT,
        &if rank == 0 {
            String::new()
        } else if t == TORSO {
            format!("{v} 件")
        } else {
            format!("Lv.{rank}")
        },
    );
    meter(c, 456, 202, rank, rank, cap(t) as usize);
    right(
        c,
        Rect(584, 185, 267, 39),
        17,
        GREY,
        if active_rank > 0 {
            "已发动"
        } else if v == 0 {
            "未装备"
        } else if t >= 332 {
            "未发动，武器种类不符"
        } else if equivalent(t, matches!(sheet().weapon_kind, 4 | 6 | 10)) != 0
            && sheet().effects[t as usize] == 0
        {
            "未发动，同类技能优先"
        } else {
            "已装备，未满足发动条件"
        },
    );
    if t == 203 {
        para(
            c,
            Rect(454, 249, 386, 173),
            19,
            GREY,
            "每件带此效果的装备额外复制一次身体防具的固有技能和已镶嵌的装饰品。",
        );
        return;
    }
    for (i, ef) in skill.effects.iter().enumerate() {
        let y = 232 + 34 * i as i32;
        if i == u.detail_rank {
            focus(c, Rect(443, y, 416, 32))
        }
        let col = if i < rank {
            MINT
        } else if i == u.detail_rank {
            LIME
        } else {
            GREY
        };
        label(c, Rect(458, y, 58, 32), 16, col, &format!("Lv.{}", i + 1));
        label(c, Rect(520, y, 236, 32), 17, col, ef.name);
        right(
            c,
            Rect(752, y, 93, 32),
            16,
            col,
            if rank == i + 1 {
                if active_rank > 0 {
                    "当前"
                } else {
                    "已装备"
                }
            } else if rank > i {
                "已达到"
            } else {
                ""
            },
        );
        button(c, Rect(443, y, 416, 32), ACTION_RANK + i as u32);
    }
    if let Some(ef) = skill.effects.get(u.detail_rank) {
        let top = 240 + 34 * skill.effects.len() as i32;
        line(c, 451, top, 405);
        label(
            c,
            Rect(454, top + 11, 389, 29),
            18,
            GOLD,
            &format!("Lv.{}   {}", u.detail_rank + 1, ef.name),
        );
        para(
            c,
            Rect(455, top + 45, 392, 581 - top),
            17,
            WHITE,
            ef.description,
        );
    }
}
fn filters(c: &mut Canvas, u: &State) {
    let range = if u.view == SMITH {
        ["已解锁", "可制作", "含未解锁"][u.show]
    } else if u.show == 0 {
        "可镶嵌"
    } else {
        "全部持有"
    };
    label(c, Rect(44, 132, 236, 29), 16, SKY, range);
    let s = if u.grade == 0 {
        "所有孔级".into()
    } else {
        format!("{} 级珠", u.grade)
    };
    right(c, Rect(235, 133, 158, 27), 16, GOLD, &s);
    button(c, Rect(40, 126, 165, 40), X);
    button(c, Rect(231, 126, 166, 40), ZR)
}
fn page_no(c: &mut Canvas, u: &State) {
    line(c, 40, 595, 354);
    let pages = u.len.div_ceil(PAGE).max(1);
    center(
        c,
        Rect(82, 598, 278, 36),
        16,
        GOLD,
        &format!(
            "第 {} / {} 页    共 {} 项",
            u.cursor / PAGE + 1,
            pages,
            u.len
        ),
    );
    center(c, Rect(39, 598, 59, 36), 17, SKY, "◀");
    center(c, Rect(340, 598, 59, 36), 17, SKY, "▶");
    button(c, Rect(33, 595, 84, 49), LEFT);
    button(c, Rect(318, 595, 84, 49), RIGHT)
}
fn inventory(c: &mut Canvas, u: &State) {
    let smith = u.view == SMITH;
    heading(
        c,
        LEFT_BOX,
        if smith {
            "工房配方"
        } else {
            "分级珠库"
        },
        "可用 / 持有",
    );
    filters(c, u);
    let start = u.cursor / PAGE * PAGE;
    for (i, &recipe) in u.rows[..u.len].iter().skip(start).take(PAGE).enumerate() {
        let n = product(recipe);
        let Some(j) = jewel(n) else { continue };
        let y = 166 + 47 * i as i32;
        let r = Rect(33, y, 374, 45);
        let sel = u.cursor == i + start;
        if sel {
            focus(c, r)
        } else {
            line(c, 41, y + 45, 355)
        }
        let ok = if smith {
            bench().possible[recipe as usize - 1]
        } else {
            u.cap() >= j.grade && (bank().free(n) > 0 || n == u.gem())
        };
        gem(c, 64, y + 23, 47, n);
        let color = if sel {
            LIME
        } else if ok {
            WHITE
        } else {
            MUTED
        };
        let suffix = if smith { recipe_variant(recipe) } else { "" };
        label(
            c,
            Rect(92, y, 214, 44),
            18,
            color,
            &format!("{}{}", j.name, suffix),
        );
        let lock = smith && !bench().unlocked[recipe as usize - 1];
        right(
            c,
            Rect(301, y, 91, 44),
            16,
            if lock {
                RED
            } else if ok {
                MINT
            } else {
                GREY
            },
            &if lock {
                "未解锁".into()
            } else {
                format!("{} / {}", bank().free(n), bank().total[n as usize - 1])
            },
        );
        button(c, r, ACTION_ROW + i as u32);
    }
    if u.len == 0 {
        center(
            c,
            Rect(38, 307, 361, 42),
            20,
            GREY,
            if smith {
                "没有符合条件的配方"
            } else {
                "没有符合条件的分级珠"
            },
        );
        center(c, Rect(39, 353, 358, 36), 16, MUTED, "按 X 切换筛选范围");
    }
    page_no(c, u)
}
fn jewel_view(c: &mut Canvas, u: &State) {
    let n = u.entry();
    let smith = u.view == SMITH;
    heading(
        c,
        CENTER,
        if smith {
            "装饰品详情"
        } else {
            "试装预览"
        },
        if smith {
            "新库专用"
        } else {
            "确认前不扣珠"
        },
    );
    let Some(j) = jewel(n) else {
        if !smith {
            let p = u.piece();
            label(c, Rect(454, 158, 389, 40), 22, WHITE, p.title());
            sockets(c, u, p, 208, false);
            para(
                c,
                Rect(455, 405, 389, 168),
                18,
                GREY,
                "可在加工店的「分级装饰品制作」中获得新珠。高等级孔可镶嵌低等级珠，每颗珠只占一个孔。",
            )
        } else {
            center(c, Rect(449, 329, 409, 45), 19, GREY, "请切换分类或筛选范围")
        }
        return;
    };
    let t = j.tree;
    gem(c, 495, 180, 82, n);
    label(c, Rect(545, 142, 298, 42), 22, WHITE, j.name);
    label(
        c,
        Rect(546, 182, 303, 32),
        17,
        GOLD,
        &format!("{}珠    Lv.{} 孔及以上", GROUPS[j.group as usize], j.grade),
    );
    line(c, 453, 226, 398);
    badge(c, 468, 260, t, true);
    label(c, Rect(495, 239, 235, 40), 21, WHITE, tree(t).name);
    right(c, Rect(714, 239, 135, 40), 19, MINT, &benefit(j.level));
    let rank = if smith {
        rank(t, j.level as i16)
    } else {
        candidate(u, t).1
    };
    let old = if smith { rank } else { u.current_rank(t) };
    meter(c, 455, 296, rank, old, tree(t).effects.len());
    right(
        c,
        Rect(578, 281, 271, 34),
        16,
        GREY,
        &if smith {
            String::new()
        } else if rank == 0 && t >= 332 {
            "武器不符，无法发动".into()
        } else if rank == 0 && equivalent(t, matches!(sheet().weapon_kind, 4 | 6 | 10)) != 0 {
            "同类技能优先，未发动".into()
        } else if rank == 0 {
            String::new()
        } else if old == 0 || rank == old {
            format!("试装  Lv.{rank}")
        } else {
            format!("试装  Lv.{old} → Lv.{rank}")
        },
    );
    let effect_rank = if rank == 0 { j.level as usize } else { rank };
    if let Some(ef) = tree(t).effects.get(effect_rank.saturating_sub(1)) {
        label(c, Rect(455, 328, 388, 32), 18, GOLD, ef.name);
        para(
            c,
            Rect(455, 368, 390, if smith { 150 } else { 104 }),
            17,
            WHITE,
            ef.description,
        )
    }
    if smith {
        line(c, 452, 527, 397);
        label(c, Rect(454, 544, 389, 28), 16, GREY, "解锁条件");
        para(
            c,
            Rect(454, 577, 389, 58),
            18,
            if bench().unlocked[u.recipe() as usize - 1] {
                MINT
            } else {
                GOLD
            },
            j.unlock,
        )
    } else {
        line(c, 453, 479, 394);
        let old = u.gem();
        socket(c, 493, 523, 64, u.cap(), old, false);
        socket(c, 664, 523, 64, u.cap(), n, false);
        label(c, Rect(551, 505, 56, 36), 24, GOLD, "→");
        label(
            c,
            Rect(705, 502, 145, 37),
            17,
            GREY,
            &format!("替换第 {} 孔", u.socket + 1),
        );
        label(
            c,
            Rect(458, 559, 385, 29),
            16,
            GREY,
            &format!("现有    {}", jewel(old).map_or("空孔", |v| v.name)),
        );
        button(c, Rect(453, 583, 394, 50), A);
        let text = if u.cap() < j.grade {
            "孔级不足"
        } else if n == old {
            "当前已镶嵌"
        } else if bank().free(n) == 0 {
            "已被占用，按 Y 取回"
        } else {
            "可镶嵌，按 A 确认"
        };
        label(
            c,
            Rect(458, 593, 382, 29),
            17,
            if u.cap() < j.grade { RED } else { MINT },
            text,
        )
    }
}
fn materials(c: &mut Canvas, u: &State) {
    heading(c, RIGHT_BOX, "制作素材", "持有 / 需要");
    if u.entry() == 0 {
        return;
    }
    let mats = costs(u.recipe());
    let q = &u.quote;
    let count = mats.iter().take_while(|m| m.qty != 0).count();
    let stride = if count <= 4 { 75 } else { 315 / count as i32 };
    for (i, m) in mats[..count].iter().enumerate() {
        let y = 133 + stride * i as i32;
        let name = if let Some(g) = jewel(m.graded) {
            g.name
        } else if !proof(m.item).is_empty() {
            proof(m.item)
        } else {
            q.names[i].text()
        };
        let color = if q.owned[i] < q.needs[i] as u32 {
            RED
        } else {
            GREY
        };
        let qty = format!("{} / {}", q.owned[i], q.needs[i]);
        let mid = y + stride / 2;
        if m.graded > 0 {
            gem(c, 933, mid, if count <= 4 { 43 } else { 32 }, m.graded)
        } else {
            diamond(c, 933, mid, 9, GOLD);
            diamond(c, 933, mid, 5, INK);
            diamond(c, 933, mid, 3, GOLD)
        }
        let title = if name.is_empty() { "素材" } else { name };
        if count <= 4 {
            label(c, Rect(961, y + 6, 270, 30), 18, WHITE, title);
            label(
                c,
                Rect(961, y + 34, 120, 28),
                15,
                if m.graded > 0 { MINT } else { MUTED },
                if m.graded > 0 {
                    "分级珠库"
                } else {
                    "道具箱及背包"
                },
            );
            right(c, Rect(1075, y + 34, 155, 31), 18, color, &qty);
        } else {
            label(
                c,
                Rect(959, y, 173, stride),
                17,
                if m.graded > 0 { MINT } else { WHITE },
                title,
            );
            right(c, Rect(1133, y, 101, stride), 16, color, &qty);
        }
        line(c, 911, y + stride - 1, 320)
    }
    c.fill(Rect(907, 456, 332, 48), 0x663f3924);
    label(c, Rect(923, 463, 112, 35), 18, GREY, "制作费");
    right(
        c,
        Rect(1025, 463, 200, 35),
        21,
        if u32::from(q.fee) > bench().money {
            RED
        } else {
            GOLD
        },
        &format!("{} z", q.fee),
    );
    if q.error.is_empty() {
        let r = Rect(911, 525, 322, 48);
        focus(c, r);
        center(c, r, 19, LIME, "A   制作一颗");
        button(c, r, A);
    } else {
        center(c, Rect(906, 523, 330, 50), 18, RED, q.error)
    }
    center(c, Rect(903, 592, 338, 35), 16, MINT, "成品只进入分级珠库")
}
fn charms(c: &mut Canvas, u: &State) {
    heading(
        c,
        LEFT_BOX,
        "新版护石",
        &format!("已入箱 {}    待领 {}", u.len, bank().pending),
    );
    label(
        c,
        Rect(46, 131, 348, 30),
        16,
        GREY,
        "装备箱位置    ·    第一技能    ·    孔位",
    );
    let start = u.cursor / PAGE * PAGE;
    for (i, &id) in u.rows[..u.len].iter().skip(start).take(PAGE).enumerate() {
        let m = bank().mounts[id as usize];
        let y = 166 + 47 * i as i32;
        let r = Rect(33, y, 374, 45);
        let sel = u.cursor == i + start;
        if sel {
            focus(c, r)
        } else {
            line(c, 41, y + 45, 355)
        }
        label(c, Rect(49, y, 52, 43), 16, GOLD, &format!("{:04}", id + 1));
        label(
            c,
            Rect(107, y, 153, 43),
            16,
            if sel { LIME } else { WHITE },
            tree(m.charm[0].tree).name,
        );
        for k in 0..3 {
            socket(
                c,
                285 + 43 * k as i32,
                y + 23,
                38,
                m.grades[k],
                m.gems[k],
                false,
            )
        }
        button(c, r, ACTION_ROW + i as u32);
    }
    page_no(c, u);
    if u.len == 0 {
        heading(c, CENTER, "鉴定结果", "");
        heading(c, RIGHT_BOX, "护石技能", "");
        center(
            c,
            Rect(444, 313, 417, 44),
            20,
            GREY,
            "请先在游戏内获取并鉴定护石",
        );
        return;
    }
    let idx = u.entry() as usize;
    let m = bank().mounts[idx];
    let mut p = Piece {
        idx,
        m,
        name: u.charm_title,
        rarity: m.key.id.min(10) as u8,
        ..Piece::EMPTY
    };
    p.inherent[..2].copy_from_slice(&m.charm);
    piece(c, u, p, false);
    heading(
        c,
        RIGHT_BOX,
        "护石技能",
        if idx == sheet().pieces[6].idx {
            "已穿戴"
        } else {
            "未穿戴"
        },
    );
    for (i, s) in m.charm.iter().enumerate() {
        if s.tree == 0 {
            continue;
        }
        let y = 151 + i as i32 * 199;
        let t = s.tree;
        badge(c, 929, y + 19, t, true);
        label(c, Rect(953, y, 186, 38), 18, WHITE, tree(t).name);
        right(c, Rect(1135, y, 96, 38), 16, MINT, &benefit(s.level));
        let r = rank(t, s.level as i16);
        meter(c, 956, y + 45, r, r, tree(t).effects.len());
        if let Some(e) = tree(t).effects.get(r.saturating_sub(1)) {
            label(c, Rect(918, y + 72, 310, 31), 17, GOLD, e.name);
            para(c, Rect(918, y + 106, 310, 78), 16, GREY, e.description)
        }
        line(c, 913, y + 190, 316)
    }
    para(
        c,
        Rect(918, 563, 304, 65),
        16,
        GREY,
        "在「选择护石」穿戴新版护石，可到奇异炼金仓库进行炼化。",
    )
}
fn modal(c: &mut Canvas, u: &State) {
    c.hits.modal();
    c.fill(Rect(0, 0, 1280, 720), 0xb0060504);
    let (title, body) = match u.modal {
        SELL => (
            "确认出售纹章",
            if let Some(p) = crate::sigil::get(u.entry()) {
                format!(
                    "出售「{}」（{}），获得 {} z。出售后无法取回。",
                    p.title(),
                    p.effect().text(),
                    p.price()
                )
            } else {
                "纹章已变更".into()
            },
        ),
        MAKE => (
            "确认制作",
            format!(
                "制作 {} × 1，支付 {} z，扣除所列素材。成品存入分级珠库。",
                jewel(u.entry()).map_or("", |j| j.name),
                u.quote.fee
            ),
        ),
        REMOVE => (
            "卸下装饰品",
            format!(
                "从{}的第 {} 孔卸下 {}，并将它退回分级珠库。",
                PARTS[u.part],
                u.socket + 1,
                jewel(u.gem()).map_or("", |j| j.name)
            ),
        ),
        RECALL => (
            "取回装饰品",
            format!(
                "将所有未穿戴装备上的 {} 退回分级珠库。当前配装保持不变。",
                jewel(u.entry()).map_or("", |j| j.name)
            ),
        ),
        _ => (
            "全部卸下",
            "将当前武器、防具和护石上的分级装饰品全部退回分级珠库。".into(),
        ),
    };
    heading(c, Rect(370, 228, 540, 257), title, "");
    para(c, Rect(407, 307, 469, 94), 20, WHITE, &body);
    for i in 0..2 {
        let r = Rect(410 + 241 * i, 414, 218, 46);
        let sel = (i == 1) == u.cancel;
        if sel {
            focus(c, r)
        } else {
            c.border(r, BORDER, 1.)
        }
        center(
            c,
            r,
            19,
            if sel { LIME } else { GREY },
            if i == 0 { "A    确定" } else { "B    取消" },
        );
        button(c, r, if i == 0 { ACTION_CONFIRM } else { B })
    }
}
pub fn draw(u: &State) -> Canvas {
    let mut c = Canvas::default();
    header(&mut c, u);
    match u.view {
        SALE => sigil_view::sale(&mut c, u),
        SMITH => {
            inventory(&mut c, u);
            jewel_view(&mut c, u);
            materials(&mut c, u)
        }
        GEMS => {
            inventory(&mut c, u);
            jewel_view(&mut c, u);
            skills(&mut c, u)
        }
        TREE => {
            tree_view(&mut c, u);
            skills(&mut c, u)
        }
        CHARMS => charms(&mut c, u),
        _ => {
            equipment_rows(&mut c, u);
            if u.view == STATS {
                stats(&mut c)
            } else {
                piece(&mut c, u, u.piece(), true)
            }
            skills(&mut c, u)
        }
    }
    if u.modal != 0 {
        modal(&mut c, u)
    }
    footer(&mut c, u);
    c
}

#[path = "charm_view.rs"]
mod charm_view;
pub use charm_view::{picker, pot, quest};

#[path = "sigil_view.rs"]
mod sigil_view;

#[path = "smith_view.rs"]
mod smith_view;
pub use smith_view::smith;
