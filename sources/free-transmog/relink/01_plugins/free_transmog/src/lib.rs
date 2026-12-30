#![no_std]

extern crate alloc;

mod appearance;
mod catalog;
mod dye;
mod itembox;
mod keyboard;
mod native_fusion;
mod palico;
mod pigment;
mod preview_camera;
mod room_service;
mod sets;
mod slots;
mod storage;
mod wardrobe;

use core::sync::atomic::{AtomicBool, AtomicU32, Ordering::Relaxed};
use forge::patch::Patch;
use log::error;

const UPDATE: u32 = 0x28_61f0;
const REQUEST_MODEL: u32 = 0x28_99fc;
const RENDER_PART: u32 = 0x28_799c;
const RESET_PART_DISPLAY: u32 = 0x28_a30c;
const EQUIPMENT_ENTRY: u32 = 0x13_c208;
const RENDER_PALICO_PART: u32 = 0x28_3bb8;
const EQUIPMENT_TABLES: u32 = 0x185_6b18;
const PALETTE_COLOR: u32 = 0x13_f670;
const MATERIAL_COLOR: u32 = 0x53_ae0c;
const BARE_PART: u32 = 0x28_9f5c;
const DRAW_PLAYER_PART: u32 = 0x30_3c0c;
const PART_DRAW_SLOTS: [u32; 2] = [0x175_1ee0 + 12 * 4, 0x175_2088 + 12 * 4];
const DRAW_SHADOW: u32 = 0x51_bed0;
const PLAYER_MANAGER: u32 = 0x188_5b58;
const UI_MANAGER: u32 = 0x189_9458;
const SESSION: u32 = 0x188_ca48;
const PLAYER_EQUIP: u32 = 5060;
const PLAYER_MODE: u32 = 5064;
const PLAYER_FLAGS: u32 = 5068;
const WEAPON_STATE: u32 = 0x2749;
const WEAPON_DRAWN: u8 = 1;
const CAT_ACTOR: u8 = 1 << 3;
const MODEL_PARTS: u32 = 9092;
const BARE_FLAGS: u32 = 9312;
const EQUIP_FLAGS: u32 = 9344;
const PART_LOAD_STATE: u32 = 4984;
const PART_MODEL: u32 = 4992;
const PART_DISPLAY_MODE: u32 = 5056;
const MAIN_WEAPON: u32 = 7;
const SUB_WEAPON: u32 = 8;
const INSECT_GLAIVE: u8 = 13;
const SECOND_PART_TYPES: u32 = 0x3745;
const EQUIP_PARTS: [u32; 6] = [7, 4, 0, 1, 2, 3];

// Appearance categories are weapon types 0–14, then head, chest, arms, waist and legs.
// Field 5 has no equippable weapon in GU. Reuse it in both profiles and sets.
const KINSECT: usize = 5;
const WEAPON_COUNT: usize = 15;
const CATEGORY_COUNT: usize = 20;
const STOCK: u16 = 0;
const EMPTY_LOOK: u16 = u16::MAX;
static BASE: AtomicU32 = AtomicU32::new(0);
static PREVIEW: AtomicU32 = AtomicU32::new(0);
static PREVIEW_SET: AtomicU32 = AtomicU32::new(0);
static ARMOR_PREVIEW: [AtomicU32; 5] = [const { AtomicU32::new(0) }; 5];
static PREVIEW_OWNER: AtomicU32 = AtomicU32::new(0);
static PREVIEW_SLOT: AtomicU32 = AtomicU32::new(u32::MAX);
static PENDING: AtomicU32 = AtomicU32::new(0);
static WEAPON_HIDING: AtomicBool = AtomicBool::new(false);

#[derive(Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
enum Visibility {
    Shown,
    AlwaysHidden,
    HiddenWhileSheathed,
}

impl Visibility {
    const ALL: [Self; 3] = [Self::Shown, Self::AlwaysHidden, Self::HiddenWhileSheathed];

    fn at(modes: u32, weapon: usize) -> Self {
        match (modes >> (2 * weapon)) & 3 {
            1 => Self::AlwaysHidden,
            2 => Self::HiddenWhileSheathed,
            _ => Self::Shown,
        }
    }

    fn set(self, modes: &mut u32, weapon: usize) {
        let shift = 2 * weapon;
        *modes = (*modes & !(3 << shift)) | ((self as u32) << shift);
    }
}

#[derive(Clone, Copy)]
struct Hunter {
    address: u32,
    dye_equip: u32,
    slot: usize,
    weapon: u8,
    gender: u8,
    in_town: bool,
}

