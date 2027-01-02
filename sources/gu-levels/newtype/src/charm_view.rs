// Common drawing for the native quest grid, equipment picker and Pot.
use super::*;
use crate::{appraisal, melding, talisman};

fn version(m: Mount) -> (&'static str, u32) {
    if m.graded() {
        ("新版", MINT)
    } else {
        ("原版", GOLD)
    }
}
fn marker(c: &mut Canvas, x: i32, y: i32, new: bool) {
    let (s, col) = if new { ("新", MINT) } else { ("原", GOLD) };
    let r = Rect(x, y, 18, 18);
    c.fill(r, INK);
    c.border(r, col, 1.);
    center(c, r, 14, col, s)
}
fn title(m: Mount) -> String {
    format!("{}  {}", version(m).0, talisman::name(m.key))
}
fn layout(c: &mut Canvas, m: Mount, x: i32, y: i32, w: i32) {
    if m.graded() {
        for i in 0..3 {
            let cx = x + w * i as i32 / 3;
            socket(c, cx + 22, y, 44, m.grades[i], m.gems[i], false);
            label(
                c,
                Rect(cx + 45, y - 18, 51, 36),
                16,
                GOLD,
                &format!("Lv.{}", m.grades[i]),
            );
        }
    } else {
        label(
            c,
            Rect(x + 6, y - 18, w - 12, 36),
            17,
            GREY,
            &format!("原版插槽  {}    ·    不装分级珠", m.key.holes),
        )
    }
}
fn trait_line(c: &mut Canvas, m: Mount, i: usize, x: i32, y: i32, w: i32) {
    let s = m.charm[i];
    if s.tree == 0 {
        label(
            c,
            Rect(x + 38, y, w - 44, 33),
            16,
            MUTED,
            if i == 0 {
                "无正向技能"
            } else {
                "无第二项正向技能"
            },
        );
        return;
    }
    skill_row(
        c,
        Rect(x + 5, y, w - 14, 33),
        s.tree,
        s.level as usize,
        tree(s.tree).name,
    );
}
pub(super) fn card(c: &mut Canvas, m: Mount, r: Rect, subtitle: &str) {
    let Rect(x, y, w, h) = r;
    c.fill(r, INK);
    if m.key.kind != 6 {
        panel(c, r);
        center(c, r, 17, MUTED, "未装备护石");
        return;
    }
    heading(c, r, &title(m), subtitle);
    trait_line(c, m, 0, x + 12, y + 55, w - 24);
    trait_line(c, m, 1, x + 12, y + 88, w - 24);
    line(c, x + 15, y + 124, w - 30);
    layout(c, m, x + 24, y + 149, w - 48);
    if h >= 200 {
        let text = if m.graded() {
            if m.template == talisman::MIGRATED {
                "保留上版鉴定结果".into()
            } else {
                format!(
                    "{}模板    ·    稀有度 {}",
                    talisman::FAMILY[m.template as usize - 1],
                    m.key.id
                )
            }
        } else {
            format!("保留原件    ·    稀有度 {}", m.key.id)
        };
        center(c, Rect(x + 8, y + h - 37, w - 16, 30), 15, GREY, &text)
    }
}
// Reserve the level column when a name is ellipsized. The full tree
// name remains in the focused card.
fn compact_trait(c: &mut Canvas, m: Mount, pos: usize, r: Rect, fg: u32, enabled: bool) {
    let t = m.charm[pos];
    if t.tree == 0 {
        label(c, r, 15, fg, "—");
        return;
    }
    let Rect(x, y, w, h) = r;
    let col = if t.tree >= 224 && enabled { SKY } else { fg };
    let name = tree(t.tree).name.trim_start_matches("冰原･");
    label(c, Rect(x, y, w - 38, h), 15, col, name);
    right(c, Rect(x + w - 36, y, 36, h), 14, col, &benefit(t.level));
}
pub(super) fn list_row(
    c: &mut Canvas,
    row: usize,
    m: Mount,
    sel: bool,
    enabled: bool,
    added: bool,
) {
    let y = 98 + row as i32 * 32;
    let r = Rect(862, y, 392, 32);
    c.fill(r, INK);
    if sel {
        focus(c, r)
    } else {
        line(c, 864, y + 31, 388)
    }
    if m.key.kind != 6 {
        return;
    }
    let (v, color) = version(m);
    let fg = if !enabled {
        MUTED
    } else if sel {
        LIME
    } else {
        WHITE
    };
    tag(
        c,
        Rect(867, y + 3, 43, 26),
        if added { "已选" } else { v },
        if enabled { color } else { MUTED },
    );
    compact_trait(c, m, 0, Rect(916, y, 112, 31), fg, enabled);
    compact_trait(c, m, 1, Rect(1036, y, 112, 31), fg, enabled);
    if m.graded() {
        for i in 0..3 {
            socket(
                c,
                1171 + i as i32 * 31,
                y + 18,
                30,
                m.grades[i],
                m.gems[i],
                false,
            )
        }
    } else {
        right(
            c,
            Rect(1157, y, 85, 32),
            15,
            fg,
            &format!("{} 孔", m.key.holes),
        )
    }
}
pub fn quest(b: &appraisal::Batch) -> Canvas {
    let mut c = Canvas::default();
    let mut n = 0;
    let mut o = 0;
    for (i, m) in b.items.iter().enumerate().skip(b.page * 100).take(100) {
        if m.key.kind != 6 {
            continue;
        }
        if m.graded() {
            n += 1
        } else {
            o += 1
        }
        marker(
            &mut c,
            900 + 36 * (i % 10) as i32,
            101 + 36 * ((i / 10) % 10) as i32,
            m.graded(),
        );
    }
    if n + o > 0 {
        let r = Rect(874, 56, 371, 39);
        c.fill(r, 0xff512c28);
        label(&mut c, Rect(886, 56, 104, 39), 19, GOLD, "鉴定箱");
        right(
            &mut c,
            Rect(971, 56, 262, 39),
            17,
            WHITE,
            &format!("原版 {o}    /    新版 {n}"),
        );
    }
    let Some(preview) = b.selected else { return c };
    let m = preview.mount;
    let r = Rect(453, 81, 410, 415);
    c.fill(r, INK);
    heading(&mut c, r, &title(m), &format!("稀有度  {}", m.key.id));
    layout(&mut c, m, 494, 166, 330);
    line(&mut c, 468, 196, 379);
    for (i, s) in m.charm.iter().enumerate() {
        let y = 203 + 124 * i as i32;
        trait_line(&mut c, m, i, 471, y, 371);
        let t = tree(s.tree);
        let lv = s.level as usize;
        if let Some(e) = t.effects.get(lv.wrapping_sub(1)) {
            right(&mut c, Rect(618, y + 31, 219, 32), 16, GOLD, e.name);
            para(&mut c, Rect(478, y + 65, 358, 50), 16, GREY, e.description)
        }
        line(&mut c, 468, y + 118, 379)
    }
    center(
        &mut c,
        Rect(464, 457, 388, 30),
        15,
        if m.graded() { MINT } else { GOLD },
        if m.graded() {
            "额外奖励  ·  与原版分开收取"
        } else {
            "原版护石  ·  同档新版单独结算"
        },
    );
    c
}
pub fn pot(s: &melding::Screen) -> Canvas {
    let mut c = Canvas::default();
    match s.state {
        1 | 2 | 0x302 => {
            let banner = Rect(20, 149, 361, 74);
            panel(&mut c, banner);
            center(
                &mut c,
                Rect(23, 154, 355, 34),
                19,
                MINT,
                "原版  /  新版护石炼化",
            );
            center(
                &mut c,
                Rect(23, 185, 355, 29),
                16,
                WHITE,
                "同版三枚委托，按原配方收取",
            );
            for (i, v) in s.order.iter().enumerate() {
                if *v != 0 {
                    marker(
                        &mut c,
                        42 + 113 * (i % 5) as i32,
                        431 + 74 * (i / 5) as i32,
                        *v == 2,
                    )
                }
            }
        }
        0x102 | 0x202 => {
            for i in 0..9 {
                let m = s.entries[i];
                let enabled =
                    (s.need == 0 || (s.need == 2) == m.graded()) && s.flags[i] & 0x19 == 1;
                list_row(&mut c, i, m, s.cursor == i, enabled, s.flags[i] & 4 != 0);
            }
            let r = Rect(18, 181, 356, 42);
            c.fill(r, INK);
            let (mode, col) = match s.need {
                2 => ("新版护石炼化", MINT),
                1 => ("原版护石炼化", GOLD),
                _ => ("护石炼化", WHITE),
            };
            center(&mut c, r, 20, col, mode);
            for (i, &m) in s.selected.iter().enumerate() {
                let y = 241 + 86 * i as i32;
                let r = Rect(21, y, 350, 83);
                c.fill(r, INK);
                panel(&mut c, r);
                if m.key.kind == 6 {
                    let (v, col) = version(m);
                    tag(&mut c, Rect(35, y + 11, 53, 25), v, col);
                    label(
                        &mut c,
                        Rect(98, y + 7, 175, 33),
                        18,
                        WHITE,
                        talisman::name(m.key),
                    );
                    right(
                        &mut c,
                        Rect(259, y + 7, 93, 33),
                        16,
                        GOLD,
                        &format!("R {}", m.key.id),
                    );
                    compact_trait(&mut c, m, 0, Rect(37, y + 40, 142, 34), GREY, true);
                    compact_trait(&mut c, m, 1, Rect(200, y + 40, 148, 34), GREY, true);
                } else {
                    center(
                        &mut c,
                        r,
                        17,
                        MUTED,
                        &format!("素材  {}   ·   待选择", i + 1),
                    )
                }
            }
            if s.state == 0x102 {
                if let Some(&m) = s.entries.get(s.cursor) {
                    card(&mut c, m, Rect(466, 97, 388, 216), "候选素材")
                }
            }
            let r = Rect(415, 410, 417, 85);
            panel(&mut c, r);
            let picked = s.selected.iter().filter(|m| m.key.kind == 6).count();
            center(
                &mut c,
                Rect(425, 418, 397, 33),
                18,
                if s.error != 0 { RED } else { col },
                if s.error != 0 {
                    "原版与新版不能混合炼化"
                } else if picked == 0 {
                    "Y  切换限制    ·    首枚确定版本"
                } else if s.need == 2 {
                    "仅消耗新版，镶嵌的分级珠自动归还"
                } else {
                    "仅消耗原版，收取原版护石"
                },
            );
            center(
                &mut c,
                Rect(424, 452, 399, 32),
                16,
                GREY,
                &format!(
                    "{}  /  3    ·    {}",
                    picked,
                    if s.need == 0 {
                        "两种均可选择"
                    } else {
                        mode
                    }
                ),
            );
        }
        0x303 | 0x403 => {
            for (i, &v) in s.kinds.iter().enumerate() {
                if v != 0 {
                    marker(
                        &mut c,
                        905 + 36 * (i % 10) as i32,
                        107 + 36 * (i / 10) as i32,
                        v == 2,
                    )
                }
            }
            if let Some(p) = s.focus {
                card(&mut c, p.mount, Rect(466, 97, 388, 216), "炼化结果")
            }
        }
        _ => {}
    }
    c
}

