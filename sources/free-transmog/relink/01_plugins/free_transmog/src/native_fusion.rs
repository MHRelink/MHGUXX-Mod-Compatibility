use core::sync::atomic::{AtomicBool, AtomicU32, Ordering::Relaxed};

use crate::{
    BASE, EQUIPMENT_ENTRY, EQUIPMENT_TABLES, UI_MANAGER,
    appearance::{put8, put16, put32, short},
    byte, word,
};

const EQUIP_BOX: u32 = 0x185_6fe8;
const SORTED_BOX_SLOTS: u32 = 220032;
const BOX_SELECTION_FLAGS: u32 = 236028;
const BOX_FUSION_RULES: u32 = 261100;
const TASK_SYSTEM: u32 = 0x212_6f48;
use crate::room_service::ROOM_UI;
const FUSION_BASE: u32 = 132;
const FUSION_SOURCE: u32 = 136;
// The equipment serializer includes this spare bit. Native equipment copies
// only transfer the two levels and type in the low fifteen bits.
const RETAINED_SOURCE: u16 = 0x8000;
const FUSION_LEVEL_MASK: u16 = 0x7c00;

static ENABLED: AtomicBool = AtomicBool::new(false);
static PARENT: AtomicU32 = AtomicU32::new(0);
static CHILD: AtomicU32 = AtomicU32::new(0);
static CONTEXT: AtomicU32 = AtomicU32::new(0);
static PANELS: AtomicU32 = AtomicU32::new(0);
static FLAGS: AtomicU32 = AtomicU32::new(0);
static PREVIEW_DETAILS: AtomicBool = AtomicBool::new(false);
static CHINESE: AtomicBool = AtomicBool::new(false);

macro_rules! native {
    ($offset:expr, $signature:ty) => {
        unsafe {
            core::mem::transmute::<usize, $signature>((BASE.load(Relaxed) + $offset) as usize)
        }
    };
}

pub(crate) fn enabled() -> bool {
    ENABLED.load(Relaxed)
}

pub(crate) fn owns_parent(ui: u32) -> bool {
    PARENT.load(Relaxed) == ui
}

fn panel_visibility(ui: u32, mask: u32, show: bool) {
    let offset = if show { 0x65_cba0 } else { 0x65_cc0c };
    let change = native!(offset, extern "C" fn(u32, u32));
    for index in 0..30 {
        if mask & (1 << index) != 0 {
            change(ui, index);
        }
    }
}

pub(crate) fn open(room: u32, chinese: bool) -> bool {
    let base = BASE.load(Relaxed);
    let manager = word(base + UI_MANAGER);
    let tasks = word(base + TASK_SYSTEM);
    if !enabled()
        || tasks == 0
        || manager == 0
        || word(manager + ROOM_UI) != room
        || CHILD.load(Relaxed) != 0
    {
        return false;
    }
    let child = native!(0x0_f248, extern "C" fn(u32, u32) -> u32)(0x200, 16);
    if child == 0 {
        return false;
    }
    native!(0x65_fcec, extern "C" fn(u32) -> u32)(child);
    let panel = crate::room_service::panel(room);
    let panels = u32::from(panel != 0 && byte(panel + 24) != 0);
    FLAGS.store(u32::from(short(manager + 408)), Relaxed);
    PANELS.store(panels, Relaxed);
    CHINESE.store(chinese, Relaxed);
    PARENT.store(room, Relaxed);
    CHILD.store(child, Relaxed);
    panel_visibility(room, panels, false);
    let setup = [0u32; 2];
    let registered = native!(
        0x3e_a218,
        extern "C" fn(u32, u32, u32, *const u32, u32) -> u32
    )(tasks, child, 0x18, setup.as_ptr(), 1);
    if registered == 0 {
        native!(0x66_549c, extern "C" fn(u32))(child);
        native!(0x65_fe10, extern "C" fn(u32))(child);
        return false;
    }
    log::info!("[free_transmog] opened native fusion UI {child:x}");
    true
}

pub(crate) fn close_for(room: u32) {
    if owns_parent(room) {
        PARENT.store(0, Relaxed);
        let child = CHILD.load(Relaxed);
        if child != 0 {
            native!(0x66_549c, extern "C" fn(u32))(child);
        }
    }
}

fn scope() -> Option<u32> {
    let ui = CONTEXT.load(Relaxed);
    (ui != 0 && ui == CHILD.load(Relaxed) && word(ui + 68) == 0).then_some(ui)
}

