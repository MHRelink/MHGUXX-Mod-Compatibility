use alloc::{borrow::ToOwned, ffi::CString, format, string::String, vec::Vec};
use core::sync::atomic::{AtomicBool, AtomicU32, Ordering::Relaxed};
use core::{ffi::CStr, ptr::addr_of_mut};
use log::info;

use crate::{
    BASE, EMPTY_LOOK, Hunter, STOCK, Visibility, WEAPON_COUNT, byte, catalog, clear_preview, dye,
    hunter, keyboard, local_player, native_fusion, palico, preview_camera, preview_model, selected,
    sets, slots, storage, visibility, word,
};

const DIALOG_TEXT: u32 = 0x55_bac0;
const INPUT_MANAGER: u32 = 0x188_c670;
pub(crate) const SELECTOR: u32 = 100;
pub(crate) const PAGE_SIZE: usize = 8;
pub(crate) const CONFIRM: u32 = 0x2000;
pub(crate) const CANCEL: u32 = 0x4000;
const SEARCH: u32 = 0x1000;
const CLEAR_SEARCH: u32 = 0x8000;
const RESTORE_LOOK: u32 = 0x400;

const PARTS: [(&CStr, &CStr); 10] = [
    (c"武器外观", c"Weapon Appearance"),
    (c"头部外观", c"Head Appearance"),
    (c"身体外观", c"Chest Appearance"),
    (c"臂部外观", c"Arms Appearance"),
    (c"腰部外观", c"Waist Appearance"),
    (c"脚部外观", c"Legs Appearance"),
    (c"随从猫", c"Palicoes"),
    (c"幻化组合", c"Appearance Sets"),
    (c"套装幻化", c"Armor Set Appearance"),
    (c"猎虫外观", c"Kinsect Appearance"),
];
const PALICO_ROW: usize = 6;
const SETS_ROW: usize = 7;
const ARMOR_SET_ROW: usize = 8;
const KINSECT_ROW: usize = 9;
const PROWLER_SET_ROW: usize = 3;
const PROWLER_PALICO_ROW: usize = 4;
const DYE_LABEL: (&CStr, &CStr) = (c"防具上色", c"Armor Pigment");
const FUSION_LABEL: (&CStr, &CStr) = (c"原生装备幻化", c"Native Equipment Fusion");
const APPLY_SET: (&CStr, &CStr) = (c"应用组合", c"Apply Set");
const SAVE_SET: (&CStr, &CStr) = (c"保存当前幻化", c"Save Current Appearance");
const NEW_SET: (&CStr, &CStr) = (c"新建组合", c"New Preset");
const PREVIOUS_GROUP: (&CStr, &CStr) = (c"上一组", c"Previous Group");
const NEXT_GROUP: (&CStr, &CStr) = (c"下一组", c"Next Group");

#[derive(Clone, Copy)]
pub(crate) enum RoomPlayer {
    Hunter(Hunter),
    Prowler(u32, palico::Actor),
}

impl RoomPlayer {
    fn address(self) -> u32 {
        match self {
            Self::Hunter(hunter) => hunter.address,
            Self::Prowler(player, _) => player,
        }
    }

    fn prowler(self) -> Option<palico::Actor> {
        match self {
            Self::Hunter(_) => None,
            Self::Prowler(_, cat) => Some(cat),
        }
    }

    fn gender(self) -> u8 {
        match self {
            Self::Hunter(hunter) => hunter.gender,
            Self::Prowler(..) => 0,
        }
    }
}

