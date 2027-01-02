// Ownership includes installed jewels. A mounting changes the reservation count
// only. The "free" count therefore cannot drift through swaps or save/load.
use crate::{abi::*, catalog::*};
use core::ptr::addr_of_mut;

pub const CAP: usize = 2000;
// Extra rows are pending one-time grants, never physical equipment indices.
pub const WAIT: usize = 2500;
const RECORDS: usize = CAP + WAIT;
pub const MAX: u16 = 9999;
pub const VOID: usize = CAP;
#[derive(Clone, Copy, Default, PartialEq, Eq)]
pub struct Key {
    pub id: u16,
    pub kind: u8,
    pub roll: u32,
    pub holes: u8,
}
impl Key {
    pub const EMPTY: Self = Self {
        id: 0,
        kind: 0,
        roll: 0,
        holes: 0,
    };
    pub fn new(r: &[u8]) -> Self {
        let kind = r[4] & 31;
        let id = u16at(r, 6);
        if kind == 0 || id == 0 {
            return Self::EMPTY;
        }
        let (roll, holes) = if kind == 6 {
            (u32at(r, 16), r[20].min(3))
        } else {
            (0, 0)
        };
        Self {
            kind,
            id,
            roll,
            holes,
        }
    }
}
#[derive(Clone, Copy, PartialEq, Eq, Default)]
pub struct Trait {
    pub tree: u16,
    pub level: u8,
}
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Mount {
    pub key: Key,
    pub template: u8,
    // A branch retains the first item's skill definition, even after a
    // second branch or a reload. Slot grades remain on this instance.
    pub origin: Key,
    pub gems: [u16; 3],
    pub grades: [u8; 3],
    pub charm: [Trait; 2],
}
impl Mount {
    pub fn inherited(self) -> bool {
        self.origin.id != 0
    }
    pub fn definition(self) -> Key {
        if self.inherited() {
            self.origin
        } else {
            self.key
        }
    }
    pub fn upgraded(self, key: Key) -> Self {
        let origin = if self.key != key {
            self.definition()
        } else {
            self.origin
        };
        Self {
            key,
            origin,
            ..self
        }
    }
    pub fn graded(self) -> bool {
        self.key.kind == 6 && self.template != 0
    }
    pub fn original(self) -> bool {
        self.key.kind == 6 && self.template == 0
    }
    pub const EMPTY: Self = Self {
        key: Key::EMPTY,
        template: 0,
        origin: Key::EMPTY,
        gems: [0; 3],
        grades: [0; 3],
        charm: [Trait { tree: 0, level: 0 }; 2],
    };
}
#[derive(Clone, Copy)]
pub struct Bank {
    pub slot: u32,
    pub locked: bool,
    pub created: bool,
    pub total: [u16; COUNT],
    reserved: [u16; COUNT],
    pub mounts: [Mount; RECORDS],
    pub paired: bool,
    pub vanilla: bool,
    pub pending: usize,
    pub orders: [u32; 10],
    counter: u32,
}
impl Bank {
    pub const NEW: Self = Self {
        slot: u32::MAX,
        locked: false,
        created: false,
        total: [0; COUNT],
        reserved: [0; COUNT],
        mounts: [Mount::EMPTY; RECORDS],
        paired: false,
        vanilla: false,
        pending: 0,
        orders: [0; 10],
        counter: 0,
    };
    pub fn ready(&self) -> bool {
        self.slot < 3 && !self.locked
    }
    pub fn free(&self, serial: u16) -> u16 {
        let i = serial.wrapping_sub(1) as usize;
        if i >= COUNT {
            0
        } else {
            self.total[i].saturating_sub(self.reserved[i])
        }
    }
    pub fn used(&self, serial: u16) -> u16 {
        self.reserved
            .get(serial.wrapping_sub(1) as usize)
            .copied()
            .unwrap_or(0)
    }
    pub fn set(&mut self, index: usize, socket: usize, serial: u16) -> bool {
        if !self.ready()
            || index >= CAP
            || socket >= 3
            || self.mounts[index].key.id == 0
            || self.mounts[index].original()
        {
            return false;
        }
        let m = self.mounts[index];
        let old = m.gems[socket];
        if serial == old {
            return true;
        }
        if serial != 0 {
            if self.free(serial) == 0 || !jewel(serial).is_some_and(|j| j.grade <= m.grades[socket])
            {
                return false;
            }
            self.reserved[(serial - 1) as usize] += 1;
        }
        if old != 0 {
            self.reserved[(old - 1) as usize] -= 1;
        }
        self.mounts[index].gems[socket] = serial;
        self.created = true;
        true
    }
    pub fn clear(&mut self, idx: usize) {
        if idx >= CAP {
            return;
        }
        for n in self.mounts[idx].gems {
            if n > 0 {
                self.reserved[n as usize - 1] -= 1
            }
        }
        self.mounts[idx] = Mount::EMPTY;
    }
    pub fn next_serial(&self) -> u32 {
        self.counter.wrapping_add(1)
    }
    pub fn advance(&mut self) -> u32 {
        self.counter = self.next_serial();
        self.created = true;
        self.counter
    }
    // Pending grants keep their own reservations until GU has space for
    // them, including pre-split test saves with jewels already installed.
    pub fn enqueue(&mut self, m: Mount) -> bool {
        if self.pending >= WAIT || !m.graded() {
            return false;
        }
        self.mounts[CAP + self.pending] = m;
        self.pending += 1;
        self.created = true;
        true
    }
    pub fn deliver(&mut self, i: usize, m: Mount) {
        self.clear(i);
        self.mounts[i] = m;
        self.created = true;
    }
    pub fn accept(&mut self, i: usize, key: Key, m: Mount) -> bool {
        if i >= CAP || !self.ready() || m.key != key || !crate::talisman::legal(m) {
            return false;
        }
        self.deliver(i, m);
        self.advance();
        true
    }
    pub fn ensure(&mut self, idx: usize, key: Key, grades: [u8; 3]) -> Mount {
        if idx >= CAP || key.id == 0 || !self.ready() {
            return Mount::EMPTY;
        }
        let m = self.mounts[idx];
        if key == m.key {
            if key.kind != 6 && !m.inherited() && m.grades != grades {
                for (i, &n) in m.gems.iter().enumerate() {
                    if jewel(n).is_some_and(|j| j.grade > grades[i]) {
                        self.set(idx, i, 0);
                    }
                }
                self.mounts[idx].grades = grades;
            }
            return self.mounts[idx];
        }
        self.clear(idx);
        let m = if key.kind == 6 {
            crate::talisman::original(key)
        } else {
            Mount {
                key,
                grades,
                ..Mount::EMPTY
            }
        };
        self.mounts[idx] = m;
        m
    }
    // Called only after the native box has committed the selected target.
    // Rebind the original mounting in place. No jewel is spent or released.
    pub fn upgrade(&mut self, idx: usize, old: Mount, target: Key) -> bool {
        if !self.ready()
            || idx >= CAP
            || old.key.id == 0
            || target.id == 0
            || old.key.kind != target.kind
            || target.kind == 6
        {
            return false;
        }
        let saved = self.mounts[idx];
        if saved.key == old.key {
            if saved.gems != old.gems {
                return false;
            }
        } else if saved.key.id != 0 || old.gems != [0; 3] {
            return false;
        }
        self.mounts[idx] = old.upgraded(target);
        self.created |= old.key != target;
        true
    }
    pub fn detach_inactive(&mut self, keep: &[usize; 7], serial: u16) -> u16 {
        let mut removed = 0;
        for i in 0..CAP {
            if keep.contains(&i) {
                continue;
            }
            for j in 0..3 {
                let n = self.mounts[i].gems[j];
                if n != 0 && (serial == 0 || n == serial) && self.set(i, j, 0) {
                    removed += 1
                }
            }
        }
        removed
    }
}
static mut BANK: Bank = Bank::NEW;
// Each callback runs synchronously. Do not hold a bank reference while entering GU.
pub fn bank() -> &'static mut Bank {
    unsafe { &mut *addr_of_mut!(BANK) }
}
static mut INPUT_HASH: u32 = 0;
const LIMIT: usize = 131072;
static mut BUFFER: [u8; LIMIT] = [0; LIMIT];
const HEADER: usize = 24;
const ROW: usize = 26;
const SCHEMA: u8 = 4;
const ORDERS: usize = 10 * 4;
const _: () = assert!(HEADER + COUNT * 4 + RECORDS * ROW + ORDERS + 4 <= LIMIT);
const CATALOG_ID: u8 = 1;
// Only the two test.1 sidecars can be imported. No vanilla item is read.
// Redundant test.1 compound variants are combined by tree and tier.
fn saved_id(id: u16, imported: bool, schema: u8) -> u16 {
    if schema < SCHEMA && (3331..=3500).contains(&id) {
        let k = (id - 3331) % 10;
        return id - k + SECRET_MIGRATION[k as usize] - 1;
    }
    if !imported {
        return id;
    }
    match id {
        3171 | 3174 | 3177 | 3189 | 3192 | 3198 | 3201 | 3204 | 3207 | 3210 | 3213 | 3216
        | 3219 | 3222 | 3225 | 3228 | 3231 | 3234 | 3237 | 3240 | 3243 | 3246 | 3289 | 3295
        | 3298 | 3310 | 3313 | 3316 | 3319 | 3322 | 3328 | 3501 | 3504 | 3507 => id + 1,
        3197 | 3254 | 3294 | 3309 => id - 1,
        3301 => 3304,
        3302 => 3306,
        10149 => 3250,
        _ => id,
    }
}
fn previous_charm(tree: u16, value: u8, imported: bool) -> Option<u8> {
    if tree == 0 {
        return (value == 0).then_some(0);
    }
    if tree > 328 || matches!(tree, 203..=205) || value == 0 || cap(tree) == 0 {
        return None;
    }
    let level = if tree < 144 || imported && tree < 224 {
        match value {
            5 | 10 => 1,
            15 => 2,
            _ => return None,
        }
    } else if value <= cap(tree) {
        value
    } else {
        return None;
    };
    Some(level.min(cap(tree)))
}
fn encode(b: &Bank, hash: u32, seq: u32, out: &mut [u8; LIMIT]) -> usize {
    out[..4].copy_from_slice(b"GJD1");
    out[4..8].copy_from_slice(&[
        SCHEMA,
        CATALOG_ID,
        b.slot as u8,
        b.paired as u8 | (b.vanilla as u8) << 1,
    ]);
    put32(&mut out[8..], hash);
    put32(&mut out[12..], seq);
    put32(&mut out[16..], b.counter);
    let mut pos = HEADER;
    for (i, &n) in b.total.iter().enumerate() {
        if n == 0 {
            continue;
        }
        put16(&mut out[pos..], CATALOG[i].id);
        put16(&mut out[pos + 2..], n);
        pos += 4;
    }
    put16(&mut out[20..], ((pos - HEADER) / 4) as u16);
    let start = pos;
    for (idx, m) in b.mounts[..CAP + b.pending].iter().enumerate() {
        if m.key.id == 0 || m.original() || (m.key.kind != 6 && !m.inherited() && m.gems == [0; 3])
        {
            continue;
        }
        let p = &mut out[pos..pos + ROW];
        put16(p, idx as u16);
        put16(&mut p[2..], m.key.id);
        p[4] = m.key.kind;
        p[5] = m.key.holes;
        put32(&mut p[6..], m.key.roll);
        p[10..13].copy_from_slice(&m.grades);
        p[13] = if m.key.kind == 6 {
            m.template
        } else {
            m.inherited() as u8
        };
        for (s, n) in m.gems.iter().enumerate() {
            put16(&mut p[14 + 2 * s..], jewel(*n).map_or(0, |j| j.id));
        }
        // Non-charms have no rolled traits. Reuse those six bytes for
        // the first ID and the optional EQM1 type/ID, without enlarging rows.
        if m.key.kind == 6 {
            for (s, t) in m.charm.iter().enumerate() {
                put16(&mut p[20 + 3 * s..], t.tree);
                p[22 + 3 * s] = t.level;
            }
        } else {
            put16(&mut p[20..], m.origin.id);
            put32(&mut p[22..], m.origin.roll);
        }
        pos += ROW;
    }
    put16(&mut out[22..], ((pos - start) / ROW) as u16);
    for stamp in b.orders {
        put32(&mut out[pos..], stamp);
        pos += 4;
    }
    let checksum = unsafe { f238(out.as_ptr(), pos) };
    put32(&mut out[pos..], checksum);
    pos + 4
}
fn decode(b: &mut Bank, data: &[u8], slot: u32, hash: u32, imported: bool) -> bool {
    if data.len() < HEADER + 4
        || &data[..4] != b"GJD1"
        || !(data[4] == 1 || (matches!(data[4], 2 | 3 | SCHEMA) && !imported))
        || data[5] != if imported { 2 } else { CATALOG_ID }
        || data[6] != slot as u8
        || data[7] > if data[4] == SCHEMA { 3 } else { 1 }
        || u32at(data, 8) != hash
    {
        return false;
    }
    let n = u16at(data, 20) as usize;
    let count = u16at(data, 22) as usize;
    let split = data[4] >= 3;
    let records_end = HEADER + 4 * n + ROW * count;
    let len = records_end + if split { ORDERS } else { 0 };
    if n > COUNT
        || count > if split { RECORDS } else { CAP }
        || len + 4 != data.len()
        || unsafe { f238(data.as_ptr(), len) } != u32at(data, len)
    {
        return false;
    }
    *b = Bank::NEW;
    b.slot = slot;
    b.created = true;
    b.counter = u32at(data, 16);
    b.paired = split && data[7] & 1 != 0;
    b.vanilla = data[7] & 2 != 0;
    if split {
        for i in 0..10 {
            b.orders[i] = u32at(data, records_end + 4 * i)
        }
    }
    let mut seen = [0u8; 2112];
    for p in data[HEADER..HEADER + 4 * n].chunks_exact(4) {
        let id = u16at(p, 0);
        let s = find(saved_id(id, imported, data[4]));
        let qty = u16at(p, 2);
        let idx = id as usize / 8;
        let mask = 1 << (id % 8);
        // Five former tiers may collapse into a single secret jewel.
        // Continue accepting the combined ownership after the next save.
        let ceiling = if jewel(s).is_some_and(|j| j.group == 2) {
            MAX * 5
        } else {
            MAX
        };
        if s == 0
            || qty == 0
            || qty > if data[4] < SCHEMA { MAX } else { ceiling }
            || idx >= seen.len()
            || seen[idx] & mask != 0
        {
            return false;
        }
        seen[idx] |= mask;
        let owned = &mut b.total[s as usize - 1];
        if *owned > ceiling - qty {
            return false;
        }
        *owned += qty;
    }
    for p in data[HEADER + 4 * n..records_end].chunks_exact(ROW) {
        let idx = u16at(p, 0) as usize;
        let key = Key {
            id: u16at(p, 2),
            kind: p[4],
            holes: p[5],
            roll: u32at(p, 6),
        };
        if idx >= RECORDS
            || (idx >= CAP && (!b.paired || idx != CAP + b.pending || key.kind != 6))
            || b.mounts[idx].key.id != 0
            || key.id == 0
            || key.kind == 0
            || key.kind > 31
            || key.holes > 3
        {
            return false;
        }
        let mut m = Mount {
            key,
            ..Mount::EMPTY
        };
        if key.kind == 6 {
            if !(1..=10).contains(&key.id) {
                return false;
            }
            m.template = if split {
                p[13]
            } else {
                crate::talisman::MIGRATED
            };
        } else if data[4] == SCHEMA && p[13] == 1 {
            let id = u16at(p, 20);
            let roll = u32at(p, 22);
            if id == 0
                || (roll != 0
                    && (key.kind < 7 || roll as u16 == 0 || !(16..=65534).contains(&(roll >> 16))))
            {
                return false;
            }
            m.origin = Key {
                id,
                roll,
                kind: key.kind,
                holes: 0,
            };
        } else if p[13] != 0 {
            return false;
        }
        m.grades.copy_from_slice(&p[10..13]);
        if m.grades.iter().any(|&g| g > 4 || (key.kind == 6 && g == 0)) {
            return false;
        }
        if !m.inherited() {
            for (s, t) in m.charm.iter_mut().enumerate() {
                *t = Trait {
                    tree: u16at(p, 20 + 3 * s),
                    level: p[22 + 3 * s],
                };
                if data[4] == 1 {
                    let Some(level) = previous_charm(t.tree, t.level, imported) else {
                        return false;
                    };
                    t.level = level;
                }
                if t.tree == 0 {
                    if t.level != 0 {
                        return false;
                    }
                } else if key.kind != 6
                    || tree(t.tree).effects.is_empty()
                    || t.level == 0
                    || t.level > cap(t.tree)
                    || t.tree > 328
                    || matches!(t.tree, 203..=205)
                {
                    return false;
                }
            }
        }
        if key.kind == 6 {
            if m.template == crate::talisman::MIGRATED {
                if m.charm[0].tree == 0 || m.charm[0].tree == m.charm[1].tree {
                    return false;
                }
            } else if !crate::talisman::legal(m) {
                return false;
            }
        }
        if idx >= CAP {
            b.pending += 1
        }
        b.mounts[idx] = m;
        for k in 0..3 {
            let id = u16at(p, 14 + 2 * k);
            if id == 0 {
                continue;
            }
            let s = find(saved_id(id, imported, data[4]));
            let Some(j) = jewel(s) else { return false };
            if b.free(s) == 0 {
                return false;
            }
            // A changed grade may no longer fit. Ownership stays in the
            // bank, so releasing that reservation returns exactly one jewel.
            if data[4] < SCHEMA && j.grade > m.grades[k] {
                continue;
            }
            if j.grade > m.grades[k] {
                return false;
            }
            b.reserved[s as usize - 1] += 1;
            b.mounts[idx].gems[k] = s;
        }
    }
    true
}
fn path(slot: u32, which: u32) -> [u8; 14] {
    let mut s = *b"graded-L0A.bin";
    s[8] = b'0' + slot as u8;
    s[9] = b'A' + (which % 12) as u8;
    s
}
unsafe fn load(slot: u32, hash: u32) {
    crate::framework::load();
    *bank() = Bank::NEW;
    if slot > 2 {
        return;
    }
    bank().slot = slot;
    let data = &mut *addr_of_mut!(BUFFER);
    let mut best = None;
    let mut found = false;
    // Prefer the current save family, and never merge inventories. Read a
    // test.1 alternative only if its GU snapshot is the only matching one.
    'family: for imported in [false, true] {
        for k in 0..12 {
            let mut p = path(slot, k);
            if imported {
                p[7] = b'P'
            }
            if rm_save_exists(p.as_ptr(), p.len()) == 0 {
                continue;
            }
            found = true;
            let n = rm_save_read(p.as_ptr(), p.len(), data.as_mut_ptr(), LIMIT);
            if n < (HEADER + 4) as i32 || n as usize > LIMIT || u32at(data, 8) != hash {
                continue;
            }
            let seq = u32at(data, 12);
            if best.is_some_and(|v| seq <= v) {
                continue;
            }
            if seq % 12 != k || !decode(bank(), &data[..n as usize], slot, hash, imported) {
                best = None;
                break 'family;
            }
            best = Some(seq);
        }
        if best.is_some() {
            break;
        }
    }
    if found && best.is_none() {
        *bank() = Bank::NEW;
        bank().slot = slot;
        bank().locked = true;
        notice("分级珠库与此存档不匹配，已保护原文件。请配套恢复存档。");
        log("Graded: no valid bank matching this character snapshot");
        return;
    }
    crate::delivery::on_load();
    crate::equipment::queue_refresh();
    log("Graded: independent bank ready");
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_f228(raw: u32, slot: u32, out: *mut u32) -> i32 {
    let rc = f228(raw, slot, out);
    if rc != 0 {
        INPUT_HASH = out.read_unaligned()
    }
    rc
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_save_state(c: i32) {
    let p = rm_call_arg(c, 0);
    let op = word(p + 56);
    let phase = word(p + 60);
    let loading = (matches!(op, 1 | 4 | 5) && phase == 14) || (op == 0 && phase < 7);
    if loading {
        crate::close_all();
        *bank() = Bank::NEW;
        INPUT_HASH = 0;
    }
    save_state(c);
    let slot = local(SLOT);
    if slot < 3 && bank().slot != slot {
        load(slot, INPUT_HASH)
    }
}
// f232 is only reached after a successful GU save. Both the classic snapshot
// and this sidecar use the same fingerprint and commit/discard together.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn stage_bank() -> i32 {
    if !bank().created || !bank().ready() {
        return 1;
    }
    let a = 3425152;
    let slot = bank().slot;
    if slot != local(SLOT) || slot != local(a + 4) & 255 {
        return 0;
    }
    let hash = local(a + 9);
    let seq = local(a + 5);
    let p = path(slot, seq);
    let buf = &mut *addr_of_mut!(BUFFER);
    let n = encode(bank(), hash, seq, buf);
    let ok = rm_save_tx_write(p.as_ptr(), p.len(), buf.as_ptr(), n);
    if ok != 1 {
        notice("分级珠库写入失败，请保留存档备份。")
    }
    ok
}