fn hunter_box() -> u32 {
    word(BASE.load(Relaxed) + EQUIP_BOX)
}

fn committing() -> Option<u32> {
    scope().filter(|&ui| byte(ui + 4) == 2 && byte(ui + 5) == 3)
}

fn fusion_rules(context: u32) -> bool {
    scope().is_some_and(|ui| context == ui + 128 || context == hunter_box() + BOX_FUSION_RULES)
}

fn text(zh: &'static core::ffi::CStr, en: &'static core::ffi::CStr) -> u32 {
    if CHINESE.load(Relaxed) { zh } else { en }.as_ptr() as u32
}

pub(crate) fn dialog_text(category: u32, group: u32, index: u32) -> Option<u32> {
    if category != 1 || group != 37 || CHILD.load(Relaxed) == 0 {
        return None;
    }
    match index {
        73 => Some(text(
            c"合成两件装备以改变外观。\n两件装备都会保留。",
            c"Fuse two pieces to change the appearance.\nBoth pieces are kept.",
        )),
        74 => Some(text(
            c"解除幻化并恢复装备的原始外观。",
            c"Remove the fusion and restore the original appearance.",
        )),
        23 => Some(text(
            c"请选择作为基础的装备。",
            c"Select the base equipment.",
        )),
        30 => Some(text(
            c"请选择同类装备作为外观来源。",
            c"Select an appearance source of the same equipment type.",
        )),
        43 => Some(text(
            c"免费合成所选装备？两件装备都会保留。",
            c"Fuse for free? Both pieces will be kept.",
        )),
        _ => None,
    }
}

fn valid_type(kind: u16) -> bool {
    matches!(kind, 1..=5 | 7..=11 | 13..=21)
}

fn equipment(box_: u32, index: u32) -> u32 {
    native!(0x14_3894, extern "C" fn(u32, u32, u32) -> u32)(box_, 0, index)
}

fn defined(record: u32) -> bool {
    if record == 0 {
        return false;
    }
    let kind = short(record + 4) & 31;
    let id = short(record + 6);
    let tables = word(BASE.load(Relaxed) + EQUIPMENT_TABLES);
    tables != 0
        && id != 0
        && valid_type(kind)
        && native!(EQUIPMENT_ENTRY, extern "C" fn(u32, u32, u32) -> u32)(
            tables,
            u32::from(kind),
            u32::from(id),
        ) != 0
}

fn retained(record: u32) -> bool {
    record != 0
        && valid_type(short(record + 4) & 31)
        && short(record + 8) != 0
        && short(record + 4) & RETAINED_SOURCE != 0
}

#[forge::hook(offset = 0x66_45cc)]
fn preview_details(ui: u32, first: u32, second: u32, mode: u32) -> u32 {
    let previous = PREVIEW_DETAILS.swap(ui == CHILD.load(Relaxed), Relaxed);
    let result = original!(ui, first, second, mode);
    PREVIEW_DETAILS.store(previous, Relaxed);
    result
}

#[forge::hook(offset = 0x0d_aeb8)]
fn preview_type(record: u32) -> u32 {
    if PREVIEW_DETAILS.load(Relaxed) && record != 0 && valid_type(short(record + 4) & 31) {
        1
    } else {
        original!(record)
    }
}

#[forge::hook(offset = 0x66_0314)]
fn update(ui: u32) -> u32 {
    if ui != CHILD.load(Relaxed) {
        return original!(ui);
    }
    CONTEXT.store(ui, Relaxed);
    let result = original!(ui);
    CONTEXT.store(0, Relaxed);
    if ui == CHILD.load(Relaxed) && byte(ui + 4) == 1 {
        if byte(ui + 342) != 2 || short(ui + 348) != 2 {
            put16(ui + 344, 0);
            if byte(ui + 341) >= 2 {
                put8(ui + 341, 1);
            }
        }
        put8(ui + 342, 2);
        put16(ui + 346, 1);
        put16(ui + 348, 2);
        put32(ui + 276, text(c"合成装备外观", c"Fuse Equipment"));
        put32(ui + 284, text(c"解除装备幻化", c"Remove Fusion"));
        put32(ui + 288, 0);
        put32(ui + 296, 0);
    }
    result
}

