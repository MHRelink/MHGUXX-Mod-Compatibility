use core::{ffi::CStr, sync::atomic::Ordering::Relaxed};

use crate::{BASE, SESSION, UI_MANAGER, appearance, byte, chained_entry, native_fusion, word};
use appearance::{CANCEL, CONFIRM, PAGE_SIZE, SELECTOR, short};

pub(crate) const ROOM_UI: u32 = 400;
const ROOT_STATE: u32 = 60;
const SELECTOR_TOTAL: u32 = 20;
const STOCK_FLAGS: u32 = 68;
const ROOM_VTABLE: u32 = 0x177_e3d0;
const PANEL_VTABLE: u32 = 0x177_5d68;
const ENTRY: (&CStr, &CStr) = (c"自由幻化", c"Equipment Appearance");

fn current_room() -> u32 {
    let manager = word(BASE.load(Relaxed) + UI_MANAGER);
    if manager == 0 {
        0
    } else {
        word(manager + ROOM_UI)
    }
}

pub(crate) fn panel(ui: u32) -> u32 {
    let children = word(ui + 52);
    if children != 0 && word(ui + 48) != 0 {
        let panel = word(children);
        if panel != 0
            && word(panel) == BASE.load(Relaxed) + PANEL_VTABLE
            && word(panel + 84) == ui + SELECTOR
            && word(panel + 92) == PAGE_SIZE as u32
        {
            return panel;
        }
    }
    0
}

fn stock_rows(ui: u32) -> usize {
    (0..PAGE_SIZE)
        .filter(|&i| matches!(byte(ui + STOCK_FLAGS + i as u32), 0 | 2))
        .count()
}

fn chinese() -> bool {
    let base = BASE.load(Relaxed);
    let strings = word(base + 0x189_9220);
    if strings == 0 {
        return false;
    }
    let lookup: extern "C" fn(u32, u32, u32, u32) -> *const core::ffi::c_char =
        unsafe { core::mem::transmute(base + 0x55_bac0) };
    let label = lookup(strings, 1, 2, 24);
    !label.is_null() && unsafe { CStr::from_ptr(label) } == c"道具箱"
}

fn visible(panel: u32, rows: usize) {
    if word(panel + 100) != rows as u32 {
        let set: extern "C" fn(u32, u32) =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + 0x5c_5500) };
        set(panel, rows as u32);
    }
}

fn text(panel: u32, node: u32, style: u32, label: &CStr) {
    let set: extern "C" fn(u32, u32, u32, *const core::ffi::c_char) =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + 0x56_ea08) };
    set(panel, node, style, label.as_ptr());
}

fn row(panel: u32, index: usize, label: &CStr, focused: bool) {
    let base = BASE.load(Relaxed);
    let nodes = word(panel + 112);
    if nodes == 0 {
        return;
    }
    let node = word(nodes + 4 * index as u32);
    let color: extern "C" fn(u32, u32, u32, u32) -> u32 =
        unsafe { core::mem::transmute(base + 0x55_0354) };
    let paint: extern "C" fn(u32, u32, u32, u32) =
        unsafe { core::mem::transmute(base + 0x56_e6fc) };
    text(panel, node, 1, label);
    paint(panel, node, 1, color(1, u32::from(focused), 0, 0));
}

