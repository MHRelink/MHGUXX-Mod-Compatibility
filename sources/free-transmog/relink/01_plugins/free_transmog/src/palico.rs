use alloc::{ffi::CString, format, vec::Vec};
use core::sync::atomic::{AtomicU8, AtomicU32, AtomicU64, Ordering::Relaxed};

use crate::{
    BASE, CAT_ACTOR, PLAYER_EQUIP, PLAYER_FLAGS, PLAYER_MODE, STOCK, byte, local_player, part_idle,
    slots, word,
};

mod profile;
pub(crate) use profile::{apply, choose, current, load_for, selected};

const MANAGER: u32 = 0x188_5468;
const ACTORS: u32 = 28;
const PROWLER_INDEX: u32 = 79_944;
const ROSTER_ORDER: u32 = 79_950;
const ROSTER: u32 = 80_184;
const RECORD_SIZE: u32 = 1_376;
const HIRED: u32 = 629;
const ID: u32 = 632;
const NAME: u32 = 1_300;
const ROSTER_SIZE: usize = 84;
const AI_CAT: u8 = CAT_ACTOR | (1 << 1);
const MODEL_PARTS: [u32; 3] = [7, 4, 0];
const FIRST_CATEGORY: usize = crate::CATEGORY_COUNT;

pub(crate) type Key = u64;
pub(crate) const PART_COUNT: usize = MODEL_PARTS.len();
pub(crate) type Look = [u16; PART_COUNT];

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum Actor {
    Companion(Key),
    Prowler(Key),
}

impl Actor {
    fn key(self) -> Key {
        match self {
            Self::Companion(key) | Self::Prowler(key) => key,
        }
    }

    fn is_prowler(self) -> bool {
        matches!(self, Self::Prowler(_))
    }
}

static PREVIEW_KEY: AtomicU64 = AtomicU64::new(0);
static PREVIEW: AtomicU32 = AtomicU32::new(0);
static PREVIEW_PROFILE: AtomicU32 = AtomicU32::new(u32::MAX);
static PENDING: [AtomicU8; ROSTER_SIZE * 2] = [const { AtomicU8::new(0) }; ROSTER_SIZE * 2];

pub(crate) struct Cat {
    pub key: Key,
    pub name: CString,
}

pub(crate) fn category(slot: usize) -> usize {
    FIRST_CATEGORY + slot
}

fn manager() -> u32 {
    word(BASE.load(Relaxed) + MANAGER)
}

fn record(manager: u32, slot: usize) -> u32 {
    manager + ROSTER + RECORD_SIZE * slot as u32
}

fn key(record: u32) -> Key {
    if byte(record + HIRED) == 0 {
        return 0;
    }
    u64::from(word(record + ID)) | u64::from(word(record + ID + 4)) << 32
}

pub(crate) fn roster() -> Vec<Cat> {
    let manager = manager();
    let mut cats = Vec::<Cat>::new();
    if manager == 0 {
        return cats;
    }
    for index in 0..ROSTER_SIZE {
        let slot = usize::from(byte(manager + ROSTER_ORDER + index as u32));
        if slot >= ROSTER_SIZE {
            continue;
        }
        let record = record(manager, slot);
        let key = key(record);
        if key == 0 || cats.iter().any(|cat| cat.key == key) {
            continue;
        }
        let bytes = unsafe { core::slice::from_raw_parts((record + NAME) as *const u8, 32) };
        let end = bytes.iter().position(|&value| value == 0).unwrap_or(32);
        let name = core::str::from_utf8(&bytes[..end]).unwrap_or("?");
        if let Ok(name) = CString::new(format!("{}  {}", cats.len() + 1, name)) {
            cats.push(Cat { key, name });
        }
    }
    cats
}

fn local_actor(player: u32) -> Option<(Actor, usize)> {
    let manager = manager();
    if manager == 0 || player == 0 {
        return None;
    }
    match byte(player + PLAYER_FLAGS) & AI_CAT {
        CAT_ACTOR if local_player() == Some(player) => {
            let index = u32::from(byte(manager + PROWLER_INDEX));
            if index >= ROSTER_SIZE as u32 {
                return None;
            }
            let slot = usize::from(byte(manager + ROSTER_ORDER + index));
            if slot >= ROSTER_SIZE {
                return None;
            }
            let key = key(record(manager, slot));
            return (key != 0).then_some((Actor::Prowler(key), slot));
        }
        AI_CAT if (0..4).any(|slot| word(manager + ACTORS + 4 * slot) == player) => {}
        _ => return None,
    }
    let offset = word(player + PLAYER_EQUIP).checked_sub(manager + ROSTER)?;
    let slot = (offset / RECORD_SIZE) as usize;
    if slot >= ROSTER_SIZE || !offset.is_multiple_of(RECORD_SIZE) {
        return None;
    }
    let key = key(record(manager, slot));
    (key != 0).then_some((Actor::Companion(key), slot))
}

pub(crate) fn prowler_in_town(player: u32) -> Option<Actor> {
    (word(player + PLAYER_MODE) == 1)
        .then(|| local_actor(player))
        .flatten()
        .map(|(actor, _)| actor)
        .filter(|actor| actor.is_prowler())
}