pub(crate) fn room_player() -> Option<RoomPlayer> {
    if let Some(hunter) = hunter(None).filter(|h| h.in_town) {
        return Some(RoomPlayer::Hunter(hunter));
    }
    let player = local_player()?;
    let cat = palico::prowler_in_town(player)?;
    slots::current()?;
    Some(RoomPlayer::Prowler(player, cat))
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Screen {
    Parts,
    Cats,
    CatParts,
    Sets,
    SetActions,
    Appearances(Target),
    WeaponHide(Target),
    Dye,
    Confirm(Action),
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Action {
    Look {
        target: Target,
        selection: u16,
        row: usize,
    },
    HideWeapon(Target, Visibility),
    Set,
}

const ANSWERS: [(&CStr, &CStr); 2] = [(c"是", c"Yes"), (c"否", c"No")];
const WEAPON_HIDE_MODES: [(&CStr, &CStr); 3] = [
    (c"始终显示", c"Always Show"),
    (c"一直隐藏", c"Always Hide"),
    (c"仅收起时隐藏", c"Hide While Sheathed"),
];

#[derive(Clone, Copy, PartialEq, Eq)]
enum Target {
    Hunter(usize),
    ArmorSet,
    Cat(palico::Actor, usize),
}

impl Target {
    fn fitting_group(self) -> u32 {
        use crate::wardrobe::{self, ARMOR, WEAPON};
        match self {
            Self::Hunter(crate::KINSECT) | Self::Cat(_, 0) => 0,
            Self::Hunter(category) if category < WEAPON_COUNT => WEAPON,
            Self::Hunter(id) => wardrobe::armor_request(crate::EQUIP_PARTS[id - WEAPON_COUNT + 1]),
            Self::ArmorSet => ARMOR,
            Self::Cat(owner, slot) => wardrobe::cat_request(owner, slot),
        }
    }

    fn is_hunter_weapon(self) -> bool {
        matches!(self, Self::Hunter(category) if category < WEAPON_COUNT && category != crate::KINSECT)
    }

    fn has_weapon_hide_row(self) -> bool {
        self.is_hunter_weapon() && crate::WEAPON_HIDING.load(Relaxed)
    }

    fn first_catalog_row(self) -> usize {
        if self == Self::Hunter(crate::KINSECT)
            || self == Self::ArmorSet
            || (self.is_hunter_weapon() && !self.has_weapon_hide_row())
        {
            1
        } else {
            2
        }
    }

    fn part_label(self, chinese: bool) -> &'static CStr {
        let row = match self {
            Self::Hunter(crate::KINSECT) => KINSECT_ROW,
            Self::Hunter(category) if category >= 15 => category - 14,
            Self::Hunter(_) => 0,
            Self::ArmorSet => ARMOR_SET_ROW,
            Self::Cat(_, slot) => slot,
        };
        localized(chinese, PARTS[row])
    }

    fn selected(self) -> u16 {
        match self {
            Self::Hunter(category) => selected(category),
            Self::ArmorSet => STOCK,
            Self::Cat(key, slot) => palico::selected(key, slot),
        }
    }

    fn choose(self, model: u16, gender: u8) -> bool {
        match self {
            Self::Hunter(category) => storage::choose(category, model),
            Self::ArmorSet => storage::choose_armor_set(catalog::armor_parts(model, gender)),
            Self::Cat(key, slot) => palico::choose(key, slot, model),
        }
    }

    fn can_preview(self) -> bool {
        match self {
            Self::Hunter(_) | Self::ArmorSet => true,
            Self::Cat(key, _) => palico::visible_in_town(key),
        }
    }

    fn wardrobe_active(self, player: u32) -> bool {
        use crate::wardrobe::covered;
        match self {
            Self::Hunter(crate::KINSECT) => false,
            Self::Hunter(category) if category >= WEAPON_COUNT => {
                covered(player, crate::EQUIP_PARTS[category - WEAPON_COUNT + 1])
            }
            Self::Hunter(_) => covered(player, crate::MAIN_WEAPON),
            Self::ArmorSet => (0..5).any(|part| covered(player, part)),
            Self::Cat(owner, slot) => palico::wardrobe_active(owner, slot),
        }
    }

    fn preview(self, player: RoomPlayer, model: u16) {
        match (self, player) {
            (Self::Hunter(category), RoomPlayer::Hunter(h)) => preview_model(h, category, model),
            (Self::ArmorSet, RoomPlayer::Hunter(h)) => {
                crate::preview_armor_set(h, model);
            }
            (Self::Cat(actor, slot), _) if palico::visible_in_town(actor) => {
                palico::preview(actor, slot, model);
            }
            _ => {}
        }
    }

    fn models(self, gender: u8) -> catalog::MenuList {
        match self {
            Self::Hunter(category) => catalog::menu_appearances(category, gender),
            Self::ArmorSet => catalog::menu_armor_sets(gender),
            Self::Cat(_, slot) => catalog::menu_appearances(palico::category(slot), 0),
        }
    }
}

fn clear_previews() {
    clear_preview();
    palico::clear_preview();
}

struct Menu {
    owner: u32,
    player: u32,
    prowler: Option<palico::Actor>,
    chinese: bool,
    screen: Screen,
    part_row: u8,
    cat_row: usize,
    cat_part_row: usize,
    set_row: Option<usize>,
    sets: Option<sets::Library>,
    set_labels: Vec<(SetRow, CString)>,
    cats: Vec<palico::Cat>,
    models: catalog::MenuList,
    query: String,
    keyboard: u32,
    skip_preview: Option<usize>,
    status: Option<CString>,
    status_index: u32,
    wardrobe_covered: bool,
    wardrobe_fitting: bool,
    heading: Option<CString>,
    original_selector: [u32; 7],
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum SetRow {
    New,
    Saved(usize),
    Previous,
    Next,
}

static mut MENU: Menu = Menu {
    owner: 0,
    player: 0,
    prowler: None,
    chinese: false,
    screen: Screen::Parts,
    part_row: 0,
    cat_row: 0,
    cat_part_row: 0,
    set_row: None,
    sets: None,
    set_labels: Vec::new(),
    cats: Vec::new(),
    models: catalog::MenuList::empty(),
    query: String::new(),
    keyboard: 0,
    skip_preview: None,
    status: None,
    status_index: 72,
    wardrobe_covered: false,
    wardrobe_fitting: false,
    heading: None,
    original_selector: [0; 7],
};
static HELP_READY: AtomicBool = AtomicBool::new(false);
static HELP_TEXT: AtomicU32 = AtomicU32::new(0);

pub(crate) fn short(address: u32) -> u16 {
    unsafe { (address as *const u16).read_volatile() }
}

pub(crate) fn put8(address: u32, value: u8) {
    unsafe { (address as *mut u8).write_volatile(value) };
}

pub(crate) fn put16(address: u32, value: u16) {
    unsafe { (address as *mut u16).write_volatile(value) };
}

pub(crate) fn put32(address: u32, value: u32) {
    unsafe { (address as *mut u32).write_volatile(value) };
}

pub(crate) fn selector_index(selector: u32) -> usize {
    usize::from(byte(selector + 13))
        + usize::from(byte(selector + 14)) * usize::from(short(selector + 16))
}

pub(crate) fn input() -> (u32, u32) {
    let input = word(BASE.load(Relaxed) + INPUT_MANAGER);
    if input == 0 {
        return (0, 0);
    }
    let pressed = word(input + 0x6bfc);
    (pressed, pressed | word(input + 0x6c34))
}

pub(crate) fn localized(chinese: bool, pair: (&'static CStr, &'static CStr)) -> &'static CStr {
    if chinese { pair.0 } else { pair.1 }
}

pub(crate) fn setup_selector(selector: u32, page_size: usize, entries: usize, focus: usize) {
    let base = BASE.load(Relaxed);
    let start: extern "C" fn(u32, u32, u32, u32) =
        unsafe { core::mem::transmute(base + 0x54_edec) };
    let count: extern "C" fn(u32, u32, u32) = unsafe { core::mem::transmute(base + 0x54_ee34) };
    start(selector, page_size as u32, 1, 0);
    count(selector, entries as u32, 3);
    put8(selector + 13, (focus % page_size) as u8);
    put16(selector + 16, (focus / page_size) as u16);
}

pub(crate) fn play_sound(event: u32) {
    let function: extern "C" fn(u32, u32) =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + 0x54_f260) };
    function(0, event);
}

