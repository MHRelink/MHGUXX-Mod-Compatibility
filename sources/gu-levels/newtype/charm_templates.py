"""Build level-only talisman rolls from the user's GU 1.4.0 tables.

The four charm families have separate first/second trait lists. The game
uses normalized strength only while generating a talisman. It is never
accumulated by the graded skill resolver.
"""
from struct import iter_unpack, unpack_from, calcsize
from .gu_catalog import native_root


def table(path, fmt):
    b = path.read_bytes()
    version, n = unpack_from('<fI', b)
    if version != 30.0 or len(b) != 8 + n * calcsize(fmt):
        raise ValueError(f'Unsupported GU table {path}')
    return list(iter_unpack(fmt, b[8:]))


def compile_charms(folder):
    tab = native_root() / 'table'
    ids = table(tab/'amuletData.amlt', '<IIB')
    if len(ids) != 11 or any(i != row[0] or i - 1 != row[2] for i,row in enumerate(ids) if i):
        raise ValueError('Unexpected talisman rarity table')
    skills = [table(tab/f'amuletSkillData{i:02d}.amskl','<Hbb') for i in range(8)]
    slots = [table(tab/f'amuletSlotData{i:02d}.amslt','<BBBB') for i in range(4)]
    if [len(t) for t in skills] != [59,0,71,74,56,105,62,94]:
        raise ValueError('Unexpected talisman trait families')
    out = ['const SKILLS: [&[(u16,u8)]; 8] = [']
    for i, rows in enumerate(skills):
        # Map native positive bounds to whole levels at build time. Only
        # trees which may actually appear in this position are included.
        if len(set(t for t,_,_ in rows)) != len(rows) or any(
                t < 1 or t > 179 or not (lo <= hi and hi > 0) for t,lo,hi in rows):
            raise ValueError('Invalid talisman skill range')
        out.append('&[' + ','.join(f'({t},{(hi+4)//5})' for t,_,hi in rows) + '],')
    out += ['];', 'const WEIGHTS: [[[u8;4];21];4] = [']
    for rows in slots:
        if len(rows) != 21 or any(sum(row) != 100 for row in rows):
            raise ValueError('Invalid talisman slot weights')
        out.append(str([list(row) for row in rows])+',')
    out += ['];']
    # Produce a small set of valid, decoration-free native representatives
    # for each rarity. Prevent carrying edited or unavailable native rolls
    # onto the new copy. The mod's actual skills are stored separately.
    out.append('const CARRIERS: [&[(u32,u8)];10] = [')
    for target in range(1,11):
        family = (target>2)+(target>4)+(target>7)
        options = []
        primary = skills[2*family]
        secondary = skills[2*family+1]
        for i,(t,lo,hi) in enumerate(primary):
            for j in range(4):
                u,_,limit = secondary[(i*17+j*7)%len(secondary)] if j and secondary else (0,0,1)
                if t == u:
                    continue
                for n in range(lo,hi+1):
                    for m in range(1,limit+1) if u else [0]:
                        value = 10*n/hi + 10*m/limit
                        # Use only values away from floating-point boundaries.
                        if min(abs(value-v) for v in range(21)) < .01 and (
                                (10*n)%hi or (10*m)%limit):
                            continue
                        for h,w in enumerate(slots[family][int(value)]):
                            if not w:
                                continue
                            rarity = (1,3,5,8)[family]+int(value+2*h>=8)+int(family>=2 and value+2*h>=13)
                            if rarity == target:
                                options.append((t | u<<8 | n<<16 | m<<24,h))
        assert options, target
        # Fixed stride sampling includes distinct native rows throughout
        # the pool, with no dependency on Python's random implementation.
        length = min(len(options), 96)
        out.append('&['+','.join(str(options[i*len(options)//length]) for i in range(length))+'],')
    out.append('];')
    (folder/'charm_rules.rs').write_text('\n'.join(out),encoding='utf-8')