pub(crate) fn visible_in_town(actor: Actor) -> bool {
    if actor.is_prowler() {
        return local_player().and_then(prowler_in_town) == Some(actor);
    }
    let manager = manager();
    manager != 0
        && (0..4).any(|slot| {
            let player = word(manager + ACTORS + 4 * slot);
            player != 0
                && word(player + PLAYER_MODE) == 1
                && local_actor(player).is_some_and(|(owner, _)| owner == actor)
        })
}

// Wardrobe numbers deployed seats, while our profiles follow roster keys.
// Never release the other seat, a Prowler or a companion still at home.
pub(crate) fn wardrobe_seat(owner: Actor) -> Option<u8> {
    let manager = manager();
    if manager == 0 || owner.is_prowler() {
        return None;
    }
    (0..4).find_map(|i| {
        let actor = word(manager + ACTORS + 4 * i);
        if actor == 0 || word(actor + PLAYER_MODE) != 1 || local_actor(actor)?.0 != owner {
            return None;
        }
        let seat = byte(actor + 0x1051);
        (seat < 2).then_some(seat)
    })
}

pub(crate) fn wardrobe_active(owner: Actor, slot: usize) -> bool {
    let manager = manager();
    !owner.is_prowler()
        && slot != 0
        && manager != 0
        && (0..4).any(|i| {
            let actor = word(manager + ACTORS + 4 * i);
            actor != 0
                && local_actor(actor).is_some_and(|(cat, _)| cat == owner)
                && crate::wardrobe::covered(actor, MODEL_PARTS[slot])
        })
}

fn pending(actor: Actor, record_slot: usize) -> &'static AtomicU8 {
    &PENDING[record_slot + usize::from(actor.is_prowler()) * ROSTER_SIZE]
}

fn refresh(actor: Actor, slot: usize) {
    let manager = manager();
    if manager != 0 {
        if let Some(record_slot) =
            (0..ROSTER_SIZE).find(|&slot| key(record(manager, slot)) == actor.key())
        {
            pending(actor, record_slot).fetch_or(1 << slot, Relaxed);
        }
    }
}

pub(crate) fn preview(actor: Actor, slot: usize, model: u16) {
    let Some(profile) = slots::current() else {
        return;
    };
    let choice =
        ((slot as u32 + 1) << 16) | (u32::from(actor.is_prowler()) << 31) | u32::from(model);
    if PREVIEW_PROFILE.load(Relaxed) == profile as u32
        && PREVIEW_KEY.load(Relaxed) == actor.key()
        && PREVIEW.load(Relaxed) == choice
    {
        return;
    }
    clear_preview();
    PREVIEW_PROFILE.store(profile as u32, Relaxed);
    PREVIEW_KEY.store(actor.key(), Relaxed);
    PREVIEW.store(choice, Relaxed);
    refresh(actor, slot);
}

pub(crate) fn clear_preview() {
    if PREVIEW.load(Relaxed) == 0 {
        return;
    }
    let choice = PREVIEW.swap(0, Relaxed);
    if choice != 0 {
        let key = PREVIEW_KEY.load(Relaxed);
        let actor = if choice >> 31 != 0 {
            Actor::Prowler(key)
        } else {
            Actor::Companion(key)
        };
        let slot = ((choice >> 16) & 0x7fff) as usize - 1;
        if selected(actor, slot) != choice as u16 {
            refresh(actor, slot);
        }
    }
}

pub(crate) fn selection_for(player: u32, part: u32) -> Option<(usize, u16)> {
    let slot = MODEL_PARTS
        .iter()
        .position(|&draw_part| draw_part == part)?;
    let (actor, _) = local_actor(player)?;
    let profile = slots::current()?;
    let choice = PREVIEW.load(Relaxed);
    let model = if word(player + PLAYER_MODE) == 1
        && PREVIEW_PROFILE.load(Relaxed) == profile as u32
        && PREVIEW_KEY.load(Relaxed) == actor.key()
        && (choice >> 16) & 0x7fff == slot as u32 + 1
        && choice >> 31 == u32::from(actor.is_prowler())
    {
        choice as u16
    } else {
        selected(actor, slot)
    };
    (model != STOCK).then_some((category(slot), model))
}

pub(crate) fn refresh_flags(player: u32) -> u32 {
    if word(player + PLAYER_MODE) != 1 || byte(player + PLAYER_FLAGS) & CAT_ACTOR == 0 {
        return 0;
    }
    let Some((actor, record_slot)) = local_actor(player) else {
        return 0;
    };
    let pending = pending(actor, record_slot);
    let requested = pending.load(Relaxed);
    if requested == 0 {
        return 0;
    }
    let mut ready = 0;
    let mut covered = 0;
    for (slot, part) in MODEL_PARTS.into_iter().enumerate() {
        let bit = 1 << slot;
        if requested & bit != 0 && part_idle(player, part) {
            if part != 7 && crate::wardrobe::covered(player, part) {
                covered |= bit;
            } else {
                ready |= bit;
            }
        }
    }
    pending.fetch_and(!(ready | covered), Relaxed);
    u32::from(ready)
}