fn compared(c: &mut Canvas, p: &crate::picker::Picker) {
    let mut trial = p.current;
    trial[p.part] = p.new;
    let mut matched = [false; 349];
    let mut rows = [0; 112];
    let mut n = 0;
    for group in [
        &trial[p.part..=p.part],
        &p.current[p.part..=p.part],
        &trial[..],
    ] {
        for piece in group {
            for t in piece.inherent.iter().map(|s| s.tree).chain(
                piece
                    .m
                    .gems
                    .iter()
                    .filter_map(|&g| jewel(g).map(|j| j.tree)),
            ) {
                if t != 0 && (t as usize) < matched.len() && !matched[t as usize] {
                    rows[n] = t;
                    n += 1;
                    matched[t as usize] = true
                }
            }
        }
    }
    let r = Rect(18, 48, 393, 454);
    c.fill(r, INK);
    const PER_PAGE: usize = 6;
    let pages = n.div_ceil(PER_PAGE).max(1);
    let page = (p.subpage as i16 as i32).rem_euclid(pages as i32) as usize;
    heading(c, r, "技能树对比", &format!("{}  /  {}", page + 1, pages));
    for (x, title, m, color) in [
        (36, "穿戴中", p.current[p.part].m, GREY),
        (228, "试装后", p.new.m, MINT),
    ] {
        label(c, Rect(x, 103, 55, 36), 15, color, title);
        if m.original() {
            center(c, Rect(x + 54, 103, 111, 36), 15, GREY, "原版护石");
        } else {
            for k in 0..3 {
                socket(
                    c,
                    x + 74 + 36 * k as i32,
                    121,
                    33,
                    m.grades[k],
                    m.gems[k],
                    false,
                );
            }
        }
    }
    center(c, Rect(198, 103, 24, 36), 16, GOLD, "→");
    line(c, 36, 140, 353);
    label(c, Rect(39, 141, 170, 31), 16, GREY, "技能");
    center(c, Rect(214, 141, 90, 31), 16, GREY, "穿戴中");
    center(c, Rect(304, 141, 90, 31), 16, MINT, "试装后");
    for (i, &t) in rows[..n]
        .iter()
        .skip(page * PER_PAGE)
        .take(PER_PAGE)
        .enumerate()
    {
        let y = 172 + i as i32 * 47;
        let before = rank(t, projected(&p.current, t));
        let after = rank(t, projected(&trial, t));
        comparison_name(c, Rect(35, y, 179, 47), t, after > 0);
        comparison_levels(c, Rect(214, y, 180, 47), t, before, after);
        line(c, 36, y + 46, 353);
    }
    if n == 0 {
        center(c, Rect(39, 246, 350, 51), 17, GREY, "无技能")
    }
    center(
        c,
        Rect(27, 458, 375, 33),
        15,
        GREY,
        if pages > 1 {
            "ZL / ZR 翻页    ·    每个蓝格代表 1 级"
        } else {
            "每格 1 级，实际发动受装备条件限制"
        },
    )
}
fn inset(c: &mut Canvas, piece: Piece, y: i32, detail: u8) {
    if piece.m.key.kind == 0 {
        return;
    }
    if detail == 1 {
        return;
    }
    if detail == 0 {
        let r = Rect(30, y + 119, 178, 33);
        c.fill(r, INK);
        label(c, Rect(34, y + 120, 56, 31), 16, GOLD, "孔位");
        for i in 0..3 {
            socket(
                c,
                104 + i as i32 * 38,
                y + 137,
                35,
                piece.m.grades[i],
                piece.m.gems[i],
                false,
            );
        }
    } else {
        let r = Rect(20, y, 389, 214);
        if detail == 2 {
            c.fill(r, INK);
            heading(c, r, piece.title(), "可发动技能");
            let mut counts = [0u8; 349];
            for st in piece.inherent {
                if st.tree > 0 {
                    counts[st.tree as usize] = st.level
                }
            }
            for g in piece.m.gems {
                if let Some(j) = jewel(g) {
                    counts[j.tree as usize] = counts[j.tree as usize].saturating_add(j.level)
                }
            }
            let mut row = 0;
            for (t, v) in counts.iter().copied().enumerate() {
                if v == 0 {
                    continue;
                }
                let t = t as u16;
                let lv = v.min(cap(t));
                let top = y + 56 + (row % 4) * 37;
                let x = 29 + row / 4 * 187;
                badge(c, x + 14, top + 16, t, true);
                label(
                    c,
                    Rect(x + 31, top, 149, 32),
                    16,
                    WHITE,
                    tree(t)
                        .effects
                        .get(lv.wrapping_sub(1) as usize)
                        .map_or(tree(t).name, |e| e.name),
                );
                row += 1;
            }
            if row == 0 {
                center(
                    c,
                    Rect(32, y + 95, 366, 40),
                    17,
                    MUTED,
                    "无固有技能或分级珠",
                )
            }
            return;
        }
        c.fill(r, INK);
        heading(
            c,
            r,
            piece.title(),
            if detail == 3 {
                "固有技能"
            } else {
                "分级装饰品"
            },
        );
        if detail == 3 {
            let mut count = 0;
            for t in piece.inherent {
                if t.tree == 0 {
                    continue;
                }
                let ly = y + 53 + count * 30;
                skill_row(
                    c,
                    Rect(36, ly, 349, 30),
                    t.tree,
                    t.level as usize,
                    tree(t.tree).name,
                );
                count += 1;
            }
            if count == 0 {
                center(c, Rect(32, y + 95, 366, 40), 17, MUTED, "无固有技能")
            }
        } else {
            for i in 0..3 {
                let ly = y + 56 + i as i32 * 49;
                if piece.m.grades[i] == 0 {
                    label(c, Rect(46, ly, 289, 42), 17, MUTED, "—     无孔");
                    continue;
                }
                socket(
                    c,
                    54,
                    ly + 23,
                    43,
                    piece.m.grades[i],
                    piece.m.gems[i],
                    false,
                );
                label(
                    c,
                    Rect(83, ly, 78, 42),
                    17,
                    GOLD,
                    &benefit(piece.m.grades[i]),
                );
                label(
                    c,
                    Rect(158, ly, 232, 42),
                    17,
                    WHITE,
                    jewel(piece.m.gems[i]).map_or("空孔", |j| j.name),
                )
            }
        }
    }
}
pub fn picker(p: &crate::picker::Picker) -> Canvas {
    let mut c = Canvas::default();
    if p.list {
        for (i, m) in p.entries.iter().copied().enumerate() {
            list_row(&mut c, i, m, i == p.cursor, true, false)
        }
        let m = p.entries.get(p.cursor).copied().unwrap_or(Mount::EMPTY);
        if m.key.kind == 6 {
            let (v, col) = version(m);
            c.fill(Rect(919, 415, 270, 36), INK);
            label(
                &mut c,
                Rect(925, 415, 258, 36),
                18,
                col,
                &format!("{}  {}", v, talisman::name(m.key)),
            )
        }
    }
    if p.skill {
        compared(&mut c, p)
    } else if p.part == 6 {
        card(&mut c, p.current[6].m, Rect(18, 49, 391, 215), "穿戴中");
        card(&mut c, p.new.m, Rect(18, 276, 391, 215), "候选护石")
    } else {
        inset(&mut c, p.current[p.part], 51, p.details);
        inset(&mut c, p.new, 278, p.details);
    }
    c
}