#[forge::hook(offset = 0x66_549c)]
fn close(ui: u32) -> u32 {
    let own = ui == CHILD.load(Relaxed);
    if own {
        CHILD.store(0, Relaxed);
    }
    let result = original!(ui);
    if own {
        let room = PARENT.swap(0, Relaxed);
        let manager = word(BASE.load(Relaxed) + UI_MANAGER);
        if room != 0
            && manager != 0
            && word(manager + ROOM_UI) == room
            && matches!(word(room + 12) & 7, 1 | 2)
        {
            put16(manager + 408, FLAGS.load(Relaxed) as u16);
            panel_visibility(room, PANELS.load(Relaxed), true);
            put32(room + 816, 9);
        }
    }
    result
}

#[forge::hook(offset = 0x14_0b7c)]
fn validity(context: u32, record: u32) -> u32 {
    if !fusion_rules(context) {
        return original!(context, record);
    }
    if defined(record) {
        original!(context, record) & !0x1a
    } else {
        0x1000
    }
}

#[forge::hook(offset = 0x14_0d60)]
fn pair(context: u32, base: u32, source: u32, first: u32, second: u32) -> u32 {
    if !fusion_rules(context) {
        return original!(context, base, source, first, second);
    }
    if defined(base) && defined(source) {
        original!(context, base, source, first, second) & !0x201a
    } else {
        0x1000
    }
}

#[forge::hook(offset = 0x14_1060)]
fn quote(context: u32, base: u32, source: u32, fee: u32, materials: u32) -> u32 {
    let result = original!(context, base, source, fee, materials);
    if scope().is_some_and(|ui| context == ui + 128) {
        put32(fee, 0);
        put16(materials + 2, 0);
    }
    result
}

#[forge::hook(offset = 0x14_1288)]
fn affordable(context: u32, base: u32, source: u32) -> u32 {
    if fusion_rules(context) {
        1
    } else {
        original!(context, base, source)
    }
}

#[forge::hook(offset = 0x54_ff80)]
fn consume(item: u32, quantity: i32) -> u32 {
    if quantity == 0 && committing().is_some() {
        0
    } else {
        original!(item, quantity)
    }
}

#[forge::hook(offset = 0x14_4590)]
fn equipped(box_: u32, index: u32) -> u32 {
    if committing().is_some_and(|ui| box_ == hunter_box() && index == word(ui + FUSION_SOURCE)) {
        0
    } else {
        original!(box_, index)
    }
}

#[forge::hook(offset = 0x14_8f00)]
fn fuse(box_: u32, domain: u32, first: u32, second: u32) -> u32 {
    if domain != 0
        || !committing().is_some_and(|ui| {
            box_ == hunter_box()
                && first == word(ui + FUSION_BASE)
                && second == word(ui + FUSION_SOURCE)
        })
    {
        return original!(box_, domain, first, second);
    }
    let target = equipment(box_, first);
    let source = equipment(box_, second);
    if first == second || !defined(target) || !defined(source) {
        return 0;
    }
    let flags = short(target + 4);
    let appearance = short(source + 4);
    if (flags ^ appearance) & 31 != 0 || short(target + 8) != 0 || short(source + 8) != 0 {
        return 0;
    }
    put16(target + 8, short(source + 6));
    put16(
        target + 4,
        (flags & !FUSION_LEVEL_MASK) | ((appearance << 5) & FUSION_LEVEL_MASK) | RETAINED_SOURCE,
    );
    native!(0x14_864c, extern "C" fn(u32, u32, u32) -> u32)(box_, domain, first);
    log::info!(
        "[free_transmog] fused type {} box {} <- {} (appearance {})",
        flags & 31,
        first,
        second,
        short(source + 6)
    );
    1
}

#[forge::hook(offset = 0x14_8e24)]
fn can_separate(box_: u32, domain: u32, sorted: u32, full: u32) -> u32 {
    if domain == 0 && sorted < 2000 && box_ == hunter_box() {
        let index = short(box_ + SORTED_BOX_SLOTS + 8 * sorted);
        if retained(equipment(box_, u32::from(index))) {
            return 1;
        }
    }
    original!(box_, domain, sorted, full)
}

#[forge::hook(offset = 0x14_9e6c)]
fn selection_flags(box_: u32, domain: u32, filter: u32, selected: u32) -> u32 {
    let result = original!(box_, domain, filter, selected);
    if domain == 0
        && filter == 12
        && scope().is_some_and(|ui| byte(ui + 4) == 3 && box_ == hunter_box())
    {
        for sorted in 0..2000 {
            let index = short(box_ + SORTED_BOX_SLOTS + 8 * sorted);
            if index == 0xffff {
                break;
            }
            if retained(equipment(box_, u32::from(index))) {
                put8(box_ + BOX_SELECTION_FLAGS + sorted, 1);
            }
        }
    }
    result
}

