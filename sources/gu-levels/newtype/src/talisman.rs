//! GU 1.4.0 native records keep their own representation. The graded layer
//! uses a finite set of levels, admissible trees and socket layouts.
use crate::{
    bank::{Key, Mount, Trait},
    catalog::{cap, equivalent},
};

include!(concat!(env!("OUT_DIR"), "/charm_rules.rs"));
pub const MIGRATED: u8 = 0x80;
pub const NAMES: [&str; 11] = [
    "护石",
    "士兵护石",
    "斗士护石",
    "骑士护石",
    "城塞护石",
    "女王护石",
    "王之护石",
    "龙之护石",
    "英雄护石",
    "传说护石",
    "天之护石",
];
pub const FAMILY: [&str; 4] = ["谜之", "发光", "陈旧", "风化"];
pub fn family(id: u16) -> Option<usize> {
    match id {
        1..=2 => Some(0),
        3..=4 => Some(1),
        5..=7 => Some(2),
        8..=10 => Some(3),
        _ => None,
    }
}
pub fn name(key: Key) -> &'static str {
    NAMES.get(key.id as usize).copied().unwrap_or(NAMES[0])
}
pub fn origin(id: u16) -> u16 {
    353 + family(id).unwrap_or(0) as u16
}
// The column is drawn with GU's 0/1/2/3-slot probability at the rolled
// skill strength. Each column is a legal *three socket* graded layout.
const LAYOUT: [[[u8; 3]; 4]; 10] = [
    [[1, 1, 1], [2, 1, 1], [2, 1, 1], [2, 1, 1]],
    [[2, 1, 1], [2, 2, 1], [2, 2, 1], [2, 2, 1]],
    [[2, 1, 1], [2, 2, 1], [3, 1, 1], [3, 1, 1]],
    [[2, 2, 1], [3, 1, 1], [3, 2, 1], [3, 2, 1]],
    [[2, 2, 1], [3, 1, 1], [3, 2, 1], [3, 2, 2]],
    [[3, 1, 1], [3, 2, 1], [3, 2, 2], [3, 3, 1]],
    [[3, 2, 1], [3, 2, 2], [3, 3, 2], [4, 2, 1]],
    [[3, 2, 1], [3, 2, 2], [4, 2, 1], [4, 3, 1]],
    [[3, 2, 2], [4, 2, 1], [4, 3, 1], [4, 3, 2]],
    [[4, 2, 1], [4, 3, 1], [4, 3, 2], [4, 4, 3]],
];
const MAX_LEVEL: [[u8; 2]; 10] = [
    [1, 0],
    [2, 0],
    [1, 1],
    [2, 1],
    [2, 1],
    [2, 2],
    [2, 2],
    [2, 2],
    [3, 2],
    [4, 3],
];

