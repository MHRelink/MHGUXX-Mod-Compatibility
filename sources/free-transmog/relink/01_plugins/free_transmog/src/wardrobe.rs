//! Wardrobe owns only the pieces it actually supplied. A selection key alone
//! cannot distinguish an entire costume from a helmet or an asynchronous swap.
use core::sync::atomic::{AtomicU32, Ordering::Relaxed};

use crate::{Hunter, MAIN_WEAPON, MODEL_PARTS, PLAYER_MODE, word};

// Latest host.frame flags from wardrobe.inc. No plugin pointers cross the bridge.
#[unsafe(no_mangle)]
pub static free_transmog_wardrobe: AtomicU32 = AtomicU32::new(0);
#[unsafe(no_mangle)]
pub static free_transmog_editor: AtomicU32 = AtomicU32::new(0);

pub const OPEN: u32 = 1;
pub const ARMOR: u32 = 2;
pub const WEAPON: u32 = 4;
pub const CAT_1: u32 = 8;

pub fn editor(mask: u32) {
    free_transmog_editor.store(mask, Relaxed);
}

pub fn fitting() -> bool {
    (free_transmog_wardrobe.load(Relaxed) >> 16) & free_transmog_editor.load(Relaxed) != 0
}

// A helmet-only pack stays on while the player edits gloves, for example.
// Once a group has been released, its effective coverage is zero by design.
pub fn armor_request(part: u32) -> u32 {
    let state = free_transmog_wardrobe.load(Relaxed);
    if state & COOP == 0 || state & ((ARMOR << 16) | (1 << (21 + part))) != 0 {
        ARMOR
    } else {
        0
    }
}

pub fn cat_request(owner: crate::palico::Actor, slot: usize) -> u32 {
    let state = free_transmog_wardrobe.load(Relaxed);
    if state & COOP == 0 {
        return 0;
    }
    let Some(i) = crate::palico::wardrobe_seat(owner) else {
        return 0;
    };
    let group = CAT_1 << i;
    let piece = u32::from(slot == 1); // head, then body in the menu
    if state & ((group << 16) | (1 << (26 + 2 * u32::from(i) + piece))) != 0 {
        group
    } else {
        0
    }
}

const PROVIDER: u32 = 1;
const HIDE: u32 = 2;
const CARD: u32 = 4;
const SWAPPING: u32 = 8;
const COOP: u32 = 16;
const WEAPON_SKIN: u32 = 32;
const MODEL_RESOURCE: u32 = 0xf0;
const RESOURCE_PATH: u32 = 8;

fn local_flags(h: Hunter) -> u32 {
    let state = free_transmog_wardrobe.load(Relaxed);
    if (state >> 8) & 0xff == u32::from(h.weapon) + 1
        && (state & CARD != 0) == (word(h.address + PLAYER_MODE) == 2)
    {
        state
    } else {
        // An empty Wardrobe library still supports global weapon hiding.
        if state & COOP != 0 && state & 0xff00 == 0 {
            state & HIDE
        } else {
            0
        }
    }
}

pub fn switching(h: Hunter) -> bool {
    local_flags(h) & SWAPPING != 0
}

pub fn shortcuts() -> bool {
    free_transmog_wardrobe.load(Relaxed) & 0xff00 != 0
}

// Both nonzero visibility options set the same flag in Wardrobe 3.1.
// Let Wardrobe implement them; never force a model or its shadow visible.
pub fn weapon_visibility(h: Hunter) -> bool {
    local_flags(h) & (HIDE | WEAPON_SKIN) != 0 || covered(h.address, MAIN_WEAPON)
}

pub fn covered(actor: u32, slot: u32) -> bool {
    if free_transmog_wardrobe.load(Relaxed) & PROVIDER == 0 || !matches!(slot, 0..=4 | 7..=8) {
        return false;
    }
    let part = word(actor + MODEL_PARTS + 4 * slot);
    if part == 0 || word(part + 0x30) != actor {
        return false;
    }
    // GU 1.4.0 uPlParts::rModel. The engine retains the previous resource
    // during smooth swaps. Read its bounded path only while it is attached.
    let resource = word(part + MODEL_RESOURCE);
    if resource & 3 != 0 || !(0x0200_0000..=0x7fff_ffb8).contains(&resource) {
        return false;
    }
    let path = unsafe { core::slice::from_raw_parts((resource + RESOURCE_PATH) as *const u8, 64) };
    path.iter()
        .position(|&b| b == 0)
        .is_some_and(|n| tagged(&path[..n]))
}

// Public Hunter Wardrobe resource naming, not a filename or directory search.
// _HW001 .. _HW999, then _HX followed by at least 3 uppercase base-36 digits.
fn tagged(path: &[u8]) -> bool {
    let Some(p) = path.iter().rposition(|&b| b == b'_') else {
        return false;
    };
    match &path[p + 1..] {
        [b'H', b'W', digits @ ..] => {
            digits.len() == 3 && digits != b"000" && digits.iter().all(u8::is_ascii_digit)
        }
        [b'H', b'X', digits @ ..] if (3..=7).contains(&digits.len()) => {
            let mut id = 0u32;
            for d in digits {
                let val = match *d {
                    b'0'..=b'9' => d - b'0',
                    b'A'..=b'Z' => d - b'A' + 10,
                    _ => return false,
                };
                let Some(next) = id.checked_mul(36).and_then(|n| n.checked_add(val.into())) else {
                    return false;
                };
                id = next;
            }
            id >= 1000
        }
        _ => false,
    }
}
