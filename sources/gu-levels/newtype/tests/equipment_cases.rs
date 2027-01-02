// A small deterministic model of the fields read by resolve(). Supplying
// 32 different enhancement values exercises the actual projection code.
const BASE: u32 = 0x10000000;
const MGR: u32 = 0x30000;
const TABLE: u32 = 0x40000;
const ROWS: u32 = 0x50000;
const WEAPON: u32 = 0x100000;
const STAGE: u32 = 0x110000;
const VT: u32 = 0x120000;
// One simulated base/level pair per native weapon table. Use a single
// nonzero width byte in each fixture so a wrong field reads as zero.
const WEAPON_LAYOUTS: [(u8, u32); 14] = [
    (0, 18),
    (1, 18),
    (2, 18),
    (3, 18),
    (4, 14),
    (6, 14),
    (7, 18),
    (8, 20),
    (9, 19),
    (10, 16),
    (11, 20),
    (12, 19),
    (13, 18),
    (14, 20),
];
const STRIDE: u32 = 256;
const WS_END: u32 = WEAPON + STRIDE * WEAPON_LAYOUTS.len() as u32;
const LS_END: u32 = STAGE + STRIDE * WEAPON_LAYOUTS.len() as u32;
#[unsafe(no_mangle)]
extern "C" fn rm_game_base() -> u32 {
    BASE
}
#[unsafe(no_mangle)]
unsafe extern "C" fn rm_guest_read_bytes(a: u32, dst: *mut u8, n: u32) -> i32 {
    let buf = std::slice::from_raw_parts_mut(dst, n as usize);
    let value = match a {
        a if a == BASE + 0x1856b18 => MGR,
        a if a == MGR + 60 => TABLE,
        a if a == TABLE + 100 => 2048,
        a if a == TABLE + 108 => ROWS,
        a if (WEAPON..WS_END).contains(&a) => match (a - WEAPON) % STRIDE {
            0 => VT,
            15 => 5,
            _ => 0,
        },
        a if (STAGE..LS_END).contains(&a) => {
            let index = ((a - STAGE) / STRIDE) as usize;
            match (a - STAGE) % STRIDE {
                9 => 1,
                field if field == WEAPON_LAYOUTS[index].1 => 1 + index as u32 % 3,
                _ => 0,
            }
        }
        a if a == VT + 0xd8 => BASE + 0x200,
        a if (ROWS..ROWS + 2048 * 140).contains(&a) => match (a - ROWS) % 140 {
            115 => 10,
            120..=124 => 2,
            36 | 52 | 68 | 84 | 100 if n == 16 => {
                // Includes an innate deviant skill, a negative and a zero.
                buf.copy_from_slice(&[18, 0, 70, 0, 146, 0, 69, 0, 71, 0, 1, 7, 2, 255, 0, 0]);
                return 0;
            }
            _ => 0,
        },
        _ => 0,
    };
    buf.copy_from_slice(&value.to_le_bytes()[..n as usize]);
    0
}
#[unsafe(no_mangle)]
unsafe extern "C" fn rm_guest_call(pc: u32, row: u32, arg: u32, _: u32, _: u32) -> u32 {
    match pc - BASE {
        0x13f03c if (WEAPON..WS_END).contains(&arg) => arg,
        0x200 if (WEAPON..WS_END).contains(&row) && arg == 0 => STAGE + (row - WEAPON),
        // Simulate the native armor gate that used to unlock on upgrade.
        0x4d2fa0 | 0x4d2fdc if arg == 146 => 1,
        _ => 0,
    }
}
#[test]
fn all_native_weapon_types_use_their_first_level_width() {
    for (i, (weapon_type, _)) in WEAPON_LAYOUTS.into_iter().enumerate() {
        let key = Key {
            kind: weapon_type + 7,
            id: 90,
            ..Key::EMPTY
        };
        let rec = WEAPON + i as u32 * STRIDE;
        let width = 1 + i as u8 % 3;
        assert_eq!(
            weapon_quality(rec, key),
            Some((6, width)),
            "type {weapon_type}"
        );
        for level in 0..32 {
            let mut raw = [0; 24];
            put16(&mut raw[4..], key.kind as u16 | (level << 5));
            put16(&mut raw[6..], key.id);
            let p = resolve(rec, &raw, key, VOID, false, Mount::EMPTY);
            assert_eq!(p.rarity, 6);
            assert_eq!(p.m.grades, if width == 3 { [4, 2, 1] } else { [3, 2, 2] });
            assert!(p.inherent.iter().all(|s| s.tree == 0));
        }
    }
}
fn read_piece(k: Key, level: u8, idx: usize, commit: bool, m: Mount) -> Piece {
    let mut raw = [0; 24];
    put16(&mut raw[4..], k.kind as u16 | ((level as u16 - 1) << 5));
    put16(&mut raw[6..], k.id);
    resolve(
        if k.kind >= 7 { WEAPON } else { ROWS },
        &raw,
        k,
        idx,
        commit,
        m,
    )
}
#[test]
fn armor_and_weapon_definitions_ignore_all_32_upgrade_levels() {
    *bank() = Bank::NEW;
    bank().slot = 0;
    for (index, (kind, id, grades, traits)) in [
        (1, 1031, [3, 2, 1], vec![(18, 1), (70, 2), (146, 1)]),
        (1, 2, [4, 2, 0], vec![(18, 1), (70, 2)]),
        (2, 1031, [4, 4, 3], vec![(18, 1), (70, 2), (146, 1)]),
        (7, 20, [3, 2, 0], vec![(18, 2)]),
        (7, 90, [3, 2, 2], vec![]),
        (3, 1031, [4, 4, 3], vec![(18, 1), (70, 2), (146, 1)]),
        (4, 1031, [4, 4, 3], vec![(18, 1), (70, 2), (146, 1)]),
        (5, 1031, [4, 4, 3], vec![(18, 1), (70, 2), (146, 1)]),
    ]
    .into_iter()
    .enumerate()
    {
        let k = Key {
            kind,
            id,
            ..Key::EMPTY
        };
        let mut previous = None;
        for level in 1..=32 {
            let preview = read_piece(k, level, VOID, false, Mount::EMPTY);
            let equipped = read_piece(k, level, index, true, Mount::EMPTY);
            assert_eq!(preview.level, level - 1);
            assert_eq!(preview.rarity, if kind < 6 { 11 } else { 6 });
            assert_eq!(preview.m.grades, grades);
            assert!(preview.inherent == equipped.inherent);
            assert_eq!(
                preview
                    .inherent
                    .iter()
                    .filter(|s| s.tree != 0)
                    .map(|s| (s.tree, s.level))
                    .collect::<Vec<_>>(),
                traits
            );
            let raw = project(equipped);
            if let Some(before) = previous {
                assert_eq!(raw, before);
            }
            previous = Some(raw);
        }
    }
    let from = bank().mounts[3];
    let target = Key {
        kind: 7,
        id: 23,
        ..Key::EMPTY
    };
    let preview = read_piece(target, 1, VOID, false, from.upgraded(target));
    assert!(bank().upgrade(3, from, target));
    let actual = read_piece(target, 1, 3, true, Mount::EMPTY);
    assert_eq!(project(preview), project(actual));
    assert_eq!(actual.m.grades, [3, 2, 0]);
    assert_eq!(actual.inherent[0].level, 2);
    assert_eq!(actual.inherent[0].tree, 18);
    *bank() = Bank::NEW;
}
