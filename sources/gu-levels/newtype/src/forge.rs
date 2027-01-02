// GU and extension recipes keep their original costs and gates. A material
// that is itself a decoration always denotes a FREE entry of this bank.
use crate::{
    abi::*,
    bank::{MAX, bank},
    catalog::*,
};
use core::ptr::addr_of_mut;
const GROUPS: usize = 12;
const GROUP_INDEX: usize = 283664;
#[derive(Clone, Copy)]
pub struct Workbench {
    pub unlocked: [bool; RECIPES],
    pub possible: [bool; RECIPES],
    pub money: u32,
    pub free: bool,
    pub free_proof: bool,
}
static mut BENCH: Workbench = Workbench {
    unlocked: [false; RECIPES],
    possible: [false; RECIPES],
    money: 0,
    free: false,
    free_proof: false,
};
pub fn bench() -> &'static mut Workbench {
    unsafe { &mut *addr_of_mut!(BENCH) }
}
#[derive(Clone, Copy)]
pub struct Quote {
    pub names: [Name; MATERIALS],
    pub owned: [u32; MATERIALS],
    pub needs: [u16; MATERIALS],
    pub fee: u16,
    pub error: &'static str,
}
impl Quote {
    pub const EMPTY: Self = Self {
        names: [Name::EMPTY; MATERIALS],
        owned: [0; MATERIALS],
        needs: [0; MATERIALS],
        fee: 0,
        error: "",
    };
}
fn wallet() -> u32 {
    global(0x1897f78)
}
fn hosts() -> bool {
    valid(global(0x1858438)) && valid(global(0x18584b8)) && valid(wallet())
}
fn group(i: usize) -> usize {
    unsafe { *((GROUP_INDEX + ORIGINAL_INDEX[i] as usize) as *const u8) as usize }
}
fn waived(j: &Jewel) -> bool {
    if j.group == 2 {
        bench().free_proof
    } else {
        bench().free
    }
}
fn held(m: Material) -> u32 {
    if m.graded != 0 {
        return bank().free(m.graded) as u32;
    }
    if m.qty == 0 {
        return 0;
    }
    let mut row = [0; 4];
    unsafe { f46(row.as_mut_ptr(), m.item as u32, m.qty as u32) }
    row[2].saturating_add(row[3])
}
// GU's decoCreate list checks the discovered-material bits (0x19443c).
// Snapshot that exact set on each visit and again on confirmation.
fn discoveries() -> [u8; 376] {
    let ptr = word(global(0x1838bd0));
    if !valid(ptr) {
        return [0; 376];
    }
    bytes(ptr + 0x9c)
}
fn discovered(bits: &[u8; 376], recipe: u16) -> bool {
    costs(recipe).iter().all(|m| {
        m.item == 0
            || bits
                .get(m.item as usize / 8)
                .is_some_and(|b| b & (1 << (m.item % 8)) != 0)
    })
}
pub fn start() -> bool {
    if !hosts() || !bank().ready() {
        return false;
    }
    let mut gates = [false; GROUPS];
    for (g, d) in gates.iter_mut().enumerate() {
        *d = unsafe { f156(g as u32) != 0 };
    }
    bench().money = word(wallet() + 36);
    bench().free = unsafe { f45() != 0 };
    bench().free_proof = bench().free && unsafe { f151() != 0 };
    // Cache per material for this visit. Re-read everything before a purchase.
    let mut stock = [u32::MAX; 3290];
    let bits = discoveries();
    for i in 0..RECIPES {
        let recipe = i as u16 + 1;
        let k = product(recipe) as usize - 1;
        let j = &CATALOG[k];
        let open = if k >= EXTENDED {
            discovered(&bits, recipe)
        } else {
            gates.get(group(k)).copied().unwrap_or(false)
        };
        bench().unlocked[i] = open;
        let can = open
            && bank().total[k] < MAX
            && bench().money >= j.fee as u32
            && (waived(j)
                || costs(recipe).iter().all(|&m| {
                    if m.item == 0 {
                        return true;
                    }
                    let Some(n) = stock.get_mut(m.item as usize) else {
                        return held(m) >= m.qty as u32;
                    };
                    if *n == u32::MAX {
                        *n = held(m)
                    }
                    *n >= m.qty as u32
                }));
        bench().possible[i] = can;
    }
    true
}
pub fn quote(recipe: u16) -> Quote {
    let serial = product(recipe);
    let mut q = Quote::EMPTY;
    let Some(j) = jewel(serial) else {
        q.error = "未选择配方";
        return q;
    };
    let i = serial as usize - 1;
    if !hosts() || !bank().ready() {
        q.error = "角色数据尚未就绪";
        return q;
    }
    q.fee = j.fee;
    for (k, &m) in costs(recipe).iter().enumerate() {
        if m.qty == 0 {
            continue;
        }
        q.owned[k] = held(m);
        if m.graded == 0 {
            q.names[k] = item_name(m.item)
        }
        q.needs[k] = if waived(j) { 0 } else { m.qty };
        if q.owned[k] < q.needs[k] as u32 {
            q.error = if m.graded == 0 {
                "所需素材不足"
            } else {
                "新库未镶嵌的素材珠不足"
            }
        }
    }
    if word(wallet() + 36) < q.fee as u32 {
        q.error = "所持金不足"
    }
    if bank().total[i] >= MAX {
        q.error = "该珠已达库存上限"
    }
    if !bench().unlocked[recipe as usize - 1] {
        q.error = "尚未解锁此配方"
    }
    q
}
pub fn buy(recipe: u16) -> Result<(), &'static str> {
    let serial = product(recipe);
    let j = jewel(serial).ok_or("配方不可用")?;
    let i = serial as usize - 1;
    if !bank().ready() || !hosts() {
        return Err("角色数据尚未就绪");
    }
    let open = if i >= EXTENDED {
        discovered(&discoveries(), recipe)
    } else {
        let g = group(i);
        g < GROUPS && unsafe { f156(g as u32) != 0 }
    };
    if !open {
        return Err("尚未解锁此配方");
    }
    let free = unsafe { f45() != 0 && (j.group != 2 || f151() != 0) };
    if free != waived(j) {
        return Err("制作条件已变更，请重新确认");
    }
    let q = quote(recipe);
    if !q.error.is_empty() {
        return Err(q.error);
    }
    let mut rows = [[0u32; 4]; MATERIALS];
    let mut n = 0;
    for (k, &m) in costs(recipe).iter().enumerate() {
        if m.graded != 0 || q.needs[k] == 0 {
            continue;
        }
        unsafe { f46(rows[n].as_mut_ptr(), m.item as u32, m.qty as u32) }
        if rows[n][2].saturating_add(rows[n][3]) < m.qty as u32 {
            return Err("所需素材不足");
        }
        n += 1;
    }
    // Product zero selects the original spend-only transaction with its
    // bag/box/wallet rollback. No legacy decoration ever enters this call.
    if unsafe { f47(rows.as_ptr().cast(), n as i32, 0, -1, q.fee as u32) } != 1 {
        return Err("交易失败，未发放装饰品");
    }
    for (k, &m) in costs(recipe).iter().enumerate() {
        if m.graded > 0 {
            bank().total[m.graded as usize - 1] -= q.needs[k];
        }
    }
    bank().total[i] += 1;
    bank().created = true;
    log("Graded: crafted one decoration in the separate bank");
    Ok(())
}

// GU's ordinary pouch adjustment clamps a pre-existing oversized stack to
// its normal carry cap, even when spending a single unit. Take from storage
// first. For a partial stack keep every remaining unit in the same slot.
#[unsafe(no_mangle)]
pub extern "C" fn spend_pouch(pouch: u32, item: u32, qty: u32, owned: u32, stock: u32) -> i32 {
    let take = qty.saturating_sub(stock);
    if take == 0 {
        return 0;
    }
    if take > owned || owned > i16::MAX as u32 || !valid(pouch) {
        return -1;
    }
    let bag = bytes::<128>(pouch + 26);
    for (i, row) in bag.chunks_exact(4).enumerate() {
        if u16at(row, 0) as u32 != item {
            continue;
        }
        if u16at(row, 2) as u32 != owned {
            return -1;
        }
        if take == owned {
            call(0x19b7fc, pouch, item, 0u32.wrapping_sub(take), 0);
        } else if !write(
            pouch + 28 + i as u32 * 4,
            &((owned - take) as u16).to_le_bytes(),
        ) {
            return -1;
        }
        return take as i32;
    }
    -1
}
