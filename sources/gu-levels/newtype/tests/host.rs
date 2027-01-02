//! Host fixtures using the same parser, catalog and save code as graded.wasm.
//! All state lives in process memory. No game process or player file is opened.
#![allow(dead_code, unused_imports, unsafe_op_in_unsafe_fn)]
extern crate alloc;
#[path = "../src/abi.rs"]
mod abi;
#[path = "../src/catalog.rs"]
mod catalog;
#[path = "../src/icons.rs"]
mod icons;
mod level_bars;
#[path = "../src/rules.rs"]
mod rules;
#[path = "../src/talisman.rs"]
mod talisman;
mod bank {
    include!("../src/bank.rs");
    include!("bank_cases.rs");
}
// Unused live callbacks must still type-check in a host test.
fn close_all() {}
mod framework {
    pub fn load() {}
    pub fn select(kind: u32, id: u16) -> crate::rules::Override {
        let mut rows = crate::parse(include_str!("../examples/armor_levels.json"), 0, 0);
        rows.extend(crate::parse(
            include_str!("../examples/weapon_levels.json"),
            1,
            0,
        ));
        rows.extend(crate::parse(
            r#"{"version":1,"priority":999,"equipment":[
            {"kind":1,"id":1031,"from_level":2,"slots":[0,0,0],"skills":[]},
            {"weapon_type":0,"id":20,"from_level":6,"slots":[4,4,4],"skills":[]}
        ]}"#,
            2,
            0,
        ));
        rows.sort_unstable_by_key(|r| r.order());
        crate::rules::select(&rows, kind, id)
    }
}
mod equipment {
    include!("../src/equipment.rs");
    include!("equipment_cases.rs");
}
mod delivery {
    pub fn on_load() {}
    pub fn tick() {}
    pub fn inserting() -> bool {
        false
    }
}
mod controller {
    pub fn projected(_: &[crate::equipment::Piece; 7], _: u16) -> i16 {
        unreachable!()
    }
}
mod smith {
    pub fn native_rebuild() {}
    pub fn reset() {}
    pub fn before_rebuild(_: usize, _: crate::Key, _: u8) {}
}
mod picker {
    pub fn reset() {}
}
mod appraisal {
    pub fn accepted(_: u32, _: crate::Key) -> Option<crate::Mount> {
        None
    }
}
mod melding {
    pub use super::appraisal::accepted;
}
fn appraisal_notice(_: Mount) {}
// The linked maintenance module provides the byte checksum in game.
// Use an independent checksum here to exercise encode/decode and bad input.
#[unsafe(no_mangle)]
unsafe extern "C" fn f238(src: *const u8, len: usize) -> u32 {
    std::slice::from_raw_parts(src, len)
        .iter()
        .fold(0u32, |sum, &n| sum.rotate_left(5) ^ n as u32)
}
use bank::*;
use catalog::*;

fn parse(text: &str, file: u16, base: u16) -> Vec<rules::Rule> {
    let mut out = [rules::Rule::EMPTY; 64];
    let n = rules::parse(text.as_bytes(), &mut out, file, base).unwrap();
    out[..n].to_vec()
}

#[test]
fn static_gear_config_and_priority() {
    let mut data = parse(include_str!("../examples/armor_levels.json"), 0, 0);
    data.extend(parse(include_str!("../examples/weapon_levels.json"), 1, 0));
    data.extend(parse(
        r#"{"version":1,"priority":999,"equipment":[
        {"kind":1,"id":2,"slots":[1,1,1]},
        {"kind":1,"id":2,"from_level":2,"slots":[4,4,4],"skills":[]},
        {"weapon_type":0,"id":20,"from_level":6,"skills":[]}
    ]}"#,
        2,
        0,
    ));
    data.extend(parse(
        r#"{"version":1,"equipment":[
        {"kind":1,"id":2,"slots":[3,1,0]},
        {"kind":1,"id":746,"skills":[]}
    ]}"#,
        128,
        1000,
    ));
    data.sort_unstable_by_key(|r| r.order());
    let piece = rules::select(&data, 1, 2);
    assert_eq!(piece.slots, Some([3, 1, 0]));
    assert_eq!(
        piece.skills.unwrap().map(|t| (t.tree, t.level)),
        [(18, 1), (70, 2), (0, 0), (0, 0), (0, 0)]
    );
    let explicit = rules::select(&data, 1, 746);
    assert_eq!(explicit.slots, Some([4, 3, 2]));
    assert!(explicit.skills.unwrap().iter().all(|t| t.tree == 0));
    let mask = rules::select(&data, 1, 1031);
    assert_eq!(mask.slots, Some([3, 2, 1]));
    assert!(mask.skills.is_none());
    let sword = rules::select(&data, 7, 20);
    assert_eq!(sword.slots, Some([3, 2, 0]));
    assert_eq!(sword.skills.unwrap()[0].level, 2);
    assert_eq!(rules::select(&data, 23, 4097).slots, Some([4, 3, 2]));
    assert!(rules::select(&data, 7, 4097).slots.is_none());
    assert!(rules::select(&data, 2, 1031).skills.is_none());
}

