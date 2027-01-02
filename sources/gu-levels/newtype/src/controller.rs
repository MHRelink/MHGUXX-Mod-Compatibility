use crate::gesture::Input;
use crate::{
    abi::*,
    bank::*,
    catalog::*,
    equipment::*,
    forge::{self, Quote, bench},
    sigil,
};
use core::ptr::addr_of_mut;

pub const GEAR: u8 = 0;
pub const GEMS: u8 = 1;
pub const STATS: u8 = 2;
pub const DETAIL: u8 = 3;
pub const TREE: u8 = 4;
pub const CHARMS: u8 = 5;
pub const SMITH: u8 = 6;
pub const SALE: u8 = 7;
pub const SELL: u8 = 5;
pub const TAB_ORDER: [u8; 5] = [GEAR, DETAIL, STATS, TREE, CHARMS];
pub const PAGE: usize = 9;
pub const SKILLS: usize = 8;
pub const REMOVE: u8 = 1;
pub const MAKE: u8 = 2;
pub const RECALL: u8 = 3;
pub const CLEAR: u8 = 4;
pub const FILTER: [&str; 5] = ["全部", "复合", "冰原", "秘传", "GU 原版"];
pub const CUSTOM_KEY: u32 = 0x100000;
pub const ACTION_PREV: u32 = CUSTOM_KEY + 1;
pub const ACTION_NEXT: u32 = CUSTOM_KEY + 2;
pub const ACTION_TREE: u32 = CUSTOM_KEY + 3;
pub const ACTION_DETAIL: u32 = CUSTOM_KEY + 4;
pub const ACTION_CHARM: u32 = CUSTOM_KEY + 5;
pub const ACTION_CLEAR: u32 = CUSTOM_KEY + 6;
pub const ACTION_CONFIRM: u32 = CUSTOM_KEY + 7;
pub const ACTION_RECALL: u32 = CUSTOM_KEY + 8;
pub const ACTION_BROWSE: u32 = CUSTOM_KEY + 9;
pub const ACTION_FILTER: u32 = CUSTOM_KEY + 30;
pub const ACTION_RANK: u32 = CUSTOM_KEY + 50;
pub const ACTION_TAB: u32 = CUSTOM_KEY + 100;
pub const ACTION_SOCKET: u32 = CUSTOM_KEY + 200;
pub const ACTION_ROW: u32 = CUSTOM_KEY + 300;
pub const ACTION_SKILL: u32 = CUSTOM_KEY + 400;

