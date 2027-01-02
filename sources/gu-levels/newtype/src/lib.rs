#![no_std]
#![allow(unsafe_op_in_unsafe_fn, dead_code)]
mod abi;
mod appraisal;
mod bank;
mod catalog;
mod controller;
mod delivery;
mod equipment;
mod forge;
mod framework;
mod gesture;
mod icons;
mod melding;
mod menu;
mod picker;
mod rules;
fn opened() -> bool {
    unsafe { OPEN != 0 }
}
mod render;
mod sigil;
mod smith;
mod status;
mod talisman;
mod view;
use abi::*;
use core::alloc::{GlobalAlloc, Layout};
use core::ptr::addr_of_mut;
extern crate alloc;

// Canvas allocations are frame-local. Never store pointers to them in gameplay state.
struct FramePool;
static mut POOL: [u8; 768 * 1024] = [0; 768 * 1024];
static mut USED: usize = 0;
unsafe impl GlobalAlloc for FramePool {
    unsafe fn alloc(&self, l: Layout) -> *mut u8 {
        let start = addr_of_mut!(POOL) as usize;
        let p = (start + USED + l.align() - 1) & !(l.align() - 1);
        if p + l.size() > start + 768 * 1024 {
            return core::ptr::null_mut();
        }
        USED = p + l.size() - start;
        p as *mut u8
    }
    unsafe fn dealloc(&self, _p: *mut u8, _l: Layout) {}
}
#[global_allocator]
static ALLOC: FramePool = FramePool;
#[panic_handler]
fn panic(_info: &core::panic::PanicInfo) -> ! {
    log("Graded: invariant failure");
    core::arch::wasm32::unreachable()
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_rmod_init() -> i32 {
    let rc = rmod_init();
    if rc != 0 {
        return rc;
    }
    let name = "graded_hud";
    if rm_hud_add(name.as_ptr(), name.len()) <= 0 {
        return 1;
    }

    if !status::install() {
        return 1;
    }
    for (offset, phase, prio, name) in [
        (0xddd48, 3, 40, "graded_piece"),
        (0x6dd228, 2, 40, "graded_melding"),
        (0x3850b0, 3, 40, "graded_appraisal_screen"),
        (0x143160, 3, 40, "graded_appraise"),
        (0x1421b4, 3, 40, "graded_appraise"),
        (0x143aa8, 3, 40, "graded_swap"),
        (0x143390, 3, 40, "graded_remove"),
    ] {
        if !hook(offset, phase, prio, name) {
            return 1;
        }
    }
    log("Graded equipment | integrated GU menus and independent bank");
    0
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_frame(c: i32) {
    frame(c);
    appraisal::tick();
    melding::tick();
    picker::tick();
    smith::tick();
    equipment::tick();
    status::tick()
}
static mut OPEN: u32 = 0;
fn close_all() {
    appraisal::reset();
    delivery::reset();
    melding::reset();
    picker::reset();
    smith::reset();
    status::clear();
    equipment::reset()
}
fn appraisal_notice(m: bank::Mount) {
    use core::fmt::Write;
    struct Message([u8; 192], usize);
    impl Write for Message {
        fn write_str(&mut self, text: &str) -> core::fmt::Result {
            let end = self.1 + text.len();
            self.0
                .get_mut(self.1..end)
                .ok_or(core::fmt::Error)?
                .copy_from_slice(text.as_bytes());
            self.1 = end;
            Ok(())
        }
    }
    let mut s = Message([0; 192], 0);
    let _ = write!(
        s,
        "新版护石  {} Lv.{}",
        catalog::tree(m.charm[0].tree).name,
        m.charm[0].level
    );
    if m.charm[1].tree != 0 {
        let _ = write!(
            s,
            " · {} Lv.{}",
            catalog::tree(m.charm[1].tree).name,
            m.charm[1].level
        );
    }
    let _ = write!(
        s,
        "  孔位 {} / {} / {}",
        m.grades[0], m.grades[1], m.grades[2]
    );
    notice(core::str::from_utf8(&s.0[..s.1]).unwrap_or("护石已鉴定"))
}
fn sale() {
    if !sigil::ready() {
        notice("纹章箱暂不可用");
        return;
    }
    unsafe {
        OPEN = 1;
    }
    controller::show(controller::SALE);
    sound(6)
}
fn open(smith: bool) {
    unsafe {
        if !bank::bank().ready() {
            notice("分级珠库未就绪");
            return;
        }
        let previous = bank::bank().vanilla;
        if !smith {
            equipment::set_mode(false);
            delivery::request();
            delivery::tick()
        }
        let ok = if smith {
            forge::start()
        } else {
            equipment::inspect()
        };
        if !ok {
            if !smith {
                equipment::set_mode(previous)
            }
            notice("未能打开当前猎人的装备");
            return;
        }
        OPEN = if smith { 2 } else { 1 };
        controller::show(if smith {
            controller::SMITH
        } else {
            controller::GEAR
        });
        sound(6);
        #[cfg(diagnostics)]
        {
            if !smith {
                let t = equipment::sheet();
                for p in t.pieces {
                    log(&alloc::format!(
                        "GPart {} {} {} {} {} {:?} {:?} name={}",
                        p.idx,
                        p.m.key.kind,
                        p.m.key.id,
                        p.rarity,
                        p.level,
                        p.m.grades,
                        p.inherent.map(|x| (x.tree, x.level)),
                        p.title()
                    ))
                }
                log(&alloc::format!(
                    "GStats {:?} Effects {:?}",
                    t.stats,
                    t.applied
                ));
            } else {
                let b = forge::bench();
                log(&alloc::format!(
                    "GStore {}z {} recipes {} possible free={}",
                    b.money,
                    b.unlocked.iter().filter(|&&x| x).count(),
                    b.possible.iter().filter(|&&x| x).count(),
                    b.free
                ));
                for (i, j) in catalog::CATALOG
                    .iter()
                    .enumerate()
                    .filter(|(i, _)| b.possible[*i])
                    .take(3)
                {
                    let q = forge::quote(i as u16 + 1);
                    log(&alloc::format!(
                        "GPrice {} {} {} {} {:?}",
                        i,
                        j.name,
                        q.fee,
                        q.names[0].text(),
                        q.owned
                    ));
                }
            }
        }
    }
}
fn update(raw: u32) {
    if controller::handle(raw) {
        status::clear();
        sound(2)
    }
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn graded_hud(w: f32, h: f32, menu: i32) {
    if menu != 0 {
        gesture::reset();
        return;
    }
    USED = 0;
    if OPEN == 0 {
        if let Some(preview) = appraisal::current() {
            let panel = view::quest(preview);
            render::overlay(w, h, &panel);
        } else if let Some(s) = melding::current() {
            let panel = view::pot(s);
            render::overlay(w, h, &panel);
        } else if let Some(s) = smith::current() {
            let panel = view::smith(s);
            render::overlay(w, h, &panel);
        } else if let Some(p) = picker::current() {
            let panel = view::picker(p);
            render::overlay(w, h, &panel);
        }
        return;
    }
    let c = view::draw(controller::state());
    render::draw(w, h, &c);
}
