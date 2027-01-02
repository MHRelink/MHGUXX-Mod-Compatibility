// GU 1.4.0. The 44-byte equipment records and the 20-byte native charm data
// are read-only. Only the transient skill rows of the local hunter are projected.
use crate::{abi::*, bank::*, catalog::*};
use core::ptr::addr_of_mut;

pub const PARTS: [&str; 7] = ["武器", "头部", "身体", "腕部", "腰部", "脚部", "护石"];
pub const GROUPS: [&str; 4] = ["复合", "冰原", "秘传", "GU 原版"];
#[derive(Clone, Copy)]
pub struct Piece {
    pub idx: usize,
    pub m: Mount,
    pub name: Name,
    pub level: u8,
    pub rarity: u8,
    pub inherent: [Trait; 5],
    pub custom_slots: bool,
    pub custom_skills: bool,
}
impl Piece {
    pub const EMPTY: Self = Self {
        idx: VOID,
        m: Mount::EMPTY,
        name: Name::EMPTY,
        level: 0,
        rarity: 0,
        inherent: [Trait { tree: 0, level: 0 }; 5],
        custom_slots: false,
        custom_skills: false,
    };
    pub fn definition_label(&self) -> &'static str {
        if self.m.inherited() {
            return "沿用原孔位和技能";
        }
        match (self.custom_slots, self.custom_skills) {
            (true, true) => "自定义孔位和技能",
            (true, false) => "自定义孔位",
            (false, true) => "自定义技能",
            _ => "自动换算",
        }
    }
    pub fn title(&self) -> &str {
        if self.m.key.id == 0 {
            "未装备"
        } else if self.m.key.kind == 6 {
            crate::talisman::name(self.m.key)
        } else if self.name.text().is_empty() {
            "已装备"
        } else {
            self.name.text()
        }
    }
}
#[derive(Clone, Copy)]
pub struct Sheet {
    pub equipment: u32,
    pub weapon_kind: i32,
    pub pieces: [Piece; 7],
    pub stats: [i16; 27],
    pub applied: [u16; 30],
    pub totals: [i16; 349],
    pub effects: [u16; 349],
}
impl Sheet {
    const NEW: Self = Self {
        equipment: 0,
        weapon_kind: -1,
        pieces: [Piece::EMPTY; 7],
        stats: [0; 27],
        applied: [0; 30],
        totals: [0; 349],
        effects: [0; 349],
    };
    pub fn indices(&self) -> [usize; 7] {
        self.pieces.map(|p| p.idx)
    }
}
static mut SHEET: Sheet = Sheet::NEW;
pub fn sheet() -> &'static mut Sheet {
    unsafe { &mut *addr_of_mut!(SHEET) }
}
static mut LOCAL: [u32; 2] = [0; 2];
static mut REFRESH: bool = false;
static mut RECALC: bool = true;
static mut TICKS: u32 = 0;
static mut APPLIED: u32 = 0;
pub fn queue_refresh() {
    unsafe { REFRESH = true }
}
pub fn reset() {
    unsafe {
        LOCAL = [0; 2];
        REFRESH = false;
        RECALC = true;
        APPLIED = 0;
        *sheet() = Sheet::NEW
    }
}
fn actor() -> [u32; 2] {
    let mgr = global(0x1885b58);
    if !valid(mgr) || byte(mgr + 40028) != 0 {
        return [0; 2];
    }
    let h = call(0x276278, mgr, 0, 0, 0);
    let q = if valid(h) { word(h + 5060) } else { 0 };
    let current = call(0x275a30, mgr, 0, 0, 0);
    let ready = |v| {
        if valid(v) && valid(word(v + 396)) && byte(v + 332) != 15 {
            v
        } else {
            0
        }
    };
    [ready(q), ready(current)]
}
pub fn refresh() -> bool {
    let qs = actor();
    unsafe {
        LOCAL = qs;
        APPLIED = 0
    }
    if qs == [0; 2] {
        return false;
    }
    for (i, q) in qs.into_iter().enumerate() {
        if q == 0 || (i == 1 && q == qs[0]) {
            continue;
        }
        call(0x26fc24, q, 0, 0, 0);
    }
    unsafe {
        REFRESH = false;
    }
    true
}
pub fn set_mode(vanilla: bool) {
    if !bank().ready() || bank().vanilla == vanilla {
        return;
    }
    bank().vanilla = vanilla;
    bank().created = true;
    crate::picker::reset();
    crate::smith::reset();
    if vanilla {
        if !refresh() {
            queue_refresh()
        }
        log("GU: original equipment, signed points");
    } else {
        // Gear may have been upgraded or changed while the original GU
        // controller was active. Release stale reservations before fitting.
        sync_box();
        queue_refresh();
        log("Graded: independent equipment, skill levels");
    }
}
pub fn inspect() -> bool {
    bank().ready() && refresh() && unsafe { APPLIED > 0 } && capture()
}
pub fn tick() {
    unsafe {
        TICKS = TICKS.wrapping_add(1);
        if !bank().ready() || TICKS % 30 != 0 {
            return;
        }
        let now = actor();
        if now != LOCAL {
            LOCAL = now;
            REFRESH = true
        }
        if now != [0; 2] && valid(box_base()) {
            if RECALC
                && worn_indices()
                    .into_iter()
                    .any(|i| i < CAP && key_at(i).id != 0)
            {
                sync_box();
                RECALC = false
            }
            crate::delivery::tick()
        }
        if REFRESH && now != [0; 2] && valid(box_base()) {
            refresh();
        }
    }
}
pub fn box_base() -> u32 {
    global(0x1856fe8)
}
pub fn box_record(i: usize) -> u32 {
    let b = box_base();
    if i >= CAP || !valid(b) {
        0
    } else {
        b + 28 + 44 * i as u32
    }
}
// EQM1 resolves the *actual* equipment through the published extension
// registry. Preserve that pair in the otherwise unused non-charm key word.
// Never attach a weapon rule to every copy of a shared GU carrier.
fn identity(record: u32, raw: &[u8]) -> Key {
    let mut key = Key::new(raw);
    if key.kind >= 7 && local(3231708) != 0 && valid(record) {
        let w = unsafe { f82(record) };
        if (16..=65534).contains(&w) {
            let p = local(3231712);
            if valid(p) {
                let out = bytes::<6>(p + 32);
                let registry_type = u16at(&out, 2) as i32;
                let id = u16at(&out, 4);
                if out[0] == 0
                    && id > 0
                    && (registry_type == w || (matches!(w, 16 | 17) && registry_type == w + 200))
                {
                    key.roll = ((w as u32) << 16) | id as u32
                }
            }
        }
    }
    key
}
pub fn key_at(i: usize) -> Key {
    let rec = box_record(i);
    identity(rec, &bytes::<24>(rec))
}
fn resolve_id(k: Key) -> (u32, u16) {
    if k.kind >= 7 && k.roll != 0 {
        ((k.roll >> 16) + 7, k.roll as u16)
    } else {
        (k.kind as u32, k.id)
    }
}
fn index(q: u32, part: usize) -> usize {
    (short(q + 8 + 2 * part as u32) as usize).min(CAP)
}
pub fn same_equipment() -> bool {
    let q = sheet().equipment;
    if !valid(q) || !unsafe { LOCAL }.contains(&q) {
        return false;
    }
    for k in 0..7 {
        let p = sheet().pieces[k];
        if p.idx == VOID {
            continue;
        }
        if p.idx != index(q, k) || p.m.key != key_at(p.idx) {
            return false;
        }
    }
    true
}
pub(super) fn name(record: u32, level: u8) -> Name {
    let mgr = global(0x1856b18);
    if !valid(mgr) {
        return Name::EMPTY;
    }
    let row = call(0x13f03c, mgr, record, 0, 0);
    if !valid(row) {
        return Name::EMPTY;
    }
    let table = word(row);
    if !valid(table) {
        return Name::EMPTY;
    }
    let f = word(table + 0xbc);
    if f < base() || f >= base() + 0x1400000 {
        return Name::EMPTY;
    }
    Name::from_ptr(unsafe { rm_guest_call(f, row, level as u32, 0, 0) })
}
fn armor_row(k: Key) -> u32 {
    let mgr = global(0x1856b18);
    if !valid(mgr) || !(1..=5).contains(&k.kind) {
        return 0;
    }
    let tab = word(mgr + 60);
    if !valid(tab) || k.id as u32 >= word(tab + 100) {
        return 0;
    }
    let rows = word(tab + 108);
    if !valid(rows) {
        return 0;
    }
    rows + 140 * k.id as u32
}
fn query(row: u32, method: u32, arg: u32) -> Option<u32> {
    if !valid(row) {
        return None;
    }
    let vt = word(row);
    if !valid(vt) {
        return None;
    }
    let f = word(vt + method);
    if !(base()..base() + 0x1400000).contains(&f) {
        return None;
    }
    Some(unsafe { rm_guest_call(f, row, arg, 0, 0) })
}
// GU 1.4 base and level rows use the Relink equipment/tables.rs layouts.
// The native RARE field is zero based. Query only the first level row,
// never the current slot count or the number of free slots on the card.
fn weapon_quality(record: u32, key: Key) -> Option<(u8, u8)> {
    let mgr = global(0x1856b18);
    if !valid(mgr) || !valid(record) {
        return None;
    }
    let row = call(0x13f03c, mgr, record, 0, 0);
    if !valid(row) {
        return None;
    }
    let rarity = byte(row + 15).min(10) + 1;
    let stage = query(row, 0xd8, 0)?;
    let offset = match key.kind.checked_sub(7)? {
        0..=3 | 7 | 13 => 18,
        4 | 6 => 14,
        8 | 11 | 14 => 20,
        9 | 12 => 19,
        10 => 16,
        _ => return Some((rarity, 0)),
    };
    let width = if valid(stage) && byte(stage + 9) == 1 {
        byte(stage + offset).min(3)
    } else {
        0
    };
    Some((rarity, width))
}
fn quality(record: u32, key: Key) -> (u8, [u8; 3]) {
    let row = armor_row(key);
    let (rarity, n) = if row != 0 {
        (
            byte(row + 115).min(10) + 1,
            byte(row + 119 + key.kind as u32).min(3),
        )
    } else if key.kind == 6 {
        (key.id.min(10) as u8, key.holes)
    } else {
        weapon_quality(record, key).unwrap_or((1, 0))
    };
    let pool = match (rarity + n).min(14) {
        0..=3 => [2, 1, 1],
        4..=6 => [3, 2, 1],
        7..=8 => [3, 2, 2],
        9..=10 => [4, 2, 1],
        11..=12 => [4, 3, 2],
        _ => [4, 4, 3],
    };
    (rarity, pool)
}
fn resolve(record: u32, raw: &[u8], key: Key, idx: usize, commit: bool, inherit: Mount) -> Piece {
    if key.id == 0 {
        return Piece::EMPTY;
    }
    let level = ((u16at(raw, 4) >> 5) & 31) as u8;
    let (rarity, default) = quality(record, key);
    let saved = if idx < CAP && commit {
        bank().mounts[idx]
    } else {
        inherit
    };
    let basis = if saved.key == key {
        saved.definition()
    } else {
        key
    };
    let (kind, id) = resolve_id(basis);
    let custom = crate::framework::select(kind, id);
    let grades = custom.slots.unwrap_or(default);
    let m = if idx < CAP && commit {
        bank().ensure(idx, key, grades)
    } else if key.kind == 6 {
        if inherit.key == key {
            inherit
        } else {
            crate::talisman::original(key)
        }
    } else if inherit.inherited() && inherit.key == key {
        inherit
    } else {
        // A changed author file may make an existing jewel too large.
        // A read-only preview must not edit the saved reservation.
        let mut gems = inherit.gems;
        for (i, n) in gems.iter_mut().enumerate() {
            if jewel(*n).is_none_or(|j| j.grade > grades[i]) {
                *n = 0
            }
        }
        Mount {
            key,
            grades,
            gems,
            ..Mount::EMPTY
        }
    };
    Piece {
        idx,
        m,
        level,
        rarity,
        inherent: custom.skills.unwrap_or_else(|| inherent(basis, m)),
        name: if commit || key.kind == 6 {
            Name::EMPTY
        } else {
            name(record, level)
        },
        custom_slots: custom.slots.is_some(),
        custom_skills: custom.skills.is_some(),
    }
}
pub fn preview(idx: usize) -> Piece {
    if idx >= CAP || !bank().ready() {
        return Piece::EMPTY;
    }
    let rec = box_record(idx);
    let raw = bytes::<24>(rec);
    let key = identity(rec, &raw);
    let old = bank().mounts[idx];
    resolve(
        rec,
        &raw,
        key,
        idx,
        false,
        if old.key == key { old } else { Mount::EMPTY },
    )
}
pub fn trial(record: u32, source: Option<Piece>) -> Piece {
    let raw = bytes::<24>(record);
    let key = identity(record, &raw);
    // Keep the first definition through successive branches, including previews.
    let old = source
        .filter(|p| p.m.key.id != 0 && p.m.key.kind == key.kind)
        .map_or(Mount::EMPTY, |p| p.m.upgraded(key));
    resolve(record, &raw, key, VOID, false, old)
}
pub fn reconcile(idx: usize) {
    if idx >= CAP || !bank().ready() {
        return;
    }
    let m = bank().mounts[idx];
    if m.key.kind == 6 || (!m.inherited() && m.gems == [0; 3]) {
        return;
    }
    let rec = box_record(idx);
    let mut raw = [0; 24];
    if !read(rec, &mut raw) {
        return;
    }
    let key = identity(rec, &raw);
    if m.key != key {
        // Protect missing SDK identities if a weapon mod was disabled.
        if m.key.roll == 0 || key.roll != 0 {
            bank().clear(idx)
        }
        return;
    }
    resolve(rec, &raw, key, idx, true, Mount::EMPTY);
}
pub fn sync_box() {
    for i in 0..CAP {
        reconcile(i)
    }
}
pub fn worn_indices() -> [usize; 7] {
    let local = unsafe { LOCAL };
    let q = if valid(local[0]) { local[0] } else { local[1] };
    if !valid(q) {
        return [VOID; 7];
    }
    core::array::from_fn(|part| index(q, part))
}
fn inherent(key: Key, m: Mount) -> [Trait; 5] {
    let mut skills = [Trait::default(); 5];
    if key.kind == 6 {
        skills[..2].copy_from_slice(&m.charm);
        return skills;
    }
    if !(1..=5).contains(&key.kind) {
        return skills;
    }
    let mut n = 0;
    // Read the armor itself. The two GU skill accumulators handle the
    // spare byte differently, and both can already include saved decorations.
    let row = armor_row(key);
    if row == 0 {
        return skills;
    }
    let innate = bytes::<16>(row + 36 + 16 * (key.kind as u32 - 1));
    for i in 0..5 {
        let t = u16at(&innate, 2 * i);
        let p = innate[10 + i] as i8;
        if p <= 0 || t == 0 || t > 348 || t == 206 {
            continue;
        }
        // All graded traits apply at level one. Only GU mode keeps upgrade gates.
        // One conversion at the boundary with the original armor resource.
        // A positive native trait always contributes at least one full level.
        let value = if t == TORSO {
            1
        } else {
            (p as u8).div_ceil(5).min(cap(t))
        };
        if value == 0 {
            continue;
        }
        skills[n] = Trait {
            tree: t,
            level: value,
        };
        n += 1;
    }
    skills
}
fn add(raw: &mut [u8; 44], t: u16, level: u8) {
    if t == 0 || level == 0 {
        return;
    }
    for row in raw.chunks_exact_mut(4) {
        if u16at(row, 0) == 0 || u16at(row, 0) == t {
            put16(row, t);
            row[2] = row[2].saturating_add(level).min(cap(t));
            return;
        }
    }
}
pub fn project(p: Piece) -> [u8; 44] {
    let mut raw = [0; 44];
    for s in p.inherent {
        add(&mut raw, s.tree, s.level);
    }
    for n in p.m.gems {
        if let Some(j) = jewel(n) {
            add(&mut raw, j.tree, j.level);
        }
    }
    // A local piece has at most five inherent traits and three sockets.
    // Mark the unused last row, with ID zero, in the transient table only.
    // GU clears byte 42 on every new build, including unmodified loadouts.
    raw[42] = 0x7c;
    raw
}
fn part_of(record: u32) -> Option<(u32, usize)> {
    let list = unsafe { LOCAL };
    for q in list {
        if q == 0 {
            continue;
        }
        let offset = record.wrapping_sub(q + 24);
        if offset < 7 * 44 && offset % 44 == 0 {
            return Some((q, (offset / 44) as usize));
        }
    }
    None
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_piece(c: i32) {
    if !bank().ready() {
        return;
    }
    let p = rm_call_arg(c, 0);
    let Some((q, part)) = part_of(p) else { return };
    if bank().vanilla {
        crate::smith::native_rebuild();
        return;
    }
    let raw = bytes::<44>(p);
    let skill = u32at(&raw, 40);
    if !valid(skill) {
        return;
    }
    let idx = index(q, part);
    let key = identity(p, &raw);
    let bound = idx < CAP && key_at(idx) == key;
    if bound {
        crate::smith::before_rebuild(idx, key, ((u16at(&raw, 4) >> 5) & 31) as u8);
    }
    let piece = resolve(
        p,
        &raw,
        key,
        if bound { idx } else { VOID },
        true,
        Mount::EMPTY,
    );
    if write(skill, &project(piece)) {
        APPLIED += 1;
        if q == LOCAL[0] || LOCAL[0] == 0 {
            sheet().pieces[part] = piece;
            sheet().equipment = q;
        }
    }
}
pub fn capture() -> bool {
    let q = sheet().equipment;
    if !valid(q) || !unsafe { LOCAL }.contains(&q) {
        return false;
    }
    for i in 0..7 {
        let p = sheet().pieces[i];
        if p.m.key.id != 0 {
            let text = name(q + 24 + i as u32 * 44, p.level);
            sheet().pieces[i].name = text;
        }
    }
    let weapon = sheet().pieces[0].m.key;
    sheet().weapon_kind = if weapon.kind >= 7 && weapon.roll != 0 {
        (weapon.roll >> 16) as i32
    } else {
        unsafe { f80(q) }
    };
    let stats = bytes::<54>(q + 4 + 0x31c);
    for i in 0..27 {
        sheet().stats[i] = u16at(&stats, i * 2) as i16
    }
    let sp = word(q + 396);
    if !valid(sp) {
        return false;
    }
    let sk = bytes::<988>(sp);
    sheet().totals = [0; 349];
    sheet().effects = [0; 349];
    for i in 0..30 {
        sheet().applied[i] = u16at(&sk, 928 + 2 * i)
    }
    for i in 0..77 {
        let t = u16at(&sk, i * 12 + 6) as usize;
        if t > 0 && t < 349 {
            let raw = sk[i * 12 + 15] as i8 as i16;
            sheet().totals[t] = rank(t as u16, raw) as i16;
            sheet().effects[t] = u16at(&sk, i * 12 + 4);
        }
    }
    // GU uses a non-effect marker for the torso-copy count.
    sheet().totals[TORSO as usize] = crate::controller::projected(&sheet().pieces, TORSO);
    true
}
pub fn changed() {
    refresh();
    capture();
}
pub fn fit(part: usize, socket: usize, n: u16) -> bool {
    if !bank().ready() || !same_equipment() || part >= 7 {
        return false;
    }
    let p = sheet().pieces[part];
    if !bank().set(p.idx, socket, n) {
        return false;
    }
    changed();
    true
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_appraise(c: i32) {
    if !bank().ready() || rm_call_arg(c, 0) != box_base() || rm_call_arg(c, 1) != 0 {
        return;
    }
    let i = rm_call_result(c) as usize;
    if i >= CAP {
        return;
    }
    let k = key_at(i);
    if k.kind != 6 || k.id == 0 {
        bank().clear(i);
        return;
    }
    if crate::delivery::inserting() {
        return;
    }
    let source = rm_call_arg(c, 2);
    if let Some(m) =
        crate::appraisal::accepted(source, k).or_else(|| crate::melding::accepted(source, k))
    {
        if bank().accept(i, k, m) {
            log("Graded: new talisman accepted");
            crate::appraisal_notice(m);
            return;
        }
    }
    bank().clear(i);
    log("Graded: original talisman accepted");
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_swap(c: i32) {
    if !bank().ready() || rm_call_arg(c, 0) != box_base() || rm_call_result(c) != 1 {
        return;
    }
    let a = rm_call_arg(c, 1) as usize;
    let b = rm_call_arg(c, 2) as usize;
    if a < CAP && b < CAP {
        bank().mounts.swap(a, b);
    }
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_remove(c: i32) {
    if !bank().ready() || rm_call_arg(c, 0) != box_base() || rm_call_arg(c, 1) != 0 {
        return;
    }
    let i = rm_call_arg(c, 2) as usize;
    if i < CAP && key_at(i).id == 0 {
        bank().clear(i)
    }
}
pub fn charms(dest: &mut [u16; CAP]) -> usize {
    let save = box_base();
    if !valid(save) || !bank().ready() {
        return 0;
    }
    let mut out = 0;
    // Batch reads stay below the Relink limit for guest bytes.
    let mut page = [0u8; 44 * 80];
    for base in (0..CAP).step_by(80) {
        if !read(save + 28 + 44 * base as u32, &mut page) {
            break;
        }
        for (k, row) in page.chunks_exact(44).enumerate() {
            let key = Key::new(row);
            if key.kind == 6 {
                let idx = base + k;
                let m = bank().mounts[idx];
                if !m.graded() || m.key != key {
                    continue;
                }
                dest[out] = idx as u16;
                out += 1;
            }
        }
    }
    out
}
pub fn title_at(i: usize) -> Name {
    let p = box_record(i);
    if !valid(p) {
        return Name::EMPTY;
    }
    name(p, ((short(p + 4) >> 5) & 31) as u8)
}
