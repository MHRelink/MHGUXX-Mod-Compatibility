use core::sync::atomic::{AtomicBool, AtomicU32, Ordering::Relaxed};

use crate::{BASE, PLAYER_MODE, appearance::put32, local_player, word};

const CAMERA_UPDATE: u32 = 0x02_add4;
const CAMERA_MANAGER: u32 = 0x184_d750;
const INPUT_MANAGER: u32 = 0x188_c670;
const FACING: u32 = 4076;
const TARGET_FACING: u32 = 5280;
const ROTATE_LEFT: u32 = 0x80_0000;
const ROTATE_RIGHT: u32 = 0x20_0000;

static PLAYER: AtomicU32 = AtomicU32::new(0);
static ORIGINAL_FACING: AtomicU32 = AtomicU32::new(0);
static ORIGINAL_TARGET: AtomicU32 = AtomicU32::new(0);
static AZIMUTH: AtomicU32 = AtomicU32::new(0);
static CAMERA_READY: AtomicBool = AtomicBool::new(false);

pub(crate) fn install(base: u32) {
    if word(base + CAMERA_UPDATE) == 0xe92d_4010 && word(base + CAMERA_UPDATE + 4) == 0xe1a0_4000 {
        forge::install_hook!(base, update);
        CAMERA_READY.store(true, Relaxed);
    }
}

pub(crate) fn open(player: u32) {
    close();
    ORIGINAL_FACING.store(word(player + FACING), Relaxed);
    ORIGINAL_TARGET.store(word(player + TARGET_FACING), Relaxed);
    let yaw = if CAMERA_READY.load(Relaxed) {
        u32::MAX
    } else {
        word(player + FACING) & 0xffff
    };
    AZIMUTH.store(yaw, Relaxed);
    PLAYER.store(player, Relaxed);
}

pub(crate) fn close() {
    let player = PLAYER.swap(0, Relaxed);
    if local_player() == Some(player) && word(player + PLAYER_MODE) == 1 {
        put32(player + FACING, ORIGINAL_FACING.load(Relaxed));
        put32(player + TARGET_FACING, ORIGINAL_TARGET.load(Relaxed));
    }
}

pub(crate) fn rotate(player: u32) -> bool {
    let yaw = AZIMUTH.load(Relaxed);
    let input = word(BASE.load(Relaxed) + INPUT_MANAGER);
    if yaw > u32::from(u16::MAX) || input == 0 {
        return false;
    }
    let held = word(input + 27636);
    let turn = match held & (ROTATE_LEFT | ROTATE_RIGHT) {
        ROTATE_LEFT => -485,
        ROTATE_RIGHT => 485,
        _ => return false,
    };
    aim(player, yaw.wrapping_add_signed(turn) & 0xffff);
    true
}

fn aim(player: u32, yaw: u32) {
    AZIMUTH.store(yaw, Relaxed);
    put32(player + FACING, yaw);
    put32(player + TARGET_FACING, yaw);
}

fn float(address: u32) -> f32 {
    f32::from_bits(word(address))
}

fn horizontal_distance(x: f32, z: f32) -> f32 {
    x.abs().max(z.abs()) + 0.42 * x.abs().min(z.abs())
}

fn facing(x: f32, z: f32) -> u32 {
    // Approximate the angle in the game's 16-bit turn units.
    let ax = x.abs();
    let az = z.abs();
    let fraction = ax.min(az) / ax.max(az).max(1.0);
    let octant = fraction * (8192.0 + 2848.0 * (1.0 - fraction));
    let angle = if az >= ax { octant } else { 16384.0 - octant };
    let angle = if z >= 0.0 { angle } else { 32768.0 - angle };
    (if x >= 0.0 { angle } else { -angle } as i32 as u32) & 0xffff
}

#[forge::hook(offset = 0x02_add4)]
fn update(camera: u32) -> u32 {
    let result = original!(camera);
    let player = PLAYER.load(Relaxed);
    let manager = word(BASE.load(Relaxed) + CAMERA_MANAGER);
    if player == 0
        || manager == 0
        || word(manager + 84) != camera
        || local_player() != Some(player)
        || word(player + PLAYER_MODE) != 1
    {
        return result;
    }
    if AZIMUTH.load(Relaxed) == u32::MAX {
        // Use the room's stock conversation camera. Widening or moving it can
        // expose the outside of a small room and conflict with camera mods.
        let dx = float(camera + 64) - float(player + 64);
        let dz = float(camera + 72) - float(player + 72);
        let distance = horizontal_distance(dx, dz);
        if distance.is_finite() && distance > 8.0 {
            aim(player, facing(dx, dz));
        } else {
            AZIMUTH.store(word(player + FACING) & 0xffff, Relaxed);
        }
    }
    result
}
