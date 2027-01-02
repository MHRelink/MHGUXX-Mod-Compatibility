fn equipped(kind: u8, id: u16, roll: u32) -> Key {
    Key {
        kind,
        id,
        roll,
        holes: 0,
    }
}
fn blank() -> Bank {
    Bank {
        slot: 0,
        paired: true,
        ..Bank::NEW
    }
}
fn reload(b: &Bank) -> Bank {
    let mut buf = [0x71u8; LIMIT];
    let len = encode(b, 0x101, 9, &mut buf);
    let mut out = Bank::NEW;
    assert!(decode(&mut out, &buf[..len], 0, 0x101, false));
    assert!(
        out.ready() && b.total == out.total && b.reserved == out.reserved && b.orders == out.orders
    );
    assert!(out.vanilla == b.vanilla && out.paired == b.paired && out.pending == b.pending);
    out
}

#[test]
fn branch_retains_definition_and_reservation() {
    for native in [false, true] {
        for roll in [0, (16 << 16) | 4097] {
            let mut b = blank();
            b.vanilla = native;
            let k = equipped(7, 20, roll);
            let to = equipped(7, 199, if roll == 0 { 0 } else { roll + 1 });
            let last = equipped(7, 200, if roll == 0 { 0 } else { roll + 2 });
            let j = find(0x4000);
            assert_ne!(j, 0);
            b.total[(j - 1) as usize] = 1;
            b.ensure(0, k, [3, 2, 0]);
            assert!(!b.set(0, 2, j));
            assert!(b.set(0, 0, j));
            let before = b.mounts[0];
            assert!(b.upgrade(0, before, k));
            assert!(b.mounts[0] == before);
            let preview = before.upgraded(to);
            assert!(before == b.mounts[0] && preview.definition() == k);
            assert!(!b.upgrade(0, before, equipped(1, 10, 0)));
            assert!(b.upgrade(0, before, to));
            assert!(b.mounts[0] == preview);
            let mut saved = reload(&b);
            assert!(saved.ensure(0, to, [1, 1, 1]) == preview);
            assert!(saved.upgrade(0, preview, last));
            let mut branch = reload(&saved);
            let m = branch.ensure(0, last, [0, 0, 0]);
            assert!(m.definition() == k && m.key == last && m.inherited());
            assert_eq!(m.grades, [3, 2, 0]);
            assert_eq!(m.gems, [j, 0, 0]);
            assert_eq!((branch.used(j), branch.free(j)), (1, 0));
            assert!(branch.set(0, 0, 0));
            let empty = reload(&branch);
            assert!(empty.mounts[0].definition() == k);
            assert_eq!(empty.mounts[0].grades, [3, 2, 0]);
            assert_eq!((empty.used(j), empty.free(j)), (0, 1));
            branch.clear(0);
            assert!(!branch.ensure(0, last, [4, 4, 4]).inherited());
        }
    }
}

#[test]
fn changed_configuration_only_releases_oversized_jewels() {
    let mut b = blank();
    let k = equipped(1, 1031, 0);
    let j = find(3339);
    assert_eq!(jewel(j).unwrap().grade, 3);
    b.total[(j - 1) as usize] = 1;
    b.ensure(13, k, [3, 2, 1]);
    assert!(b.set(13, 0, j));
    b.ensure(13, k, [3, 0, 0]);
    assert_eq!(b.free(j), 0);
    b.ensure(13, k, [2, 0, 0]);
    assert_eq!(b.free(j), 1);
    assert_eq!(b.used(j), 0);
    assert!(!b.set(13, 0, j));
}

