//! Observe native smithy records after GU has handled each command.
//! Previews never reserve, remove or install a decoration. A completed
//! upgrade is recognized by reading the original equipment box slot.
use crate::{
    abi::*,
    bank::*,
    equipment::{self, Piece},
};
use core::ptr::addr_of_mut;

const PICK: u32 = 0x107;
const UPGRADE: u32 = 0x1907;
const COMPARE_UP: u32 = 0x11907;
const CONFIRM_UP: u32 = 0x51907;
const RESULT_UP: u32 = 0xa1907;
const PRODUCE: u32 = 3;
const COMPARE: u32 = 0xa03;
const CONFIRM: u32 = 0xe03;
const RESULT: u32 = 0x203;
// GU reaches this state only after entering the native fitting grid.
// Browsing the decoration submenu (2/0x102) and crafting leave the mode alone.
const NATIVE_FIT: u32 = 0x106;
#[derive(Clone, Copy, PartialEq, Eq)]
struct Selection {
    owner: u32,
    state: u32,
    row: u32,
    slot: usize,
    part: usize,
    worn: [usize; 7],
    page: u8,
    subpage: i16,
}
#[derive(Clone, Copy)]
pub struct Preview {
    pub target: Piece,
    pub before: Piece,
    pub worn: [Piece; 7],
    pub part: usize,
    pub page: u8,
    pub subpage: i16,
    pub compare: bool,
    pub confirm: bool,
    pub upgrade: bool,
    pub picking: bool,
    pub result: bool,
    selected: Option<Selection>,
    hold: u8,
}
impl Preview {
    const EMPTY: Self = Self {
        target: Piece::EMPTY,
        before: Piece::EMPTY,
        worn: [Piece::EMPTY; 7],
        part: 0,
        page: 0,
        subpage: 0,
        compare: false,
        confirm: false,
        upgrade: false,
        picking: false,
        result: false,
        selected: None,
        hold: 0,
    };
}
#[derive(Clone, Copy)]
struct Watching {
    owner: u32,
    index: usize,
    source: Piece,
    target: Piece,
}
static mut VIEW: Preview = Preview::EMPTY;
static mut TRACK: Option<Watching> = None;
fn view() -> &'static mut Preview {
    unsafe { &mut *addr_of_mut!(VIEW) }
}
fn watching() -> &'static mut Option<Watching> {
    unsafe { &mut *addr_of_mut!(TRACK) }
}
pub fn reset() {
    *watching() = None;
    *view() = Preview::EMPTY
}
pub fn tick() {
    let p = view();
    p.hold = p.hold.saturating_sub(1);
    if p.hold == 0 {
        p.selected = None
    }
}
pub fn current() -> Option<&'static Preview> {
    let p = view();
    (p.hold > 0 && p.selected.is_some() && bank().ready() && !bank().vanilla).then_some(p)
}

fn settle(o: u32) {
    let Some(w) = *watching() else { return };
    if w.owner != o {
        *watching() = None;
        return;
    }
    let rec = equipment::box_record(w.index);
    if !valid(rec) {
        return;
    }
    let raw = word(rec + 4);
    let k = w.target.m.key;
    let level = ((raw >> 5) & 31) as u8;
    if raw as u16 & 31 != k.kind as u16
        || (raw >> 16) as u16 != k.id
        || level != w.target.level
        || (w.source.level == level && w.source.m.key == k)
    {
        return;
    }
    if equipment::key_at(w.index) != k {
        return;
    }
    before_rebuild(w.index, k, level);
}

// GU rebuilds the wearer during its confirmation animation, sometimes
// before the smith controller is observed again. In native mode only read
// the physical box slot. Never write a projected skill table in that mode.
pub fn native_rebuild() {
    if let Some(w) = *watching() {
        settle(w.owner);
    }
}

