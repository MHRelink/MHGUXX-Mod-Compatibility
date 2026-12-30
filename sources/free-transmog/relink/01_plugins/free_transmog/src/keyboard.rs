use alloc::string::String;
use core::{ffi::CStr, sync::atomic::Ordering::Relaxed};

use crate::{BASE, UI_MANAGER, byte, word};

const KEYBOARD_CONTEXT: u32 = 0x191_ea90;
const BUSY: u32 = 512;
const RESULT: u32 = 513;
const TEXT: u32 = 514;
const TEXT_CAPACITY: usize = 108;

pub(crate) fn open(initial: &CStr) -> Option<u32> {
    let base = BASE.load(Relaxed);
    let manager = word(base + UI_MANAGER);
    if manager == 0 || byte(manager + BUSY) != 0 {
        return None;
    }
    let clear_help: extern "C" fn(i32) = unsafe { core::mem::transmute(base + 0x65_f480) };
    let begin: extern "C" fn(u32) = unsafe { core::mem::transmute(base + 0x55_f1bc) };
    let configure: extern "C" fn(u32, u32, u32, u32) =
        unsafe { core::mem::transmute(base + 0x55_f208) };
    let show: extern "C" fn(u32, *const core::ffi::c_char, u32) =
        unsafe { core::mem::transmute(base + 0x55_f760) };
    clear_help(-1);
    begin(manager);
    configure(manager, 0, 26, base + KEYBOARD_CONTEXT);
    show(manager, initial.as_ptr(), 0);
    Some(manager)
}

pub(crate) fn result(manager: u32) -> Option<Option<String>> {
    if word(BASE.load(Relaxed) + UI_MANAGER) != manager {
        return Some(None);
    }
    if byte(manager + BUSY) == 1 {
        return None;
    }
    if byte(manager + RESULT) != 2 {
        return Some(None);
    }
    let text = unsafe { core::slice::from_raw_parts((manager + TEXT) as *const u8, TEXT_CAPACITY) };
    let query = CStr::from_bytes_until_nul(text)
        .ok()
        .and_then(|text| text.to_str().ok())
        .map(|text| String::from(text.trim()));
    Some(query)
}
