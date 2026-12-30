use core::sync::atomic::{AtomicBool, AtomicU32, AtomicU64, Ordering::Relaxed};

use crate::{
    BASE, Hunter, UI_MANAGER, WEAPON_COUNT, appearance::put32, byte, hunter, pigment,
    refresh_category, storage, word,
};

const INIT_PIGMENT: u32 = 0x72_91cc;
const UPDATE_PIGMENT: u32 = 0x71_e780;
const CLOSE_PIGMENT: u32 = 0x71_d1e0;
const COMMIT_PIGMENT: u32 = 0x72_a428;
const OPEN_BOX: u32 = 0x55_e854;
const CLOSE_UI: u32 = 0x65_c9d4;
const VILLAGE: u32 = 0x189_79f0;
const INPUT_MANAGER: u32 = 0x188_c670;
const SHOW_CHILD: u32 = 0x65_cba0;
const HIDE_CHILD: u32 = 0x65_cc0c;
const CREATE_LOOK_KIND: u32 = 148;
const PIGMENT_STATE: u32 = 152;
const SWATCH_ACCEPTED: u32 = 201;
const PIGMENT_SLOT: u32 = 236;
const BOX_UI: u32 = 352;
const BOX_STATE: u32 = 64;

static CARRIER: AtomicU32 = AtomicU32::new(0);
static CARRIER_READY: AtomicU32 = AtomicU32::new(0);
static ENABLED: AtomicBool = AtomicBool::new(false);
static NATIVE_EDIT: AtomicU32 = AtomicU32::new(0);
static PREVIEW_OWNER: AtomicU32 = AtomicU32::new(0);
static PREVIEW: [AtomicU64; pigment::PARTS] =
    [const { AtomicU64::new(pigment::Color::INHERIT.pack()) }; pigment::PARTS];
static COMMITTED: AtomicBool = AtomicBool::new(false);

pub(crate) fn enabled() -> bool {
    ENABLED.load(Relaxed)
}

pub(crate) fn init(base: u32, box_ready: bool) {
    let compatible = box_ready
        && pigment::ready()
        && word(base + COMMIT_PIGMENT) == 0xe92d_4070
        && word(base + COMMIT_PIGMENT + 4) == 0xe24d_d010
        && [
            (INIT_PIGMENT, 0xe92d_4ff0),
            (UPDATE_PIGMENT, 0xe92d_41f0),
            (CLOSE_PIGMENT, 0xe92d_4010),
            (OPEN_BOX, 0xe92d_4070),
            (CLOSE_UI, 0xe92d_4070),
            (SHOW_CHILD, 0xe92d_4010),
            (HIDE_CHILD, 0xe92d_4010),
        ]
        .into_iter()
        .all(|(offset, opcode)| word(base + offset) == opcode);
    ENABLED.store(compatible, Relaxed);
    if compatible {
        forge::install_hook!(base, commit);
    } else {
        log::warn!("[free_transmog] armor pigment disabled: item box or pigment menu has changed");
    }
}

pub(crate) fn native_editing(player: u32) -> bool {
    player != 0 && NATIVE_EDIT.load(Relaxed) == player
}

pub(crate) fn preview(player: u32, part: usize) -> Option<pigment::Color> {
    (PREVIEW_OWNER.load(Relaxed) == player)
        .then(|| pigment::Color::unpack(PREVIEW[part].load(Relaxed)))
}

fn preview_colors(player: u32, colors: pigment::Colors) {
    for (value, color) in PREVIEW.iter().zip(colors) {
        value.store(color.pack(), Relaxed);
    }
    PREVIEW_OWNER.store(player, Relaxed);
}

fn with_native_editor(h: Hunter, action: impl FnOnce() -> bool) -> (bool, pigment::Colors) {
    let snapshot = pigment::EditorColors::begin(h.dye_equip, storage::current_colors(h.slot));
    NATIVE_EDIT.store(h.address, Relaxed);
    let active = action();
    let preview = pigment::native_colors(h.dye_equip);
    drop(snapshot);
    NATIVE_EDIT.store(0, Relaxed);
    // GU's palette can tint all five live materials in a single call, even
    // without an equipment refresh. Resolve covered parts from the restored
    // native fields, while retaining the user's changes for the base look.
    if !crate::wardrobe::switching(h) {
        let render: extern "C" fn(u32, u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + crate::RENDER_PART) };
        for part in 0..pigment::PARTS as u32 {
            if crate::wardrobe::covered(h.address, part) && crate::part_idle(h.address, part) {
                render(h.address, part, 0);
            }
        }
    }
    (active, preview)
}

// Only accept operations in the temporary pigment carrier. Highlighting a
// swatch also changes the native scratch colors, but never calls this function.
#[forge::hook(offset = 0x72_a428)]
fn commit(ui: u32, part: u32) -> u32 {
    let result = original!(ui, part);
    if is_carrier(ui) && NATIVE_EDIT.load(Relaxed) != 0 && byte(ui + SWATCH_ACCEPTED) != 0 {
        COMMITTED.store(true, Relaxed);
    }
    result
}