#[forge::hook(offset = 0x78_a7a8)]
fn update(ui: u32) -> u32 {
    if ui != current_room() || word(ui) != BASE.load(Relaxed) + ROOM_VTABLE {
        return original!(ui);
    }
    if native_fusion::owns_parent(ui) {
        return 0;
    }
    let session = word(BASE.load(Relaxed) + SESSION);
    let local = (session != 0 && byte(session + 77) == 1)
        .then(appearance::room_player)
        .flatten();
    let (pressed, repeat) = appearance::input();
    if appearance::update_room(ui, local, pressed, repeat) {
        return 0;
    }

    let selector = ui + SELECTOR;
    let was_root = word(ui + ROOT_STATE) == 1 && panel(ui) != 0;
    if was_root {
        let stock = stock_rows(ui);
        let focus = appearance::selector_index(selector);
        let extended = usize::from(short(selector + SELECTOR_TOTAL)) == stock + 1;
        if extended && focus == stock && pressed & CONFIRM != 0 {
            if let Some(h) = local {
                appearance::open_room(ui, h, chinese());
                appearance::play_sound(1);
            }
            return 0;
        }
        if extended && (local.is_none() || pressed & (CONFIRM | CANCEL) != 0) && stock != 0 {
            appearance::setup_selector(selector, stock, stock, focus.min(stock - 1));
        }
    }
    let result = original!(ui);
    if word(ui + ROOT_STATE) == 1 && local.is_some() && panel(ui) != 0 {
        let stock = stock_rows(ui);
        if usize::from(short(selector + SELECTOR_TOTAL)) != stock + 1 {
            let focus = appearance::selector_index(selector).min(stock);
            appearance::setup_selector(selector, (stock + 1).min(PAGE_SIZE), stock + 1, focus);
        }
        if appearance::selector_index(selector) == stock {
            appearance::help(
                66,
                chinese(),
                (
                    c"选择猎人、猎猫或随从猫的装备外观。",
                    c"Change hunter, Prowler or Palico equipment appearance.",
                ),
            );
        }
    }
    result
}

#[forge::hook(offset = 0x78_a784)]
fn close(ui: u32) -> u32 {
    native_fusion::close_for(ui);
    appearance::dismiss_room(ui);
    original!(ui)
}

#[forge::hook(offset = 0x62_691c)]
fn draw(widget: u32) -> u32 {
    let result = original!(widget);
    let ui = current_room();
    if ui == 0 || word(ui + ROOT_STATE) != 1 || panel(ui) != widget {
        return result;
    }
    let selector = ui + SELECTOR;
    let cursor = usize::from(byte(selector + 13));
    let page = usize::from(short(selector + 16));
    if let Some(labels) = appearance::room_labels(ui, page * PAGE_SIZE) {
        let count = labels.iter().flatten().count();
        visible(widget, count);
        let heading =
            appearance::room_heading(ui).unwrap_or_else(|| appearance::localized(chinese(), ENTRY));
        text(widget, 14, 3, heading);
        for (index, label) in labels.into_iter().enumerate() {
            if let Some(label) = label {
                row(widget, index, label, index == cursor);
            }
        }
    } else {
        let stock = stock_rows(ui);
        let extended = usize::from(short(selector + SELECTOR_TOTAL)) == stock + 1;
        if !extended || page == 0 && stock == PAGE_SIZE {
            visible(widget, stock);
        } else if let Some(index) = stock
            .checked_sub(page * PAGE_SIZE)
            .filter(|&i| i < PAGE_SIZE)
        {
            visible(widget, index + 1);
            row(
                widget,
                index,
                appearance::localized(chinese(), ENTRY),
                cursor == index,
            );
        }
    }
    result
}

pub(crate) fn install(base: u32) -> bool {
    // Room Service shares the stock list renderer, with its own panel and input state.
    let anchors = [
        (0x78_a7a8, 0xe92d_4bf0, 0xe24d_d008),
        (0x78_a784, 0xe92d_4800, 0xe3a0_1001),
        (0x62_691c, 0xe92d_4ff0, 0xe24d_d00c),
        (0x5c_5500, 0xe92d_4830, 0xe1a0_2001),
        (0x56_ea08, 0xe92d_4070, 0xe1a0_6000),
        (0x54_ee98, 0xe92d_4ff0, 0xe24d_d00c),
    ];
    if let Some((offset, _, _)) = anchors.into_iter().find(|&(offset, first, second)| {
        let address = base + offset;
        let stock = word(address) == first && word(address + 4) == second;
        // GU Training hooks the room update. The Frontier SDK hooks selector input.
        let chained = match offset {
            0x78_a7a8 => chained_entry(address, 0xe1a0_8000, 0xe598_203c),
            0x54_ee98 => chained_entry(address, 0xe1a0_4000, 0xe1a0_8001),
            _ => false,
        };
        !stock && !chained
    }) {
        log::warn!("[free_transmog] room service entry unavailable at main+{offset:x}");
        return false;
    }
    forge::install_hook!(base, close);
    forge::install_hook!(base, draw);
    forge::install_hook!(base, update);
    log::info!("[free_transmog] room service appearance entry ready");
    true
}