fn word(address: u32) -> u32 {
    unsafe { (address as *const u32).read_volatile() }
}

// Forge 2.0 preserves an existing detour when another hook is installed at
// its entry. Match the surviving instructions before accepting such a chain.
fn chained_entry(address: u32, third: u32, fourth: u32) -> bool {
    let target = word(address + 4);
    word(address) == 0xe51f_f004
        && target != 0
        && target & 3 == 0
        && word(address + 8) == third
        && word(address + 12) == fourth
}

fn byte(address: u32) -> u8 {
    unsafe { (address as *const u8).read_volatile() }
}

fn hunter(expected: Option<u32>) -> Option<Hunter> {
    let address = local_player()?;
    if expected.is_some_and(|player| player != address)
        || byte(address + PLAYER_FLAGS) & CAT_ACTOR != 0
    {
        return None;
    }
    let mode = word(address + PLAYER_MODE);
    if mode > 1 {
        return None;
    }
    equipped_hunter(address, mode == 1, slots::current()?)
}

fn local_player() -> Option<u32> {
    let base = BASE.load(Relaxed);
    if base == 0 {
        return None;
    }
    let manager = word(base + PLAYER_MANAGER);
    let session = word(base + SESSION);
    if manager == 0 || session == 0 {
        return None;
    }
    let index = word(session + 48);
    if index >= 4 {
        return None;
    }
    let address = word(manager + 28 + 4 * index);
    (address != 0).then_some(address)
}

fn equipped_hunter(address: u32, in_town: bool, slot: usize) -> Option<Hunter> {
    let equip = word(address + PLAYER_EQUIP);
    if equip == 0 {
        return None;
    }
    let gender = byte(equip + 1240);
    let weapon = byte(equip + 1236);
    if gender > 1 || weapon >= 15 {
        return None;
    }
    Some(Hunter {
        address,
        dye_equip: equip,
        slot,
        weapon,
        gender,
        in_town,
    })
}

fn save_select_hunter(player: u32) -> Option<Hunter> {
    let base = BASE.load(Relaxed);
    let players = word(base + PLAYER_MANAGER);
    let ui = word(base + UI_MANAGER);
    if players == 0
        || word(players + 44) != player
        || ui == 0
        || word(player + PLAYER_MODE) != 2
        || byte(player + PLAYER_FLAGS) & CAT_ACTOR != 0
    {
        return None;
    }
    let title = word(ui + 380);
    if title == 0 {
        return None;
    }
    let viewer = word(title + 112);
    // The title menu uses viewer type 2 and camera preset 8 for saved characters.
    // Character creation and the equipment fitting room also use a mode-2 actor.
    if viewer == 0 || word(viewer + 36) != 2 || word(viewer + 40) != 8 {
        return None;
    }
    let mut hunter = equipped_hunter(player, false, slots::viewed(title)?)?;
    // The title keeps the saved dye flags on its equipment copy. The viewer's
    // runtime equipment has the resolved colors but clears the default flags.
    hunter.dye_equip = title + 116;
    Some(hunter)
}

fn selected(category: usize) -> u16 {
    slots::current().map_or(STOCK, |slot| storage::selected(slot, category))
}

fn refresh_category(category: usize) {
    PENDING.fetch_or(
        if category >= 15 {
            1 << (category - 14)
        } else {
            1
        },
        Relaxed,
    );
}

fn preview_model(hunter: Hunter, category: usize, model: u16) {
    let choice = ((category as u32 + 1) << 16) | u32::from(model);
    if PREVIEW.load(Relaxed) == choice && same_preview_owner(hunter) {
        return;
    }
    PREVIEW_OWNER.store(hunter.address, Relaxed);
    PREVIEW_SLOT.store(hunter.slot as u32, Relaxed);
    PREVIEW.store(choice, Relaxed);
    refresh_category(category);
}

fn same_preview_owner(hunter: Hunter) -> bool {
    PREVIEW_OWNER.load(Relaxed) == hunter.address
        && PREVIEW_SLOT.load(Relaxed) == hunter.slot as u32
}

