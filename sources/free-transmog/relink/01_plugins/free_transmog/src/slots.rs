use alloc::{ffi::CString, format};
use core::{
    ffi::CStr,
    sync::atomic::{AtomicU32, Ordering::Relaxed},
};

use crate::{BASE, UI_MANAGER, byte, chained_entry, palico, storage, word};

pub(crate) const COUNT: usize = 3;
const MANAGER: u32 = 0x188_c76c;
const SAVE_BUFFER: u32 = 40;
const ACTIVE_SLOT: u32 = 64;
const LEGACY_OWNER: &CStr = c"savedata:/free_transmog_legacy_owner";
const UNKNOWN: u32 = u32::MAX;
const NONE: u32 = COUNT as u32;
static LEGACY: AtomicU32 = AtomicU32::new(UNKNOWN);
static PREVIEW_TITLE: AtomicU32 = AtomicU32::new(0);
static PREVIEW_SLOT: AtomicU32 = AtomicU32::new(NONE);

fn valid(slot: u32) -> Option<usize> {
    (slot < COUNT as u32).then_some(slot as usize)
}

pub(crate) fn current() -> Option<usize> {
    let manager = word(BASE.load(Relaxed) + MANAGER);
    (manager != 0)
        .then(|| word(manager + ACTIVE_SLOT))
        .and_then(valid)
}

pub(crate) fn viewed(title: u32) -> Option<usize> {
    (PREVIEW_TITLE.load(Relaxed) == title)
        .then(|| PREVIEW_SLOT.load(Relaxed))
        .and_then(valid)
}

pub(crate) fn legacy(slot: usize) -> bool {
    LEGACY.load(Relaxed) == slot as u32
}

pub(crate) fn path(stem: &str, slot: usize, copy: usize) -> CString {
    CString::new(format!(
        "savedata:/{stem}_{}.{}",
        slot + 1,
        if copy == 0 { 'a' } else { 'b' }
    ))
    .unwrap()
}

fn observe_legacy_owner(manager: u32) {
    if LEGACY.load(Relaxed) != UNKNOWN {
        return;
    }
    let buffer = word(manager + SAVE_BUFFER);
    if buffer == 0 {
        return;
    }
    let Some(_mount) = storage::Mount::open() else {
        return;
    };
    let mut marker = [0; 5];
    if storage::read_record(LEGACY_OWNER, &mut marker) == Some(marker.len()) {
        if &marker[..4] == b"TSL1" && valid(u32::from(marker[4])).is_some() {
            LEGACY.store(u32::from(marker[4]), Relaxed);
        } else {
            LEGACY.store(NONE, Relaxed);
        }
        return;
    }
    if !storage::has_legacy_files() {
        LEGACY.store(NONE, Relaxed);
        return;
    }
    // The old files had no owner. The game's system header identifies the
    // last successfully saved character independently of the current cursor.
    let last = byte(buffer + 7);
    if valid(u32::from(last)).is_none() || byte(buffer + 4 + u32::from(last)) != 1 {
        return;
    }
    marker[..4].copy_from_slice(b"TSL1");
    marker[4] = last;
    let mut check = [0; 5];
    if storage::write_record(LEGACY_OWNER, &marker)
        && storage::read_record(LEGACY_OWNER, &mut check) == Some(check.len())
        && marker == check
    {
        LEGACY.store(u32::from(last), Relaxed);
        log::info!(
            "[free_transmog] assigned legacy profile to save slot {}",
            last + 1
        );
    }
}

#[forge::hook(offset = 0x3e_1208)]
fn copy_saved_equipment(manager: u32, slot: u32, target: u32) -> u32 {
    let result = original!(manager, slot, target);
    let ui = word(BASE.load(Relaxed) + UI_MANAGER);
    let title = if ui != 0 { word(ui + 380) } else { 0 };
    if title != 0 && target == title + 116 {
        let loaded = if result != 0
            && let Some(slot) = valid(slot)
        {
            observe_legacy_owner(manager);
            storage::load_for(slot).then_some(slot)
        } else {
            None
        };
        PREVIEW_SLOT.store(loaded.map_or(NONE, |index| index as u32), Relaxed);
        PREVIEW_TITLE.store(title, Relaxed);
    }
    result
}

#[forge::hook(offset = 0x3e_0db8)]
fn load_character(manager: u32, source: u32) -> u32 {
    observe_legacy_owner(manager);
    let result = original!(manager, source);
    if let Some(slot) = valid(word(manager + ACTIVE_SLOT)) {
        storage::load_for(slot);
        palico::load_for(slot, false);
        palico::load_for(slot, true);
    }
    result
}

pub(crate) fn compatible(base: u32) -> bool {
    // On Recomp 0.21.7, Build_MOD3.2.0's relocated character-load entry
    // runs in the interpreter. Forge's original dispatch preserves that entry.
    let load = word(base + 0x3e_0db8);
    let copy = base + 0x3e_1208;
    // The Frontier SDK also observes this equipment copy.
    let copy_ready = (word(copy) == 0xe92d_48f0 && word(copy + 4) == 0xe1a0_7002)
        || chained_entry(copy, 0xe3a0_4000, 0xe357_0000);
    copy_ready && matches!(load, 0xe92d_4ff0 | 0xe28f_f790)
        && word(base + 0x3e_0dbc) == 0xe24d_dfa1
}

pub(crate) fn install(base: u32) {
    forge::install_hook!(base, copy_saved_equipment);
    forge::install_hook!(base, load_character);
}