#[forge::hook(offset = 0x14_91e4)]
fn separate(box_: u32, domain: u32, index: u32) -> u32 {
    if domain == 0 && box_ == hunter_box() {
        let record = equipment(box_, index);
        if retained(record) {
            let flags = short(record + 4);
            put16(record + 4, flags & !(FUSION_LEVEL_MASK | RETAINED_SOURCE));
            put16(record + 8, 0);
            native!(0x14_864c, extern "C" fn(u32, u32, u32) -> u32)(box_, domain, index);
            log::info!("[free_transmog] removed retained-source fusion from box {index}");
            return index;
        }
    }
    original!(box_, domain, index)
}

fn in_hunter_box(record: u32) -> bool {
    let box_ = hunter_box();
    box_ != 0
        && record
            .checked_sub(box_ + 28)
            .is_some_and(|offset| offset < 2000 * 44 && offset % 44 == 0)
}

#[forge::hook(offset = 0x0d_adf0)]
fn copy_record(target: u32, source: u32) -> u32 {
    if !in_hunter_box(target) && !in_hunter_box(source) {
        return original!(target, source);
    }
    let marker = if retained(source) { RETAINED_SOURCE } else { 0 };
    let result = original!(target, source);
    let flags = short(target + 4);
    let desired = (flags & !RETAINED_SOURCE) | marker;
    if desired != flags {
        put16(target + 4, desired);
    }
    result
}

fn compatible(base: u32, anchors: &[(u32, u32)]) -> bool {
    if let Some(&(offset, _)) = anchors
        .iter()
        .find(|&&(at, opcode)| {
            let address = base + at;
            if word(address) == opcode {
                return false;
            }
            // The SDK shares equipment-record copying and two equipment table accessors.
            !match at {
                0x0d_adf0 => crate::chained_entry(address, 0xe1d0_30b4, 0xe281_c010),
                0x14_4590 => crate::chained_entry(address, 0xe1a0_4001, 0xe79f_0000),
                0x14_9e6c => crate::chained_entry(address, 0xe1a0_b003, 0xe1a0_9001),
                _ => false,
            }
        })
    {
        log::warn!("[free_transmog] native fusion: incompatible function at main+{offset:x}");
        false
    } else {
        true
    }
}

pub(crate) fn install(base: u32, room_ready: bool) {
    let retention = [(0x14_91e4, 0xe92d4bf0), (0x0d_adf0, 0xe92d4830)];
    if !compatible(base, &retention) {
        return;
    }
    // Keep existing saved fusions safe even when the custom menu cannot open.
    forge::install_hook!(base, separate);
    forge::install_hook!(base, copy_record);
    if !room_ready {
        return;
    }
    let anchors = [
        (0x66_0314, 0xe92d4830),
        (0x66_549c, 0xe3a01001),
        (0x14_0b7c, 0xe92d4070),
        (0x14_0d60, 0xe92d4ff0),
        (0x14_1060, 0xe92d41f0),
        (0x14_1288, 0xe92d4010),
        (0x54_ff80, 0xe92d4070),
        (0x14_4590, 0xe92d4070),
        (0x14_8f00, 0xe92d47f0),
        (0x14_8e24, 0xe92d4bf0),
        (0x14_9e6c, 0xe92d4ff0),
        (0x0_f248, 0xe92d4070),
        (0x65_fcec, 0xe92d4010),
        (0x3e_a218, 0xe92d4010),
        (0x66_45cc, 0xe92d4ff0),
        (0x0d_aeb8, 0xe1d000b4),
    ];
    if !compatible(base, &anchors) {
        return;
    }
    forge::install_hook!(base, update);
    forge::install_hook!(base, close);
    forge::install_hook!(base, validity);
    forge::install_hook!(base, pair);
    forge::install_hook!(base, quote);
    forge::install_hook!(base, affordable);
    forge::install_hook!(base, consume);
    forge::install_hook!(base, equipped);
    forge::install_hook!(base, fuse);
    forge::install_hook!(base, can_separate);
    forge::install_hook!(base, selection_flags);
    forge::install_hook!(base, preview_details);
    forge::install_hook!(base, preview_type);
    ENABLED.store(true, Relaxed);
}
