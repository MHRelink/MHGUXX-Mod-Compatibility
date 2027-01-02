//! Public equipment overrides. Discover enabled mods through Relink's
//! merged RomFS, and local user overrides through this mod's asset list.
//! Parse once, sort once. Runtime lookups are by (kind, id) only.
use crate::{
    abi::*,
    rules::{self, Override, Rule},
};
use core::ptr::addr_of_mut;

const MAX: usize = 4096;
const MAX_FILE: usize = 256 * 1024;
const FILES: usize = 128;
const PUBLIC: &str = "nativeNX/gu-levels";
const LOCAL: &str = "equipment";
static mut RULES: [Rule; MAX] = [Rule::EMPTY; MAX];
static mut COUNT: usize = 0;
static mut LOADED: bool = false;
static mut TEMP: [u8; MAX_FILE + 1] = [0; MAX_FILE + 1];

fn rows() -> &'static mut [Rule; MAX] {
    unsafe { &mut *addr_of_mut!(RULES) }
}
fn filename(path: &[u8]) -> &str {
    let n = path.iter().position(|&c| c == 0).unwrap_or(path.len());
    core::str::from_utf8(&path[..n]).unwrap_or("")
}
fn interested(path: &str, public: bool) -> bool {
    if path.is_empty() || path.len() > 250 || path.contains("..") || path.contains('\\') {
        return false;
    }
    let Some((folder, file)) = path.rsplit_once('/') else {
        return false;
    };
    if public {
        let Some((root, owner)) = folder.rsplit_once('/') else {
            return false;
        };
        root.eq_ignore_ascii_case(PUBLIC)
            && !owner.is_empty()
            && matches!(
                file,
                "equipment_levels.json" | "weapon_levels.json" | "armor_levels.json"
            )
    } else {
        folder.eq_ignore_ascii_case(LOCAL) && file.ends_with(".json")
    }
}
unsafe fn scan(public: bool) -> (usize, usize) {
    let path = if public { PUBLIC } else { LOCAL };
    let n = if public {
        rm_romfs_list_count(path.as_ptr(), path.len())
    } else {
        rm_asset_list_count(path.as_ptr(), path.len())
    };
    let mut names = [[0u8; 256]; FILES];
    let mut count = 0;
    let mut errors = 0;
    for i in 0..n.max(0) {
        let mut buf = [0u8; 256];
        let rc = if public {
            rm_romfs_list_at(path.as_ptr(), path.len(), i, buf.as_mut_ptr(), buf.len())
        } else {
            rm_asset_list_at(path.as_ptr(), path.len(), i, buf.as_mut_ptr(), buf.len())
        };
        if rc != 1 || !interested(filename(&buf), public) {
            continue;
        }
        if count == FILES {
            log("Equipment: too many configuration files");
            errors += 1;
            break;
        }
        names[count] = buf;
        count += 1;
    }
    names[..count].sort_unstable();
    let bytes = &mut *addr_of_mut!(TEMP);
    for (i, name) in names[..count].iter().enumerate() {
        let file = filename(name);
        let size = if public {
            rm_romfs_read(file.as_ptr(), file.len(), bytes.as_mut_ptr(), bytes.len())
        } else {
            rm_asset_read(file.as_ptr(), file.len(), bytes.as_mut_ptr(), bytes.len())
        };
        if size <= 0 || size as usize > MAX_FILE {
            log("Equipment: unreadable or oversized file");
            log(file);
            errors += 1;
            continue;
        }
        let start = COUNT;
        match rules::parse(
            &bytes[..size as usize],
            &mut rows()[start..],
            if public { i as u16 } else { (FILES + i) as u16 },
            if public { 0 } else { 1000 },
        ) {
            Ok(n) => {
                for i in start..start + n {
                    let row = rows()[i];
                    if row.from == 1 {
                        rows()[COUNT] = row;
                        COUNT += 1;
                    }
                }
                if COUNT != start + n {
                    log("Equipment: slots and skills are fixed, ignored rows above level 1");
                    log(file);
                }
            }
            Err(pos) => {
                log(&alloc::format!(
                    "Equipment: skipped invalid configuration at byte {pos}"
                ));
                log(file);
                errors += 1;
            }
        }
    }
    (count, errors)
}
pub fn load() {
    unsafe {
        if LOADED {
            return;
        }
        LOADED = true;
        let (p, a) = scan(true);
        let (q, b) = scan(false);
        let n = COUNT;
        let rules = &mut rows()[..n];
        rules.sort_unstable_by_key(|r| r.order());
        let conflicts = rules
            .windows(2)
            .filter(|w| {
                let (a, b) = (w[0], w[1]);
                a.key() == b.key()
                    && a.priority == b.priority
                    && (a.slots.is_some() && b.slots.is_some()
                        || a.skills.is_some() && b.skills.is_some())
            })
            .count();
        log(&alloc::format!(
            "Equipment: {n} rules, {p} public files, {q} local files, {} rejected, {conflicts} overlaps",
            a + b
        ));
        if a + b != 0 {
            notice("部分装备配置有错误，已跳过。详见日志。")
        }
    }
}
pub fn select(kind: u32, id: u16) -> Override {
    rules::select(&rows()[..unsafe { COUNT }], kind, id)
}
