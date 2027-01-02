// Personal Start controllers only. Lower priority lets an active external
// loadout (including sunbreak-core) retain its own page before reaching us.
use crate::{OPEN, abi::*, bank::bank, controller::*, equipment};
static mut OWNER: u32 = 0;
pub fn install() -> bool {
    [
        (0x672b98, 2, "graded_status"),
        (0x67443c, 2, "graded_detail"),
        (0x672dac, 1, "graded_close"),
        (0x674794, 1, "graded_close"),
        (0x66e3ac, 1, "graded_close"),
    ]
    .into_iter()
    .all(|(a, p, n)| hook(a, p, -40, n))
}
pub fn clear() {
    unsafe {
        crate::sigil::cancel();
        OWNER = 0;
        OPEN = 0;
        crate::render::reset_pointer()
    }
}
pub fn tick() {
    unsafe {
        if OPEN != 0 {
            if state().hold == 0 {
                clear()
            } else {
                state().hold -= 1;
            }
        }
    }
}
unsafe fn page(c: i32, view: u8) {
    let o = rm_call_arg(c, 0);
    let which = if view == STATS { 3 } else { 4 };
    if !bank().ready() || bank().vanilla || !valid(o) || word(o + 88) != 0 || matches!(OPEN, 1 | 2)
    {
        if OWNER == o && OPEN >= 3 {
            clear()
        }
        rm_call_next(c);
        return;
    }
    if OWNER != o || OPEN != which {
        if !equipment::inspect() {
            rm_call_next(c);
            return;
        }
        OWNER = o;
        OPEN = which;
        show(view);
        call(0x65e794, 0, 0, 0, 0);
        log(if view == STATS {
            "Graded: personal status"
        } else {
            "Graded: equipment details"
        });
    } else if handle(screen_key()) {
        clear();
        if view == STATS {
            call(0x65e794, 0, 0, 0, 0);
        }
        sound(2);
        call(if view == STATS { 0x672dac } else { 0x674794 }, o, 0, 0, 0);
        rm_call_skip(c, 2);
        return;
    }
    rm_call_skip(c, 0);
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_status(c: i32) {
    page(c, STATS)
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_detail(c: i32) {
    page(c, DETAIL)
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_close(c: i32) {
    if OPEN >= 3 && OWNER == rm_call_arg(c, 0) {
        clear()
    }
}
