use alloc::{ffi::CString, format, vec, vec::Vec};
use core::ffi::CStr;
use forge::fs::file_exists;
use log::info;

use crate::storage::{self, MODEL_OUTFIT_SIZE, OLD_OUTFIT_SIZE, OUTFIT_SIZE, Outfit};
use crate::{STOCK, catalog, palico, slots};

const PAGE_CAPACITY: usize = 64;
const NAME_SIZE: usize = 105;
const ENTRY_SIZE: usize = NAME_SIZE + OUTFIT_SIZE;
const BODY_SIZE: usize = 8 + PAGE_CAPACITY * ENTRY_SIZE;
const LEGACY: [&CStr; 2] = [
    c"savedata:/free_transmog_sets.a",
    c"savedata:/free_transmog_sets.b",
];

#[derive(Clone, Copy, PartialEq, Eq)]
pub(crate) enum Target {
    Hunter,
    Prowler(palico::Actor),
}

impl Target {
    fn path(self, profile: usize, page: usize, copy: usize) -> CString {
        let stem = match self {
            Self::Hunter => "free_transmog_sets",
            Self::Prowler(_) => "prowler_transmog_sets",
        };
        if page == 0 {
            slots::path(stem, profile, copy)
        } else {
            slots::path(&format!("{stem}_page{}", page + 1), profile, copy)
        }
    }

    fn capture(self, profile: usize) -> Option<Look> {
        match self {
            Self::Hunter => storage::capture_preset(profile).map(Look::Hunter),
            Self::Prowler(actor) => {
                palico::load_for(profile, true).then(|| Look::Prowler(palico::current(actor)))
            }
        }
    }

