// Graded equipment artwork. Contours, facets and metal teeth are drawn
// separately so a small stone keeps its own silhouette in a large socket.
use crate::catalog::{cap, jewel};
use mhgu_ui::canvas::{Align, Canvas, Color, Rect};
pub const GOLD: u32 = 0xffe8cb8b;
pub const MINT: u32 = 0xff8eeace;
pub const WHITE: u32 = 0xfffaf6eb;
pub const GREY: u32 = 0xffc0b9a9;
pub const MUTED: u32 = 0xff978f7d;
pub const LIME: u32 = 0xfff3f799;
pub const SKY: u32 = 0xff95d6ec;
pub const RED: u32 = 0xffffa18b;
pub const VIOLET: u32 = 0xffc7a8f6;
pub const INK: u32 = 0xff100e0b;
pub const RARITY: [u32; 12] = [
    GREY, 0xffd1d1c8, 0xffedede7, 0xffb7d781, 0xff78cc93, 0xff77c1eb, 0xff999ef5, 0xffe2565d,
    0xfffe9a56, 0xffcf90de, 0xffefc964, 0xffb3dfe4,
];
const COLORS: [u32; 12] = [
    0xff86baff, 0xffcf89f4, 0xff74dbc6, 0xff74d2ef, 0xffe4757b, 0xffa3cf69, 0xffe4ab55, 0xffb5a1ff,
    0xffed8262, 0xffe6d383, 0xffdc90b5, 0xff7caaeb,
];
pub fn hue(t: u16) -> u32 {
    COLORS[((t as usize * 5) + t as usize / 12) % 12]
}
pub fn diamond(c: &mut Canvas, x: i32, y: i32, r: i32, col: Color) {
    let (x, y, r) = (x as f32, y as f32, r as f32);
    c.path(
        &[[x, y - r], [x + r, y], [x, y + r], [x - r, y]],
        col,
        0.,
        true,
    )
}
const CUT: [&[(i32, i32)]; 4] = [
    &[(0, -15), (11, -7), (8, 4), (0, 14), (-8, 4), (-11, -7)],
    &[
        (-8, -15),
        (8, -15),
        (17, -5),
        (9, 7),
        (0, 15),
        (-9, 7),
        (-17, -5),
    ],
    &[
        (-13, -15),
        (13, -15),
        (22, -5),
        (13, 9),
        (5, 15),
        (-5, 15),
        (-13, 9),
        (-22, -5),
    ],
    &[
        (-16, -15),
        (16, -15),
        (25, -7),
        (22, 3),
        (10, 15),
        (-10, 15),
        (-22, 3),
        (-25, -7),
    ],
];
fn outline(c: &mut Canvas, x: f32, y: f32, g: u8, s: f32, col: u32) {
    let mut a = [[0.; 2]; 8];
    let shape = CUT[g as usize - 1];
    for (i, &(dx, dy)) in shape.iter().enumerate() {
        a[i] = [x + dx as f32 * s, y + dy as f32 * s]
    }
    c.path(&a[..shape.len()], col, 0., true);
}
fn stone(c: &mut Canvas, x: f32, y: f32, g: u8, s: f32, col: u32) {
    let w = [0., 11., 17., 22., 25.][g as usize];
    outline(c, x, y, g, s * 1.1, 0xff0f0b11);
    outline(c, x, y, g, s, col);
    let xy = |a: f32, b: f32| -> [f32; 2] { [x + w * a * s, y + b * s] };
    c.path(
        &[xy(-0.89, -6.), xy(0., -14.), xy(-0.57, -5.), xy(0., 12.)],
        0x62ffffff,
        0.,
        true,
    );
    c.path(
        &[xy(-0.55, -4.5), xy(0.52, -4.5), xy(0., 5.)],
        0x78dfffff,
        0.,
        true,
    );
    c.path(
        &[xy(0.57, -5.), xy(0.98, -5.), xy(0.42, 7.), xy(0., 13.)],
        0x8a100b2a,
        0.,
        true,
    );
    c.path(
        &[xy(0., -14.), xy(0.78, -7.), xy(0.36, -7.)],
        0x63151033,
        0.,
        true,
    );
    c.path(
        &[xy(-0.8, -6.), xy(-0.08, -13.), xy(-0.3, -6.)],
        0xf0ffffff,
        0.,
        true,
    );
}
pub fn socket(c: &mut Canvas, x: i32, y: i32, size: i32, grade: u8, n: u16, sel: bool) {
    if grade == 0 || grade > 4 {
        c.fill(Rect(x - 6, y - 1, 12, 2), MUTED);
        return;
    }
    let (px, py, s) = (x as f32, y as f32 - 3., size as f32 / 64.);
    let mark = if sel { 0xffffeb91 } else { 0xffc4bcaa };
    if sel {
        c.fill(
            Rect(x - size / 2, y - size / 2 + 3, size, size - 6),
            0x685e5e23,
        );
        c.border(
            Rect(x - size / 2, y - size / 2 + 3, size, size - 6),
            0xcce3d982,
            1.3,
        )
    }
    outline(c, px, py, grade, s * 1.32, 0xff0a0908);
    outline(c, px, py, grade, s * 1.19, mark);
    outline(c, px, py + 1., grade, s * 1.08, 0xff59584e);
    outline(c, px, py + 0.6, grade, s * 0.92, 0xff11100e);
    outline(c, px, py + 1., grade, s * 0.78, 0xff27231a);
    let j = jewel(n);
    if let Some(j) = j {
        stone(c, px, py, j.grade, s * 0.76, hue(j.tree))
    }
    let pitch = [0., 0., 19., 14., 12.][grade as usize];
    for k in 0..grade {
        let tx = px + (k as f32 - (grade - 1) as f32 * 0.5) * pitch * s;
        let ty = py + 13. * s;
        let shade = if let Some(j) = j.filter(|j| k < j.grade) {
            hue(j.tree)
        } else {
            0xff1a170e
        };
        c.path(
            &[
                [tx, ty],
                [tx + 6. * s, ty + 11. * s],
                [tx - 6. * s, ty + 11. * s],
            ],
            mark,
            0.,
            true,
        );
        c.path(
            &[
                [tx, ty + 2. * s],
                [tx + 4. * s, ty + 10. * s],
                [tx - 4. * s, ty + 10. * s],
            ],
            shade,
            0.,
            true,
        )
    }
}
pub fn gem(c: &mut Canvas, x: i32, y: i32, size: i32, n: u16) {
    let Some(j) = jewel(n) else { return };
    let g = j.grade;
    let s = size as f32 / 64.;
    let col = hue(j.tree);
    stone(c, x as f32, y as f32 - 3., g, s, col);
    for k in 0..g {
        let dx = (k as f32 - (g - 1) as f32 * 0.5) * 10. * s + x as f32;
        let cy = y as f32 + 13. * s;
        c.path(
            &[
                [dx, cy],
                [dx + 4. * s, cy + 6. * s],
                [dx - 4. * s, cy + 6. * s],
            ],
            col,
            0.,
            true,
        )
    }
}
pub fn meter(c: &mut Canvas, x: i32, y: i32, n: usize, old: usize, max: usize) {
    if n > 0 {
        segments(c, x, y, 14, n, old, max.min(7));
    }
}
// Leave an absent skill's entire column blank, including its bar. Each
// nonempty side shows the capped rank and one blue cell per level.
pub fn comparison_levels(
    c: &mut Canvas,
    Rect(x, y, w, h): Rect,
    t: u16,
    before: usize,
    after: usize,
) {
    let max = cap(t) as usize;
    let (before, after) = (before.min(max), after.min(max));
    let col = if after > before {
        MINT
    } else if after < before {
        RED
    } else {
        WHITE
    };
    let width = w / 2;
    for (left, n, color) in [(x, before, GREY), (x + width, after, col)] {
        if n == 0 {
            continue;
        }
        c.label(
            Rect(left, y, width, 24),
            17,
            color,
            Align::Center,
            &alloc::format!("Lv.{n}"),
        );
        level_bar(c, Rect(left + 3, y + 23, width - 6, h - 26), n, max);
    }
}
pub fn level_bar(c: &mut Canvas, Rect(x, y, w, h): Rect, level: usize, max: usize) {
    if level == 0 || max == 0 {
        return;
    }
    let pitch = (w / max as i32).min(14);
    let left = x + (w - pitch * max as i32 + 2) / 2;
    segments(c, left, y + (h - 11) / 2, pitch, level, level, max);
}
fn segments(c: &mut Canvas, x: i32, y: i32, pitch: i32, n: usize, old: usize, max: usize) {
    for k in 0..max {
        let l = x + k as i32 * pitch;
        let color = if k >= n && k < old {
            RED
        } else if k < n && k >= old {
            MINT
        } else if k < n {
            0xff7abdef
        } else {
            0xff363530
        };
        c.fill(Rect(l, y, pitch - 2, 11), 0xff070807);
        c.fill(Rect(l + 1, y + 1, pitch - 4, 9), color);
        c.fill(
            Rect(l + 1, y + 1, pitch - 4, 2),
            if k < n { 0xbcefffff } else { 0x44555145 },
        );
    }
}
// Original, resolution-independent silhouettes for each hunter equipment slot.
pub fn equipment(c: &mut Canvas, x: i32, y: i32, part: usize, tint: u32) {
    let draw = |c: &mut Canvas, p: &[(i32, i32)], col: u32| {
        let mut points = [[0.; 2]; 10];
        for (k, &(a, b)) in p.iter().enumerate() {
            points[k] = [(x + a) as f32, (y + b) as f32]
        }
        c.path(&points[..p.len()], col, 0., true)
    };
    match part {
        0 => {
            draw(c, &[(-7, 6), (5, -11), (13, -14), (10, -6), (-4, 9)], tint);
            draw(c, &[(-12, 1), (-10, -1), (1, 10), (-2, 12)], GOLD);
            draw(c, &[(-9, 6), (-6, 9), (-12, 15), (-15, 12)], tint)
        }
        1 => {
            draw(
                c,
                &[
                    (-13, 3),
                    (-12, -8),
                    (-5, -13),
                    (5, -13),
                    (12, -8),
                    (13, 3),
                    (0, 6),
                ],
                tint,
            );
            draw(c, &[(-12, 0), (12, 0), (9, 4), (-8, 4)], INK);
            for k in [-1, 1] {
                draw(
                    c,
                    &[(k * 12, 1), (k * 4, 5), (k * 8, 12), (k * 13, 8)],
                    tint,
                )
            }
        }
        2 => {
            for k in [-1, 1] {
                draw(
                    c,
                    &[
                        (0, -6),
                        (k * 8, -11),
                        (k * 14, -5),
                        (k * 9, 1),
                        (k * 8, 12),
                        (0, 9),
                    ],
                    tint,
                )
            }
            draw(c, &[(-8, -4), (0, 1), (8, -4), (0, 6)], 0xa5282114)
        }
        3 => {
            draw(c, &[(-14, -9), (-8, -13), (8, -8), (5, 0), (-9, 2)], tint);
            draw(c, &[(-8, 4), (6, 1), (13, 8), (6, 14), (-5, 11)], tint)
        }
        4 => {
            c.fill(Rect(x - 11, y - 10, 22, 6), tint);
            for k in [-1, 1] {
                draw(c, &[(k * 10, -2), (k * 14, 8), (k * 4, 11), (k, -2)], tint)
            }
            diamond(c, x, y - 6, 4, GOLD)
        }
        5 => {
            for k in [-1, 1] {
                draw(
                    c,
                    &[
                        (k, -12),
                        (k * 10, -12),
                        (k * 8, 5),
                        (k * 14, 11),
                        (k * 2, 11),
                    ],
                    tint,
                );
                c.fill(Rect(x + k * 5 - 3, y - 8, 7, 2), 0x8a251e17)
            }
        }
        _ => {
            c.border(Rect(x - 4, y - 13, 8, 8), GOLD, 2.);
            diamond(c, x, y + 2, 11, tint);
            diamond(c, x, y + 2, 7, INK);
            diamond(c, x, y + 2, 4, tint)
        }
    }
}
pub fn badge(c: &mut Canvas, x: i32, y: i32, t: u16, on: bool) {
    let col = if on { hue(t) } else { MUTED };
    diamond(c, x, y, 14, INK);
    diamond(c, x, y, 12, col);
    diamond(c, x, y, 9, 0xff312b21);
    match t % 4 {
        0 => {
            diamond(c, x, y, 6, col);
            diamond(c, x, y, 3, WHITE)
        }
        1 => {
            for i in [-3, 3] {
                c.fill(Rect(x + i - 1, y - 4, 3, 9), col)
            }
        }
        2 => {
            c.fill(Rect(x - 1, y - 6, 3, 12), col);
            c.fill(Rect(x - 5, y - 2, 11, 3), col)
        }
        _ => {
            for k in [-1, 1] {
                diamond(c, x + k * 3, y, 3, col)
            }
            diamond(c, x, y - 4, 2, WHITE)
        }
    }
}
