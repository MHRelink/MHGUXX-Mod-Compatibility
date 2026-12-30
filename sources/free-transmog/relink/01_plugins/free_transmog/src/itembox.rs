use crate::{chained_entry, dye, word};

const UPDATE: u32 = 0x71_3db8;

// The native item box supplies the pigment panel only while the room menu owns it.
#[forge::hook(offset = 0x71_3db8)]
fn item_box_update(ui: u32) -> u32 {
    if !dye::is_carrier(ui) {
        return original!(ui);
    }
    if dye::carrier_ready(ui) {
        return 0;
    }
    let result = original!(ui);
    dye::initialize_carrier(ui);
    result
}

pub(crate) fn compatible(base: u32) -> bool {
    let entry = base + UPDATE;
    (word(entry) == 0xe92d_4070 && word(entry + 4) == 0xe1a0_4000)
        || chained_entry(entry, 0xebfd_2708, 0xe1a0_5000)
}

pub(crate) fn install(base: u32) {
    forge::install_hook!(base, item_box_update);
}