    fn decode(self, bytes: &[u8]) -> Look {
        match self {
            Self::Hunter => Look::Hunter(Outfit::decode(bytes)),
            Self::Prowler(_) => Look::Prowler(core::array::from_fn(|part| {
                let model = u16::from_le_bytes([bytes[2 * part], bytes[2 * part + 1]]);
                if catalog::supports_selection(palico::category(part), model) {
                    model
                } else {
                    STOCK
                }
            })),
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Look {
    Hunter(Outfit),
    Prowler(palico::Look),
}

impl Look {
    fn encode(self, bytes: &mut [u8]) {
        match self {
            Self::Hunter(outfit) => outfit.encode(bytes),
            Self::Prowler(models) => {
                for (model, raw) in models.into_iter().zip(bytes.chunks_exact_mut(2)) {
                    raw.copy_from_slice(&model.to_le_bytes());
                }
            }
        }
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
struct Set {
    name: [u8; NAME_SIZE],
    look: Look,
}

#[derive(PartialEq, Eq)]
struct Page {
    revision: u32,
    entries: Vec<Option<Set>>,
}

impl Page {
    fn empty() -> Self {
        Self {
            revision: 0,
            entries: vec![None; PAGE_CAPACITY],
        }
    }

    fn read(path: &CStr, target: Target) -> Option<Self> {
        let mut bytes = vec![0; BODY_SIZE + 4];
        let size = storage::read_record(path, &mut bytes)?;
        let (count, entry_size) = match &bytes[..4] {
            b"TMS1" if target == Target::Hunter => (10, NAME_SIZE + OLD_OUTFIT_SIZE),
            b"TMS2" if target == Target::Hunter => (36, NAME_SIZE + MODEL_OUTFIT_SIZE),
            b"TMS3" => (PAGE_CAPACITY, NAME_SIZE + MODEL_OUTFIT_SIZE),
            b"TMS4" => (PAGE_CAPACITY, ENTRY_SIZE),
            _ => return None,
        };
        let body = 8 + count * entry_size;
        if size != body + 4
            || storage::checksum(&bytes[..body])
                != u32::from_le_bytes(bytes[body..size].try_into().ok()?)
        {
            return None;
        }
        let mut page = Self::empty();
        page.revision = u32::from_le_bytes(bytes[4..8].try_into().ok()?);
        for (entry, raw) in page
            .entries
            .iter_mut()
            .zip(bytes[8..body].chunks_exact(entry_size))
        {
            let name = CStr::from_bytes_until_nul(&raw[..NAME_SIZE]).ok()?;
            if !name.is_empty() {
                name.to_str().ok()?;
                *entry = Some(Set {
                    name: raw[..NAME_SIZE].try_into().ok()?,
                    look: target.decode(&raw[NAME_SIZE..]),
                });
            }
        }
        Some(page)
    }

    fn write(&self, path: &CStr, target: Target) -> bool {
        let (magic, entry_size) = if target == Target::Hunter {
            (b"TMS4", ENTRY_SIZE)
        } else {
            (b"TMS3", NAME_SIZE + MODEL_OUTFIT_SIZE)
        };
        let body = 8 + PAGE_CAPACITY * entry_size;
        let mut bytes = vec![0; body + 4];
        bytes[..4].copy_from_slice(magic);
        bytes[4..8].copy_from_slice(&self.revision.to_le_bytes());
        for (entry, raw) in self
            .entries
            .iter()
            .zip(bytes[8..body].chunks_exact_mut(entry_size))
        {
            if let Some(entry) = entry {
                raw[..NAME_SIZE].copy_from_slice(&entry.name);
                entry.look.encode(&mut raw[NAME_SIZE..]);
            }
        }
        let check = storage::checksum(&bytes[..body]);
        bytes[body..].copy_from_slice(&check.to_le_bytes());
        storage::write_record(path, &bytes) && Self::read(path, target).as_ref() == Some(self)
    }
}

pub(crate) struct Library {
    target: Target,
    profile: usize,
    group: usize,
    page: Page,
    last_copy: Option<usize>,
    has_next: bool,
}

impl Library {
    pub(crate) fn load(target: Target) -> Option<Self> {
        Self::open(target, slots::current()?, 0, true)
    }

    fn open(target: Target, profile: usize, group: usize, allow_empty: bool) -> Option<Self> {
        if group >= usize::MAX / PAGE_CAPACITY {
            return None;
        }
        let _mount = storage::Mount::open()?;
        let paths = [0, 1].map(|copy| target.path(profile, group, copy));
        let latest = paths
            .iter()
            .enumerate()
            .filter_map(|(copy, path)| Page::read(path, target).map(|page| (copy, page)))
            .max_by_key(|(_, page)| page.revision);
        let (last_copy, page) = if let Some((copy, page)) = latest {
            (Some(copy), page)
        } else {
            if paths.iter().any(|p| file_exists(p.to_str().unwrap())) || !allow_empty {
                return None;
            }
            let legacy = if group == 0 && target == Target::Hunter && slots::legacy(profile) {
                let legacy = LEGACY
                    .into_iter()
                    .filter_map(|path| Page::read(path, target))
                    .max_by_key(|page| page.revision);
                if legacy.is_none() && LEGACY.iter().any(|p| file_exists(p.to_str().unwrap())) {
                    return None;
                }
                legacy
            } else {
                None
            };
            (None, legacy.unwrap_or_else(Page::empty))
        };
        let has_next =
            (0..2).any(|copy| file_exists(target.path(profile, group + 1, copy).to_str().unwrap()));
        Some(Self {
            target,
            profile,
            group,
            page,
            last_copy,
            has_next,
        })
    }

    pub(crate) fn group(&self) -> usize {
        self.group
    }

    pub(crate) fn has_next(&self) -> bool {
        self.has_next
    }

    pub(crate) fn move_to(&mut self, group: usize) -> bool {
        if group == self.group {
            return true;
        }
        if let Some(next) = Self::open(self.target, self.profile, group, false) {
            *self = next;
            true
        } else {
            false
        }
    }

    pub(crate) fn free_slot(&self) -> Option<usize> {
        self.page.entries.iter().position(Option::is_none)
    }

    pub(crate) fn number(&self, index: usize) -> usize {
        self.group * PAGE_CAPACITY + index + 1
    }

    pub(crate) fn names(&self) -> impl Iterator<Item = (usize, &CStr)> {
        self.page
            .entries
            .iter()
            .enumerate()
            .filter_map(|(index, _)| Some((index, self.name(index)?)))
    }

    pub(crate) fn name(&self, index: usize) -> Option<&CStr> {
        let entry = self.page.entries.get(index)?.as_ref()?;
        CStr::from_bytes_until_nul(&entry.name).ok()
    }

    pub(crate) fn save(&mut self, index: Option<usize>, name: &str) -> Option<usize> {
        if name.is_empty()
            || name.len() >= NAME_SIZE
            || name.as_bytes().contains(&0)
            || slots::current() != Some(self.profile)
        {
            return None;
        }
        let look = self.target.capture(self.profile)?;
        // A new group becomes visible only after the first preset is saved.
        if index.is_none() && self.free_slot().is_none() {
            let mut next = Self::open(self.target, self.profile, self.group + 1, !self.has_next)?;
            let index = next.free_slot()?;
            let saved = next.save(Some(index), name)?;
            *self = next;
            return Some(saved);
        }
        let index = index.or_else(|| self.free_slot())?;
        let mut entry = Set {
            name: [0; NAME_SIZE],
            look,
        };
        entry.name[..name.len()].copy_from_slice(name.as_bytes());
        let _mount = storage::Mount::open()?;
        let next = Page {
            revision: self.page.revision.checked_add(1)?,
            entries: {
                let mut entries = self.page.entries.clone();
                entries[index] = Some(entry);
                entries
            },
        };
        let copy = self.last_copy.map_or(1, |previous| 1 - previous);
        let path = self.target.path(self.profile, self.group, copy);
        if !next.write(&path, self.target) {
            return None;
        }
        if self.page.revision == 0
            && !next.write(&self.target.path(self.profile, self.group, 0), self.target)
        {
            log::warn!("[free_transmog] could not write the initial preset backup");
        }
        self.page = next;
        self.last_copy = Some(copy);
        info!(
            "[free_transmog] saved appearance preset {}",
            self.number(index)
        );
        Some(index)
    }

    pub(crate) fn next_number(&self) -> usize {
        self.free_slot()
            .map_or_else(|| self.number(PAGE_CAPACITY), |slot| self.number(slot))
    }

    pub(crate) fn apply(&self, index: usize) -> bool {
        if slots::current() != Some(self.profile) {
            return false;
        }
        let Some(entry) = self.page.entries.get(index).copied().flatten() else {
            return false;
        };
        let applied = match (entry.look, self.target) {
            (Look::Hunter(outfit), Target::Hunter) => storage::apply_preset(self.profile, outfit),
            (Look::Prowler(models), Target::Prowler(actor)) => palico::apply(actor, models),
            _ => false,
        };
        if applied {
            info!(
                "[free_transmog] applied appearance preset {}",
                self.number(index)
            );
        }
        applied
    }
}