pub(crate) fn help(index: u32, chinese: bool, pair: (&'static CStr, &'static CStr)) {
    help_text(index, localized(chinese, pair));
}

fn help_text(index: u32, text: &CStr) {
    if !HELP_READY.load(Relaxed) {
        return;
    }
    let show: extern "C" fn(u32, u32, u32, u32, u32, u32, u32) =
        unsafe { core::mem::transmute(BASE.load(Relaxed) + 0x65_e5bc) };
    HELP_TEXT.store(text.as_ptr() as u32, Relaxed);
    show(4, 1, 14, index, 0, 0, 0);
    HELP_TEXT.store(0, Relaxed);
}

impl Menu {
    fn notify_wardrobe(&self) {
        use crate::wardrobe;
        if self.owner == 0 {
            return;
        }
        let group = match self.screen {
            Screen::Appearances(t)
            | Screen::WeaponHide(t)
            | Screen::Confirm(Action::Look { target: t, .. } | Action::HideWeapon(t, _)) => {
                t.fitting_group()
            }
            Screen::Dye => wardrobe::ARMOR,
            Screen::Sets | Screen::SetActions | Screen::Confirm(Action::Set)
                if self.prowler.is_none() =>
            {
                wardrobe::ARMOR | wardrobe::WEAPON
            }
            _ => 0,
        };
        wardrobe::editor(wardrobe::OPEN | group);
    }

    fn open(&mut self, ui: u32, player: RoomPlayer, chinese: bool) {
        self.owner = ui;
        self.player = player.address();
        self.prowler = player.prowler();
        self.chinese = chinese;
        for (i, value) in self.original_selector.iter_mut().enumerate() {
            *value = word(ui + SELECTOR + 8 + 4 * i as u32);
        }
        self.part_row = 0;
        self.cat_row = 0;
        preview_camera::open(self.player);
        self.parts();
        info!("[free_transmog] opened room service appearance menu");
    }

    fn setup_page(&self, entries: usize, focus: usize) {
        setup_selector(self.owner + SELECTOR, PAGE_SIZE, entries, focus);
    }

    fn appearance_part_count(&self) -> usize {
        if self.prowler.is_some() {
            return PROWLER_PALICO_ROW + 1;
        }
        KINSECT_ROW
            + usize::from(
                hunter(Some(self.player)).is_some_and(|h| h.weapon == crate::INSECT_GLAIVE),
            )
    }

    fn part_count(&self) -> usize {
        self.appearance_part_count()
            + usize::from(self.has_dye())
            + usize::from(self.has_native_fusion())
    }

    fn has_dye(&self) -> bool {
        self.prowler.is_none() && dye::enabled()
    }

    fn has_native_fusion(&self) -> bool {
        self.prowler.is_none() && native_fusion::enabled()
    }

    fn fusion_row(&self) -> Option<usize> {
        self.has_native_fusion()
            .then(|| self.appearance_part_count() + usize::from(self.has_dye()))
    }

    fn parts(&mut self) {
        self.screen = Screen::Parts;
        self.heading = None;
        self.setup_page(self.part_count(), usize::from(self.part_row));
        self.parts_heading();
        help(
            63,
            self.chinese,
            (
                c"选择装备部位。左右翻页，右摇杆旋转预览。",
                c"Choose a slot. Left/Right changes page, right stick rotates preview.",
            ),
        );
    }

    fn parts_heading(&mut self) {
        let selector = self.owner + SELECTOR;
        let pages = short(selector + 18);
        if pages > 1 {
            let page = short(selector + 16) + 1;
            let title = if self.chinese {
                "自由幻化"
            } else {
                "Equipment Appearance"
            };
            self.heading = CString::new(format!("{title} {page}/{pages}")).ok();
        }
    }

    fn cats(&mut self) {
        self.screen = Screen::Cats;
        self.heading = None;
        self.setup_page(self.cats.len(), self.cat_row);
        help(69, self.chinese, (c"选择随从猫。", c"Choose a Palico."));
    }

    fn cat_parts(&mut self) {
        self.screen = Screen::CatParts;
        self.heading = None;
        self.setup_page(palico::PART_COUNT, self.cat_part_row);
        help(
            63,
            self.chinese,
            (c"选择要幻化的装备部位。", c"Choose an equipment slot."),
        );
    }