fn preview_armor_set(hunter: Hunter, series: u16) {
    // A stationary cursor should not rescan all sets and resolve five models
    // on every frame. Include stock (series 0) and invalidate on cancel.
    let key = ((u32::from(hunter.gender) << 16) | u32::from(series)) + 1;
    let same_owner = same_preview_owner(hunter);
    if same_owner && PREVIEW_SET.load(Relaxed) == key {
        return;
    }
    let pieces = catalog::armor_parts(series, hunter.gender);
    PREVIEW_SET.store(key, Relaxed);
    PREVIEW_OWNER.store(hunter.address, Relaxed);
    PREVIEW_SLOT.store(hunter.slot as u32, Relaxed);
    for (part, (pending, piece)) in ARMOR_PREVIEW.iter().zip(pieces).enumerate() {
        let value = piece.map_or(0, |choice| u32::from(choice) + 1);
        if pending.swap(value, Relaxed) != value || (!same_owner && value != 0) {
            refresh_category(WEAPON_COUNT + part);
        }
    }
}

fn clear_preview() {
    if PREVIEW.load(Relaxed) == 0 && PREVIEW_SET.load(Relaxed) == 0 {
        return;
    }
    let previous = PREVIEW.swap(0, Relaxed);
    if previous != 0 {
        let category = (previous >> 16) as usize - 1;
        if previous as u16 != selected(category) {
            refresh_category(category);
        }
    }
    if PREVIEW_SET.swap(0, Relaxed) == 0 {
        return;
    }
    for (part, pending) in ARMOR_PREVIEW.iter().enumerate() {
        let previous = pending.swap(0, Relaxed);
        let category = WEAPON_COUNT + part;
        if previous != 0 && previous - 1 != u32::from(selected(category)) {
            refresh_category(category);
        }
    }
}

fn model_category(part: u32, weapon: u8) -> Option<usize> {
    match part {
        0..=3 => Some(16 + part as usize),
        4 => Some(15),
        MAIN_WEAPON if weapon < 15 && usize::from(weapon) != KINSECT => Some(weapon.into()),
        SUB_WEAPON if weapon == INSECT_GLAIVE => Some(KINSECT),
        SUB_WEAPON if weapon < 15 && usize::from(weapon) != KINSECT => Some(weapon.into()),
        _ => None,
    }
}

fn rendered_hunter(player: u32) -> Option<Hunter> {
    hunter(Some(player)).or_else(|| save_select_hunter(player))
}

fn rendered_selection(hunter: Hunter, category: usize) -> u16 {
    preview_selection(hunter, category).unwrap_or_else(|| storage::selected(hunter.slot, category))
}

fn preview_selection(hunter: Hunter, category: usize) -> Option<u16> {
    if !hunter.in_town
        || PREVIEW_OWNER.load(Relaxed) != hunter.address
        || PREVIEW_SLOT.load(Relaxed) != hunter.slot as u32
    {
        return None;
    }
    if let Some(part) = category.checked_sub(WEAPON_COUNT) {
        if let Some(choice) = ARMOR_PREVIEW[part].load(Relaxed).checked_sub(1) {
            return Some(choice as u16);
        }
    }
    let preview = PREVIEW.load(Relaxed);
    (preview >> 16 == category as u32 + 1).then_some(preview as u16)
}

// The model requests use render part order (chest through head), while the equip update takes head first.
fn part_idle(player: u32, part: u32) -> bool {
    let object = word(player + MODEL_PARTS + 4 * part);
    object != 0 && word(object + PART_LOAD_STATE) <= 1
}

fn has_second_part(weapon: u8) -> bool {
    (1..=14).contains(&weapon) && SECOND_PART_TYPES & (1 << (weapon - 1)) != 0
}

