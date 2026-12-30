use alloc::{collections::BTreeMap, vec, vec::Vec};
use core::{cell::UnsafeCell, ffi::CStr};
use forge::os::sync::{Mutex, OnceLock, ScopedLock};
use log::info;

use super::{Actor, Key, Look, PART_COUNT, category, refresh};
use crate::{STOCK, catalog, slots, storage};

const STEM: &str = "palico_transmog";
const PROWLER_STEM: &str = "prowler_transmog";
const LEGACY: [&CStr; 2] = [
    c"savedata:/palico_transmog.a",
    c"savedata:/palico_transmog.b",
];
const HEADER: usize = 8;
const CHECKSUM: usize = 4;
const ENTRY: usize = 8 + PART_COUNT * 2;
const MAX_ENTRIES: usize = 4096;
type Choices = BTreeMap<Key, Look>;

struct Profiles {
    mutex: Mutex,
    data: UnsafeCell<[Option<(u32, Choices)>; slots::COUNT * 2]>,
}

// Only the entry point and menu callbacks load or save. The model hook shares
// their completed choices under the mutex, without holding it during file I/O.
unsafe impl Sync for Profiles {}
unsafe impl Send for Profiles {}

static PROFILES: OnceLock<Profiles> = OnceLock::new();

fn with_profile<T>(
    slot: usize,
    prowler: bool,
    f: impl FnOnce(&mut Option<(u32, Choices)>) -> T,
) -> T {
    let profiles = PROFILES.get_or_init(|| Profiles {
        mutex: Mutex::new(),
        data: UnsafeCell::new(core::array::from_fn(|_| None)),
    });
    let _lock = ScopedLock::new(&profiles.mutex);
    f(unsafe { &mut (*profiles.data.get())[slot + usize::from(prowler) * slots::COUNT] })
}

fn read(path: &CStr, buffer: &mut [u8]) -> Option<(u32, Choices)> {
    let size = storage::read_record(path, buffer)?;
    if size < HEADER + CHECKSUM || !(size - HEADER - CHECKSUM).is_multiple_of(ENTRY) {
        return None;
    }
    let (body, check) = buffer[..size].split_at(size - CHECKSUM);
    if &body[..4] != b"TMP1"
        || storage::checksum(body) != u32::from_le_bytes(check.try_into().ok()?)
    {
        return None;
    }
    let revision = u32::from_le_bytes(body[4..HEADER].try_into().ok()?);
    let mut choices = Choices::new();
    for entry in body[HEADER..].chunks_exact(ENTRY) {
        let key = Key::from_le_bytes(entry[..8].try_into().ok()?);
        let mut models = [STOCK; PART_COUNT];
        for (slot, raw) in entry[8..].chunks_exact(2).enumerate() {
            let model = u16::from_le_bytes([raw[0], raw[1]]);
            if catalog::supports_selection(category(slot), model) {
                models[slot] = model;
            }
        }
        if key != 0 && models != [STOCK; PART_COUNT] {
            choices.insert(key, models);
        }
    }
    Some((revision, choices))
}

fn stem(prowler: bool) -> &'static str {
    if prowler { PROWLER_STEM } else { STEM }
}

pub(crate) fn load_for(slot: usize, prowler: bool) -> bool {
    if with_profile(slot, prowler, |profile| profile.is_some()) {
        return true;
    }
    let Some(_mount) = storage::Mount::open() else {
        return false;
    };
    let mut buffer = vec![0; HEADER + MAX_ENTRIES * ENTRY + CHECKSUM];
    let latest = (0..2)
        .filter_map(|copy| read(&slots::path(stem(prowler), slot, copy), &mut buffer))
        .max_by_key(|(revision, _)| *revision)
        .or_else(|| {
            if !prowler && slots::legacy(slot) {
                LEGACY
                    .into_iter()
                    .filter_map(|path| read(path, &mut buffer))
                    .max_by_key(|(revision, _)| *revision)
            } else {
                None
            }
        })
        .unwrap_or_default();
    info!(
        "[free_transmog] loaded {} profile {} ({} cats) in save slot {}",
        if prowler { "Prowler" } else { "Palico" },
        latest.0,
        latest.1.len(),
        slot + 1
    );
    with_profile(slot, prowler, |profile| *profile = Some(latest));
    true
}

pub(crate) fn current(actor: Actor) -> Look {
    let Some(active) = slots::current() else {
        return [STOCK; PART_COUNT];
    };
    with_profile(active, actor.is_prowler(), |profile| {
        profile
            .as_ref()
            .and_then(|(_, choices)| choices.get(&actor.key()))
            .copied()
            .unwrap_or([STOCK; PART_COUNT])
    })
}

pub(crate) fn selected(actor: Actor, slot: usize) -> u16 {
    current(actor)[slot]
}

pub(crate) fn choose(actor: Actor, slot: usize, model: u16) -> bool {
    if !slots::current().is_some_and(|active| load_for(active, actor.is_prowler())) {
        return false;
    }
    let mut models = current(actor);
    models[slot] = model;
    apply(actor, models)
}

pub(crate) fn apply(actor: Actor, models: Look) -> bool {
    let prowler = actor.is_prowler();
    let Some(active) = slots::current().filter(|&active| load_for(active, prowler)) else {
        return false;
    };
    let previous = current(actor);
    if previous == models {
        return true;
    }
    let Some((revision, mut choices)) = with_profile(active, prowler, |profile| profile.clone())
    else {
        return false;
    };
    let new_revision = revision + 1;
    if models == [STOCK; PART_COUNT] {
        choices.remove(&actor.key());
    } else {
        choices.insert(actor.key(), models);
    }
    if choices.len() > MAX_ENTRIES {
        return false;
    }
    let Some(_mount) = storage::Mount::open() else {
        return false;
    };
    let mut data = Vec::with_capacity(HEADER + ENTRY * choices.len() + CHECKSUM);
    data.extend_from_slice(b"TMP1");
    data.extend_from_slice(&new_revision.to_le_bytes());
    for (key, models) in &choices {
        data.extend_from_slice(&key.to_le_bytes());
        for model in models {
            data.extend_from_slice(&model.to_le_bytes());
        }
    }
    data.extend_from_slice(&storage::checksum(&data).to_le_bytes());
    let path = slots::path(stem(prowler), active, (new_revision & 1) as usize);
    let mut check = vec![0; data.len()];
    if !storage::write_record(&path, &data)
        || storage::read_record(&path, &mut check) != Some(data.len())
        || data != check
    {
        return false;
    }
    with_profile(active, prowler, |profile| {
        *profile = Some((new_revision, choices))
    });
    for (slot, (&old, &new)) in previous.iter().zip(&models).enumerate() {
        if old != new {
            refresh(actor, slot);
        }
    }
    info!(
        "[free_transmog] saved {} appearance {:?} in save slot {}",
        if prowler { "Prowler" } else { "Palico" },
        models,
        active + 1
    );
    true
}
