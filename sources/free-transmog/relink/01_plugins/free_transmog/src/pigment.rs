use core::sync::atomic::{AtomicBool, Ordering::Relaxed};

use crate::{
    BARE_FLAGS, BASE, Hunter,
    appearance::{put16, put32, short},
    byte, dye, rendered_hunter, storage, word,
};

const RGBA: u32 = 1248;
pub(crate) const DEFAULT_FLAGS: u32 = 1286;
const MODES: u32 = 1288;
const DEFAULT_COLOR: u32 = 0x26_f228;
const BASE_MODE: u32 = 0x28_a1dc;
const LOCAL_MODE: u32 = 0x28_e15c;
pub(crate) const PARTS: usize = 5;
pub(crate) const SIZE: usize = PARTS * 5;
static READY: AtomicBool = AtomicBool::new(false);

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) struct Color {
    pub rgba: u32,
    mode: u8,
}

impl Color {
    const DEFAULT: u8 = 32;
    pub const INHERIT: Self = Self { rgba: 0, mode: 255 };

    pub fn owns(self) -> bool {
        self != Self::INHERIT
    }

    pub fn is_default(self) -> bool {
        self.mode == Self::DEFAULT
    }

    pub fn effect(self) -> u32 {
        if self.mode < Self::DEFAULT {
            u32::from(self.mode)
        } else {
            0
        }
    }

    pub const fn pack(self) -> u64 {
        self.rgba as u64 | (self.mode as u64) << 32
    }

    pub fn unpack(value: u64) -> Self {
        let mode = (value >> 32) as u8;
        match mode {
            0 => Self {
                rgba: value as u32,
                mode,
            },
            1..=Self::DEFAULT => Self { rgba: 0, mode },
            _ => Self::INHERIT,
        }
    }
}

pub(crate) type Colors = [Color; PARTS];
pub(crate) const INHERIT: Colors = [Color::INHERIT; PARTS];

pub(crate) fn decode(bytes: &[u8]) -> Colors {
    core::array::from_fn(|part| {
        let raw = &bytes[5 * part..5 * part + 5];
        let rgba = u32::from_le_bytes(raw[..4].try_into().unwrap());
        Color::unpack(u64::from(rgba) | u64::from(raw[4]) << 32)
    })
}

pub(crate) fn encode(colors: Colors, bytes: &mut [u8]) {
    for (color, raw) in colors.into_iter().zip(bytes.chunks_exact_mut(5)) {
        raw[..4].copy_from_slice(&color.rgba.to_le_bytes());
        raw[4] = color.mode;
    }
}

pub(crate) fn missing_from(colors: &mut Colors, fallback: Colors) {
    for (color, inherit) in colors.iter_mut().zip(fallback) {
        if !color.owns() {
            *color = inherit;
        }
    }
}

pub(crate) fn native_default(equip: u32, part: u32) -> u32 {
    let lookup: extern "C" fn(&mut u32, u32, u32) -> u32 =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + DEFAULT_COLOR) };
    let mut color = 0;
    lookup(&mut color, equip, part);
    color
}

#[derive(Clone, Copy)]
struct NativeFields {
    equip: u32,
    rgba: [u32; PARTS],
    default: u16,
    modes: u32,
}

impl NativeFields {
    fn read(equip: u32) -> Self {
        Self {
            equip,
            rgba: core::array::from_fn(|part| word(equip + RGBA + 4 * part as u32)),
            default: short(equip + DEFAULT_FLAGS),
            modes: word(equip + MODES),
        }
    }

    fn write(&self) {
        for (part, rgba) in self.rgba.into_iter().enumerate() {
            put32(self.equip + RGBA + 4 * part as u32, rgba);
        }
        put16(self.equip + DEFAULT_FLAGS, self.default);
        put32(self.equip + MODES, self.modes);
    }
}

// The stock editor reads and previews through the live equipment object.
// Limit that substitution to the synchronous editor call and restore exact bytes.
pub(crate) struct EditorColors(NativeFields);

impl EditorColors {
    pub(crate) fn begin(equip: u32, colors: Colors) -> Self {
        let before = NativeFields::read(equip);
        let mut edited = before;
        for (part, color) in colors.into_iter().enumerate().filter(|(_, c)| c.owns()) {
            let bit = 1 << part;
            edited.default &= !bit;
            edited.modes = edited.modes & !(31 << (5 * part)) | color.effect() << (5 * part);
            if color.is_default() {
                edited.default |= bit;
                edited.rgba[part] = native_default(equip, part as u32);
            } else if color.effect() == 0 {
                edited.rgba[part] = color.rgba;
            }
        }
        edited.write();
        Self(before)
    }
}

impl Drop for EditorColors {
    fn drop(&mut self) {
        self.0.write();
    }
}

pub(crate) fn native_colors(equip: u32) -> Colors {
    let defaults = short(equip + DEFAULT_FLAGS);
    let modes = word(equip + MODES);
    core::array::from_fn(|part| {
        let mode = if defaults & (1 << part) != 0 {
            Color::DEFAULT
        } else {
            (modes >> (part * 5) & 31) as u8
        };
        Color::unpack(u64::from(word(equip + RGBA + 4 * part as u32)) | u64::from(mode) << 32)
    })
}

pub(crate) fn effective(h: Hunter, part: u32) -> Option<Color> {
    if part >= PARTS as u32 || !ready() || dye::native_editing(h.address) {
        return None;
    }
    let color = dye::preview(h.address, part as usize)
        .unwrap_or_else(|| storage::color(h.slot, part as usize));
    color.owns().then_some(color)
}

fn effect(player: u32, part: u32) -> Option<u32> {
    if part >= PARTS as u32 || !ready() || dye::native_editing(player) {
        return None;
    }
    let h = rendered_hunter(player)?;
    let color = effective(h, part)?;
    if crate::wardrobe::covered(player, part) {
        return None;
    }
    Some(
        if (byte(player + BARE_FLAGS) | byte(player + BARE_FLAGS + 1)) & (1 << part) == 0 {
            color.effect()
        } else {
            0
        },
    )
}

#[forge::hook(offset = 0x28_a1dc)]
fn base_mode(player: u32, part: u32) -> u32 {
    let native = original!(player, part);
    effect(player, part).unwrap_or(native)
}

#[forge::hook(offset = 0x28_e15c)]
fn local_mode(player: u32, part: u32) -> u32 {
    let native = original!(player, part);
    effect(player, part).unwrap_or(native)
}

pub(crate) fn ready() -> bool {
    READY.load(Relaxed)
}

pub(crate) fn install(base: u32) {
    for (offset, first, second) in [
        (BASE_MODE, 0xe92d_4830, 0xe1a0_5001),
        (LOCAL_MODE, 0xe92d_4070, 0xe1a0_5000),
        (DEFAULT_COLOR, 0xe92d_4830, 0xe24d_d008),
    ] {
        if word(base + offset) != first || word(base + offset + 4) != second {
            log::warn!("[free_transmog] independent armor pigment unavailable at main+{offset:x}");
            return;
        }
    }
    forge::install_hook!(base, base_mode);
    forge::install_hook!(base, local_mode);
    READY.store(true, Relaxed);
}