// GU can rebuild an equipped item before returning from its smith controller.
// Only migrate once the target actually occupies the observed physical slot.
pub fn before_rebuild(index: usize, key: Key, level: u8) {
    let Some(w) = *watching() else { return };
    if index != w.index
        || key != w.target.m.key
        || level != w.target.level
        || (w.source.level == level && w.source.m.key == key)
    {
        return;
    }
    *watching() = None;
    if !bank().upgrade(index, w.source.m, key) {
        equipment::reconcile(index);
    } else if w.source.m.key != key {
        log("Equipment: branch retained slots, skills and decorations");
    }
    view().selected = None;
    if !bank().vanilla {
        equipment::queue_refresh();
    }
}
pub fn observe(o: u32) {
    if !valid(o) || !bank().ready() || crate::opened() {
        return reset();
    }
    settle(o);
    if byte(o + 0x38) != 3 {
        view().selected = None;
        return;
    }
    let state = word(o + 4);
    if state == NATIVE_FIT {
        reset();
        equipment::set_mode(true);
        return;
    }
    // In native mode watch only changes to box identity. Never draw a
    // graded overlay, but preserve the inactive graded set on a branch.
    let picking = state == PICK;
    let upgrade = matches!(state, UPGRADE | COMPARE_UP | CONFIRM_UP | RESULT_UP);
    let result = matches!(state, RESULT | RESULT_UP);
    if bank().vanilla && !picking && !upgrade {
        // A transient animation/material state can occur between confirm
        // and the committed box change. Keep watching until a new selection.
        view().selected = None;
        return;
    }
    if !matches!(
        state,
        PICK | UPGRADE | COMPARE_UP | CONFIRM_UP | RESULT_UP | PRODUCE | COMPARE | CONFIRM | RESULT
    ) {
        view().selected = None;
        return;
    }
    let prev = view().selected.filter(|p| p.owner == o);
    let compare = matches!(state, COMPARE | COMPARE_UP);
    let confirm = matches!(state, CONFIRM | CONFIRM_UP);
    let slot = if picking || upgrade {
        let page = short(o + 0x20c0) as usize;
        let row = byte(o + 0x20bd) as usize;
        let col = byte(o + 0x20bc) as usize;
        if page >= 20 || row >= 10 || col >= 10 {
            view().selected = None;
            return;
        }
        page * 100 + row * 10 + col
    } else {
        VOID
    };
    let kind = if picking {
        byte(equipment::box_record(slot) + 4) as u16 & 31
    } else {
        short(o + 0x5c)
    };
    let part = match kind {
        1..=5 => kind as usize,
        7..=31 => 0,
        _ => {
            view().selected = None;
            return;
        }
    };
    let record = o + 0x2108 + 44 * part as u32;
    let row = word(if picking {
        equipment::box_record(slot) + 4
    } else {
        record + 4
    });
    if (row & 31) != kind as u32 || row >> 16 == 0 {
        view().selected = None;
        return;
    }
    let mut subpage = prev
        .filter(|p| p.row == row && p.state == state)
        .map_or(0, |p| p.subpage);
    if compare || byte(o + 0x1f95) >= 2 {
        let keys = screen_key();
        if keys & ZL != 0 {
            subpage = subpage.wrapping_sub(1)
        }
        if keys & ZR != 0 {
            subpage = subpage.wrapping_add(1)
        }
    }
    let sel = Selection {
        owner: o,
        state,
        row,
        slot,
        part,
        worn: equipment::worn_indices(),
        page: byte(o + 0x1f95),
        subpage,
    };
    if Some(sel) == prev {
        view().hold = 5;
        return;
    }
    let worn = if prev.is_some_and(|s| s.worn == sel.worn) {
        view().worn
    } else {
        sel.worn.map(equipment::preview)
    };
    let before = if upgrade && slot < CAP {
        equipment::preview(slot)
    } else {
        worn[part]
    };
    let target = if picking || state == RESULT_UP {
        equipment::preview(slot)
    } else {
        equipment::trial(record, upgrade.then_some(before))
    };
    if target.m.key.id == 0 {
        view().selected = None;
        return;
    }
    if upgrade && !result && slot < CAP && before.m.key.kind == target.m.key.kind {
        *watching() = Some(Watching {
            owner: o,
            index: slot,
            source: before,
            target,
        });
    } else {
        *watching() = None
    }
    *view() = Preview {
        target,
        before,
        worn,
        part,
        page: sel.page,
        subpage,
        compare,
        confirm,
        upgrade,
        picking,
        result,
        selected: Some(sel),
        hold: 5,
    };
}