#[test]
fn strict_files() {
    for entry in [
        r#"{"kind":1,"id":0,"slots":[2,1,1]}"#,
        r#"{"kind":6,"id":1,"slots":[2,1,1]}"#,
        r#"{"kind":1,"weapon_type":0,"id":1,"slots":[2,1,1]}"#,
        r#"{"kind":1,"id":1,"slots":[2,1,5]}"#,
        r#"{"kind":1,"id":1,"slots":[1,1]}"#,
        r#"{"kind":1,"id":1,"slot":[2,1,1]}"#,
        r#"{"kind":1,"id":1,"id":2,"skills":[]}"#,
        r#"{"kind":1,"id":1,"skills":[{"tree":18,"level":7}]}"#,
        r#"{"kind":1,"id":1,"skills":[{"tree":18,"level":1},{"tree":18,"level":2}]}"#,
        r#"{"kind":1,"id":1,"skills":[]},{"kind":1,"id":1,"skills":[]}"#,
    ] {
        let json = format!(r#"{{"version":1,"equipment":[{entry}]}}"#);
        let mut buf = [rules::Rule::EMPTY; 8];
        assert!(
            rules::parse(json.as_bytes(), &mut buf, 0, 0).is_err(),
            "{entry}"
        );
    }
}

#[test]
fn documented_tree_limits_match_the_public_parser() {
    let mut seen = [false; 349];
    for line in include_str!(concat!(env!("OUT_DIR"), "/skill_index.csv")).lines().skip(1) {
        let (id, rest) = line.split_once(',').unwrap();
        let (name, value) = rest.rsplit_once(',').unwrap();
        let t: u16 = id.parse().unwrap();
        let max: u8 = value.parse().unwrap();
        assert!(!seen[t as usize]);
        seen[t as usize] = true;
        assert_eq!(tree(t).name, name);
        assert_eq!(max, if t == TORSO { 1 } else { cap(t) });
        for level in [max, max + 1] {
            let json = format!(
                r#"{{"version":1,"equipment":[{{"kind":3,"id":1,"skills":[{{"tree":{t},"level":{level}}}]}}]}}"#
            );
            let mut rows = [rules::Rule::EMPTY; 1];
            assert_eq!(
                rules::parse(json.as_bytes(), &mut rows, 0, 0).is_ok(),
                level == max
            );
        }
    }
    assert_eq!(seen.iter().filter(|&&present| present).count(), 345);
    for t in 1..=348 {
        assert_eq!(seen[t], cap(t as u16) != 0);
    }
}

#[test]
fn catalog_and_recipes() {
    use std::collections::HashSet;
    assert_eq!((COUNT, RECIPES, EXTENDED), (467, 500, 225));
    let mut ids = HashSet::new();
    let mut classes = [0; 4];
    for j in &CATALOG {
        assert!(ids.insert(j.id));
        assert!((1..=cap(j.tree)).contains(&j.level));
        assert!((1..=4).contains(&j.grade));
        classes[j.group as usize] += 1;
        if j.group == 3 {
            assert!((0x4000..0x4000 + 251).contains(&j.id));
        }
    }
    assert_eq!(classes, [86, 105, 34, 242]);
    for tree in 332..=348 {
        let items: Vec<_> = CATALOG
            .iter()
            .filter(|j| j.tree == tree)
            .map(|j| (j.grade, j.level))
            .collect();
        assert_eq!(items, vec![(2, 1), (3, 2)]);
        assert_eq!(cap(tree), 4);
    }
    let mut native = 0;
    for recipe in 1..=RECIPES as u16 {
        let j = jewel(product(recipe)).unwrap();
        if j.group == 3 {
            native += 1;
        }
        assert!(costs(recipe)[0].qty > 0);
        for m in costs(recipe).iter().filter(|m| m.qty > 0) {
            assert!(!(2638..=2888).contains(&m.item));
            if m.graded != 0 {
                assert_eq!(jewel(m.graded).unwrap().id, m.item);
            }
            if j.group == 3 {
                assert!(m.item < 2638 && m.graded == 0);
            }
        }
    }
    assert_eq!(native, 275);
}
