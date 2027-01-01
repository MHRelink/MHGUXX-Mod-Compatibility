"""Read every released ARC member, check the item payouts and reject malformed icon data."""
from collections import Counter
from hashlib import sha256
import json
from struct import unpack_from
from verify_payloads import HUNTS, check
from build_support import RUNTIME, ASSETS, BUILD
import icon_tex
import frontier_quest as quest


def check_arcs(runtime):
    sizes = Counter()
    totals = Counter()
    paths = set()
    for root in sorted(runtime.glob('*/romfs/nativeNX')):
        for file in root.rglob('*'):
            if not file.is_file(): continue
            name = file.relative_to(root).as_posix().casefold()
            check(name not in paths and '\\' not in name, file)
            paths.add(name)
            if file.suffix != '.arc': continue
            raw = file.read_bytes()
            idx = set()
            entries = list(quest.members(raw))
            end = 12 + len(entries)*80
            group = 'quest' if 'quest' in file.parts else 'enemy' if 'enemy' in file.parts else 'map'
            for i, (member, kind, flags, packed, read) in enumerate(entries):
                start = unpack_from('<I',raw,12 + 80*i + 76)[0]
                check(start>=end and start+len(packed)<=len(raw), (file,member))
                end=start+len(packed)
                content = read()
                check((member,kind) not in idx and len(content)==flags & 0x1fffffff, (file,member))
                idx.add((member,kind))
                totals[group]+=1
                sizes['bytes']+=len(content)
            sizes['arcs']+=1
    check(sizes['arcs']==93 and len(paths)==166, sizes)
    check(totals=={'map':1121, 'enemy':183, 'quest':108} and sizes['bytes']==199450351, totals)
    print(f"PASS: {len(paths)} unique nativeNX paths, {sizes['arcs']} ARCs, {sum(totals.values())} members, {sizes['bytes']} decoded bytes")


def check_dragon(runtime,mod):
    folder=runtime/mod
    nx=folder/'romfs/nativeNX'
    data=json.loads((folder/'content.json').read_bytes())
    for actor,info in zip(data['monsters'],data['quests'],strict=True):
        number=info['quest_id']
        spec,stars,stage,area,unlock,code,tag,title=HUNTS[number]
        hard=spec==586
        expected=(1,0.,343.,16.,-2087.) if hard else (8,-176.,1100.,274.,1772.)
        raw=(nx/f'loc/arc/quest/q{number}.arc').read_bytes()
        arc={(name,k):fn() for name,k,_,__,fn in quest.members(raw)}
        spawn,=(b for (name,k),b in arc.items() if name.endswith(tag) and k==quest.BOSS_SET)
        check(unpack_from('<I4f',spawn,12)==expected,tag)
        model=(nx/f'arc/enemy/{tag}.arc').read_bytes()
        members={(name,k):fn() for name,k,_,__,fn in quest.members(model)}
        by_name={n for n,k in members}
        check(all(r['path'] in by_name for r in actor['resources']), tag)
        lmt,=(b for (name,k),b in members.items() if k==0x76820d81 and not name.endswith('_option'))
        ctrl=actor['controller']
        moves=ctrl['moves']
        ids={m['id'] for m in moves}
        check(len(ids)==len(moves)=={586:46,330:37,150:40}[spec], tag)
        for m in moves:
            at=unpack_from('<I',lmt,8+4*m['clip'])[0]
            frames=unpack_from('<I',lmt,at+8)[0]
            check(at and frames>=2 and m['next'] in ids, m['id'])
            for hit in m.get('hits',()):
                check(0<=hit['row']<ctrl['attack_rows'] and 0<=hit['start']<hit['stop']<=frames,hit)
        # Contact windows live in the manifest. The particle test counts external shots separately.
        windows=sorted((m['clip'],h['row'],h['start'],h['stop'],h['channel'])
                       for m in moves for h in m.get('hits',()))
        if spec==150:
            check(len(windows)==22 and ctrl['attack_rows']==46 and ctrl['pose_joints']==list(range(54)),tag)
            check((ctrl['initial'],ctrl['reaction'],ctrl['slain'])==(32,61,68),tag)
            expected=json.loads((ASSETS/'toa/events.json').read_bytes())['clips']
            clips={str(i):unpack_from('<I',lmt,offset+8)[0] for i in range(unpack_from('<H',lmt,6)[0])
                   if (offset:=unpack_from('<I',lmt,8+4*i)[0])}
            check(clips==expected and len(clips)==79,tag)
            print('PASS:',tag,title,'spawn, 79 motion slots, 40 moves, 22 contact windows')
            continue
        compiled=json.loads((BUILD/'shiginryu/combat.json').read_bytes())['hits'][int(hard)]
        source=sorted((h['clip'],h['row'],h['start'],h['stop'],h['channel']) for h in compiled)
        check(windows==source and len(windows)==(27 if hard else 30),(tag,'contact windows'))
        print('PASS:',tag,title,'spawn, motion slots, attacks')


def check_bad_icons():
    original=icon_tex.from_png(ASSETS/'icons/em074_01.png')
    broken=original[:16]+bytes(4)+original[20:]
    check(sha256(broken).hexdigest()=='9b8eb4874a8478f9bd4e97b4483f3f1b12f5c92563d3a7f99d877c2206df7570','0.7.0 header')
    check([i for i,(a,b) in enumerate(zip(original,broken,strict=True)) if a!=b]==[0x12], 'changed pixels')
    for invalid in [broken,original[:-1],original+b'X',original[:20]+b'X'+original[21:],b'X'+original[1:]]:
        try: icon_tex.decode(invalid)
        except ValueError: continue
        raise ValueError('Invalid TEX accepted')
    # Non-symmetric test pattern exercises the full address space, including alpha.
    pattern = bytes((x*37+y*83+x*y+c*29)%256 for y in range(128) for x in range(128) for c in range(4))
    check(icon_tex.decode(icon_tex.encode(pattern))==pattern,'tiled RGBA addresses')
    print('PASS: 5 invalid TEX cases rejected including 0.7.0, all 65,536 RGBA bytes round-trip')


if __name__=='__main__':
    check_arcs(RUNTIME)
    for mod in ('mhfz-em140','mhfz-em150'):check_dragon(RUNTIME,mod)
    check_bad_icons()
