"""Build the Great Forest from the verified 0.3.1 stage and processed bird models."""
from hashlib import sha256
from struct import pack_into, unpack_from
import json
import re
import shutil
from birds import BIRDS, GU, INPUT, OUT, NX, MAP, MOD
from build_support import ASSETS, int_keys
import frontier_quest as q
import icon_tex
import frontier_loot as loot


def u32(data, offset):
    return unpack_from('<I', data, offset)[0]


def icon(bird):
    q.emit(NX, bird.key+'.tex', icon_tex.from_png(ASSETS/'icons'/(bird.tag+'.png')))


SLOTS={0x58a15856:0,0x76820d81:4,0x70bb64ba:26,0x5653c1b0:28,0x1ac7b52d:30,
       0x59d9c3da:32,0x48e8ac29:33,0x1bbc291e:34,0x4bf84f6f:40,0x56d892d0:41,
       0x197e4d7a:42,0x15e98d21:43,0x947f3c8:44}

# GU tests the body row's 16-bit mask for both weapon and hunter contact.
# The FZ bird has no pre-existing gates. Keep the native tail bit untouched.
CORPSE_GATE = 1 << 14
STAGGER_HP = (400,450,450,600,600,350,400,350)


def forest():
    nx = INPUT/'romfs/nativeNX'
    files = [p for p in nx.rglob('*') if p.is_file() and 'enemy' not in p.parts[-3:]]
    if len(files) != 94:
        raise ValueError('Expected 94 stage files for map 78')
    for path in files:
        rel = path.relative_to(nx)
        if 'm78' not in rel.as_posix() or rel.suffix not in {'.arc','.opus'}:
            raise ValueError(f'Unexpected map input {rel}')
        q.emit(NX, rel, path.read_bytes())


def monster(bird):
    name = 'ai-source.json' if not bird.variant else f'ai-source-{bird.source:03}.json'
    for report in (name, f'motion-{bird.source:03}.json'):
        shutil.copyfile(INPUT/report, OUT/report)
    ai = json.loads((OUT/name).read_bytes(), object_hook=int_keys)
    assert ai['source'] == f'em{bird.source:03}'
    motion = json.loads((OUT/f'motion-{bird.source:03}.json').read_bytes())
    assert motion['tag'] == bird.tag
    arc = f'arc/enemy/{bird.tag}.arc'
    def replace(path,kind,read):
        if kind==0x59d9c3da:
            return path,loot.bird_base(read())
        return loot.replace_table(bird.species,path,kind)
    raw = q.archive(INPUT/'romfs/nativeNX'/arc,replace)
    resources, records = [], {}
    for path, kind, _, _, read in q.members(raw):
        assert bird.tag in path
        if kind in SLOTS:
            assert kind not in records
            records[kind] = read()
            resources.append(dict(slot=SLOTS[kind],path=path))
        elif kind == 0x33a84e14:
            resources.append(dict(slot=46+int(re.search(r'hagi_s(\d)',path)[1]),path=path))
    assert sorted(r['slot'] for r in resources)==sorted(SLOTS.values())+list(range(46,51))
    lmt, hde = records[0x76820d81], records[0x70bb64ba]
    assert sha256(lmt).hexdigest()==motion['lmt']
    assert sha256(records[0x58a15856]).hexdigest()==motion['gu_model']
    assert hde.startswith(b'HDE\0') and records[0x5653c1b0].startswith(b'HTS\0')
    q.emit(NX, arc, raw)
    return ai, hde, resources, lmt


def voices():
    audio = (INPUT/'voice.pcm').read_bytes()
    report = (INPUT/'voice-source.json').read_bytes()
    sounds = []
    for b, row in zip(BIRDS, json.loads(report), strict=True):
        assert row['form'] == b.species
        assert [v['cue'] for v in row['cues']] == ['spawn','breath','strike','leap','slain']
        track = []
        for v in row['cues']:
            first, n = v['first'], v['count']
            assert 0 <= first < first+n <= len(audio)//2
            assert sha256(audio[2*first:2*(first+n)]).hexdigest()==v['sha256']
            track.append([first,n])
        sounds.append(track)
    (MOD/'voice.pcm').write_bytes(audio)
    (OUT/'voice-source.json').write_bytes(report)
    return sounds, len(audio)//2


def quest(bird):
    # Copy HP, attack, defense and progression from an existing hunt of the same G rank.
    mirror=GU/f'loc/arc/quest/q{bird.unlock:07}.arc'
    ext,=(fn() for _,kind,_,__,fn in q.members(mirror.read_bytes()) if kind==q.EXT)
    assert (u32(ext,12),ext[18],ext[19])==(bird.unlock,10+bird.stars,5)
    rewards=loot.rem(bird.species)
    fee,main,hrp=bird.payout
    template=q.ArenaQuest(11408,bird.quest,None,ext[105],rewards,stat_ranks=tuple(ext[106:108]),
                          payout=q.Payout(fee,main,0,hrp,0),star=ext[18])
    q.build_arena_quests(GU,NX,[template],bird.species,bird.tag,MAP,(-1738.,0.,-38.),bird.titles)
    path=NX/f'loc/arc/quest/q{bird.quest}.arc'
    def set_area(name,kind,unpack):
        if kind==q.SUPPLY:
            src=GU/'loc/arc/quest/q0011106.arc'
            kit,=(fn()[8:24] for _,t,_,__,fn in q.members(src.read_bytes()) if t==q.SUPPLY)
            assert kit==bytes.fromhex('b3060100')*4
            data=bytearray(unpack())
            assert len(data)==168 and not any(data[72:88])
            data[72:88]=kit
            return name,data
        if kind==q.BOSS_SET and name.endswith(bird.tag):
            data=bytearray(unpack())
            assert len(data)==32 and u32(data,12)==1
            pack_into('<If',data,12,7,44.1)
            return name,data
    path.write_bytes(q.archive(path,set_area))
    return dict(quest_id=bird.quest,category='hub',star=10+bird.stars,prowler=False,group=[0,0,1],
                unlock=dict(kind='mirror',quest_id=bird.unlock),required_species=bird.species,
                required_map=MAP,player_start_area=0,icons=[bird.icon])