#[forge::hook(offset = 0x28_61f0)]
fn update_equipment(player: u32) -> u32 {
    let cat_ready = palico::refresh_flags(player);
    let mut ready = cat_ready;
    if PENDING.load(Relaxed) != 0 {
        if let Some(hunter) = hunter(Some(player)).filter(|h| h.in_town && !wardrobe::switching(*h))
        {
            let requested = PENDING.swap(0, Relaxed);
            let mut covered = 0;
            for (slot, part) in EQUIP_PARTS.into_iter().enumerate() {
                let bit = 1 << slot;
                if requested & bit != 0
                    && part_idle(player, part)
                    && (part != MAIN_WEAPON
                        || !has_second_part(hunter.weapon)
                        || part_idle(player, SUB_WEAPON))
                {
                    // Wardrobe refreshes this slot on release. Keep only the
                    // underlying selection, without reloading its active ARC.
                    // Glaive refreshes also carry the independent Kinsect.
                    if !(part == MAIN_WEAPON && hunter.weapon == INSECT_GLAIVE)
                        && wardrobe::covered(player, part)
                    {
                        covered |= bit;
                    } else {
                        ready |= bit;
                    }
                }
            }
            PENDING.fetch_or(requested & !(ready | covered), Relaxed);
        }
    }
    if ready != 0 {
        let flags = (player + EQUIP_FLAGS) as *mut u32;
        unsafe { flags.write_volatile(flags.read_volatile() | ready) };
    }
    let result = original!(player);
    // A different palette can use the already loaded model. Reapply its material
    // colors, including on restore when the real equipment has the same model.
    if ready != 0
        && let Some(hunter) = hunter(Some(player))
    {
        let render: extern "C" fn(u32, u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + RENDER_PART) };
        for (slot, part) in EQUIP_PARTS.into_iter().enumerate() {
            if ready & (1 << slot) != 0 && part_idle(player, part) {
                render(player, part, 0);
            }
        }
        if ready & 1 != 0 && has_second_part(hunter.weapon) && part_idle(player, SUB_WEAPON) {
            render(player, SUB_WEAPON, 0);
        }
    }
    if cat_ready & 6 != 0 {
        let render: extern "C" fn(u32, u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + RENDER_PALICO_PART) };
        for (bit, part) in [(2, 4), (4, 0)] {
            if cat_ready & bit != 0 && part_idle(player, part) {
                render(player, part, 0);
            }
        }
    }
    result
}

#[forge::hook(offset = 0x28_99fc)]
fn request_model(player: u32, part: u32, stock_model: u32) -> u32 {
    if stock_model == u32::MAX {
        return original!(player, part, stock_model);
    }
    let appearance = rendered_hunter(player)
        .and_then(|h| {
            let category = model_category(part, h.weapon)?;
            Some((category, rendered_selection(h, category), h.gender))
        })
        .or_else(|| {
            palico::selection_for(player, part)
                .map(|(category, selection)| (category, selection, 0))
        });
    let Some((category, selection, gender)) = appearance else {
        return original!(player, part, stock_model);
    };
    let model = if selection == EMPTY_LOOK && part <= 4 {
        let bare: extern "C" fn(u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + BARE_PART) };
        if part_idle(player, part) {
            let flags = (player + BARE_FLAGS) as *mut u8;
            unsafe { flags.write_volatile(flags.read_volatile() | (1 << part)) };
        }
        bare(player, part)
    } else if let Some(model) = catalog::hunter_model(category, selection, gender) {
        if part <= 4 && part_idle(player, part) {
            let flags = (player + BARE_FLAGS) as *mut u8;
            unsafe { flags.write_volatile(flags.read_volatile() & !(1 << part)) };
        }
        u32::from(model)
    } else {
        stock_model
    };
    original!(player, part, model)
}

// GU otherwise applies the player's hair/body material to a Wardrobe model
// sitting over our "Unequipped" appearance. Mask only our bit while GU paints
// that part, keeping the underlying appearance and other flags intact.
fn suspend_empty_material(player: u32, part: u32) -> u8 {
    if player == 0
        || part > 4
        || byte(player + BARE_FLAGS) & (1 << part) == 0
        || !wardrobe::covered(player, part)
    {
        return 0;
    }
    let choice = if let Some(h) = rendered_hunter(player) {
        model_category(part, h.weapon).map(|id| rendered_selection(h, id))
    } else {
        palico::selection_for(player, part).map(|(_, choice)| choice)
    };
    if choice != Some(EMPTY_LOOK) {
        return 0;
    }
    let mask = 1u8 << part;
    appearance::put8(player + BARE_FLAGS, byte(player + BARE_FLAGS) & !mask);
    mask
}

fn resume_empty_material(player: u32, mask: u8) {
    if mask != 0 {
        appearance::put8(player + BARE_FLAGS, byte(player + BARE_FLAGS) | mask);
    }
}