pub struct State {
    pub view: u8,
    pub home: u8,
    pub back: u8,
    pub part: usize,
    pub socket: usize,
    pub rows: [u16; CAP],
    pub len: usize,
    pub cursor: usize,
    pub filter: usize,
    pub grade: usize,
    pub show: usize,
    pub modal: u8,
    pub cancel: bool,
    pub quote: Quote,
    pub skills: [u16; 349],
    pub skill_len: usize,
    pub skill: usize,
    pub skill_page: usize,
    pub all_trees: bool,
    pub detail_rank: usize,
    pub charm_title: Name,
    pub msg: &'static str,
    pub timer: u16,
    pub hold: u8,
    pub source_part: usize,
}
impl State {
    const NEW: Self = Self {
        view: GEAR,
        home: GEAR,
        back: GEAR,
        part: 0,
        socket: 0,
        rows: [0; CAP],
        len: 0,
        cursor: 0,
        filter: 0,
        grade: 0,
        show: 0,
        modal: 0,
        cancel: false,
        quote: Quote::EMPTY,
        skills: [0; 349],
        skill_len: 0,
        skill: 0,
        skill_page: 0,
        all_trees: false,
        detail_rank: 0,
        charm_title: Name::EMPTY,
        msg: "",
        timer: 0,
        hold: 0,
        source_part: 0,
    };
    pub fn entry(&self) -> u16 {
        if self.view == SMITH {
            product(self.recipe())
        } else {
            self.recipe()
        }
    }
    pub fn recipe(&self) -> u16 {
        if self.cursor < self.len {
            self.rows[self.cursor]
        } else {
            0
        }
    }
    pub fn selected_tree(&self) -> u16 {
        if self.skill < self.skill_len {
            self.skills[self.skill]
        } else {
            0
        }
    }
    pub fn piece(&self) -> Piece {
        sheet().pieces[self.part]
    }
    pub fn gem(&self) -> u16 {
        self.piece().m.gems[self.socket]
    }
    pub fn cap(&self) -> u8 {
        self.piece().m.grades[self.socket]
    }
    pub fn readonly(&self) -> bool {
        self.home == STATS || self.home == DETAIL
    }
    pub fn say(&mut self, msg: &'static str) {
        self.msg = msg;
        self.timer = 113;
    }
    pub fn error(&mut self, m: &'static str) {
        self.say(m);
        sound(3)
    }
    fn refresh_quote(&mut self) {
        if self.view == SMITH {
            self.quote = forge::quote(self.recipe())
        }
        if self.view == CHARMS && self.len > 0 {
            self.charm_title = title_at(self.entry() as usize)
        }
    }
    pub fn current_rank(&self, t: u16) -> usize {
        if t == TORSO {
            return rank(t, sheet().totals[t as usize]);
        }
        let id = sheet().effects[t as usize];
        if id == 0 {
            return 0;
        }
        // Iceborne stores a projected effect in the active list. The row is
        // cleared by GU when an equivalent native effect takes precedence.
        if (224..=328).contains(&t) {
            return rank(t, sheet().totals[t as usize]);
        }
        if !sheet().applied.contains(&id) {
            return 0;
        }
        tree(t)
            .effects
            .iter()
            .position(|e| e.id == id)
            .map_or(0, |i| i + 1)
    }
    fn rank_cursor(&mut self) {
        let t = self.selected_tree();
        let learned = sheet().totals[t as usize] as usize;
        self.detail_rank = self.current_rank(t).max(learned).saturating_sub(1);
    }
    pub fn refresh_skills(&mut self) {
        let old = self.selected_tree();
        self.skill_len = 0;
        for active in [true, false] {
            for t in 1..349u16 {
                if tree(t).effects.is_empty() && t != 203 {
                    continue;
                }
                if !self.all_trees && sheet().totals[t as usize] == 0 {
                    continue;
                }
                if (self.current_rank(t) > 0) != active {
                    continue;
                }
                self.skills[self.skill_len] = t;
                self.skill_len += 1;
            }
        }
        self.skill = self.skills[..self.skill_len]
            .iter()
            .position(|&s| s == old)
            .unwrap_or(0);
        self.skill_page = self
            .skill_page
            .min(self.skill_len.saturating_sub(1) / SKILLS);
        self.rank_cursor()
    }
    pub fn rows_for_view(&mut self, keep: u16) {
        self.len = 0;
        self.cursor = 0;
        if self.view == SALE {
            for id in 1..=sigil::count() as u16 {
                let Some(piece) = sigil::get(id) else {
                    continue;
                };
                if self.filter == 1 && piece.bound() || self.filter == 2 && !piece.bound() {
                    continue;
                }
                self.rows[self.len] = id;
                self.len += 1;
            }
        }
        if self.view == CHARMS {
            self.len = charms(&mut self.rows)
        }
        if matches!(self.view, GEMS | SMITH) {
            for (i, j) in CATALOG.iter().enumerate() {
                let n = i as u16 + 1;
                if self.filter != 0 && self.filter != 1 + j.group as usize {
                    continue;
                }
                if self.grade != 0 && self.grade != j.grade as usize {
                    continue;
                }
                if self.view == SMITH {
                    let mut offer = |id: usize| {
                        if self.show == 0 && !bench().unlocked[id]
                            || self.show == 1 && !bench().possible[id]
                        {
                            return;
                        }
                        self.rows[self.len] = id as u16 + 1;
                        self.len += 1;
                    };
                    offer(i);
                    if i >= EXTENDED {
                        if let Some(k) = ALTERNATE.iter().position(|r| r.0 == n) {
                            offer(COUNT + k)
                        }
                    }
                    continue;
                } else {
                    if bank().total[i] == 0 {
                        continue;
                    }
                    if self.show == 0
                        && (j.grade > self.cap() || bank().free(n) == 0 && self.gem() != n)
                    {
                        continue;
                    }
                }
                self.rows[self.len] = n;
                self.len += 1;
            }
        }
        if keep > 0 {
            self.cursor = self.rows[..self.len]
                .iter()
                .position(|&s| s == keep)
                .unwrap_or(0)
        }
        self.refresh_quote();
    }
    fn change(&mut self, next: u8) {
        if self.readonly() && matches!(next, GEAR | GEMS | CHARMS) {
            return;
        }
        self.modal = 0;
        self.timer = 0;
        self.show = 0;
        self.grade = 0;
        self.filter = 0;
        if next == TREE {
            self.back = if self.view == TREE {
                self.home
            } else {
                self.view
            };
            self.all_trees = false;
        }
        if self.view == TREE && next != TREE {
            self.all_trees = false;
            self.skill = 0;
            self.skill_len = 0;
            self.skill_page = 0;
        }
        self.view = next;
        if !matches!(next, SMITH | SALE) {
            self.refresh_skills()
        }
        if next == CHARMS {
            self.rows_for_view(sheet().pieces[6].idx as u16)
        } else if next == GEMS {
            self.rows_for_view(self.gem())
        } else if matches!(next, SMITH | SALE) {
            self.rows_for_view(0)
        }
    }
    fn select_page(&mut self, delta: i32) {
        if self.len == 0 {
            return;
        }
        self.cursor =
            step(self.cursor / PAGE, delta, self.len.div_ceil(PAGE)) * PAGE + self.cursor % PAGE;
        self.cursor = self.cursor.min(self.len - 1);
        self.refresh_quote();
    }
    fn choose(&mut self, k: u8) {
        if k == REMOVE && self.gem() == 0 {
            self.error("当前孔位尚未镶嵌");
            return;
        }
        if k == MAKE && (self.len == 0 || !self.quote.error.is_empty()) {
            self.error(if self.len == 0 {
                "当前分类没有配方"
            } else {
                self.quote.error
            });
            return;
        }
        if k == CLEAR && !sheet().pieces.iter().any(|p| p.m.gems != [0; 3]) {
            self.error("当前装备没有分级装饰品");
            return;
        }
        if k == SELL {
            if let Err(msg) = sigil::request(self.entry()) {
                self.error(msg);
                return;
            }
        }
        self.cancel = matches!(k, CLEAR | RECALL | SELL);
        self.modal = k;
        sound(6)
    }
    fn commit(&mut self) {
        let n = self.entry();
        let kind = self.modal;
        self.modal = 0;
        match kind {
            SELL => {
                let old = self.cursor;
                match sigil::sell(n) {
                    Ok(()) => {
                        sound(10);
                        self.say("已出售纹章，资金已入账")
                    }
                    Err(e) => self.error(e),
                }
                self.rows_for_view(0);
                self.cursor = old.min(self.len.saturating_sub(1));
            }
            MAKE => {
                let recipe = self.recipe();
                match forge::buy(recipe) {
                    Ok(()) => {
                        sound(10);
                        self.say("制作成功，已存入分级珠库")
                    }
                    Err(e) => self.error(e),
                }
                forge::start();
                self.rows_for_view(recipe)
            }
            REMOVE => {
                if fit(self.part, self.socket, 0) {
                    sound(10);
                    self.say("已卸下，装饰品返回分级珠库");
                    self.refresh_skills();
                    if self.view == GEMS {
                        self.rows_for_view(n)
                    }
                } else {
                    self.error("装备已变更，请重新打开")
                }
            }
            CLEAR | RECALL => {
                if !same_equipment() {
                    self.error("装备已变更，请重新打开");
                    return;
                }
                let indices = sheet().indices();
                if kind == CLEAR {
                    for i in indices {
                        for s in 0..3 {
                            bank().set(i, s, 0);
                        }
                    }
                    changed();
                    self.refresh_skills();
                    self.say("当前七件装备上的分级珠已卸下")
                } else {
                    let removed = bank().detach_inactive(&indices, n);
                    if removed == 0 {
                        self.error("其他装备上没有这颗珠子");
                        return;
                    }
                    self.rows_for_view(n);
                    self.say("已从未穿戴的装备中取回")
                }
                sound(10)
            }
            _ => {}
        }
    }
    fn handle(&mut self, mut key: u32) -> bool {
        self.hold = 12;
        if self.timer > 0 {
            self.timer -= 1
        }
        if key == 0 {
            return false;
        }
        self.timer = 0;
        if self.modal != 0 {
            if key == ACTION_CONFIRM {
                self.cancel = false;
                key = A
            }
            if key >= CUSTOM_KEY {
                return false;
            }
            if key & B != 0 {
                sigil::cancel();
                self.modal = 0;
                sound(2)
            } else if key & A != 0 {
                if self.cancel {
                    sigil::cancel();
                    self.modal = 0;
                    sound(2)
                } else {
                    self.commit()
                }
            } else if key & (UP | DOWN | LEFT | RIGHT) != 0 {
                self.cancel = !self.cancel;
                sound(1)
            }
            return false;
        }
        if (ACTION_FILTER..ACTION_FILTER + FILTER.len() as u32).contains(&key) {
            self.filter = (key - ACTION_FILTER) as usize;
            self.rows_for_view(0);
            sound(1);
            return false;
        }
        if (ACTION_RANK..ACTION_RANK + 7).contains(&key) {
            self.detail_rank = (key - ACTION_RANK) as usize;
            sound(1);
            return false;
        }
        if (ACTION_TAB..ACTION_TAB + 7).contains(&key) {
            self.change((key - ACTION_TAB) as u8);
            sound(1);
            return false;
        }
        if (ACTION_SOCKET..ACTION_SOCKET + 21).contains(&key) {
            let i = (key - ACTION_SOCKET) as usize;
            let hit = self.part == i / 3 && self.socket == i % 3;
            self.part = i / 3;
            self.socket = i % 3;
            key = if hit && self.view == GEAR { A } else { 0 }
        } else if (ACTION_ROW..ACTION_ROW + 32).contains(&key) {
            let i = self.cursor / PAGE * PAGE + (key - ACTION_ROW) as usize;
            if i < self.len {
                let same = i == self.cursor;
                self.cursor = i;
                self.refresh_quote();
                key = if same { A } else { 0 }
            } else {
                return false;
            }
        } else if (ACTION_SKILL..ACTION_SKILL + SKILLS as u32).contains(&key) {
            let i = self.skill_page * SKILLS + (key - ACTION_SKILL) as usize;
            if i < self.skill_len {
                let t = self.skills[i];
                if self.view != TREE {
                    self.change(TREE)
                }
                self.skill = self.skills[..self.skill_len]
                    .iter()
                    .position(|&v| v == t)
                    .unwrap_or(0);
                self.skill_page = self.skill / SKILLS;
                self.rank_cursor()
            }
            return false;
        }
        match key {
            ACTION_TREE => {
                self.change(TREE);
                return false;
            }
            ACTION_CLEAR => {
                self.choose(CLEAR);
                return false;
            }
            ACTION_RECALL => {
                self.choose(RECALL);
                return false;
            }
            ACTION_PREV | ACTION_NEXT => {
                let step_by = if key == ACTION_PREV { -1 } else { 1 };
                self.skill_page = step(
                    self.skill_page,
                    step_by,
                    self.skill_len.div_ceil(SKILLS).max(1),
                );
                self.skill = self.skill_page * SKILLS;
                self.rank_cursor();
                return false;
            }
            _ => {}
        }
        if key == 0 {
            sound(1);
            return false;
        }
        if key & B != 0 {
            let next = if self.view == GEMS {
                GEAR
            } else if self.view == TREE && self.view != self.home {
                self.back
            } else if self.view != self.home {
                self.home
            } else {
                return true;
            };
            self.change(next);
            sound(2);
            return false;
        }
        if self.view == SALE {
            if key & (L | R | X) != 0 {
                self.filter = step(
                    self.filter,
                    if key & L != 0 { -1 } else { 1 },
                    sigil::FILTERS.len(),
                );
                self.rows_for_view(0)
            } else if key & (LEFT | RIGHT) != 0 {
                self.select_page(if key & LEFT != 0 { -1 } else { 1 })
            } else if key & (UP | DOWN) != 0 && self.len != 0 {
                self.cursor = step(self.cursor, if key & UP != 0 { -1 } else { 1 }, self.len)
            } else if key & A != 0 {
                self.choose(SELL);
                return false;
            } else {
                return false;
            }
            sound(1);
            return false;
        }
        if matches!(self.view, GEMS | SMITH) {
            let smith = self.view == SMITH;
            if key & (L | R) != 0 {
                self.filter = step(self.filter, if key & L != 0 { -1 } else { 1 }, FILTER.len());
                self.rows_for_view(0)
            } else if key & (LEFT | RIGHT) != 0 {
                self.select_page(if key & LEFT != 0 { -1 } else { 1 })
            } else if key & (UP | DOWN) != 0 && self.len != 0 {
                self.cursor = step(self.cursor, if key & UP != 0 { -1 } else { 1 }, self.len);
                self.refresh_quote()
            } else if key & X != 0 {
                self.show = (self.show + 1) % if smith { 3 } else { 2 };
                self.rows_for_view(self.recipe())
            } else if (smith && key & Y != 0) || key & (ZL | ZR) != 0 {
                self.grade = step(self.grade, if key & ZL != 0 { -1 } else { 1 }, 5);
                self.rows_for_view(0)
            } else if key & Y != 0 {
                if self.entry() != 0 && bank().used(self.entry()) > 0 && self.gem() != self.entry()
                {
                    self.choose(RECALL)
                } else {
                    self.choose(REMOVE)
                }
                return false;
            } else if key & A != 0 {
                if smith {
                    self.choose(MAKE);
                    return false;
                }
                let n = self.entry();
                if n == 0 {
                    self.error("没有可选珠子，请到加工店制作");
                    return false;
                }
                if n == self.gem() {
                    self.change(GEAR);
                    sound(2);
                    return false;
                }
                if jewel(n).is_some_and(|j| j.grade > self.cap()) {
                    self.error("孔位等级不足");
                    return false;
                }
                if bank().free(n) == 0 {
                    self.error("该珠已被占用，可按 Y 从其他装备取回");
                    return false;
                }
                if fit(self.part, self.socket, n) {
                    self.change(GEAR);
                    self.say("已镶嵌，技能已更新");
                    sound(10)
                } else {
                    self.error("装备发生变化，请重新打开")
                }
                return false;
            } else {
                return false;
            }
            sound(1);
            return false;
        }
        if key & (L | R) != 0 {
            let tabs = if self.readonly() {
                &TAB_ORDER[1..4]
            } else {
                &TAB_ORDER[..]
            };
            let old = tabs.iter().position(|&v| v == self.view).unwrap_or(0);
            self.change(tabs[step(old, if key & L != 0 { -1 } else { 1 }, tabs.len())]);
            sound(1);
            return false;
        }
        if self.view != TREE && key & (ZL | ZR) != 0 {
            return self.handle(if key & ZL != 0 {
                ACTION_PREV
            } else {
                ACTION_NEXT
            });
        }
        if self.view == TREE {
            if key & X != 0 {
                self.all_trees = !self.all_trees;
                self.refresh_skills();
                self.skill_page = self.skill / SKILLS
            } else if key & (UP | DOWN | ZL | ZR) != 0 && self.skill_len > 0 {
                let d = if key & (UP | ZL) != 0 { -1 } else { 1 };
                if key & (ZL | ZR) != 0 {
                    self.skill =
                        step(self.skill / SKILLS, d, self.skill_len.div_ceil(SKILLS)) * SKILLS;
                } else {
                    self.skill = step(self.skill, d, self.skill_len)
                }
                self.skill_page = self.skill / SKILLS;
                self.rank_cursor()
            } else if key & (LEFT | RIGHT) != 0 {
                self.detail_rank = step(
                    self.detail_rank,
                    if key & LEFT != 0 { -1 } else { 1 },
                    tree(self.selected_tree()).effects.len().max(1),
                );
            } else if key & A != 0 {
                let t = self.selected_tree();
                if let Some(i) = sheet().pieces.iter().position(|p| contribution(*p, t) > 0) {
                    self.part = i;
                    self.change(if self.readonly() { DETAIL } else { GEAR })
                }
            } else {
                return false;
            }
        } else if self.view == CHARMS {
            if key & (UP | DOWN) != 0 && self.len != 0 {
                self.cursor = step(self.cursor, if key & UP != 0 { -1 } else { 1 }, self.len);
                self.refresh_quote()
            } else if key & (LEFT | RIGHT) != 0 {
                self.select_page(if key & LEFT != 0 { -1 } else { 1 })
            } else if key & A != 0 && self.len != 0 {
                if self.entry() as usize == sheet().pieces[6].idx {
                    self.part = 6;
                    self.socket = 0;
                    self.change(GEAR)
                } else {
                    self.say("在原版「更换装备」中穿戴这枚护石")
                }
            } else {
                return false;
            }
        } else if key & X != 0 {
            self.change(if self.view == STATS { DETAIL } else { STATS })
        } else if key & (DOWN | UP) != 0 {
            self.part = step(self.part, if key & UP != 0 { -1 } else { 1 }, 7)
        } else if key & (LEFT | RIGHT) != 0 {
            self.socket = step(self.socket, if key & LEFT != 0 { -1 } else { 1 }, 3)
        } else if key & A != 0 {
            if self.view != GEAR {
                self.change(TREE)
            } else if self.piece().m.original() {
                self.error("原版护石不能镶嵌分级珠，请先穿戴新版护石");
                return false;
            } else if self.piece().idx == VOID {
                self.error("此部位未装备可镶嵌的装备");
                return false;
            } else if self.cap() == 0 {
                self.error("此处没有装饰孔，请选择其他孔位");
                return false;
            } else {
                self.change(GEMS)
            }
        } else if key & Y != 0 {
            if self.view == GEAR {
                self.choose(REMOVE);
                return false;
            }
            self.change(TREE)
        } else {
            return false;
        }
        sound(1);
        false
    }
}
fn step(value: usize, by: i32, n: usize) -> usize {
    (value as i32 + by).rem_euclid(n.max(1) as i32) as usize
}
pub fn source_levels(p: Piece, t: u16) -> (i16, i16) {
    if t == 0 {
        return (0, 0);
    }
    let innate = p
        .inherent
        .iter()
        .filter(|s| s.tree == t)
        .map(|s| s.level as i16)
        .sum::<i16>();
    let gems =
        p.m.gems
            .iter()
            .filter_map(|&n| jewel(n))
            .filter(|j| j.tree == t)
            .map(|j| j.level as i16)
            .sum::<i16>();
    (innate, gems)
}
pub fn contribution(p: Piece, t: u16) -> i16 {
    let (innate, gems) = source_levels(p, t);
    innate + gems
}
pub fn multiplier(i: usize, copies: i16, boost: bool) -> i16 {
    match i {
        2 => 1 + copies,
        6 if boost => 2,
        _ => 1,
    }
}
// Rebuild the candidate from every source, before capping. Subtracting from
// a capped level loses overflow and misses indirect changes from a swap.
pub fn projected(pieces: &[Piece; 7], t: u16) -> i16 {
    let copies = pieces
        .iter()
        .filter(|&&p| contribution(p, TORSO) > 0)
        .count() as i16;
    if t == TORSO {
        return copies;
    }
    let boost = pieces.iter().any(|&p| contribution(p, CHARM_BOOST) > 0);
    let value = pieces
        .iter()
        .enumerate()
        .map(|(i, &p)| contribution(p, t) * multiplier(i, copies, boost))
        .sum::<i16>();
    if value > 0
        && !matches!(t, SECRET_ARTS | CHARM_BOOST)
        && pieces.iter().any(|&p| contribution(p, SECRET_ARTS) > 0)
    {
        value + 2
    } else {
        value
    }
}
pub fn candidate(u: &State, t: u16) -> (i16, usize) {
    let v = sheet().totals[t as usize];
    let now = u.current_rank(t);
    if u.view != GEMS || u.len == 0 || u.gem() == u.entry() {
        return (v, now);
    }
    let mut pieces = sheet().pieces;
    let before = projected(&pieces, t);
    pieces[u.part].m.gems[u.socket] = u.entry();
    let after = projected(&pieces, t);
    let primary = equivalent(t, matches!(sheet().weapon_kind, 4 | 6 | 10));
    let suppressed = primary != 0 && projected(&pieces, primary) > 0;
    let learned = rank(t, after);
    if suppressed {
        return (learned as i16, 0);
    }
    if before == after && !(primary != 0 && sheet().totals[primary as usize] > 0) {
        return (v, now);
    }
    let compatible = if (332..=348).contains(&t) {
        // The maintenance module uses this weapon order in $admit.
        const KIND: [i32; 17] = [0, 7, 1, 11, 2, 12, 3, 9, 8, 14, 13, 6, 4, 10, 16, 17, 18];
        KIND[t as usize - 332] == sheet().weapon_kind
    } else {
        // Do not present an already suppressed effect as active just because
        // a multiplier changed. A removed native blocker can release it.
        before == 0 || now > 0 || primary != 0 && sheet().totals[primary as usize] > 0
    };
    (learned as i16, if compatible { learned } else { 0 })
}
static mut UI: State = State::NEW;
pub fn state() -> &'static mut State {
    unsafe { &mut *addr_of_mut!(UI) }
}
pub fn show(home: u8) {
    let u = state();
    *u = State::NEW;
    u.home = home;
    u.part = if sheet().pieces[1].idx != VOID { 1 } else { 0 };
    u.change(home);
    u.hold = 12;
    crate::render::reset_pointer();
}
pub fn handle(raw: u32) -> bool {
    let input = crate::gesture::input(raw);
    let u = state();
    match input {
        Input::Key(k) => return u.handle(k),
        _ if u.modal != 0 => return u.handle(0),
        Input::Equip(part, socket)
            if matches!(u.view, GEAR | DETAIL | STATS) && part < 7 && socket < 3 =>
        {
            u.part = part;
            u.socket = socket;
        }
        Input::List(i) if matches!(u.view, SMITH | GEMS | CHARMS | SALE) && i < u.len => {
            u.cursor = i;
            u.refresh_quote()
        }
        Input::Skill(i) if i < u.skill_len => {
            u.skill = i;
            u.skill_page = i / SKILLS;
            u.rank_cursor()
        }
        _ => return u.handle(0),
    }
    u.timer = 0;
    sound(1);
    u.handle(0)
}
