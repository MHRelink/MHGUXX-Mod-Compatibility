//! GU's native Melding Pot owns unlocks, materials, fees, selection, order
//! timers, rolls, confirmation, withdrawal and sales. We tag only shipments
//! placed with three graded source records. No existing order is converted.
use crate::{abi::*, appraisal::Preview, bank::*, equipment, talisman};
use core::ptr::addr_of_mut;

const ORDERS: usize = 10;
const RESULTS: usize = 70;
#[derive(Clone, Copy)]
pub struct Screen {
    pub owner: u32,
    pub state: u16,
    pub hold: u8,
    pub menu: u8,
    pub cursor: usize,
    pub selected: [Mount; 3],
    pub positions: [usize; 9],
    pub entries: [Mount; 9],
    pub flags: [u32; 9],
    pub focus: Option<Preview>,
    pub kinds: [u8; RESULTS],
    pub order: [u8; ORDERS],
    pub need: u8,
    pub error: u8,
    pub choice: u8,
    ptr: u32,
}
impl Screen {
    const EMPTY: Self = Self {
        owner: 0,
        state: 0,
        hold: 0,
        menu: 0,
        cursor: 0,
        selected: [Mount::EMPTY; 3],
        positions: [VOID; 9],
        entries: [Mount::EMPTY; 9],
        flags: [0; 9],
        focus: None,
        kinds: [0; RESULTS],
        order: [0; ORDERS],
        need: 0,
        error: 0,
        choice: 0,
        ptr: 0,
    };
}
static mut SCREEN: Screen = Screen::EMPTY;
fn state() -> &'static mut Screen {
    unsafe { &mut *addr_of_mut!(SCREEN) }
}
pub fn reset() {
    *state() = Screen::EMPTY
}
pub fn tick() {
    let s = state();
    s.hold = s.hold.saturating_sub(1);
    s.error = s.error.saturating_sub(1);
}
pub fn current() -> Option<&'static Screen> {
    let s = state();
    (bank().ready()
        && s.hold != 0
        && matches!(
            s.state,
            1 | 2 | 0x102 | 0x202 | 0x302 | 3 | 0x103 | 0x203 | 0x303 | 0x403
        ))
    .then_some(s)
}
fn order(i: usize) -> u32 {
    let mgr = global(0x18583a8);
    if !valid(mgr) || i >= ORDERS {
        0
    } else {
        mgr + 0x103c + i as u32 * 500
    }
}
// The controller shifts completed rows when 'Finish' is confirmed. Include
// GU's order seed, recipe and all three sources but never the days remaining
// or the partially collected results in an order identity.
fn stamp(i: usize) -> u32 {
    let p = order(i);
    if p == 0 {
        return 0;
    }
    let mut d = bytes::<136>(p);
    if d[0] > 5 {
        return 0;
    }
    d[1] = 0;
    for j in 0..3 {
        let idx = 4 + 44 * j;
        let k = Key::new(&d[idx..idx + 44]);
        if k.kind != 6 || talisman::family(k.id).is_none() {
            return 0;
        }
        d[idx..idx + 4].fill(0);
        d[idx + 40..idx + 44].fill(0);
    }
    unsafe { f238(d.as_ptr(), d.len()).max(1) }
}
fn queued() -> usize {
    let mgr = global(0x18583a8);
    if !valid(mgr) {
        return ORDERS;
    }
    (call(0x1963d0, mgr, 0, 0, 0) as usize).min(ORDERS)
}
fn row(idx: usize) -> Mount {
    if idx >= CAP {
        return Mount::EMPTY;
    }
    let k = equipment::key_at(idx);
    if k.kind != 6 || talisman::family(k.id).is_none() {
        return Mount::EMPTY;
    }
    let m = bank().mounts[idx];
    if m.graded() && m.key == k {
        m
    } else {
        talisman::original(k)
    }
}
fn picked(o: u32) -> [usize; 3] {
    let n = (word(o + 0x54) as usize).min(3);
    core::array::from_fn(|i| {
        if i < n {
            word(o + 0x48 + 4 * i as u32) as usize
        } else {
            VOID
        }
    })
}
fn kind(m: Mount) -> u8 {
    if m.graded() {
        2
    } else if m.original() {
        1
    } else {
        0
    }
}
fn sel(o: u32) -> usize {
    let c = bytes::<6>(o + 0x120);
    let [x, y, w, h] = [c[0] as usize, c[1] as usize, c[2] as usize, c[3] as usize];
    if x >= w || y >= h || w > 10 || h > 7 {
        return RESULTS;
    }
    (u16at(&c, 4) as usize * h + y) * w + x
}
fn source(o: u32, i: usize) -> u32 {
    o + 0x450 + 60 * i as u32
}
fn result(o: u32, i: usize) -> Option<Preview> {
    if i >= RESULTS {
        return None;
    }
    let src = source(o, i);
    if word(src - 8) != 2 {
        return None;
    }
    let k = Key::new(&bytes::<24>(src));
    let job = word(src - 16) as usize;
    let index = word(src - 12);
    if k.kind != 6 || job >= ORDERS || index >= 7 {
        return None;
    }
    let id = bank().orders[job];
    let m = if id != 0 && id == stamp(job) {
        talisman::generate(k, index, bank().slot, id)
    } else {
        talisman::original(k)
    };
    Some(Preview {
        mount: m,
        pos: i,
        meld: true,
    })
}
pub fn accepted(src: u32, k: Key) -> Option<Mount> {
    let s = current()?;
    if s.state != 0x403 || s.ptr != src {
        return None;
    }
    s.focus
        .filter(|p| p.mount.graded() && p.mount.key == k)
        .map(|p| p.mount)
}
fn capture(o: u32, st: u16) {
    let s = state();
    let previous = s.state;
    let prior_cursor = s.cursor;
    s.owner = o;
    s.state = st;
    s.hold = 5;
    s.cursor = byte(o + 0xd1) as usize;
    s.menu = byte(o + 0x3a);
    s.ptr = 0;
    s.focus = None;
    match st {
        1 | 2 | 0x302 => {
            if st != previous || st == 0x302 {
                for i in 0..ORDERS {
                    let id = bank().orders[i];
                    s.order[i] = if byte(order(i)) > 5 {
                        0
                    } else if id != 0 && id == stamp(i) {
                        2
                    } else {
                        1
                    };
                }
            }
            if st != 0x302 {
                s.choice = 0;
                s.error = 0
            }
        }
        0x102 | 0x202 => {
            let pick = picked(o);
            s.selected = pick.map(row);
            s.need = kind(s.selected[0]).max(s.choice);
            for i in 0..9 {
                let a = o + 0x174 + 24 * i as u32;
                s.flags[i] = word(a);
                s.positions[i] = word(a + 8) as usize;
                s.entries[i] = row(s.positions[i]);
            }
        }
        0x303 | 0x403 => {
            if previous != st || st == 0x403 && (prior_cursor != sel(o) || screen_key() & A != 0) {
                // Each Relink guest read is limited to 4096 bytes.
                let mut data = [0; 4200];
                for (ix, part) in data.chunks_mut(2100).enumerate() {
                    if !read(o + 0x440 + ix as u32 * 2100, part) {
                        s.kinds = [0; RESULTS];
                        return;
                    }
                }
                let mut new = [false; ORDERS];
                for (i, v) in new.iter_mut().enumerate() {
                    *v = bank().orders[i] != 0 && bank().orders[i] == stamp(i)
                }
                for i in 0..RESULTS {
                    let ix = u32at(&data, i * 60) as usize;
                    s.kinds[i] = if u32at(&data, i * 60 + 8) != 2 || ix >= ORDERS {
                        0
                    } else if new[ix] {
                        2
                    } else {
                        1
                    };
                }
            }
            if st == 0x403 {
                let i = sel(o);
                s.cursor = i;
                s.focus = result(o, i);
                if s.focus.is_some() {
                    s.ptr = source(o, i)
                } else if i < RESULTS {
                    s.kinds[i] = 0
                }
            }
        }
        _ => {}
    }
}
fn can_submit(o: u32, ids: [usize; 3], ms: [Mount; 3]) -> bool {
    if ids[0] == ids[1] || ids[1] == ids[2] || ids[2] == ids[0] {
        return false;
    }
    let equipped = equipment::worn_indices()[6];
    for i in 0..3 {
        let k = Key::new(&bytes::<24>(o + 0x250 + i as u32 * 44));
        if ids[i] >= CAP
            || ids[i] == equipped
            || k != ms[i].key
            || kind(ms[i]) == 0
            || ms[i].graded() != ms[0].graded()
        {
            return false;
        }
    }
    true
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_melding(c: i32) {
    let o = rm_call_arg(c, 0);
    if !valid(o) || !bank().ready() {
        rm_call_next(c);
        return;
    }
    if state().owner != o || state().hold == 0 {
        reset()
    }
    let st = short(o + 4);
    let key = screen_key();
    if st == 0x102 {
        let count = word(o + 0x54);
        if key & Y != 0 && count == 0 {
            let s = state();
            s.choice = match s.choice {
                0 => 2,
                2 => 1,
                _ => 0,
            };
            s.error = 0;
            sound(1);
            capture(o, st);
            rm_call_skip(c, 0);
            return;
        }
        if key & A != 0 && key & B == 0 {
            let cur = byte(o + 0xd1) as u32;
            let r = o + 0x174 + 24 * cur;
            let want = if count > 0 {
                kind(row(word(o + 0x48) as usize))
            } else {
                state().choice
            };
            if cur < 9 && word(r) & 4 == 0 && want != 0 && kind(row(word(r + 8) as usize)) != want {
                state().error = 100;
                sound(3);
                capture(o, st);
                rm_call_skip(c, 0);
                return;
            }
        }
    }
    let submit = st == 0x202 && key & A != 0 && key & B == 0;
    let finish = matches!(st, 0x603 | 0x803);
    let ids = if submit { picked(o) } else { [VOID; 3] };
    let ms = if submit {
        ids.map(row)
    } else {
        [Mount::EMPTY; 3]
    };
    if submit && !can_submit(o, ids, ms) {
        notice("护石已改变或版本不一致，请取消后重新选择");
        sound(3);
        rm_call_skip(c, 0);
        return;
    }
    let before = if submit || finish { queued() } else { 0 };
    // Preserve the selected record through the synchronous GU insert callback.
    if st == 0x403 && key & A != 0 {
        capture(o, st)
    }
    rm_call_next(c);
    let next = short(o + 4);
    if submit && before < ORDERS && next == 0x302 && queued() == before + 1 {
        let id = if ms[0].graded() { stamp(before) } else { 0 };
        bank().orders[before] = id;
        bank().created = true;
        for i in ids {
            if equipment::key_at(i).id == 0 {
                bank().clear(i)
            }
        }
        if id != 0 {
            log("Graded: native melding registered with three new talismans");
            notice(if ms.iter().any(|m| m.gems != [0; 3]) {
                "新版护石炼化已委托，镶嵌的分级珠已归还"
            } else {
                "新版护石炼化已委托"
            })
        }
    }
    if finish && before > 0 {
        let after = queued();
        if after < before {
            let b = bank();
            b.orders.copy_within(before - after..before, 0);
            b.orders[after..].fill(0);
            b.created = true;
        }
    }
    capture(o, next);
}