#[forge::hook(offset = 0x28_799c)]
fn render_part(player: u32, part: u32, arg: u32) -> u32 {
    let mask = suspend_empty_material(player, part);
    let result = original!(player, part, arg);
    resume_empty_material(player, mask);
    let Some(hunter) = rendered_hunter(player) else {
        return result;
    };
    let Some(category) = model_category(part, hunter.weapon).filter(|&id| id != KINSECT) else {
        return result;
    };
    if wardrobe::covered(player, part) {
        return result;
    }
    let paint = pigment::effective(hunter, part);
    let native_default =
        part > 4 || byte(hunter.dye_equip + pigment::DEFAULT_FLAGS) & (1 << part) != 0;
    if part < pigment::PARTS as u32 {
        if byte(player + BARE_FLAGS) & (1 << part) != 0 {
            return result;
        }
        if let Some(color) = paint.filter(|color| !color.is_default()) {
            if color.effect() == 0 {
                apply_material(player, part, color.rgba);
            }
            // Nonzero modes are resolved by the original animated material path.
            return result;
        }
    }
    if native_default || paint.is_some() {
        if let Some((model, palette)) = catalog::appearance_color(
            category,
            rendered_selection(hunter, category),
            hunter.gender,
        ) {
            apply_palette(player, part, model, palette);
        } else if paint.is_some() && !native_default {
            apply_material(
                player,
                part,
                pigment::native_default(hunter.dye_equip, part),
            );
        }
    }
    result
}

#[forge::hook(offset = 0x28_a30c)]
fn reset_part_display(player: u32) -> u32 {
    let result = original!(player);
    let Some(hunter) = rendered_hunter(player) else {
        return result;
    };
    let base = BASE.load(Relaxed);
    let tables = word(base + EQUIPMENT_TABLES);
    if tables == 0 {
        return result;
    }
    let lookup: extern "C" fn(u32, u32, u32) -> u32 =
        unsafe { core::mem::transmute(base + EQUIPMENT_ENTRY) };
    // GU initializes display modes on these three hunter parts. Its update
    // then chooses the visible meshes for the current pose, including fists.
    for (part, category) in [(0, 16), (1, 17), (4, 15)] {
        if wardrobe::covered(player, part) {
            continue;
        }
        let selection = rendered_selection(hunter, category);
        let Some((model, series)) = catalog::armor_display(category, selection, hunter.gender)
        else {
            continue;
        };
        let object = word(player + MODEL_PARTS + part * 4);
        if object == 0 || word(object + PART_MODEL) != u32::from(model) {
            continue;
        }
        let entry = lookup(tables, category as u32 - 14, u32::from(series));
        if entry != 0 {
            let display: extern "C" fn(u32) -> u32 =
                unsafe { core::mem::transmute(word(word(entry) + 108)) };
            appearance::put8(object + PART_DISPLAY_MODE, display(entry) as u8);
        }
    }
    result
}

#[forge::hook(offset = 0x28_3bb8)]
fn render_palico_part(player: u32, part: u32, arg: u32) -> u32 {
    let mask = suspend_empty_material(player, part);
    let result = original!(player, part, arg);
    resume_empty_material(player, mask);
    if !matches!(part, 0 | 4) {
        return result;
    }
    if let Some((category, selection)) = palico::selection_for(player, part)
        && !wardrobe::covered(player, part)
        && let Some((model, palette)) = catalog::appearance_color(category, selection, 0)
    {
        apply_palette(player, part, model, palette);
    }
    result
}

fn hidden_weapon(object: u32) -> bool {
    // uPlParts are parented to their actor. Only the registered local weapon
    // parts are hidden, so the model, joints and actions still update normally.
    let player = word(object + 48);
    if player == 0 {
        return false;
    }
    // Both draw passes visit every attached part. Reject non-weapons before
    // looking up the save slot, local actor, or Palico roster.
    let main = word(player + MODEL_PARTS + 4 * MAIN_WEAPON) == object;
    if !main && word(player + MODEL_PARTS + 4 * SUB_WEAPON) != object {
        return false;
    }
    if let Some(hunter) = rendered_hunter(player) {
        let weapon = usize::from(hunter.weapon);
        return (main || hunter.weapon != INSECT_GLAIVE)
            && preview_selection(hunter, weapon).is_none()
            && hide_selected_weapon(player, storage::visibility(hunter.slot, weapon))
            && !wardrobe::weapon_visibility(hunter);
    }
    main && palico::selection_for(player, MAIN_WEAPON)
        .is_some_and(|(_, choice)| choice == EMPTY_LOOK)
}

fn visibility(weapon: usize) -> Visibility {
    slots::current().map_or(Visibility::Shown, |slot| storage::visibility(slot, weapon))
}

fn hide_selected_weapon(player: u32, visibility: Visibility) -> bool {
    match visibility {
        Visibility::Shown => false,
        Visibility::AlwaysHidden => true,
        Visibility::HiddenWhileSheathed => {
            word(player + PLAYER_MODE) != 0 || byte(player + WEAPON_STATE) & WEAPON_DRAWN == 0
        }
    }
}

