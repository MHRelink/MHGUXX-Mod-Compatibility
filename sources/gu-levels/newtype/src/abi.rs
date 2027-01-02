#![allow(dead_code)]
#[link(wasm_import_module = "rm")]
unsafe extern "C" {
    pub fn rm_asset_list_count(path: *const u8, n: usize) -> i32;
    pub fn rm_asset_list_at(path: *const u8, n: usize, i: i32, b: *mut u8, len: usize) -> i32;
    pub fn rm_asset_read(path: *const u8, n: usize, b: *mut u8, len: usize) -> i32;
    pub fn rm_romfs_list_count(path: *const u8, n: usize) -> i32;
    pub fn rm_romfs_list_at(path: *const u8, n: usize, i: i32, b: *mut u8, len: usize) -> i32;
    pub fn rm_romfs_read(path: *const u8, n: usize, b: *mut u8, len: usize) -> i32;
    pub fn rm_game_base() -> u32;
    pub fn rm_guest_read_bytes(a: u32, p: *mut u8, n: u32) -> i32;
    pub fn rm_guest_write_bytes(a: u32, p: *const u8, n: u32) -> i32;
    pub fn rm_guest_call(a: u32, r0: u32, r1: u32, r2: u32, r3: u32) -> u32;
    pub fn rm_guest_alloc(n: u32) -> u32;
    pub fn rm_call_result(id: i32) -> u32;
    pub fn rm_call_arg(id: i32, k: i32) -> u32;
    pub fn rm_call_next(id: i32) -> i32;
    pub fn rm_call_skip(id: i32, v: i32) -> i32;
    pub fn rm_call_set_arg(id: i32, k: i32, val: u32) -> i32;
    pub fn rm_hook_add_addr(
        a: u32,
        phase: i32,
        priority: i32,
        name: *const u8,
        len: usize,
        flags: i32,
    ) -> i32;
    pub fn rm_hud_add(name: *const u8, n: usize) -> i32;
    pub fn rm_hud_rect(x: f32, y: f32, r: f32, b: f32, col: u32, radius: f32) -> i32;
    pub fn rm_hud_text(x: f32, y: f32, s: f32, col: u32, text: *const u8, n: usize) -> i32;
    pub fn rm_hud_triangle(x: f32, y: f32, x2: f32, y2: f32, x3: f32, y3: f32, col: u32) -> i32;
    pub fn rm_hud_circle(x: f32, y: f32, r: f32, col: u32) -> i32;
    pub fn rm_log(k: i32, p: *const u8, n: usize);
    pub fn rm_notify(t: *const u8, n: usize, p: *const u8, m: usize);
    pub fn rm_save_exists(path: *const u8, len: usize) -> i32;
    pub fn rm_save_read(path: *const u8, len: usize, out: *mut u8, max: usize) -> i32;
    pub fn rm_save_tx_begin() -> i32;
    pub fn rm_save_tx_write(path: *const u8, len: usize, p: *const u8, size: usize) -> i32;
    pub fn rm_save_tx_commit() -> i32;
    pub fn rm_save_tx_discard() -> i32;
    pub fn rm_input_mouse(
        x: *mut f64,
        y: *mut f64,
        b: *mut u32,
        inside: *mut i32,
        dx: *mut f64,
        dy: *mut f64,
    );
    pub fn rm_input_mouse_free(free: i32);
    pub fn rm_input_sticks(lx: *mut f64, ly: *mut f64, rx: *mut f64, ry: *mut f64);
    pub fn rm_touch_points(out: *mut f64, n: i32) -> i32;
    pub fn rm_touch_button_add(
        label: *const u8,
        l: usize,
        buttons: *const u8,
        b: usize,
        x: f64,
        y: f64,
        size: f64,
        opacity: f64,
        visible: i32,
        hit: i32,
    ) -> i32;
    pub fn rm_touch_button_remove(h: i32) -> i32;
    pub fn rm_touch_button_state2(h: i32, geo: *mut f64, pointers: *mut u32) -> i32;
    pub fn rm_input_touch(x: *mut f64, y: *mut f64) -> i32;
}
#[link(wasm_import_module = "classic")]
unsafe extern "C" {
    pub fn rmod_init() -> i32;
    pub fn gear_ctrl(id: i32);
    pub fn cursor_move(id: i32);
    pub fn smith_ctrl(id: i32);
    pub fn draw_gear(id: i32);
    pub fn frame(id: i32);
    pub fn save_state(id: i32);
    pub fn f209(o: u32) -> i32;
    pub fn f206(o: u32) -> i32;
    pub fn f214(index: u32, s: *const u8, args: u32) -> u32;
    pub fn f215(s: u32);
    pub fn f218(o: u32, slot: u32, text: u32, selected: i32, enabled: i32);
    pub fn f48();
    pub fn f53(dst: *mut u8, row: *const u32, detail: i32);
    pub fn f45() -> i32;
    pub fn f151() -> i32;
    pub fn f156(group: u32) -> i32;
    pub fn f46(out: *mut u32, item: u32, amount: u32);
    pub fn f47(rows: *const u32, count: i32, product: u32, dest: i32, cost: u32) -> i32;
    pub fn f228(src: u32, slot: u32, out: *mut u32) -> i32;
    pub fn f238(src: *const u8, len: usize) -> u32;
    pub fn f80(eq: u32) -> i32;
    pub fn f82(record: u32) -> i32;
}
pub fn log(s: &str) {
    unsafe { rm_log(0, s.as_ptr(), s.len()) }
}
pub fn notice(s: &str) {
    unsafe {
        let t = "分级装饰品";
        rm_notify(t.as_ptr(), t.len(), s.as_ptr(), s.len())
    }
}
pub fn read(a: u32, dst: &mut [u8]) -> bool {
    a >= 0x10000 && unsafe { rm_guest_read_bytes(a, dst.as_mut_ptr(), dst.len() as u32) == 0 }
}
pub fn bytes<const N: usize>(a: u32) -> [u8; N] {
    let mut b = [0; N];
    read(a, &mut b);
    b
}
pub fn write(a: u32, data: &[u8]) -> bool {
    a >= 0x10000 && unsafe { rm_guest_write_bytes(a, data.as_ptr(), data.len() as u32) == 0 }
}
pub fn word(a: u32) -> u32 {
    u32::from_le_bytes(bytes(a))
}
pub fn byte(a: u32) -> u8 {
    bytes::<1>(a)[0]
}
pub fn short(a: u32) -> u16 {
    u16::from_le_bytes(bytes(a))
}
pub fn local(a: usize) -> u32 {
    unsafe { (a as *const u32).read_unaligned() }
}
pub fn put(a: usize, v: u32) {
    unsafe { (a as *mut u32).write_unaligned(v) }
}
pub fn flag(a: usize) -> bool {
    unsafe { (a as *const u8).read() != 0 }
}
pub fn base() -> u32 {
    unsafe { rm_game_base() }
}
pub fn call(a: u32, r0: u32, r1: u32, r2: u32, r3: u32) -> u32 {
    unsafe { rm_guest_call(base() + a, r0, r1, r2, r3) }
}
pub fn sound(i: u32) {
    call(5567072, 0, i, 0, 0);
}
pub fn screen_key() -> u32 {
    let pad = word(base() + 0x188c670);
    if pad == 0 {
        return 0;
    }
    word(pad + 27644) | (word(pad + 27700) & 0xf0)
}
pub const UP: u32 = 0x10;
pub const RIGHT: u32 = 0x20;
pub const DOWN: u32 = 0x40;
pub const LEFT: u32 = 0x80;
pub const A: u32 = 0x2000;
pub const B: u32 = 0x4000;
pub const X: u32 = 0x1000;
pub const Y: u32 = 0x8000;
pub const MENU: usize = 1002072;
pub const SLOT: usize = 341100;

