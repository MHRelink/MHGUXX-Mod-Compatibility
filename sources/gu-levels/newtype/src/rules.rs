//! Small, allocation-free decoder for the public version-1 equipment
//! format. Only ASCII field names, arrays, objects and unsigned integers
//! are legal. Reject whole files on typos or values outside game limits.
use crate::{bank::Trait, catalog::cap};

#[derive(Clone, Copy)]
pub struct Rule {
    pub kind: u32,
    pub id: u16,
    pub from: u8,
    pub priority: u16,
    pub file: u16,
    pub slots: Option<[u8; 3]>,
    pub skills: Option<[Trait; 5]>,
}
impl Rule {
    pub const EMPTY: Self = Self {
        kind: 0,
        id: 0,
        from: 1,
        priority: 0,
        file: 0,
        slots: None,
        skills: None,
    };
    pub fn key(&self) -> (u32, u16) {
        (self.kind, self.id)
    }
    pub fn order(&self) -> (u32, u16, u16, u8, u16) {
        (self.kind, self.id, self.priority, self.from, self.file)
    }
}
type Parse<T> = Result<T, ()>;
struct Parser<'a> {
    b: &'a [u8],
    i: usize,
}
impl<'a> Parser<'a> {
    fn next(&mut self) -> u8 {
        loop {
            let b = self.b.get(self.i).copied().unwrap_or(0);
            if !matches!(b, b' ' | b'\t' | b'\r' | b'\n') {
                return b;
            }
            self.i += 1;
        }
    }
    fn eat(&mut self, c: u8) -> bool {
        if self.next() != c {
            return false;
        }
        self.i += 1;
        true
    }
    fn expect(&mut self, c: u8) -> Parse<()> {
        self.eat(c).then_some(()).ok_or(())
    }
    fn key(&mut self, keys: &[&[u8]], seen: &mut u16) -> Parse<usize> {
        self.expect(b'"')?;
        let start = self.i;
        while self.i < self.b.len() && self.b[self.i] != b'"' {
            self.i += 1
        }
        let word = &self.b[start..self.i];
        self.expect(b'"')?;
        self.expect(b':')?;
        let k = keys.iter().position(|x| *x == word).ok_or(())?;
        if *seen & (1 << k) != 0 {
            return Err(());
        }
        *seen |= 1 << k;
        Ok(k)
    }
    fn number(&mut self, min: u32, max: u32) -> Parse<u32> {
        let first = self.next();
        if !first.is_ascii_digit() {
            return Err(());
        }
        self.i += 1;
        let mut n = (first - b'0') as u32;
        while let Some(&c) = self.b.get(self.i) {
            if !c.is_ascii_digit() {
                break;
            }
            if first == b'0' || n > max {
                return Err(());
            }
            n = n * 10 + (c - b'0') as u32;
            self.i += 1;
        }
        (min..=max).contains(&n).then_some(n).ok_or(())
    }
    fn trait_entry(&mut self) -> Parse<Trait> {
        self.expect(b'{')?;
        let mut seen = 0;
        let mut t = Trait::default();
        loop {
            match self.key(&[b"tree", b"level"], &mut seen)? {
                0 => t.tree = self.number(1, 348)? as u16,
                _ => t.level = self.number(1, 7)? as u8,
            }
            if self.eat(b'}') {
                break;
            }
            self.expect(b',')?;
        }
        if seen != 3 || t.level > cap(t.tree) || t.tree == 203 && t.level != 1 {
            return Err(());
        }
        Ok(t)
    }
    fn traits(&mut self) -> Parse<[Trait; 5]> {
        let mut out = [Trait::default(); 5];
        self.expect(b'[')?;
        if self.eat(b']') {
            return Ok(out);
        }
        for i in 0..5 {
            let t = self.trait_entry()?;
            if out[..i].iter().any(|x| x.tree == t.tree) {
                return Err(());
            }
            out[i] = t;
            if self.eat(b']') {
                return Ok(out);
            }
            self.expect(b',')?;
        }
        Err(())
    }
    fn rule(&mut self) -> Parse<Rule> {
        let mut out = Rule::EMPTY;
        let mut seen = 0;
        self.expect(b'{')?;
        loop {
            match self.key(
                &[
                    b"kind",
                    b"weapon_type",
                    b"id",
                    b"from_level",
                    b"slots",
                    b"skills",
                ],
                &mut seen,
            )? {
                0 => {
                    out.kind = self.number(1, 31)?;
                    if out.kind == 6 {
                        return Err(());
                    }
                }
                1 => out.kind = self.number(0, 65534)? + 7,
                2 => out.id = self.number(1, 65535)? as u16,
                3 => out.from = self.number(1, 32)? as u8,
                4 => {
                    self.expect(b'[')?;
                    let a = self.number(0, 4)? as u8;
                    self.expect(b',')?;
                    let b = self.number(0, 4)? as u8;
                    self.expect(b',')?;
                    let c = self.number(0, 4)? as u8;
                    self.expect(b']')?;
                    out.slots = Some([a, b, c]);
                }
                _ => out.skills = Some(self.traits()?),
            }
            if self.eat(b'}') {
                break;
            }
            self.expect(b',')?;
        }
        if !matches!(seen & 3, 1 | 2) || out.id == 0 || out.slots.is_none() && out.skills.is_none()
        {
            return Err(());
        }
        Ok(out)
    }
    fn file(&mut self, rows: &mut [Rule], file: u16, base: u16) -> Parse<usize> {
        self.expect(b'{')?;
        let mut seen = 0;
        let mut count = 0;
        let mut priority = 0;
        loop {
            match self.key(&[b"version", b"priority", b"equipment"], &mut seen)? {
                0 => {
                    self.number(1, 1)?;
                }
                1 => priority = self.number(0, 999)? as u16,
                _ => {
                    self.expect(b'[')?;
                    loop {
                        *rows.get_mut(count).ok_or(())? = self.rule()?;
                        count += 1;
                        if self.eat(b']') {
                            break;
                        }
                        self.expect(b',')?;
                    }
                }
            }
            if self.eat(b'}') {
                break;
            }
            self.expect(b',')?;
        }
        self.next();
        if self.i != self.b.len() || seen & 5 != 5 {
            return Err(());
        }
        let rules = &mut rows[..count];
        rules.sort_unstable_by_key(|r| r.order());
        if rules.windows(2).any(|w| w[0].order() == w[1].order()) {
            return Err(());
        }
        for r in rules {
            r.file = file;
            r.priority = base + priority;
        }
        Ok(count)
    }
}

pub fn parse(bytes: &[u8], out: &mut [Rule], file: u16, base: u16) -> Result<usize, usize> {
    let mut p = Parser {
        b: bytes.strip_prefix(b"\xef\xbb\xbf").unwrap_or(bytes),
        i: 0,
    };
    p.file(out, file, base).map_err(|_| p.i)
}

#[derive(Clone, Copy, Default)]
pub struct Override {
    pub slots: Option<[u8; 3]>,
    pub skills: Option<[Trait; 5]>,
}
// The smithy can change equipment level but never either part of its
// definition. Do not accept a level here, even on a read-only preview.
pub fn select(rows: &[Rule], kind: u32, id: u16) -> Override {
    let mut out = Override::default();
    let key = (kind, id);
    let start = rows.partition_point(|r| r.key() < key);
    for r in rows[start..].iter().take_while(|r| r.key() == key) {
        // Ignore complete higher-stage rows from the pre-release draft.
        if r.from == 1 {
            out.slots = r.slots.or(out.slots);
            out.skills = r.skills.or(out.skills);
        }
    }
    out
}