fn draw(x: &mut u32, n: usize) -> usize {
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    (*x as usize) % n
}
fn seed(key: Key, index: u32, slot: u32, seq: u32) -> u32 {
    (key.roll.rotate_left(7)
        ^ (key.id as u32 * 65537)
        ^ (key.holes as u32 * 1219)
        ^ index.wrapping_mul(0x85ebca6b)
        ^ seq.wrapping_mul(0xc2b2ae35)
        ^ slot.wrapping_mul(123457)
        ^ 0xa8d39ef1)
        .max(1)
}
pub fn carrier(key: Key, index: u32, slot: u32, seq: u32) -> Key {
    let Some(choices) = CARRIERS.get(key.id.wrapping_sub(1) as usize) else {
        return Key::EMPTY;
    };
    let mut x = seed(key, index, slot, seq);
    let pos = draw(&mut x, choices.len());
    let (roll, holes) = choices[if choices[pos] == (key.roll, key.holes) {
        (pos + 1) % choices.len()
    } else {
        pos
    }];
    Key {
        kind: 6,
        id: key.id,
        roll,
        holes,
    }
}
// Non-GU skills are explicit extensions to the high-rank templates. Native
// set multipliers, reserved IDs and the weapon-only secret trees are absent.
fn extensions(f: usize, pos: usize) -> &'static [(u16, u16, u8)] {
    match (f, pos) {
        (2, 0) => &[(224, 328, 2)],
        (2, 1) => &[(180, 202, 1), (206, 223, 1)],
        (3, 0) => &[(224, 328, 4), (206, 223, 2)],
        (3, 1) => &[(180, 202, 2), (206, 223, 2), (224, 328, 3)],
        _ => &[],
    }
}
fn limit(id: u16, f: usize, pos: usize, t: u16) -> u8 {
    let top = cap(t).min(MAX_LEVEL[id as usize - 1][pos]);
    if top == 0 || t == 0 {
        return 0;
    }
    if let Some((_, max)) = SKILLS[f * 2 + pos].iter().find(|(s, _)| *s == t) {
        return top.min(*max);
    }
    for &(lo, hi, max) in extensions(f, pos) {
        if (lo..=hi).contains(&t) {
            return top.min(max);
        }
    }
    0
}
fn clash(t: u16, other: u16) -> bool {
    other != 0
        && (t == other
            || [true, false]
                .into_iter()
                .any(|ranged| equivalent(t, ranged) == other || equivalent(other, ranged) == t))
}
fn pick(id: u16, f: usize, pos: usize, avoid: u16, x: &mut u32) -> Trait {
    let rows = SKILLS[f * 2 + pos];
    let extra = extensions(f, pos);
    let n = rows.len()
        + extra
            .iter()
            .map(|(lo, hi, _)| (*hi - *lo + 1) as usize)
            .sum::<usize>();
    if n == 0 {
        return Trait::default();
    }
    let first = draw(x, n);
    for off in 0..n {
        let i = (first + off) % n;
        let t = if i < rows.len() {
            rows[i].0
        } else {
            let mut j = (i - rows.len()) as u16;
            let mut sel = 0;
            for &(a, b, _) in extra {
                if j <= b - a {
                    sel = a + j;
                    break;
                }
                j -= b - a + 1;
            }
            sel
        };
        let max = limit(id, f, pos, t);
        if max > 0 && !clash(t, avoid) {
            return Trait {
                tree: t,
                level: 1 + draw(x, max as usize) as u8,
            };
        }
    }
    Trait::default()
}
fn weight_row(m: Mount, f: usize) -> usize {
    let mut v = 0;
    for (i, t) in m.charm.into_iter().enumerate() {
        if t.tree != 0 {
            v += 10 * t.level as usize / limit(m.key.id, f, i, t.tree).max(1) as usize;
        }
    }
    v.min(20)
}
pub fn legal(m: Mount) -> bool {
    let Some(f) = family(m.key.id) else {
        return false;
    };
    if m.key.kind != 6
        || m.template != 1 + f as u8
        || m.charm[0].tree == 0
        || clash(m.charm[0].tree, m.charm[1].tree)
    {
        return false;
    }
    for (i, t) in m.charm.into_iter().enumerate() {
        if (t.tree == 0) != (t.level == 0) || t.level > limit(m.key.id, f, i, t.tree) {
            return false;
        }
    }
    let weights = WEIGHTS[f][weight_row(m, f)];
    LAYOUT[m.key.id as usize - 1]
        .iter()
        .enumerate()
        .any(|(i, g)| *g == m.grades && weights[i] > 0)
}
pub fn generate(key: Key, index: u32, slot: u32, seq: u32) -> Mount {
    let Some(f) = family(key.id) else {
        return Mount::EMPTY;
    };
    let mut m = Mount {
        key,
        template: 1 + f as u8,
        ..Mount::EMPTY
    };
    let mut x = seed(key, index, slot, seq);
    m.charm[0] = pick(key.id, f, 0, 0, &mut x);
    if f != 0 && draw(&mut x, 100) >= [100, 35, 25, 15][f] {
        m.charm[1] = pick(key.id, f, 1, m.charm[0].tree, &mut x);
    }
    let mut roll = draw(&mut x, 100);
    for (i, w) in WEIGHTS[f][weight_row(m, f)].into_iter().enumerate() {
        if roll < w as usize {
            m.grades = LAYOUT[key.id as usize - 1][i];
            break;
        }
        roll -= w as usize;
    }
    if legal(m) { m } else { Mount::EMPTY }
}
// Convert only the innate positives on a worn original, once per piece.
// Its original storage, negative traits and regular jewels stay untouched.
pub fn original(key: Key) -> Mount {
    let mut m = Mount {
        key,
        ..Mount::EMPTY
    };
    let b = key.roll.to_le_bytes();
    for i in 0..2 {
        let t = b[i] as u16;
        let raw = b[i + 2] as i8;
        if t > 0 && t < 180 && raw > 0 && cap(t) > 0 {
            m.charm[i] = Trait {
                tree: t,
                level: (raw as u8).div_ceil(5).min(cap(t)),
            }
        }
    }
    m
}
