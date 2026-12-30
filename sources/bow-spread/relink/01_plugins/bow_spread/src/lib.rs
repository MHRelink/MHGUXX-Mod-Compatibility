#![no_std]

extern crate alloc;

use alloc::ffi::CString;
use forge::fs::romfs;
use forge::log::prelude::*;
use forge::mt::fs::{MtFile, OpenMode};
use forge::patch::Patch;

#[path = "../../_shared/native_prefs.rs"]
mod native_prefs;
#[path = "../../_shared/native_settings.rs"]
mod native_settings;

// Main module offset in GU 1.4.0. Angle units are 1/65536 of a turn.
const ANGLE_TABLE: u32 = 0x0162_B60C;
const ORIGINAL: [u16; 5] = [0, 1456, 2367, 1456, 1820];
const DEFAULT_PERCENT: u32 = 50;
const ORIGINAL_PERCENT: u32 = 100;
const PREFS: &str = "gu_bow_spread_settings.ini";
struct Spread {
    patch: Patch,
    percent: u32,
}
static mut SPREAD: Option<Spread> = None;
static SETTINGS: native_settings::Setting =
    native_settings::Setting::new(c"散射角度", c"%", 0, 200, 5, 0);

#[unsafe(no_mangle)]
pub extern "C" fn gu_mod_control_bow(mode: u32) -> u32 {
    // GU calls this from the menu on the game thread, after Forge initialization.
    let state = unsafe { &mut *core::ptr::addr_of_mut!(SPREAD) };
    let Some(Spread { patch, .. }) = state.as_mut() else { return 0 };
    match mode {
        1 => patch.disable(),
        2 => patch.enable(),
        _ => (),
    }
    1 + u32::from(patch.enabled())
}

#[unsafe(no_mangle)]
pub extern "C" fn gu_native_mod_settings_v1(command: u32, index: u32, value: i32) -> u32 {
    let state = unsafe { &mut *core::ptr::addr_of_mut!(SPREAD) };
    let Some(state) = state.as_mut() else { return 0 };
    match command {
        native_settings::COUNT => 1,
        native_settings::CAPTION => c"弓散射角度".as_ptr() as u32,
        native_settings::DESCRIBE if index == 0 => core::ptr::addr_of!(SETTINGS) as u32,
        native_settings::READ if index == 0 => state.percent,
        native_settings::WRITE if index == 0 && (SETTINGS.min..=SETTINGS.max).contains(&value) => {
            u32::from(set_percent(state, value as u32))
        }
        _ => 0,
    }
}

fn scaled_angles(percent: u32) -> [u16; 5] {
    ORIGINAL.map(|angle| ((u32::from(angle) * percent + 50) / 100) as u16)
}

fn set_percent(state: &mut Spread, percent: u32) -> bool {
    let was_enabled = state.patch.enabled();
    state.patch.disable();
    if state.patch.enabled() {
        return false;
    }

    let bytes = scaled_angles(percent).map(u16::to_le_bytes);
    let mut replacement = Patch::new(state.patch.addr(), &bytes.as_flattened()[2..], was_enabled);
    if replacement.len() != 8 || replacement.enabled() != was_enabled ||
        !native_prefs::write(PREFS, &alloc::format!("spread_percent = {percent}\n"))
    {
        replacement.disable();
        if was_enabled {
            state.patch.enable();
        }
        return false;
    }
    state.patch = replacement;
    state.percent = percent;
    true
}

fn parse_percent(text: &str) -> Option<u32> {
    for line in text.trim_start_matches('\u{feff}').lines() {
        let line = line.split([';', '#']).next().unwrap_or("");
        let Some((key, value)) = line.split_once('=') else {
            continue;
        };
        if key.trim() == "spread_percent" {
            return value.trim().parse().ok().filter(|&percent| percent <= 200);
        }
    }
    None
}

fn romfs_percent() -> u32 {
    let path = CString::new(alloc::format!(
        "{}:/nativeNX/plugins/bow_spread.ini",
        romfs::mount_point()
    ))
    .expect("valid ROMFS path");
    let Ok(file) = MtFile::open(&path, OpenMode::Read) else {
        warn!("bow_spread: missing INI, using {}%", DEFAULT_PERCENT);
        return DEFAULT_PERCENT;
    };
    let mut buffer = [0u8; 1024];
    let count = file.read(&mut buffer);
    file.close();
    let percent = core::str::from_utf8(&buffer[..count])
        .ok()
        .and_then(parse_percent);
    percent.unwrap_or_else(|| {
        warn!("bow_spread: invalid spread_percent; keeping original width");
        ORIGINAL_PERCENT
    })
}

#[forge::entry]
fn main() {
    let mut buffer = [0u8; 128];
    let saved = native_prefs::read(PREFS, &mut buffer)
        .and_then(|size| core::str::from_utf8(&buffer[..size]).ok())
        .and_then(parse_percent);
    let percent = saved.unwrap_or_else(romfs_percent);

    let address = forge::mem::text_addr() + ANGLE_TABLE;
    let current = unsafe { core::ptr::read_volatile(address as *const [u16; 5]) };
    if current != ORIGINAL {
        warn!("bow_spread: unexpected angle table; leaving data untouched");
        return;
    }

    // The original scatter selector (6..=10) indexes these four steps.
    // Other shots use entry zero, which stays zero.
    let scaled = scaled_angles(percent);
    let bytes = scaled.map(u16::to_le_bytes);
    let patch = Patch::new(address + 2, &bytes.as_flattened()[2..], true);
    if !patch.enabled() {
        warn!("bow_spread: could not apply angle table");
        return;
    }

    unsafe { SPREAD = Some(Spread { patch, percent }) };
    info!("bow_spread: spread={}%, steps={:?}", percent, scaled);
}
