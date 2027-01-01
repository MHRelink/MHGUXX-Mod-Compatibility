"""Generate three Hypnocatrice quests, regenerate the controller and compile its WASM."""
from struct import unpack_from
import json
import os
import shutil
import assets, routes, mist
import frontier_loot as loot
from assets import u32
from birds import BIRDS, ROOT, NX, MOD, OUT, MAP, VERSION, translated
from build_support import compile_guest

def controller(bird,ai,hde,lmt):
    extra=ai['extra']
    base={1,31,60,61,62,63,64,66,68,70,76,96,160,161,162,*ai['turn'][2:]}
    nodes={k:(k,68 if k==68 else 1) for k in base}
    nodes[163]=(68,163)  # full flight, terminal descent
    nodes[164]=(160,1)   # stun holds the grounded struggle until GU releases it
    nodes[165]=(29,1)    # grounded wing display while GU processes departure
    def chain(ids,clips):
        for move,clip,nxt in zip(ids,clips,[*ids[1:],1],strict=True):
            assert nodes.setdefault(move,(clip,nxt))==(clip,nxt)
    for macro in ai['macros']: chain(macro['ids'],macro['clips'])
    if extra: chain(extra['follow'],extra['follow'])
    rows={r:i for i,r in enumerate(ai['rows'])}
    rows.update({r:19+i for i,r in enumerate(ai['extra_rows'])})
    moves=[]
    for mid,(clip,nxt) in sorted(nodes.items()):
        pos=u32(lmt,8+4*clip)
        assert pos and pos+12<=len(lmt)
        frames=u32(lmt,pos+8)
        m=dict(id=mid,clip=clip,next=nxt)
        if mid==1 or mid in ai['turn'][2:]: m['interrupt']=2
        if clip in (31,70,76,96): m['sustain']=[12,frames-16]
        if mid in (60,61,62,63,64,160,161,164):
            m['pose_track']=True
        if mid==164: m['sustain']=[127,207]
        if mid in (162,163):
            m['flight']=dict(mode=4,velocity=[0,-38,0])
        # Permit a confirmed part flinch to cut a ground attack. Only the
        # controller can choose an early exit, never a link or a fresh roll.
        if mid not in base and mid not in (11,18,40,52,120,121,122,163,164):
            m['interrupt']=1
        if clip in (17,19,36,41,51,57,102,103,105,106,108,109,110,111,112,113,123,124,125,128,129):
            m['track']=True
        if clip==108: m['end']=int(ai['end108'])
        if clip==11:
            duration=round(2/ai['descent'])
            m.update(end=duration,flight=dict(mode=4,velocity=[0,-ai['tracks'][18][-1][1]/duration,0]))
        if clip==40: m['interrupt']=64
        if clip==52: m['interrupt']=102
        if clip==103: m['markers']=[dict(at=ai['field_at'],bit=3)]
        if extra:
            if mid==120: m['turn']=2.5
            if mid==121: m.update(interrupt=1,flight=dict(mode=4,velocity=[0,-75,0]))
            if mid==122: m['interrupt']=extra['land_branch']
            if mid==124:
                m['links']=[dict(to=extra['dance_follow'],max=extra['follow_distance'])]
            if mid==126: m['turn']=3.1
            if mid in (212,213): m['end']=int(extra['side_ends'][mid-212])
            if mid==220: m.update(end=extra['wait']['frames'],interrupt=1)
        for frame,src in ai['hits'].get(clip,[]):
            row=rows[src]
            length=unpack_from('<H',hde,18+row*32)[0]
            stop=min(m.get('end',frames-1),frame+length)
            assert frame<stop
            hits=m.setdefault('hits',[])
            busy={h['channel'] for h in hits if h['stop']>frame}
            channel=next(c for c in range(2) if c not in busy)
            hits.append(dict(row=row,start=frame,stop=stop,channel=channel))
        for bit,(frame,*_) in enumerate(ai['shots'].get(clip,[])):
            assert frame<frames-1
            m.setdefault('markers',[]).append(dict(at=frame,bit=bit))
        moves.append(m)
    assert sum(len(m.get('hits',[])) for m in moves)==(41 if extra else 23)
    count=u32(hde,8)
    assert count==len(rows)+5
    atk,defense,rage=bird.rates
    return dict(initial=1,slain=68,reaction=66,air_reaction=162,air_slain=163,
                callback=True,actions=True,combat=True,pose_joints=[34],watch_joints=[34],
                rewards=loot.rewards(bird.species),preserve_area=True,trace=os.getenv('TRACE')=='1',attack_rows=count,directions=[{'owner':0}]*count,
                encounter=dict(attack=atk,defense=defense,enraged_attack=rage),moves=moves)

