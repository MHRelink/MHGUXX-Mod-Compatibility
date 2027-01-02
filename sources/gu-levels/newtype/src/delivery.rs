//! One-time split of pre-0.10-test.3 talismans. Never insert a copy by
//! copying a whole worn record: its normal decorations belong to the original.
use crate::{abi::*, bank::*, equipment, talisman};
static mut SCRATCH: u32 = 0;
static mut INSERTING: bool = false;
static mut RETRY: bool = false;
static mut REPORTED: bool = false;
pub fn reset() {
    unsafe {
        INSERTING = false;
        RETRY = false;
        REPORTED = false
    }
}
pub fn on_load() {
    reset();
    request()
}
pub fn request() {
    unsafe { RETRY = true }
}
pub fn inserting() -> bool {
    unsafe { INSERTING }
}
pub fn copy_for(old: Key, i: u32, seq: u32) -> Mount {
    let slot = bank().slot;
    let k = talisman::carrier(old, i, slot, seq);
    talisman::generate(k, i, slot, seq)
}
pub fn clean(key: Key) -> [u8; 44] {
    let mut r = [0; 44];
    r[4] = 6;
    put16(&mut r[6..], key.id);
    put32(&mut r[16..], key.roll);
    r[20] = key.holes;
    put16(&mut r[22..], talisman::origin(key.id));
    r
}
fn snapshot() -> bool {
    // Read all native keys before granting anything. A partial scan or
    // loading screen must never consume the per-character migration flag.
    let mut keys = [Key::EMPTY; CAP];
    let mut buf = [0; 44 * 80];
    for i in (0..CAP).step_by(80) {
        if !read(equipment::box_record(i), &mut buf) {
            return false;
        }
        for (j, r) in buf.chunks_exact(44).enumerate() {
            keys[i + j] = Key::new(r)
        }
    }
    let worn = equipment::worn_indices();
    if !worn.into_iter().any(|i| i < CAP && keys[i].kind >= 1) {
        return false;
    }
    if bank().pending != 0 {
        return false;
    }
    let slot = bank().slot;
    for (idx, k) in keys.iter().copied().enumerate() {
        if k.kind != 6 || talisman::family(k.id).is_none() {
            continue;
        }
        let old = bank().mounts[idx];
        let seq = bank().advance();
        let m = if old.graded() && old.key == k {
            // Transfer the existing reservation, without releasing or
            // reserving any of the same jewels a second time.
            Mount {
                key: talisman::carrier(k, idx as u32, slot, seq),
                ..old
            }
        } else {
            bank().clear(idx);
            copy_for(k, idx as u32, seq)
        };
        if !bank().enqueue(m) {
            bank().locked = true;
            notice("护石模板异常，已中止补发并保护原珠库");
            return false;
        }
        bank().mounts[idx] = talisman::original(k);
    }
    bank().paired = true;
    bank().created = true;
    equipment::queue_refresh();
    log("Graded: one-time talisman split staged");
    true
}
fn insert(m: Mount) -> Option<usize> {
    if !m.graded() || talisman::family(m.key.id).is_none() {
        return None;
    }
    let b = equipment::box_base();
    if !valid(b) {
        return None;
    }
    // Relink may archive an unrelated piece when a physical bank is
    // full. Never allow a background grant to evict somebody's equipment.
    let next = call(0x142938, b, 0, 0, 0) as usize;
    if next >= CAP || byte(equipment::box_record(next) + 4) & 31 != 0 {
        return None;
    }
    unsafe {
        if !valid(SCRATCH) {
            SCRATCH = rm_guest_alloc(44)
        }
        if !valid(SCRATCH) || !write(SCRATCH, &clean(m.key)) {
            return None;
        }
        INSERTING = true;
        let i = call(0x143160, b, 0, SCRATCH, 0) as usize;
        INSERTING = false;
        (i < CAP && equipment::key_at(i) == m.key).then_some(i)
    }
}
pub fn tick() {
    if !bank().ready() || !unsafe { RETRY } {
        return;
    }
    if !bank().paired && !snapshot() {
        return;
    }
    let count = bank().pending;
    if count == 0 {
        unsafe { RETRY = false };
        return;
    }
    // Bound GU work per update even when a character has thousands of charms.
    let mut n = 0;
    for i in 0..count.min(32) {
        let m = bank().mounts[CAP + i];
        let Some(idx) = insert(m) else { break };
        bank().deliver(idx, m);
        n += 1;
    }
    if n > 0 {
        let b = bank();
        b.mounts.copy_within(CAP + n..CAP + count, CAP);
        b.mounts[CAP + count - n..CAP + count].fill(Mount::EMPTY);
        b.pending -= n;
    }
    if n == count {
        unsafe {
            RETRY = false;
            REPORTED = false
        }
        log("Graded: granted matching talismans, original records retained");
        notice("同档新版护石已送入装备箱，原版护石保留")
    } else if n < 32 {
        unsafe {
            RETRY = false;
            if !REPORTED {
                REPORTED = true;
                notice("新版护石暂存中。腾出空位后重新打开「分级装饰品」领取")
            }
        }
    }
}