pub fn global(off: u32) -> u32 {
    word(base() + off)
}
pub fn valid(a: u32) -> bool {
    (0x10000..0xf0000000).contains(&a)
}
pub fn hook(off: u32, phase: i32, prio: i32, name: &str) -> bool {
    unsafe { rm_hook_add_addr(base() + off, phase, prio, name.as_ptr(), name.len(), 0) > 0 }
}
pub fn put16(dst: &mut [u8], x: u16) {
    dst[..2].copy_from_slice(&x.to_le_bytes())
}
pub fn put32(dst: &mut [u8], x: u32) {
    dst[..4].copy_from_slice(&x.to_le_bytes())
}
pub fn u16at(s: &[u8], i: usize) -> u16 {
    u16::from_le_bytes([s[i], s[i + 1]])
}
pub fn u32at(s: &[u8], i: usize) -> u32 {
    u32::from_le_bytes([s[i], s[i + 1], s[i + 2], s[i + 3]])
}
#[derive(Clone, Copy)]
pub struct Name(pub [u8; 96]);
impl Name {
    pub const EMPTY: Self = Self([0; 96]);
    pub fn from_ptr(p: u32) -> Self {
        let mut name = Self::EMPTY;
        if valid(p) {
            read(p, &mut name.0);
        }
        name
    }
    pub fn text(&self) -> &str {
        let n = self.0.iter().position(|&x| x == 0).unwrap_or(96);
        core::str::from_utf8(&self.0[..n]).unwrap_or("")
    }
}
pub fn item_name(item: u16) -> Name {
    let m = global(0x18583ac);
    if !valid(m) || item == 0 || item >= 2991 {
        return Name::EMPTY;
    }
    Name::from_ptr(call(0xb84114, m, item as u32 * 2, 0, 0))
}
pub const L: u32 = 0x100;
pub const R: u32 = 0x200;
pub const ZL: u32 = 0x400;
pub const ZR: u32 = 0x800;
