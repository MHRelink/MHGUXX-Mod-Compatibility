//! Add graded fitting/crafting and a separate sigil sale row. The native cursor
//! only ever receives native indices. Existing Wystone and Sigil commands
//! retain their own controllers, and only the inserted row consumes A.
use crate::{OPEN, abi::*, bank::bank, equipment, open, update};

#[derive(Clone, Copy, Default)]
struct Root {
    owner: u32,
    smith: bool,
    stone: bool,
    extra: bool,
}
static mut ROOT: Root = Root {
    owner: 0,
    smith: false,
    stone: false,
    extra: false,
};
impl Root {
    fn decoration(self) -> u32 {
        if self.stone || self.smith { 3 } else { 2 }
    }
    fn sigil(self) -> u32 {
        if self.stone { 7 } else { 3 }
    }
    fn inserted(self, i: u32) -> bool {
        i == self.decoration() || !self.smith && i == self.sigil()
    }
    fn cursor(self) -> u32 {
        self.owner + if self.smith { 8036 } else { 336 }
    }
    fn attached(self) -> bool {
        self.owner != 0 && local(MENU) == self.owner && flag(MENU + 44) == self.smith
    }
    fn main(self) -> bool {
        self.owner != 0 && (!self.attached() || !flag(MENU + 45))
    }
    fn row(self) -> u32 {
        if self.attached() {
            local(MENU + 16)
        } else {
            byte(self.cursor() + 13) as u32
        }
    }
    fn visual(self) -> u32 {
        let i = self.row();
        i + (i > self.decoration()) as u32
            + (!self.smith && i > self.sigil()) as u32
            + (self.extra && self.inserted(i)) as u32
    }
}

#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_cursor_move(id: i32) {
    let r = ROOT;
    if !r.main() || !r.attached() || rm_call_arg(id, 0) != r.cursor() || !flag(MENU + 64) {
        cursor_move(id);
        return;
    }
    let old = r.row();
    let old_top = local(MENU + 20);
    let native = byte(r.cursor() + 13);
    cursor_move(id);
    let to = r.row();
    if old == to {
        return;
    }
    let last = if r.smith {
        4
    } else if r.stone {
        7
    } else {
        6
    };
    let down = to == (old + 1) % (last + 1);
    let up = old == (to + 1) % (last + 1);
    if r.inserted(old) && (!r.extra && down || r.extra && up) {
        put(MENU + 16, old);
        put(MENU + 20, old_top);
        write(r.cursor() + 13, &[native]);
        ROOT.extra = !r.extra;
    } else {
        ROOT.extra = up && r.inserted(to);
    }
}

unsafe fn controller(id: i32, smith: bool) {
    let o = rm_call_arg(id, 0);
    let valid = valid(o) && if smith { f206(o) != 0 } else { f209(o) != 0 };
    if !valid || ROOT.owner != o || ROOT.smith != smith {
        if matches!(OPEN, 1 | 2) {
            crate::status::clear()
        }
        ROOT = Root {
            owner: if valid { o } else { 0 },
            smith,
            stone: valid && !smith && byte(o + 350) == 7,
            extra: false,
        };
    }
    if valid && ROOT.main() {
        let key = screen_key();
        if matches!(OPEN, 1 | 2) {
            update(key);
            rm_call_skip(id, 0);
            return;
        }
        let d = ROOT.decoration();
        if key & A != 0
            && key & B == 0
            && ROOT.inserted(ROOT.row())
            && call(0x65d9e8, o, 0, 0, 0) == 0
        {
            if !smith && ROOT.row() != d {
                if ROOT.extra && ROOT.attached() {
                    crate::sale();
                    rm_call_skip(id, 0);
                    return;
                }
                gear_ctrl(id);
                return;
            }
            if ROOT.extra && ROOT.attached() {
                open(smith);
                rm_call_skip(id, 0);
                return;
            }
            if !smith && bank().ready() {
                equipment::set_mode(true);
            }
        }
    }
    if smith { smith_ctrl(id) } else { gear_ctrl(id) }
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_gear_ctrl(id: i32) {
    let o = rm_call_arg(id, 0);
    controller(id, false);
    crate::picker::observe(o)
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_smith_ctrl(id: i32) {
    let o = rm_call_arg(id, 0);
    controller(id, true);
    crate::smith::observe(o)
}
unsafe fn text(i: u32, s: &str) -> u32 {
    f214(i, s.as_ptr(), 0)
}
#[unsafe(no_mangle)]
pub unsafe extern "C" fn wrap_draw_gear(id: i32) {
    draw_gear(id);
    let r = ROOT;
    if r.smith || !r.main() || !r.attached() {
        return;
    }
    let p = rm_call_arg(id, 0);
    if word(p + 152) != 0
        || word(p + 84) != r.owner + 300
        || word(p + 156) != 3
        || word(p + 36) == 0
        || word(p + 180) == 0
        || f209(r.owner) == 0
    {
        return;
    }
    let selected = r.visual();
    let slots = if r.stone { 7 } else { 6 };
    let top = selected.saturating_sub(slots - 1);
    let d = r.decoration();
    let messages = global(25793056);
    if !valid(messages) {
        return;
    }
    for (k, &widget) in [18, 19, 20, 21, 29, 30, 32]
        .iter()
        .take(slots as usize)
        .enumerate()
    {
        let v = top + k as u32;
        let classic = v - (v > d) as u32 - (v > r.sigil() + 1) as u32;
        let (ptr, enabled) = if v == d + 1 {
            (text(2, "分级装饰品\0"), 1)
        } else if v == r.sigil() + 2 {
            (text(4, "出售纹章\0"), 1)
        } else if classic == r.sigil() {
            (f214(0, 264394 as *const u8, 0), 1)
        } else if r.stone && classic == 2 {
            (text(3, "选择抗龙石\0"), 1)
        } else {
            let n = classic - ((r.stone && classic > 2) || (!r.stone && classic > 3)) as u32;
            if n > 5 {
                continue;
            }
            let msg = local(274752 + 4 * n as usize);
            (
                call(5618368, messages, 1, 22, msg),
                (byte(p + 173 + n) != 0) as i32,
            )
        };
        f218(p, widget, ptr, (v == selected) as i32, enabled)
    }
    if selected == r.sigil() + 2 {
        f215(text(15, "出售未装备的纹章，查看效果和卖价。\0"))
    } else if selected == d + 1 {
        f215(text(15, "使用独立分级珠库，按技能等级发动。\0"))
    } else if selected == d {
        f215(text(15, "穿戴、卸除原版装饰品，恢复原版技能点数。\0"))
    }
}
// The smith draw routine uses a temporary 7-row buffer and a separate
// display cursor. Copy the last Sigil row first, leaving rows 0..3 intact.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn smith_rows() {
    let r = ROOT;
    if !r.smith || !r.main() || !r.attached() {
        return;
    }
    let ptr = local(MENU + 244);
    let cursor = local(MENU + 68);
    if !valid(ptr) || !valid(cursor) {
        return;
    }
    let sigil = bytes::<8>(ptr + 36);
    write(ptr + 44, &sigil);
    write(ptr + 36, &1u32.to_le_bytes());
    write(ptr + 40, &text(2, "分级装饰品制作\0").to_le_bytes());
    call(5565932, cursor, 6, 1, 0);
    write(cursor + 13, &[r.visual() as u8]);
    if r.extra {
        f215(text(15, "制作分级装饰品，成品只进入分级珠库。\0"))
    }
}
