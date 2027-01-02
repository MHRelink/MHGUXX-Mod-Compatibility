use super::*;
use crate::smith::Preview;

fn slots(c: &mut Canvas, p: Piece, y: i32) {
    if p.m.key.id == 0 {
        return;
    }
    c.fill(Rect(470, y, 181, 32), INK);
    label(c, Rect(474, y, 50, 31), 16, GOLD, "分级");
    for i in 0..3 {
        socket(
            c,
            538 + i as i32 * 43,
            y + 16,
            34,
            p.m.grades[i],
            p.m.gems[i],
            false,
        )
    }
}
fn card(c: &mut Canvas, p: Piece, y: i32, page: u8, sub: i16) {
    if page == 0 {
        return slots(c, p, y + 118);
    }
    if page == 1 || p.m.key.id == 0 {
        return;
    }
    let mut rows = [0u16; 8];
    let mut n = 0;
    for s in p.inherent {
        if s.tree != 0 {
            rows[n] = s.tree;
            n += 1
        }
    }
    if page == 2 {
        for j in p.m.gems.into_iter().filter_map(jewel) {
            if !rows[..n].contains(&j.tree) {
                rows[n] = j.tree;
                n += 1
            }
        }
    }
    let pages = n.div_ceil(5).max(1);
    let pos = (sub as i32).rem_euclid(pages as i32) as usize;
    c.fill(Rect(470, y + 5, 371, 169), INK);
    label(
        c,
        Rect(480, y + 5, 223, 28),
        17,
        GOLD,
        if page == 2 {
            "发动技能预览"
        } else {
            "固有技能树"
        },
    );
    if pages > 1 {
        right(
            c,
            Rect(682, y + 5, 148, 28),
            15,
            GREY,
            &format!("ZL / ZR    {} / {pages}", pos + 1),
        )
    }
    if n == 0 {
        center(c, Rect(478, y + 64, 345, 46), 18, GREY, "无固有技能")
    }
    let row_h = if n <= 3 { 45 } else { 27 };
    for (k, &t) in rows[..n].iter().skip(pos * 5).take(5).enumerate() {
        let top = y + 33 + k as i32 * row_h;
        let level = rank(
            t,
            if page == 2 {
                contribution(p, t)
            } else {
                source_levels(p, t).0
            },
        );
        skill_row(
            c,
            Rect(481, top, 348, row_h),
            t,
            level,
            if page == 2 {
                branch_name(t, level)
            } else {
                tree(t).name
            },
        );
    }
}
fn summary(c: &mut Canvas, s: &Preview) {
    let p = s.target;
    let r = Rect(464, 506, 790, 85);
    c.fill(r, 0xf211100e);
    c.border(r, BORDER, 1.25);
    diamond(c, 484, 527, 5, GOLD);
    let kind = if s.result {
        if s.upgrade {
            "强化完成"
        } else {
            "生产完成"
        }
    } else if s.picking {
        "强化选材"
    } else if s.upgrade {
        "强化预览"
    } else {
        "生产预览"
    };
    label(c, Rect(498, 510, 108, 31), 18, GOLD, kind);
    let status = if s.upgrade && s.part != 0 {
        "仅提升防御力"
    } else {
        p.definition_label()
    };
    label(
        c,
        Rect(606, 510, 230, 31),
        16,
        if p.custom_slots || p.custom_skills || p.m.inherited() || s.upgrade {
            MINT
        } else {
            GREY
        },
        status,
    );
    let [a, b, d] =
        p.m.grades
            .map(|g| if g == 0 { '–' } else { (b'0' + g) as char });
    let sockets = format!("固定孔级  {a} / {b} / {d}");
    label(c, Rect(809, 510, 226, 31), 16, WHITE, &sockets);
    right(
        c,
        Rect(1036, 510, 198, 31),
        16,
        GREY,
        &if s.upgrade && !s.result && s.before.m.key.id != 0 {
            format!(
                "{}   Lv.{}  →  Lv.{}",
                PARTS[s.part],
                s.before.level + 1,
                p.level + 1
            )
        } else {
            format!("{}    Lv.{}", PARTS[s.part], p.level + 1)
        },
    );
    line(c, 481, 542, 755);
    for i in 0..3 {
        socket(
            c,
            498 + i as i32 * 47,
            566,
            41,
            p.m.grades[i],
            p.m.gems[i],
            false,
        )
    }
    c.fill(Rect(622, 550, 1, 32), LINE);
    let n = p.inherent.iter().filter(|s| s.tree != 0).count();
    if n == 0 {
        label(c, Rect(643, 547, 495, 36), 17, GREY, "无固有技能")
    }
    for (i, t) in p
        .inherent
        .into_iter()
        .filter(|t| t.tree != 0)
        .take(3)
        .enumerate()
    {
        let x = 636 + i as i32 * 184;
        skill_row(
            c,
            Rect(x, 544, 168, 43),
            t.tree,
            t.level as usize,
            tree(t.tree).name,
        );
    }
    if n > 3 {
        right(c, Rect(1188, 546, 45, 37), 16, GOLD, &format!("+{}", n - 3))
    }
}
fn compare(c: &mut Canvas, s: &Preview) {
    let mut trial = s.worn;
    trial[s.part] = s.target;
    let mut ids = [0u16; 64];
    let mut n = 0;
    for p in [s.target, s.worn[s.part]].into_iter().chain(s.worn) {
        for t in p
            .inherent
            .into_iter()
            .map(|v| v.tree)
            .chain(p.m.gems.into_iter().filter_map(jewel).map(|j| j.tree))
        {
            if t != 0 && !ids[..n].contains(&t) {
                ids[n] = t;
                n += 1
            }
        }
    }
    const PER_PAGE: usize = 7;
    let pages = n.div_ceil(PER_PAGE).max(1);
    let page = (s.subpage as i32).rem_euclid(pages as i32) as usize;
    let r = Rect(461, 51, 798, 445);
    c.fill(r, INK);
    heading(c, r, "试装技能树", &format!("{} / {} 页", page + 1, pages));
    for (x, name, m, color) in [
        (693, "穿戴中", s.worn[s.part].m, GREY),
        (927, "试装后", s.target.m, MINT),
    ] {
        label(c, Rect(x, 60, 69, 38), 16, color, name);
        for k in 0..3 {
            socket(
                c,
                x + 83 + 42 * k as i32,
                80,
                36,
                m.grades[k],
                m.gems[k],
                false,
            );
        }
    }
    center(c, Rect(884, 60, 31, 38), 17, GOLD, "→");
    label(c, Rect(491, 106, 222, 34), 17, GREY, "技能树");
    for (i, part) in PARTS.iter().enumerate() {
        center(
            c,
            Rect(721 + 42 * i as i32, 106, 42, 34),
            16,
            if i == s.part { LIME } else { GREY },
            part,
        )
    }
    center(c, Rect(1019, 106, 112, 34), 16, GREY, "穿戴中");
    center(c, Rect(1131, 106, 112, 34), 16, MINT, "试装后");
    line(c, 481, 140, 758);
    for (i, &t) in ids[..n]
        .iter()
        .skip(page * PER_PAGE)
        .take(PER_PAGE)
        .enumerate()
    {
        let y = 141 + 44 * i as i32;
        let before = rank(t, projected(&s.worn, t));
        let after = rank(t, projected(&trial, t));
        comparison_name(c, Rect(483, y, 234, 44), t, after > 0);
        for (j, &p) in trial.iter().enumerate() {
            let x = 721 + j as i32 * 42;
            let r = Rect(x, y, 42, 43);
            if j == s.part {
                c.fill(r, 0x394cae9d)
            }
            let level = rank(t, contribution(p, t));
            if level > 0 {
                center(
                    c,
                    r,
                    16,
                    if j == s.part { LIME } else { WHITE },
                    &benefit(level as u8),
                )
            }
        }
        comparison_levels(c, Rect(1019, y, 224, 44), t, before, after);
        line(c, 481, y + 43, 758)
    }
    if n == 0 {
        center(c, Rect(480, 237, 750, 44), 19, GREY, "无技能")
    }
    center(
        c,
        Rect(479, 454, 761, 35),
        16,
        GREY,
        if pages > 1 {
            "ZL / ZR 翻页    ·    每个蓝格代表 1 级"
        } else {
            "每个蓝格代表 1 级    ·    实际发动受武器种类和同类技能限制"
        },
    )
}
pub fn smith(s: &Preview) -> Canvas {
    let mut c = Canvas::default();
    if s.compare {
        compare(&mut c, s)
    } else if s.confirm {
        card(&mut c, s.before, 53, s.page, s.subpage);
        card(&mut c, s.target, 283, s.page, s.subpage);
    } else {
        card(&mut c, s.target, 53, s.page, s.subpage)
    }
    summary(&mut c, s);
    c
}
