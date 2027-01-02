//! A sale uses the existing in-memory sigil inventory. The original RM
//! save transaction will serialize the compacted 96-row array with the
//! character. We never create a second collection of sellable sigils.
use crate::{abi::*, bank::bank};
use core::ptr;

const COUNT: usize = 997384;
const FIRST: usize = COUNT + 4;
const SIZE: usize = 20;
const LIMIT: usize = 96;
const RECIPES: usize = 298192;
const STRIDE: usize = 240;
const MONEY_CAP: u32 = 9_999_999;

#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Sigil {
    pub index: u16,
    raw: [u32; 5],
}
static mut OFFER: Option<Sigil> = None;
pub const FILTERS: [&str; 3] = ["全部", "可出售", "已装备"];

fn label(addr: usize) -> &'static str {
    if !(262144..308992).contains(&addr) {
        return "";
    }
    let data = unsafe { core::slice::from_raw_parts(addr as *const u8, 96) };
    let len = data.iter().position(|&v| v == 0).unwrap_or(96);
    core::str::from_utf8(&data[..len]).unwrap_or("")
}
fn wallet() -> u32 {
    global(0x1897f78)
}
pub fn money() -> u32 {
    let p = wallet();
    if valid(p) { word(p + 36) } else { 0 }
}
pub fn ready() -> bool {
    bank().ready()
        && flag(COUNT - 4)
        && local(COUNT) <= LIMIT as u32
        && valid(wallet())
        && local(3231752) == 0
}
pub fn count() -> usize {
    (local(COUNT) as usize).min(LIMIT)
}
pub fn get(serial: u16) -> Option<Sigil> {
    let i = serial.checked_sub(1)? as usize;
    if i >= count() {
        return None;
    }
    let raw: [u32; 5] = core::array::from_fn(|k| local(FIRST + SIZE * i + k * 4));
    let recipe = raw[0] as usize;
    let roll = raw[1] as usize;
    if !(RECIPES..RECIPES + 44 * STRIDE).contains(&recipe)
        || (recipe - RECIPES) % STRIDE != 0
        || !(recipe + 48..recipe + STRIDE).contains(&roll)
        || (roll - recipe) % 24 != 0
        || local(roll) > 64
        || !(1..=6000).contains(&local(recipe + 16))
    {
        return None;
    }
    Some(Sigil { index: serial, raw })
}
impl Sigil {
    pub fn title(self) -> &'static str {
        label(local(self.raw[0] as usize + 36) as usize)
    }
    pub fn bound(self) -> bool {
        self.raw[2] != 0
    }
    pub fn binding(self) -> (&'static str, u16) {
        let weapon = (self.raw[2] >> 16).wrapping_sub(1) as usize;
        (
            if weapon < 19 {
                label(local(298000 + 4 * weapon) as usize)
            } else {
                "武器"
            },
            self.raw[2] as u16,
        )
    }
    pub fn kind(self) -> &'static str {
        let k = local(self.raw[0] as usize + 4) as usize;
        if k < 19 {
            label(local(298000 + 4 * k) as usize)
        } else {
            "通用"
        }
    }
    pub fn effect(self) -> Name {
        let mut text = [0u8; 120];
        unsafe { f53(text.as_mut_ptr(), self.raw.as_ptr(), 1) }
        let mut v = Name::EMPTY;
        v.0.copy_from_slice(&text[..96]);
        v
    }
    pub fn cost(self) -> u32 {
        local(self.raw[0] as usize + 16)
    }
    pub fn price(self) -> u32 {
        self.cost() / 4
    }
    fn allowed(self) -> Result<(), &'static str> {
        if !ready() {
            return Err("纹章箱暂不可用");
        }
        if self.bound() {
            return Err("请先在「纹章装备」中卸下该纹章");
        }
        if self.price() == 0 || money() > MONEY_CAP - self.price() {
            return Err("超出所持金上限，已保留纹章");
        }
        Ok(())
    }
}
pub fn request(serial: u16) -> Result<(), &'static str> {
    let row = get(serial).ok_or("没有可出售的纹章")?;
    row.allowed()?;
    unsafe { OFFER = Some(row) };
    Ok(())
}
pub fn cancel() {
    unsafe { OFFER = None }
}
pub fn sell(serial: u16) -> Result<(), &'static str> {
    let row = get(serial).ok_or("纹章箱有变动，请重新选择")?;
    let offer = unsafe { ptr::addr_of_mut!(OFFER).replace(None) };
    if offer != Some(row) {
        return Err("纹章箱有变动，请重新选择");
    }
    row.allowed()?;
    let p = wallet() + 36;
    let before = word(p);
    let after = before
        .checked_add(row.price())
        .filter(|&z| z <= MONEY_CAP)
        .ok_or("超过所持金上限")?;
    let remaining = count() - 1;
    let pos = serial as usize - 1;
    // Validate all parameters first. There is only one fallible write.
    // The subsequent local move cannot fail or run another guest callback.
    if !write(p, &after.to_le_bytes()) {
        return Err("无法结算，已保留纹章");
    }
    unsafe {
        let dst = (FIRST + pos * SIZE) as *mut u8;
        ptr::copy(dst.add(SIZE), dst, (remaining - pos) * SIZE);
        ptr::write_bytes((FIRST + remaining * SIZE) as *mut u8, 0, SIZE);
        put(COUNT, remaining as u32);
        f48();
    }
    log("Sigil: sold one unbound sigil");
    Ok(())
}