    fn show_sets(&mut self) {
        let library = self.sets.as_ref().unwrap();
        self.set_labels.clear();
        if library.group() > 0 {
            self.set_labels.push((
                SetRow::Previous,
                localized(self.chinese, PREVIOUS_GROUP).to_owned(),
            ));
        }
        if library.has_next() {
            self.set_labels
                .push((SetRow::Next, localized(self.chinese, NEXT_GROUP).to_owned()));
        }
        if library.free_slot().is_some() || !library.has_next() {
            self.set_labels
                .push((SetRow::New, localized(self.chinese, NEW_SET).to_owned()));
        }
        self.set_labels.extend(library.names().map(|(slot, name)| {
            let label = name.to_str().unwrap_or("");
            let number = library.number(slot);
            (
                SetRow::Saved(slot),
                CString::new(format!("{number:02}  {label}")).unwrap(),
            )
        }));
        self.screen = Screen::Sets;
        let focus = self
            .set_row
            .and_then(|slot| {
                self.set_labels
                    .iter()
                    .position(|(action, _)| *action == SetRow::Saved(slot))
            })
            .unwrap_or(0);
        self.setup_page(self.set_labels.len(), focus);
        self.sets_heading();
        help(
            69,
            self.chinese,
            (
                c"选择组合或新建。左右翻页，X 跳转组号。",
                c"Choose or create a preset. Left/Right turns pages, X jumps to a group.",
            ),
        );
    }

    fn sets_heading(&mut self) {
        let group = self.sets.as_ref().unwrap().group() + 1;
        let selector = self.owner + SELECTOR;
        let page = short(selector + 16) + 1;
        let pages = short(selector + 18).max(1);
        let title = if self.chinese { "组合" } else { "Presets" };
        self.heading = CString::new(format!("{title} {group} ({page}/{pages})")).ok();
    }

    fn show_set_actions(&mut self) {
        self.screen = Screen::SetActions;
        let library = self.sets.as_ref().unwrap();
        self.heading = Some(library.name(self.set_row.unwrap()).unwrap().to_owned());
        self.setup_page(2, 0);
        help(
            63,
            self.chinese,
            (
                c"应用此组合，或用当前外观覆盖它。",
                c"Apply this preset or replace it with the current appearance.",
            ),
        );
    }

    fn open_set_keyboard(&mut self) {
        let library = self.sets.as_ref().unwrap();
        let name = self
            .set_row
            .and_then(|slot| library.name(slot))
            .unwrap_or(c"");
        if let Some(manager) = keyboard::open(name) {
            self.screen = Screen::SetActions;
            self.keyboard = manager;
            help(
                75,
                self.chinese,
                (
                    c"输入组合名称并确认保存。",
                    c"Name the preset and confirm to save.",
                ),
            );
        }
    }

    fn appearances(&mut self, h: RoomPlayer, target: Target) {
        self.screen = Screen::Appearances(target);
        self.models = target.models(h.gender());
        self.filter(target, String::new());
    }

    fn filter(&mut self, target: Target, query: String) {
        self.skip_preview = None;
        // Japanese and Chinese names can be entered with full-width Latin characters.
        let normalized: String = query
            .chars()
            .map(|character| match character {
                '\u{3000}' => ' ',
                '\u{ff01}'..='\u{ff5e}' => char::from_u32(character as u32 - 0xfee0).unwrap(),
                _ => character,
            })
            .collect();
        let normalized = normalized.trim();
        self.models.filter(normalized);
        if self.models.is_empty() {
            play_sound(3);
        }
        self.query = if normalized.is_empty() {
            String::new()
        } else {
            query
        };
        let current = target.selected();
        let focus = self.models.position(current).map_or_else(
            || {
                if self.query.is_empty() || self.models.is_empty() {
                    usize::from(current == EMPTY_LOOK)
                } else {
                    target.first_catalog_row()
                }
            },
            |index| index + target.first_catalog_row(),
        );
        self.setup_page(self.models.len() + target.first_catalog_row(), focus);
        self.appearance_help(target);
    }

    fn appearance_help(&mut self, target: Target) {
        let selector = self.owner + SELECTOR;
        let page = short(selector + 16) + 1;
        let pages = short(selector + 18).max(1);
        let part = target.part_label(self.chinese).to_str().unwrap_or("");
        self.heading = CString::new(format!("{part} {page}/{pages}")).ok();
        let covered = target.wardrobe_active(self.player);
        self.wardrobe_covered = covered;
        self.wardrobe_fitting = crate::wardrobe::fitting();
        let status = match (self.chinese, self.query.is_empty(), target.can_preview()) {
            (true, false, _) if self.models.is_empty() => "没有匹配的外观　X 重搜　Y 清除　ZL 还原",
            (false, false, _) if self.models.is_empty() => "No matching looks   X Search   Y Clear",
            (true, true, _) if self.wardrobe_fitting => "试穿中　返回部位列表恢复衣橱　X 搜索",
            (false, true, _) if self.wardrobe_fitting => {
                "Fitting. Back restores Wardrobe.  X Search"
            }
            (true, true, _) if covered => "衣橱覆盖的部位会在还原衣橱后显示幻化　X 搜索",
            (false, true, _) if covered => {
                "Reset the Wardrobe look to see covered parts.  X Search"
            }
            (true, true, true) => "X 搜索　ZL 还原　左右翻页　光标预览",
            (true, true, false) => "X 搜索　ZL 还原　确认后随从出场时显示",
            (true, false, _) => "X 重新搜索　Y 清除筛选　ZL 还原",
            (false, true, true) => "X Search   ZL Restore   Left/Right Page",
            (false, true, false) => "X Search   ZL Restore   Apply for next deployment",
            (false, false, _) => "X Search   Y Clear filter   ZL Restore",
        };
        if let Ok(status) = CString::new(status) {
            self.status = Some(status);
            self.status_index ^= 1;
            help_text(self.status_index, self.status.as_deref().unwrap());
        }
    }