extern "C" fn draw_player_part(object: u32, view: u32) -> u32 {
    if hidden_weapon(object) {
        0
    } else {
        let draw: extern "C" fn(u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + DRAW_PLAYER_PART) };
        draw(object, view)
    }
}

fn install_part_draw(base: u32) -> bool {
    if word(base + DRAW_PLAYER_PART) != 0xea08_d864
        || word(base + DRAW_SHADOW) != 0xe92d_4ff0
        || PART_DRAW_SLOTS
            .iter()
            .any(|&slot| word(base + slot) != base + DRAW_PLAYER_PART)
    {
        return false;
    }
    let entry = (draw_player_part as *const () as u32).to_le_bytes();
    let patches = PART_DRAW_SLOTS.map(|slot| Patch::new(base + slot, &entry, true));
    if patches.iter().all(Patch::enabled) {
        // Keep the two vtable entries patched until game exit. The native draw
        // method still calls the shared renderer, where PostFX installs its hook.
        core::mem::forget(patches);
        forge::install_hook!(base, draw_shadow);
        true
    } else {
        false
    }
}

#[forge::hook(offset = 0x51_bed0)]
fn draw_shadow(object: u32, view: u32) -> u32 {
    if hidden_weapon(object) {
        0
    } else {
        original!(object, view)
    }
}

fn apply_palette(player: u32, part: u32, model: u16, palette: u8) {
    let object = word(player + MODEL_PARTS + 4 * part);
    if object == 0 || word(object + PART_MODEL) != u32::from(model) {
        return;
    }

    let base = BASE.load(Relaxed);
    let tables = word(base + EQUIPMENT_TABLES);
    if tables != 0 {
        let lookup: extern "C" fn(&mut u32, u32, u32) -> u32 =
            unsafe { core::mem::transmute(base + PALETTE_COLOR) };
        let mut color = 0;
        lookup(&mut color, tables, u32::from(palette));
        apply_material(player, part, color);
        log::debug!(
            "[free_transmog] render part {} model {} palette {} RGBA {:08x}",
            part,
            model,
            palette,
            color
        );
    }
}

fn apply_material(player: u32, part: u32, rgba: u32) {
    let object = word(player + MODEL_PARTS + 4 * part);
    if object != 0 {
        let apply: extern "C" fn(u32, &u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + MATERIAL_COLOR) };
        apply(object, &rgba, 3);
    }
}

#[forge::entry]
fn main() {
    let base = forge::mem::text_addr();
    if word(base + UPDATE) != 0xe92d_4ff0
        || word(base + UPDATE + 4) != 0xe24d_df59
        || word(base + REQUEST_MODEL) != 0xe92d_4070
        || word(base + REQUEST_MODEL + 4) != 0xe1a0_5001
        || word(base + RENDER_PART) != 0xe92d_48f0
        || word(base + RENDER_PART + 4) != 0xe24d_d008
        || word(base + RESET_PART_DISPLAY) != 0xe92d_4ff0
        || word(base + RESET_PART_DISPLAY + 4) != 0xe24d_d00c
        || word(base + EQUIPMENT_ENTRY) != 0xe92d_4070
        || word(base + RENDER_PALICO_PART) != 0xe92d_41f0
        || word(base + RENDER_PALICO_PART + 4) != 0xe24d_d008
        || word(base + PALETTE_COLOR) != 0xe92d_4830
        || word(base + MATERIAL_COLOR) != 0xe92d_4bf0
        || word(base + BARE_PART) != 0xe92d_4830
        || !slots::compatible(base)
    {
        error!("[free_transmog] unsupported or modified equipment model functions");
        return;
    }
    BASE.store(base, Relaxed);
    catalog::load_optional_models();
    let room_ready = room_service::install(base);
    pigment::install(base);
    let pigment_box_ready = room_ready && itembox::compatible(base);
    dye::init(base, pigment_box_ready);
    preview_camera::install(base);
    slots::install(base);
    forge::install_hook!(base, request_model);
    forge::install_hook!(base, render_part);
    forge::install_hook!(base, reset_part_display);
    forge::install_hook!(base, render_palico_part);
    WEAPON_HIDING.store(install_part_draw(base), Relaxed);
    if !WEAPON_HIDING.load(Relaxed) {
        log::warn!("[free_transmog] weapon hiding disabled: renderer has changed");
    }
    forge::install_hook!(base, update_equipment);
    if room_ready {
        appearance::install_help(base);
    }
    native_fusion::install(base, room_ready);
    if dye::enabled() {
        itembox::install(base);
    }
}
