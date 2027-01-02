//! Observe the existing box after it handles native keys. No second
//! inventory, cursor or equipment-change transaction lives here.
use crate::{
    abi::*,
    bank::*,
    equipment::{self, Piece},
};
use core::ptr::addr_of_mut;

#[derive(Clone, Copy, PartialEq, Eq)]
struct State {
    owner: u32,
    kind: u32,
    slot: usize,
    page: u16,
    cursor: usize,
    sort: u32,
    active: [usize; 7],
    details: u8,
    skill: bool,
    subpage: u16,
}
#[derive(Clone, Copy)]
pub struct Picker {
    pub new: Piece,
    pub current: [Piece; 7],
    pub part: usize,
    pub entries: [Mount; 9],
    pub cursor: usize,
    pub list: bool,
    pub details: u8,
    pub skill: bool,
    pub subpage: u16,
    last: Option<State>,
    hold: u8,
}
impl Picker {
    const EMPTY: Self = Self {
        new: Piece::EMPTY,
        current: [Piece::EMPTY; 7],
        part: 6,
        entries: [Mount::EMPTY; 9],
        cursor: 0,
        list: false,
        details: 0,
        skill: false,
        subpage: 0,
        last: None,
        hold: 0,
    };
}
static mut PICKER: Picker = Picker::EMPTY;
fn store() -> &'static mut Picker {
    unsafe { &mut *addr_of_mut!(PICKER) }
}
pub fn reset() {
    *store() = Picker::EMPTY
}
pub fn tick() {
    let p = store();
    p.hold = p.hold.saturating_sub(1);
    if p.hold == 0 {
        p.last = None
    }
}
pub fn current() -> Option<&'static Picker> {
    let p = store();
    (p.hold != 0 && p.last.is_some() && bank().ready()).then_some(p)
}
pub fn observe(o: u32) {
    if !valid(o)
        || !bank().ready()
        || bank().vanilla
        || word(o + 0x3c) != 0
        || word(o + 0x40) != 3
        || word(o + 0x58) != 2
        || word(o + 0x74) != 5
        || word(o + 0x88) > 1
        || crate::opened()
    {
        return reset();
    }
    let kind = word(o + 0x84);
    if !matches!(kind, 0 | 1 | 3 | 4 | 5) {
        return reset();
    }
    let list = matches!(kind, 1 | 3);
    let idx = word(o + 0x338) as usize;
    let cur = byte(o + 0x259) as usize;
    let previous = store().last;
    let skill = byte(o + 0x340) == 1;
    let mut offset = previous
        .filter(|p| p.skill && skill && p.owner == o && p.slot == idx)
        .map_or(0, |p| p.subpage);
    if skill {
        let k = screen_key();
        if k & ZR != 0 {
            offset = offset.wrapping_add(1)
        }
        if k & ZL != 0 {
            offset = offset.wrapping_sub(1)
        }
    }
    let info = State {
        owner: o,
        kind,
        slot: idx,
        page: short(o + 0x25c),
        cursor: cur,
        sort: word(o + 0x4c0),
        active: equipment::worn_indices(),
        details: byte(o + 0x1a5),
        skill: byte(o + 0x340) == 1,
        subpage: offset,
    };
    let old = store().last;
    if old == Some(info) {
        store().hold = 5;
        return;
    }
    let mut p = Picker {
        list,
        cursor: cur,
        skill: info.skill,
        details: info.details,
        subpage: info.subpage,
        last: Some(info),
        hold: 5,
        ..Picker::EMPTY
    };
    if list {
        for j in 0..9 {
            let i = word(o + 0x4cc + 24 * j as u32) as usize;
            if i < CAP {
                let m = equipment::preview(i).m;
                if m.key.kind == 6 {
                    p.entries[j] = m
                }
            }
        }
    }
    let id = if list && cur < 9 {
        word(o + 0x4cc + 24 * cur as u32) as usize
    } else {
        idx
    };
    p.new = equipment::preview(id);
    p.part = if list {
        6
    } else {
        match p.new.m.key.kind {
            1..=6 => p.new.m.key.kind as usize,
            7..=31 => 0,
            _ => VOID,
        }
    };
    if p.part == VOID && !list {
        return reset();
    }
    if kind == 3 && p.new.m.key.kind != 6 {
        return reset();
    }
    p.current = if old.is_some_and(|prev| prev.active == info.active) {
        store().current
    } else {
        info.active.map(equipment::preview)
    };
    *store() = p;
}
