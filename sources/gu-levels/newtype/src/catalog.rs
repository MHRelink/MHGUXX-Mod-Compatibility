#[derive(Clone, Copy)]
pub struct Material {
    pub item: u16,
    pub qty: u16,
    pub graded: u16,
}
impl Material {
    pub const EMPTY: Self = Self {
        item: 0,
        qty: 0,
        graded: 0,
    };
}
#[derive(Clone, Copy)]
pub struct Jewel {
    pub id: u16,
    pub name: &'static str,
    pub group: u8,
    pub grade: u8,
    pub tree: u16,
    pub level: u8,
    pub fee: u16,
    pub unlock: &'static str,
    pub materials: [Material; MATERIALS],
}
pub struct Effect {
    pub id: u16,
    pub name: &'static str,
    pub description: &'static str,
}
pub struct Tree {
    pub name: &'static str,
    pub effects: &'static [Effect],
}
include!(concat!(env!("OUT_DIR"), "/catalog.rs"));
pub fn jewel(serial: u16) -> Option<&'static Jewel> {
    CATALOG.get(serial.wrapping_sub(1) as usize)
}
pub fn find(id: u16) -> u16 {
    CATALOG
        .iter()
        .position(|j| j.id == id)
        .map_or(0, |n| n as u16 + 1)
}
pub fn tree(t: u16) -> &'static Tree {
    TREES.get(t as usize).unwrap_or(&TREES[0])
}
// Each listed effect is one level. The chest-copy trait counts pieces.
pub const TORSO: u16 = 203;
pub const SECRET_ARTS: u16 = 204;
pub const CHARM_BOOST: u16 = 205;
pub fn cap(t: u16) -> u8 {
    if t == TORSO {
        5
    } else {
        tree(t).effects.len() as u8
    }
}
pub fn rank(t: u16, levels: i16) -> usize {
    levels.clamp(0, cap(t) as i16) as usize
}

// The alternate 33 GU recipes refer to the SAME private product.
pub fn product(recipe: u16) -> u16 {
    if recipe as usize <= COUNT {
        return recipe;
    }
    ALTERNATE
        .get(recipe as usize - COUNT - 1)
        .map_or(0, |r| r.0)
}
pub fn costs(recipe: u16) -> &'static [Material; MATERIALS] {
    if recipe as usize > COUNT && recipe as usize <= RECIPES {
        &ALTERNATE[recipe as usize - COUNT - 1].1
    } else {
        jewel(recipe).map_or(&[Material::EMPTY; MATERIALS], |j| &j.materials)
    }
}
pub fn recipe_variant(recipe: u16) -> &'static str {
    if recipe as usize > COUNT {
        "乙"
    } else if recipe as usize > EXTENDED && ALTERNATE.iter().any(|(n, _)| *n == recipe) {
        "甲"
    } else {
        ""
    }
}