    fn confirm(&mut self, action: Action) {
        let prompt = match action {
            Action::Look {
                target: Target::ArmorSet,
                selection: STOCK,
                ..
            } => {
                clear_previews();
                (c"还原所有防具部位的外观？", c"Restore all armor slots?")
            }
            Action::Look {
                selection: STOCK, ..
            } => {
                clear_previews();
                (
                    c"还原该部位的装备外观？",
                    c"Restore this equipment slot's look?",
                )
            }
            Action::Look {
                selection: EMPTY_LOOK,
                ..
            } => (c"应用无装备外观？", c"Apply the unequipped look?"),
            Action::Look {
                target: Target::ArmorSet,
                ..
            } => (c"应用所选整套防具外观？", c"Apply the whole armor set?"),
            Action::Look { .. } => (c"应用所选外观？", c"Apply the selected appearance?"),
            Action::HideWeapon(_, Visibility::Shown) => {
                (c"始终显示武器？", c"Always show the weapon?")
            }
            Action::HideWeapon(_, Visibility::AlwaysHidden) => {
                (c"一直隐藏武器？", c"Always hide the weapon?")
            }
            Action::HideWeapon(_, Visibility::HiddenWhileSheathed) => (
                c"仅在武器收起时隐藏？",
                c"Hide the weapon only while sheathed?",
            ),
            Action::Set => (c"应用幻化组合？", c"Apply this appearance set?"),
        };
        self.screen = Screen::Confirm(action);
        self.heading = Some(localized(self.chinese, prompt).to_owned());
        self.setup_page(ANSWERS.len(), 1);
        play_sound(1);
        help(66, self.chinese, prompt);
    }

    fn weapon_hide_modes(&mut self, target: Target) {
        let Target::Hunter(weapon) = target else {
            return;
        };
        let title = (c"武器隐藏方式", c"Weapon Visibility");
        clear_previews();
        self.screen = Screen::WeaponHide(target);
        self.heading = Some(localized(self.chinese, title).to_owned());
        self.setup_page(WEAPON_HIDE_MODES.len(), visibility(weapon) as usize);
        if crate::wardrobe::fitting()
            || hunter(Some(self.player)).is_some_and(crate::wardrobe::weapon_visibility)
        {
            help(
                66,
                self.chinese,
                (
                    c"还原衣橱武器和显隐后使用此设置。",
                    c"Reset Wardrobe weapon and visibility to use this setting.",
                ),
            );
        } else {
            help(66, self.chinese, title);
        }
    }

    fn return_to_looks(&mut self, target: Target, row: usize, skip_preview: bool) {
        self.screen = Screen::Appearances(target);
        self.skip_preview = skip_preview.then_some(row);
        self.setup_page(self.models.len() + target.first_catalog_row(), row);
        self.appearance_help(target);
    }

    fn finish_confirmation(&mut self, player: RoomPlayer, action: Action, yes: bool) {
        clear_previews();
        let success = match action {
            Action::Look {
                target,
                selection,
                row,
            } => {
                let applied = yes && target.choose(selection, player.gender());
                let row = if applied && selection == STOCK {
                    0
                } else {
                    row
                };
                self.return_to_looks(target, row, !applied);
                applied
            }
            Action::HideWeapon(target, mode) => {
                let Target::Hunter(weapon) = target else {
                    unreachable!()
                };
                let applied = yes && storage::choose_visibility(weapon, mode);
                self.return_to_looks(target, 1, false);
                applied
            }
            Action::Set => {
                let applied = yes && self.sets.as_ref().unwrap().apply(self.set_row.unwrap());
                if applied {
                    self.show_sets();
                } else {
                    self.show_set_actions();
                }
                applied
            }
        };
        if !yes {
            play_sound(2);
        } else if success {
            play_sound(1);
            help(
                65,
                self.chinese,
                match action {
                    Action::Look {
                        selection: STOCK, ..
                    } => (c"已还原装备外观。", c"Equipment look restored."),
                    Action::Look { .. } => (c"外观已应用。", c"Appearance applied."),
                    Action::HideWeapon(..) => {
                        (c"已保存武器显示设置。", c"Weapon visibility saved.")
                    }
                    Action::Set => (c"已应用幻化组合。", c"Appearance set applied."),
                },
            );
        } else {
            self.set_save_error();
        }
    }