#[test]
fn talisman_templates() {
    use crate::talisman::*;
    let mut b = blank();
    for id in 1..=10 {
        let old = equipped(6, id, 0);
        for i in 0..32 {
            let k = carrier(old, i, 0, 42);
            let m = generate(k, i, 0, 42);
            assert!(k.id == id && k.kind == 6 && k.holes <= 3 && k.roll != 0);
            assert!(m == generate(k, i, 0, 42) && legal(m));
            assert!(m.charm[0].level > 0 && m.grades.iter().all(|v| (1..=4).contains(v)));
            let mut bad = m;
            bad.grades[0] = 5;
            assert!(!legal(bad));
            bad = m;
            bad.charm[1] = bad.charm[0];
            assert!(!legal(bad));
            bad = m;
            bad.charm[0].level = 9;
            assert!(!legal(bad));
            bad = m;
            bad.template = 0;
            assert!(!legal(bad));
            bad = m;
            bad.charm[0].tree = 205;
            assert!(!legal(bad));
            assert!(b.accept(i as usize, k, m));
        }
    }
    let j = find(0x4000);
    b.total[j as usize - 1] = 1;
    b.mounts[0] = original(b.mounts[1].key);
    assert!(!b.set(0, 0, j));
    assert!(b.set(1, 0, j) && b.free(j) == 0 && !b.set(1, 1, j));
    assert!(b.enqueue(b.mounts[2]));
    b.orders[2] = 5;
    let mut out = reload(&b);
    assert!(out.mounts[1] == b.mounts[1] && out.mounts[CAP] == b.mounts[2]);
    out.clear(1);
    assert_eq!(out.free(j), 1);
}
// Use a serialized pre-test.4 inventory. Five legacy tiers go to each of
// the two remaining products. Invalidated reservations go back to free stock.
#[test]
fn migrate_all_secret_tiers() {
    let mut buf = [0u8; LIMIT];
    let mut b = blank();
    let hash = 0x3091;
    let n = 170;
    let count = 3;
    encode(&b, hash, 4, &mut buf);
    buf[4] = 3;
    put16(&mut buf[20..], n as u16);
    put16(&mut buf[22..], count as u16);
    for i in 0..n {
        let p = HEADER + 4 * i;
        put16(&mut buf[p..], 3331 + i as u16);
        put16(&mut buf[p + 2..], MAX);
    }
    for (i, (id, grade)) in [(3331, 1), (3334, 2), (3340, 3)].into_iter().enumerate() {
        let p = &mut buf[HEADER + 4 * n + ROW * i..];
        put16(p, i as u16);
        put16(&mut p[2..], 1);
        p[4] = 7;
        p[10..13].copy_from_slice(&[grade, 1, 1]);
        put16(&mut p[14..], id);
    }
    let len = HEADER + 4 * n + ROW * count + ORDERS;
    let hash_bytes = unsafe { f238(buf.as_ptr(), len) };
    put32(&mut buf[len..], hash_bytes);
    assert!(decode(&mut b, &buf[..len + 4], 0, hash, false));
    assert_eq!(b.total.iter().filter(|&&n| n > 0).count(), 34);
    for w in 0..17 {
        for i in 0..10 {
            let old = 3331 + w * 10 + i;
            let id = 3331 + w * 10 + if i < 5 { 1 } else { 8 };
            assert_eq!(saved_id(old, false, 3), id);
            assert_eq!(saved_id(old, true, 1), id);
            assert_eq!(b.total[find(id) as usize - 1], 5 * MAX);
        }
    }
    assert_eq!(b.mounts[0].gems, [0; 3]);
    assert_eq!(b.mounts[1].gems, [find(3332), 0, 0]);
    assert_eq!(b.mounts[2].gems, [find(3339), 0, 0]);
    let saved = reload(&b);
    assert_eq!(saved.free(find(3339)), 5 * MAX - 1);
}

#[test]
fn validate_save_family_and_full_queue() {
    let mut b = blank();
    let mut buf = [0u8; LIMIT];
    let key = crate::talisman::carrier(equipped(6, 8, 0), 4, 0, 2);
    let charm = crate::talisman::generate(key, 4, 0, 2);
    b.vanilla = true;
    b.total.fill(1);
    for i in 0..CAP {
        b.mounts[i] = Mount {
            key: equipped(7, 22, 0),
            origin: equipped(7, 18, 0),
            grades: [4, 0, 1],
            ..Mount::EMPTY
        };
    }
    for _ in 0..WAIT {
        assert!(b.enqueue(charm));
    }
    assert!(!b.enqueue(charm));
    let mut copy = reload(&b);
    assert!(copy.mounts == b.mounts);
    let size = encode(&b, 77, 11, &mut buf);
    assert!(size <= LIMIT);
    assert!(!decode(&mut copy, &buf[..size], 1, 77, false));
    assert!(!decode(&mut copy, &buf[..size], 0, 76, false));
    assert!(!decode(&mut copy, &buf[..size - 1], 0, 77, false));
    buf[22] ^= 2;
    assert!(!decode(&mut copy, &buf[..size], 0, 77, false));
    buf[22] ^= 2;
    buf[size - 1] ^= 1;
    assert!(!decode(&mut copy, &buf[..size], 0, 77, false));
}