def title(bird,resources,control):
    return dict(id=bird.species,actor='common',name=bird.names[1],names=bird.names,
                resources=resources,texture=dict(code=bird.icon,path=bird.key.replace('/','\\')),alerts_hunters=True,
                ailments=dict(allow_capture=False,base_thresholds=True),controller=control,
                note=dict(family=4,danger=4+bird.variant,capturable=False,after_hunt=True,description=bird.about,tips=bird.tips))

def header(blob,programs,sounds,nsamples):
    def table(v):
        return json.dumps(v,allow_nan=False,separators=(',',':')).replace('[','{').replace(']','}')
    def choices(ai):
        return [[[k for k,n in row for _ in range(n)] for row in ai['weights'][state]] for state in ('calm','angry')]
    def attacks(ai):
        return [[m['ids'][0],int(len(m['steps'])==2)] for m in ai['macros']]
    ai,blue,silver=programs
    for key in ('aim','turn','tracks','shots','rows','radii','durations','gravity','midpoint'):
        assert ai[key]==blue[key]==silver[key]
    assert ai['pursuit']==blue['pursuit']==silver['pursuit'][:len(ai['pursuit'])]
    assert attacks(ai)==attacks(blue)==attacks(silver)[:12]
    extra=silver['extra']
    rounds=[[clip,bit,kind-25,yaw,pitch] for clip,shots in ai['shots'].items()
            for bit,(_,kind,yaw,pitch) in enumerate(shots)]
    tracks=''.join(f'static const float path{k}[][3]={table(v)};\n' for k,v in ai['tracks'].items())
    return mist.header()+f'''static const char content[] = {json.dumps(blob,ensure_ascii=False)};
static const unsigned char choices[3][2][5][32]={table([choices(p) for p in programs])};
static const unsigned char attacks[21][2]={table(attacks(silver))};
static const float dive_gravity={ai['gravity']/4};
static const float limits[3][4]={table([p['thresholds'] for p in programs])};
static const unsigned turn[5]={table(ai['turn'])};
static const int aim[11][2]={table(ai['aim'])};
static const int rounds[][5]={table(rounds)};
enum {{ SHOT_ROW={len(ai['rows'])}, FIELD_ROW=SHOT_ROW+2, SAMPLES={nsamples} }};
enum {{ CORPSE_GATE={assets.CORPSE_GATE} }};
static const unsigned short stagger_hp[8]={table(assets.STAGGER_HP)};
static const unsigned char destination[9]={table([routes.NEXT.get(i,0) for i in range(9)])};
static const short departure_yaw[9]={table(routes.headings())};
static const float midpoint={ai['midpoint']};
static const float duration[3]={table(ai['durations'])};
static const float radius[5]={table(ai['radii'])};
static const float pursuit[][5]={table(silver['pursuit'])};
static const unsigned dodge[3]={table(extra['wait']['branches'])};
static const float dodge_range={extra['wait']['radius']};
static const float follow_range={extra['follow_distance']};
static const float leap_limit={extra['target_limit']};
static const float lift_at={extra['takeoff']};
static const float follow_at={extra['land_branch']};
{tracks}
static const unsigned sounds[3][5][2]={table(sounds)};
'''

def build():
    OUT.mkdir(parents=True,exist_ok=True)
    NX.mkdir(parents=True,exist_ok=True)
    assets.forest()
    monsters, quests, programs = [], [], []
    for b in BIRDS:
        print('Building',b.tag,b.names[8],flush=True)
        ai,hde,resources,lmt = assets.monster(b)
        assets.icon(b)
        monsters.append(title(b,resources,controller(b,ai,hde,lmt)))
        quests.append(assets.quest(b))
        programs.append(ai)
    area=dict(id=MAP,areas=9,name='Great Forest',names=translated('樹海','Great Forest','樹海','树海'))
    blob=json.dumps(dict(items=loot.items(174),monsters=monsters,maps=[area],quests=quests),ensure_ascii=False,allow_nan=False,separators=(',',':'))
    for target in (OUT,MOD):
        (target/'content.json').write_bytes(blob.encode())
    sounds,count=assets.voices()
    (OUT/'hunt.h').write_bytes(header(blob,programs,sounds,count).encode())
    shutil.copyfile(ROOT/'mod.ini', MOD/'mod.ini')
    compile_guest(ROOT/'main.c',OUT,MOD/'mod.wasm')
    print('Built',MOD.name,VERSION)

if __name__=='__main__':
    build()