    fn label(&self, index: usize) -> Option<&CStr> {
        match self.screen {
            Screen::Parts if self.prowler.is_some() => {
                let part = match index {
                    0..=2 => index,
                    PROWLER_SET_ROW => SETS_ROW,
                    PROWLER_PALICO_ROW => PALICO_ROW,
                    _ => return None,
                };
                Some(localized(self.chinese, PARTS[part]))
            }
            Screen::Parts if self.has_dye() && index == self.appearance_part_count() => {
                Some(localized(self.chinese, DYE_LABEL))
            }
            Screen::Parts if self.fusion_row() == Some(index) => {
                Some(localized(self.chinese, FUSION_LABEL))
            }
            Screen::Parts => PARTS[..self.appearance_part_count()]
                .get(index)
                .map(|&pair| localized(self.chinese, pair)),
            Screen::Dye => None,
            Screen::Cats => self.cats.get(index).map(|cat| cat.name.as_c_str()),
            Screen::CatParts => PARTS[..palico::PART_COUNT]
                .get(index)
                .map(|&pair| localized(self.chinese, pair)),
            Screen::Sets => self
                .set_labels
                .get(index)
                .map(|(_, label)| label.as_c_str()),
            Screen::SetActions => {
                self.set_row?;
                match index {
                    0 => Some(localized(self.chinese, APPLY_SET)),
                    1 => Some(localized(self.chinese, SAVE_SET)),
                    _ => None,
                }
            }
            Screen::Confirm(_) => ANSWERS
                .get(index)
                .map(|&pair| localized(self.chinese, pair)),
            Screen::WeaponHide(_) => WEAPON_HIDE_MODES
                .get(index)
                .map(|&pair| localized(self.chinese, pair)),
            Screen::Appearances(Target::ArmorSet) if index == 0 => Some(localized(
                self.chinese,
                (c"还原全部防具外观", c"Restore All Armor Looks"),
            )),
            Screen::Appearances(_) if index == 0 => Some(localized(
                self.chinese,
                (c"还原装备外观", c"Restore Equipment Look"),
            )),
            Screen::Appearances(target) if index == 1 && target.has_weapon_hide_row() => {
                Some(localized(self.chinese, (c"隐藏武器", c"Hide Weapon")))
            }
            Screen::Appearances(target) if index == 1 && target.first_catalog_row() == 2 => {
                Some(localized(self.chinese, (c"无装备外观", c"Unequipped Look")))
            }
            Screen::Appearances(target) => self
                .models
                .get(index - target.first_catalog_row())
                .map(|entry| localized(self.chinese, entry.labels)),
        }
    }

    fn restore(&mut self) {
        let ui = self.owner;
        for (i, &value) in self.original_selector.iter().enumerate() {
            put32(ui + SELECTOR + 8 + 4 * i as u32, value);
        }
        self.discard();
        put32(ui + 816, 9); // Refresh the native room help after returning.
    }

    fn discard(&mut self) {
        crate::wardrobe::editor(0);
        self.models = catalog::MenuList::empty();
        self.query = String::new();
        if self.screen == Screen::Dye {
            dye::close_carrier(self.owner);
        }
        self.owner = 0;
        self.keyboard = 0;
        self.sets = None;
        preview_camera::close();
        clear_previews();
    }

