use super::*;
use crate::sigil::{self, Sigil};
fn crest(c: &mut Canvas, x: i32, y: i32, s: i32, p: Sigil) {
    let color = if p.kind() != "通用" {
        VIOLET
    } else if p.cost() > 1000 {
        SKY
    } else {
        GOLD
    };
    for (a, b) in [(-1, -1), (-1, 1), (1, -1), (1, 1)] {
        diamond(c, x + a * s / 2, y + b * s / 2, s / 2, color);
        diamond(c, x + a * s / 2, y + b * s / 2, s / 4, INK);
    }
    diamond(c, x, y, s * 3 / 4, INK);
    diamond(c, x, y, s / 2, color);
    diamond(c, x, y, s / 5, WHITE)
}
pub fn sale(c: &mut Canvas, u: &State) {
    let held = sigil::money();
    for (i, name) in sigil::FILTERS.iter().enumerate() {
        let r = Rect(397 + i as i32 * 151, 9, 145, 45);
        if i == u.filter {
            c.gradient(r, 0x09676a28, 0x55626621);
            c.fill(Rect(r.0 + 5, 55, 135, 2), LIME)
        }
        center(c, r, 19, if i == u.filter { LIME } else { GREY }, name);
        button(c, r, ACTION_FILTER + i as u32);
    }
    right(
        c,
        Rect(880, 10, 357, 42),
        21,
        GOLD,
        &format!("所持金    {held} z"),
    );
    heading(
        c,
        Rect(24, 75, 668, 573),
        "纹章箱",
        &format!("{} / 96 枚", sigil::count()),
    );
    label(c, Rect(53, 128, 225, 35), 16, GREY, "纹章名称");
    label(c, Rect(296, 128, 240, 35), 16, GREY, "实际效果");
    right(c, Rect(554, 128, 111, 35), 16, GREY, "卖价");
    let base = u.cursor / PAGE * PAGE;
    for (k, &id) in u.rows[..u.len].iter().skip(base).take(PAGE).enumerate() {
        let Some(p) = sigil::get(id) else { continue };
        let y = 166 + k as i32 * 47;
        let r = Rect(33, y, 649, 45);
        let sel = base + k == u.cursor;
        if sel {
            focus(c, r)
        } else {
            line(c, 47, y + 45, 620)
        }
        crest(c, 63, y + 22, 13, p);
        label(
            c,
            Rect(88, y, 196, 45),
            18,
            if sel { LIME } else { WHITE },
            p.title(),
        );
        label(
            c,
            Rect(296, y, 247, 45),
            17,
            if sel { WHITE } else { GREY },
            p.effect().text(),
        );
        if p.bound() {
            tag(c, Rect(580, y + 9, 83, 27), "已装备", SKY)
        } else {
            right(
                c,
                Rect(546, y, 119, 45),
                18,
                GOLD,
                &format!("{} z", p.price()),
            )
        }
        button(c, r, ACTION_ROW + k as u32)
    }
    center(
        c,
        Rect(122, 594, 470, 42),
        17,
        GOLD,
        &format!(
            "第 {} / {} 页      共 {} 枚",
            u.cursor / PAGE + 1,
            u.len.div_ceil(PAGE).max(1),
            u.len
        ),
    );
    for (x, s, key) in [(41, "◀", LEFT), (586, "▶", RIGHT)] {
        let r = Rect(x, 591, 86, 48);
        center(c, r, 18, SKY, s);
        button(c, r, key)
    }
    heading(c, Rect(704, 75, 552, 573), "出售详情", "单枚结算");
    let Some(p) = sigil::get(u.entry()) else {
        center(
            c,
            Rect(52, 304, 610, 50),
            22,
            GREY,
            if sigil::count() == 0 {
                "纹章箱为空"
            } else {
                "此分类没有纹章"
            },
        );
        center(
            c,
            Rect(724, 304, 510, 44),
            19,
            GREY,
            "在加工店的「纹章制作」中制作纹章",
        );
        center(
            c,
            Rect(724, 352, 510, 44),
            17,
            MUTED,
            "已装备的纹章需要先卸下才能出售",
        );
        return;
    };
    crest(c, 775, 190, 32, p);
    label(c, Rect(832, 147, 396, 46), 25, WHITE, p.title());
    label(
        c,
        Rect(832, 194, 396, 32),
        17,
        GREY,
        &format!("纹章箱  {:02}    ·    {}", p.index, p.kind()),
    );
    line(c, 738, 249, 481);
    label(c, Rect(741, 258, 440, 40), 18, GOLD, "纹章效果");
    para(c, Rect(741, 306, 474, 65), 22, MINT, p.effect().text());
    let mut row = |y, key: &str, value: &str, color| {
        label(c, Rect(741, y, 168, 41), 18, GREY, key);
        right(c, Rect(906, y, 305, 41), 20, color, value)
    };
    if p.bound() {
        let (kind, id) = p.binding();
        row(384, "装备武器", &format!("{kind}  #{id}"), SKY);
        row(430, "状态", "已装备，无法出售", GREY);
        center(
            c,
            Rect(724, 522, 510, 46),
            18,
            GOLD,
            "请先在「纹章装备」中卸下",
        );
    } else {
        row(363, "卖价", &format!("+ {} z", p.price()), GOLD);
        row(
            410,
            "出售后所持金",
            &format!("{} z", held.saturating_add(p.price())),
            LIME,
        );
        let r = Rect(745, 492, 465, 59);
        c.gradient(r, 0xc2483d1b, 0xb13f361b);
        c.border(r, GOLD, 1.);
        center(c, r, 22, LIME, "A    出售这枚纹章");
        button(c, r, A);
        center(
            c,
            Rect(724, 567, 510, 42),
            16,
            GREY,
            "按制作费的 1/4 回收，不返还素材",
        );
    }
}