fn open(box_ui: u32) {
    put32(box_ui + CREATE_LOOK_KIND, 4);
    put32(box_ui + PIGMENT_STATE, 0);
    put32(box_ui + PIGMENT_SLOT, 0);
    let init: extern "C" fn(u32, u32, u32) =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + INIT_PIGMENT) };
    init(box_ui, 0, 0);
    child_visibility(box_ui, false);
}

fn update(box_ui: u32, ignored: u32) -> bool {
    let base = BASE.load(Relaxed);
    let update: extern "C" fn(u32) -> u32 = unsafe { core::mem::transmute(base + UPDATE_PIGMENT) };
    let kept = [27636, 27644, 27700];
    let input = if ignored != 0 {
        word(base + INPUT_MANAGER)
    } else {
        0
    };
    let mut original = [0; 3];
    if input != 0 {
        for (i, offset) in kept.into_iter().enumerate() {
            original[i] = word(input + offset);
            put32(input + offset, original[i] & !ignored);
        }
    }
    let active = update(box_ui) != 0;
    if input != 0 {
        for (i, offset) in kept.into_iter().enumerate() {
            put32(input + offset, original[i]);
        }
    }
    if active {
        return true;
    }
    let close: extern "C" fn(u32) =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + CLOSE_PIGMENT) };
    close(box_ui);
    false
}

pub(crate) fn open_for_room(room: u32) -> bool {
    let base = BASE.load(Relaxed);
    let manager = word(base + UI_MANAGER);
    let village = word(base + VILLAGE);
    if manager == 0 || village == 0 || word(manager + BOX_UI) != 0 {
        return false;
    }
    let mode = word(village + 480);
    let pending_mode = word(village + 484);
    let open_box: extern "C" fn(u32, u32, u32, u32, u32) -> u32 =
        unsafe { core::mem::transmute(base + OPEN_BOX) };
    // The outside-box variant owns the stock color widgets without
    // changing the village NPC and camera state.
    open_box(manager, 0, 0, 0, 1);
    put32(village + 480, mode);
    put32(village + 484, pending_mode);
    let box_ui = word(manager + BOX_UI);
    if box_ui == 0 {
        return false;
    }
    CARRIER.store(box_ui, Relaxed);
    CARRIER_READY.store(0, Relaxed);
    child_visibility(room, false);
    true
}

pub(crate) fn is_carrier(ui: u32) -> bool {
    CARRIER.load(Relaxed) == ui
}

pub(crate) fn carrier_ready(ui: u32) -> bool {
    CARRIER_READY.load(Relaxed) == ui
}

pub(crate) fn initialize_carrier(ui: u32) {
    if word(ui + BOX_STATE) == 1
        && let Some(h) = hunter(None).filter(|h| h.in_town)
    {
        let (_, colors) = with_native_editor(h, || {
            open(ui);
            true
        });
        preview_colors(h.address, colors);
        CARRIER_READY.store(ui, Relaxed);
    }
}

pub(crate) enum State {
    Editing,
    Closed,
    SaveFailed,
}

pub(crate) fn update_carrier(ignored: u32) -> State {
    let ui = CARRIER.load(Relaxed);
    let manager = word(BASE.load(Relaxed) + UI_MANAGER);
    if ui == 0 || manager == 0 || word(manager + BOX_UI) != ui {
        return State::Closed;
    }
    if !carrier_ready(ui) {
        return State::Editing;
    }
    let Some(h) = hunter(None).filter(|h| h.in_town && h.address == PREVIEW_OWNER.load(Relaxed))
    else {
        return State::Closed;
    };
    // The part list's reset shortcut applies the defaults directly, without
    // passing through the swatch confirmation callback.
    let before_reset = (word(ui + PIGMENT_STATE) == 0).then(|| {
        let mut colors = storage::current_colors(h.slot);
        pigment::missing_from(&mut colors, pigment::native_colors(h.dye_equip));
        colors
    });
    COMMITTED.store(false, Relaxed);
    let (active, colors) = with_native_editor(h, || update(ui, ignored));
    let changed =
        COMMITTED.swap(false, Relaxed) || before_reset.is_some_and(|before| before != colors);
    if changed && !storage::choose_colors(h.slot, colors) {
        return State::SaveFailed;
    }
    preview_colors(h.address, colors);
    if active {
        State::Editing
    } else {
        State::Closed
    }
}

pub(crate) fn close_carrier(room: u32) {
    let ui = CARRIER.swap(0, Relaxed);
    CARRIER_READY.store(0, Relaxed);
    if PREVIEW_OWNER.swap(0, Relaxed) != 0 {
        for part in 0..pigment::PARTS {
            refresh_category(WEAPON_COUNT + part);
        }
    }
    let manager = word(BASE.load(Relaxed) + UI_MANAGER);
    if ui != 0 && manager != 0 && word(manager + BOX_UI) == ui {
        let close: extern "C" fn(u32) =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + CLOSE_UI) };
        close(ui);
    }
    if room != 0 && manager != 0 && word(manager + crate::room_service::ROOM_UI) == room {
        child_visibility(room, true);
    }
}

fn child_visibility(owner: u32, show: bool) {
    let set: extern "C" fn(u32, u32) = unsafe {
        core::mem::transmute(BASE.load(Relaxed) + if show { SHOW_CHILD } else { HIDE_CHILD })
    };
    set(owner, 0);
}