    fn tick(&mut self, h: RoomPlayer, pressed: u32, mut repeat: u32) {
        let ui = self.owner;
        let rotating = self.keyboard == 0 && preview_camera::rotate(h.address());
        // Filter only this menu's navigation. Keep the pad untouched for
        // Wardrobe, which samples its shortcuts separately on host.frame.
        let mut ignored = if rotating { 0xa0 } else { 0 };
        if crate::wardrobe::shortcuts() {
            let input = word(BASE.load(Relaxed) + INPUT_MANAGER);
            if input != 0 && word(input + 0x6bf4) & 0x100 != 0 {
                ignored |= 0xf0;
            }
        }
        repeat &= !ignored;
        if self.screen == Screen::Dye {
            match dye::update_carrier(ignored) {
                dye::State::Editing => {}
                state => {
                    dye::close_carrier(ui);
                    self.parts();
                    if matches!(state, dye::State::SaveFailed) {
                        self.set_save_error();
                    }
                }
            }
            return;
        }
        if self.screen == Screen::Sets {
            if self.keyboard != 0 {
                if let Some(result) = keyboard::result(self.keyboard) {
                    self.keyboard = 0;
                    match result {
                        Some(input) => {
                            let group = input
                                .parse::<usize>()
                                .ok()
                                .and_then(|number| number.checked_sub(1));
                            if group.is_some_and(|group| self.sets.as_mut().unwrap().move_to(group))
                            {
                                self.set_row = None;
                                self.show_sets();
                            } else {
                                self.show_sets();
                                play_sound(3);
                                help(
                                    67,
                                    self.chinese,
                                    (c"找不到该组组合。", c"Preset group not found."),
                                );
                            }
                        }
                        None => self.show_sets(),
                    }
                }
                return;
            }
            if pressed & SEARCH != 0 {
                let group = self.sets.as_ref().unwrap().group() + 1;
                let label = CString::new(format!("{group}")).unwrap();
                if let Some(manager) = keyboard::open(&label) {
                    self.keyboard = manager;
                    help(
                        75,
                        self.chinese,
                        (c"输入组合组号。", c"Enter the preset group number."),
                    );
                }
                return;
            }
        }
        if self.screen == Screen::SetActions && self.keyboard != 0 {
            if let Some(result) = keyboard::result(self.keyboard) {
                self.keyboard = 0;
                if let Some(name) = result {
                    let library = self.sets.as_mut().unwrap();
                    let name = if name.is_empty() {
                        let number = self
                            .set_row
                            .map_or_else(|| library.next_number(), |slot| library.number(slot));
                        format!("{} {number:02}", if self.chinese { "组合" } else { "Set" },)
                    } else {
                        name
                    };
                    if let Some(slot) = library.save(self.set_row, &name) {
                        self.set_row = Some(slot);
                        self.show_sets();
                        play_sound(1);
                        help(
                            65,
                            self.chinese,
                            (c"已保存幻化组合。", c"Appearance set saved."),
                        );
                    } else {
                        self.show_sets();
                        self.set_save_error();
                    }
                } else if self.set_row.is_some() {
                    self.show_set_actions();
                } else {
                    self.show_sets();
                }
            }
            return;
        }
        if let Screen::Appearances(target) = self.screen {
            if self.keyboard != 0 {
                if let Some(result) = keyboard::result(self.keyboard) {
                    self.keyboard = 0;
                    if let Some(query) = result {
                        self.filter(target, query);
                    } else {
                        self.appearance_help(target);
                    }
                }
                return;
            }
            if self.wardrobe_fitting != crate::wardrobe::fitting()
                || self.wardrobe_covered != target.wardrobe_active(self.player)
            {
                self.appearance_help(target);
            }
            if pressed & SEARCH != 0 {
                if let Ok(initial) = CString::new(self.query.as_bytes()) {
                    if let Some(manager) = keyboard::open(&initial) {
                        clear_previews();
                        self.keyboard = manager;
                        help(
                            75,
                            self.chinese,
                            (
                                c"输入外观名称。回车确认，Esc 取消。",
                                c"Enter an appearance name. Enter confirms, Esc cancels.",
                            ),
                        );
                    }
                }
                return;
            }
            if pressed & CLEAR_SEARCH != 0 && !self.query.is_empty() {
                clear_previews();
                self.filter(target, String::new());
                return;
            }
            if pressed & RESTORE_LOOK != 0 {
                let row = selector_index(ui + SELECTOR);
                self.confirm(Action::Look {
                    target,
                    selection: STOCK,
                    row,
                });
                return;
            }
        }
        if pressed & CANCEL != 0 {
            play_sound(2);
            match self.screen {
                Screen::Parts => self.restore(),
                Screen::Dye => unreachable!(),
                Screen::Cats => self.parts(),
                Screen::CatParts => self.cats(),
                Screen::Sets => self.parts(),
                Screen::SetActions => self.show_sets(),
                Screen::Confirm(action) => self.finish_confirmation(h, action, false),
                Screen::WeaponHide(target) => self.return_to_looks(target, 1, false),
                Screen::Appearances(Target::Hunter(_) | Target::ArmorSet) => {
                    clear_previews();
                    self.parts();
                }
                Screen::Appearances(Target::Cat(actor, _)) => {
                    clear_previews();
                    if Some(actor) == self.prowler {
                        self.parts();
                    } else {
                        self.cat_parts();
                    }
                }
            }
            return;
        }
        let move_cursor: extern "C" fn(u32, u32) -> u32 =
            unsafe { core::mem::transmute(BASE.load(Relaxed) + 0x54_ee98) };
        let selector = ui + SELECTOR;
        if pressed & CONFIRM == 0 && move_cursor(selector, repeat) != 0 {
            self.skip_preview = None;
            if self.screen == Screen::Parts {
                self.parts_heading();
            }
            if self.screen == Screen::Sets {
                self.sets_heading();
            }
            if let Screen::Appearances(target) = self.screen {
                self.appearance_help(target);
            }
        }
        let row = selector_index(selector);
        match self.screen {
            Screen::Confirm(action) if pressed & CONFIRM != 0 => {
                self.finish_confirmation(h, action, row == 0);
            }
            Screen::WeaponHide(target)
                if pressed & CONFIRM != 0 && row < WEAPON_HIDE_MODES.len() =>
            {
                self.confirm(Action::HideWeapon(target, Visibility::ALL[row]));
            }
            Screen::Parts
                if pressed & CONFIRM != 0
                    && row
                        == if self.prowler.is_some() {
                            PROWLER_SET_ROW
                        } else {
                            SETS_ROW
                        } =>
            {
                let target = self
                    .prowler
                    .map_or(sets::Target::Hunter, sets::Target::Prowler);
                if let Some(library) = sets::Library::load(target) {
                    self.part_row = row as u8;
                    self.set_row = None;
                    self.sets = Some(library);
                    play_sound(1);
                    self.show_sets();
                } else {
                    self.set_save_error();
                }
            }
            Screen::Sets if pressed & CONFIRM != 0 && row < self.set_labels.len() => {
                play_sound(1);
                match self.set_labels[row].0 {
                    SetRow::New => {
                        self.set_row = None;
                        self.open_set_keyboard();
                    }
                    SetRow::Saved(slot) => {
                        self.set_row = Some(slot);
                        self.show_set_actions();
                    }
                    direction => {
                        let library = self.sets.as_mut().unwrap();
                        let group = if direction == SetRow::Previous {
                            library.group() - 1
                        } else {
                            library.group() + 1
                        };
                        if library.move_to(group) {
                            self.set_row = None;
                            self.show_sets();
                        } else {
                            self.set_save_error();
                        }
                    }
                }
            }
            Screen::SetActions if pressed & CONFIRM != 0 => {
                if row == 0 {
                    self.confirm(Action::Set);
                } else {
                    self.open_set_keyboard();
                }
            }
            Screen::Parts
                if pressed & CONFIRM != 0
                    && row
                        == if self.prowler.is_some() {
                            PROWLER_PALICO_ROW
                        } else {
                            PALICO_ROW
                        } =>
            {
                self.cats = palico::roster();
                if self.cats.is_empty() {
                    play_sound(3);
                    help(
                        71,
                        self.chinese,
                        (c"还没有雇用随从猫。", c"No hired Palicoes."),
                    );
                    return;
                }
                if !slots::current().is_some_and(|slot| palico::load_for(slot, false)) {
                    self.set_save_error();
                    return;
                }
                self.part_row = row as u8;
                self.cat_row = self.cat_row.min(self.cats.len() - 1);
                play_sound(1);
                self.cats();
            }
            Screen::Parts if pressed & CONFIRM != 0 && self.fusion_row() == Some(row) => {
                let chinese = self.chinese;
                self.restore();
                if native_fusion::open(ui, chinese) {
                    play_sound(1);
                } else {
                    self.open(ui, h, chinese);
                    self.set_save_error();
                }
            }
            Screen::Parts
                if pressed & CONFIRM != 0
                    && self.has_dye()
                    && row == self.appearance_part_count() =>
            {
                self.part_row = row as u8;
                if !dye::open_for_room(ui) {
                    play_sound(3);
                    return;
                }
                self.screen = Screen::Dye;
                play_sound(1);
            }
            Screen::Parts if pressed & CONFIRM != 0 && row < self.part_count() => {
                if let RoomPlayer::Prowler(_, actor) = h {
                    if row < palico::PART_COUNT {
                        self.part_row = row as u8;
                        play_sound(1);
                        self.appearances(h, Target::Cat(actor, row));
                    }
                    return;
                }
                let RoomPlayer::Hunter(hunter) = h else {
                    return;
                };
                if row == ARMOR_SET_ROW {
                    self.part_row = row as u8;
                    play_sound(1);
                    self.appearances(h, Target::ArmorSet);
                    return;
                }
                let category = if row == KINSECT_ROW {
                    crate::KINSECT
                } else if row == 0 {
                    usize::from(hunter.weapon)
                } else {
                    14 + row
                };
                if row == 0
                    && (category >= WEAPON_COUNT
                        || category == crate::KINSECT
                        || catalog::MODELS[category].is_empty())
                {
                    play_sound(3);
                    return;
                }
                self.part_row = row as u8;
                play_sound(1);
                self.appearances(h, Target::Hunter(category));
            }
            Screen::Cats if pressed & CONFIRM != 0 && row < self.cats.len() => {
                self.cat_row = row;
                self.cat_part_row = 0;
                play_sound(1);
                self.cat_parts();
            }
            Screen::CatParts if pressed & CONFIRM != 0 && row < palico::PART_COUNT => {
                self.cat_part_row = row;
                play_sound(1);
                let cat = palico::Actor::Companion(self.cats[self.cat_row].key);
                self.appearances(h, Target::Cat(cat, row));
            }
            Screen::Appearances(target) => {
                if row == 1 && target.has_weapon_hide_row() {
                    if pressed & CONFIRM != 0 {
                        self.weapon_hide_modes(target);
                    } else {
                        clear_previews();
                    }
                    return;
                }
                let model = match row {
                    0 => STOCK,
                    1 if target.first_catalog_row() == 2 => EMPTY_LOOK,
                    _ => {
                        let Some(entry) = self.models.get(row - target.first_catalog_row()) else {
                            return;
                        };
                        entry.selection
                    }
                };
                if pressed & CONFIRM != 0 {
                    target.preview(h, model);
                    self.confirm(Action::Look {
                        target,
                        selection: model,
                        row,
                    });
                } else if self.skip_preview != Some(row)
                    && (model != target.selected()
                        || (target.is_hunter_weapon() && row >= target.first_catalog_row()))
                {
                    target.preview(h, model);
                } else {
                    clear_previews();
                }
            }
            _ => {}
        }
    }

