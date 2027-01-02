//! Quest and appraisal handling. Add a second, independently selectable
//! record only after GU has revealed the original reward. Never resize the
//! list, move a reward, or touch its normal equipment/decorations.
use crate::{abi::*, bank::*, delivery, talisman};
use core::ptr::addr_of_mut;

const ROW: u32 = 52;
const LIMIT: usize = 150;
#[derive(Clone, Copy)]
pub struct Preview {
    pub mount: Mount,
    pub pos: usize,
    pub meld: bool,
}
#[derive(Clone, Copy)]
pub struct Batch {
    owner: u32,
    rows: u32,
    slot: u32,
    count: usize,
    pub items: [Mount; LIMIT],
    pub selected: Option<Preview>,
    pub page: usize,
    pub hold: u8,
    pub active: bool,
}
impl Batch {
    const EMPTY: Self = Self {
        owner: 0,
        rows: 0,
        slot: u32::MAX,
        count: 0,
        items: [Mount::EMPTY; LIMIT],
        selected: None,
        page: 0,
        hold: 0,
        active: false,
    };
    fn add(&mut self, visible: usize) {
        let mut free = [0; LIMIT];
        let mut n = 0;
        let mut row = [0; 52];
        // Snapshot the native rows before touching any of the empty cells.
        for i in 0..self.count {
            let ptr = self.rows + ROW * i as u32;
            if !read(ptr, &mut row) {
                return;
            }
            match u32at(&row, 0) {
                0 if i < visible && n < free.len() && u32at(&row, 48) == 0 => {
                    free[n] = i;
                    n += 1;
                }
                2 => {
                    let k = Key::new(&row[8..]);
                    if k.kind == 6 && talisman::family(k.id).is_some() {
                        self.items[i] = talisman::original(k);
                    }
                }
                _ => {}
            }
        }
        let mut added = 0;
        let mut pending = 0;
        let serial = bank().next_serial();
        for i in 0..self.count {
            let old = self.items[i];
            if !old.original() {
                continue;
            }
            let m = delivery::copy_for(old.key, i as u32, serial);
            if !m.graded() {
                continue;
            }
            let src = self.rows + ROW * i as u32;
            if added < n {
                let j = free[added];
                let dst = self.rows + ROW * j as u32;
                let mut copy = [0; 52];
                put32(&mut copy, 2);
                copy[8..].copy_from_slice(&delivery::clean(m.key));
                put32(&mut copy[8..], word(src + 8));
                if word(dst) == 0 && write(dst, &copy) {
                    self.items[j] = m;
                    added += 1;
                    continue;
                }
            }
            // A saturated reward grid must not replace a native item.
            if bank().enqueue(m) {
                pending += 1
            }
        }
        if pending > 0 {
            bank().advance();
            notice("鉴定箱空格不足，多出的新版护石已暂存，回村后可领取")
        }
        if added != 0 {
            log("Graded: independent original and new quest rewards")
        }
    }
    fn index(&self, source: u32) -> Option<usize> {
        let rel = source.checked_sub(self.rows.checked_add(8)?)?;
        let i = (rel / ROW) as usize;
        (rel % ROW == 0 && i < self.count).then_some(i)
    }
}
static mut BATCH: Batch = Batch::EMPTY;
fn batch() -> &'static mut Batch {
    unsafe { &mut *addr_of_mut!(BATCH) }
}
pub fn reset() {
    *batch() = Batch::EMPTY
}
pub fn tick() {
    let b = batch();
    b.hold = b.hold.saturating_sub(1)
}
pub fn current() -> Option<&'static Batch> {
    let b = batch();
    (bank().ready() && b.hold > 0 && b.active && b.slot == bank().slot).then_some(b)
}
pub fn accepted(source: u32, key: Key) -> Option<Mount> {
    let b = batch();
    if b.slot != bank().slot || b.hold == 0 {
        return None;
    }
    let i = b.index(source)?;
    let m = b.items[i];
    if m.key != key {
        return None;
    }
    b.items[i] = Mount::EMPTY;
    m.graded().then_some(m)
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_appraisal_screen(c: i32) {
    let o = rm_call_arg(c, 0);
    if !bank().ready() || !valid(o) || word(o + 0x3c) != 6 {
        return reset();
    }
    let stage = word(o + 0x44);
    if !(3..=6).contains(&stage) {
        return reset();
    }
    let ptr = word(o + 0x7c);
    let count = word(o + 0x80) as usize;
    if !valid(ptr) || !(1..=LIMIT).contains(&count) {
        return reset();
    }
    let slot = bank().slot;
    let b = batch();
    let cur = bytes::<8>(o + 0xd8);
    if (b.owner, b.rows, b.slot) != (o, ptr, slot) {
        *b = Batch {
            owner: o,
            rows: ptr,
            count,
            slot,
            ..Batch::EMPTY
        };
        if stage == 3 {
            let cells = (cur[2] as usize * cur[3] as usize).min(100);
            let visible = if cur[6] >= 2 { count } else { cells.min(count) };
            b.add(visible);
        }
    }
    b.hold = 6;
    b.active = (3..=5).contains(&stage);
    b.page = u16at(&cur, 4) as usize;
    b.selected = None;
    let x = cur[0] as usize;
    let y = cur[1] as usize;
    let w = cur[2] as usize;
    let h = cur[3] as usize;
    if stage == 5 && x < w && y < h && w <= 10 && h <= 10 {
        let i = (b.page * h + y) * w + x;
        if i < count && b.items[i].key.kind == 6 {
            let row = ptr + ROW * i as u32;
            if word(row) == 2 && Key::new(&bytes::<24>(row + 8)) == b.items[i].key {
                b.selected = Some(Preview {
                    mount: b.items[i],
                    pos: i,
                    meld: false,
                })
            } else {
                b.items[i] = Mount::EMPTY
            }
        }
    }
}
