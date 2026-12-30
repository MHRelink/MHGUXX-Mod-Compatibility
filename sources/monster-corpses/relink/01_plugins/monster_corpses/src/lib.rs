#![no_std]

use forge::log::prelude::*;

const STATUS: u32 = 0x1428;
const HP: u32 = 0x17b0;
const ACTION_GROUP: u32 = 0x73e0;
const DEATH_ACTION: u8 = 11;
const REJECT_HITS: u32 = 1452;

unsafe fn read<T: Copy>(address: u32) -> T {
    unsafe { core::ptr::read_volatile(address as *const T) }
}

unsafe fn write<T>(address: u32, value: T) {
    unsafe { core::ptr::write_volatile(address as *mut T, value) }
}

fn slain_status(enemy: u32) -> Option<u32> {
    // The transient death-kind byte is cleared after the fall.
    if unsafe { read::<u8>(enemy + ACTION_GROUP) } != DEATH_ACTION
        || unsafe { read::<u32>(enemy + HP) } != 0
    {
        return None;
    }
    let status = unsafe { read::<u32>(enemy + STATUS) };
    (status != 0).then_some(status)
}

#[forge::hook(offset = 0x7e11c)]
fn suppress_hurt_shapes(enemy: u32) -> u32 {
    if slain_status(enemy).is_some() {
        return 0;
    }
    original!(enemy)
}

#[forge::hook(offset = 0x81a14)]
fn can_receive_hit(enemy: u32, attack: u32) -> u32 {
    let Some(status) = slain_status(enemy) else {
        return original!(enemy, attack);
    };
    let lock = status + REJECT_HITS;
    let saved = unsafe { read::<u8>(lock) };
    unsafe { write(lock, 0u8) };
    let result = original!(enemy, attack);
    unsafe { write(lock, saved) };
    result
}

#[forge::entry]
fn main() {
    let base = forge::mem::text_addr();
    for (offset, instruction) in [(0x7e11c, 0xe92d4830), (0x81a14, 0xe92d48f0)] {
        if unsafe { read::<u32>(base + offset) } != instruction {
            error!("[monster-corpses] incompatible instruction at +{:x}", offset);
            return;
        }
    }
    forge::install_hook!(base, suppress_hurt_shapes);
    forge::install_hook!(base, can_receive_hit);
    info!("[monster-corpses] v0.4.0 hit-only loaded");
}