    fn set_save_error(&self) {
        play_sound(3);
        help(
            67,
            self.chinese,
            (
                c"无法读取或保存幻化。",
                c"Could not read or save the appearance.",
            ),
        );
    }
}

pub(crate) fn open_room(ui: u32, h: RoomPlayer, chinese: bool) {
    storage::load_current();
    let menu = unsafe { &mut *addr_of_mut!(MENU) };
    menu.open(ui, h, chinese);
    menu.notify_wardrobe();
}

pub(crate) fn update_room(ui: u32, h: Option<RoomPlayer>, pressed: u32, repeat: u32) -> bool {
    let menu = unsafe { &mut *addr_of_mut!(MENU) };
    if menu.owner != ui {
        return false;
    }
    if let Some(h) = h.filter(|h| h.address() == menu.player && h.prowler() == menu.prowler) {
        menu.tick(h, pressed, repeat);
        menu.notify_wardrobe();
    } else {
        menu.restore();
    }
    true
}

pub(crate) fn room_labels(ui: u32, first: usize) -> Option<[Option<&'static CStr>; PAGE_SIZE]> {
    let menu = unsafe { &*core::ptr::addr_of!(MENU) };
    (menu.owner == ui).then(|| core::array::from_fn(|row| menu.label(first + row)))
}

pub(crate) fn room_heading(ui: u32) -> Option<&'static CStr> {
    let menu = unsafe { &*core::ptr::addr_of!(MENU) };
    (menu.owner == ui)
        .then(|| menu.heading.as_deref())
        .flatten()
}

pub(crate) fn dismiss_room(ui: u32) {
    let menu = unsafe { &mut *addr_of_mut!(MENU) };
    if menu.owner == ui {
        menu.discard();
    }
}

#[forge::hook(offset = 0x55_bac0)]
fn dialog_text(manager: u32, category: u32, group: u32, index: u32) -> u32 {
    if let Some(replacement) = native_fusion::dialog_text(category, group, index) {
        return replacement;
    }
    let replacement = HELP_TEXT.load(Relaxed);
    if replacement != 0 && category == 1 && group == 14 && (63..=75).contains(&index) {
        return replacement;
    }
    original!(manager, category, group, index)
}

pub(crate) fn install_help(base: u32) {
    if word(base + DIALOG_TEXT) == 0xe92d_4070 {
        forge::install_hook!(base, dialog_text);
        HELP_READY.store(true, Relaxed);
    }
}
