"""Build the Snowy Mountains Toa Tesukatora hunt entirely from local reviewed inputs."""
from pathlib import Path
from struct import unpack_from
import json,os,shutil,sys

HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE.parent/'shared'),str(HERE.parent/'shiginryu')]
from build_support import ASSETS,BUILD,RUNTIME,NATIVE,checked,int_keys,compile_guest
import frontier_quest as q
import frontier_loot as materials
import icon_tex,combat,fz_ai,behavior,frost

SRC=ASSETS/'toa'
OUT=BUILD/'toa'
MOD=RUNTIME/'mhfz-em150'
NX=MOD/'romfs/nativeNX'
TAG='em150_00'
SLOTS={0x58a15856:0,0x76820d81:4,0x70bb64ba:26,0x5653c1b0:28,0x1ac7b52d:30,
       0x59d9c3da:32,0x48e8ac29:33,0x1bbc291e:34,0x4bf84f6f:40,0x56d892d0:41,
       0x197e4d7a:42,0x15e98d21:43,0x0947f3c8:44}

def enemy(original,tables,data):
    omit={n for n,*_ in q.members(original) if not n.startswith('enemy\\')}
    def replace(n,k,read):
        if k==0x1ac7b52d:return n,materials.dragon_body(read(),150)
        if k in tables:return n,tables[k]
        return materials.replace_table(150,n,k)
    arc=q.archive(SRC/(TAG+'.arc'),replace,omit=omit)
    resources=[]
    for name,k,_,__,read in q.members(arc):
        slot=SLOTS.get(k)
        if slot==0 and name.endswith('_tail'):slot=1
        if slot==4 and name.endswith('_option'):slot=45
        if k==0x33a84e14:slot=46+int(name.split('hagi_s')[1][0])
        if slot==4:
            raw=read()
            clips={i:combat.u32(raw,combat.u32(raw,8+4*i)+8) for i in range(combat.u16(raw,6))
                   if combat.u32(raw,8+4*i)}
            assert clips==data['clips']
        if slot==33:
            tune=read()
            assert tune[8]==3 and combat.u16(tune,116)==3500
        if slot is not None:resources.append(dict(slot=slot,path=name))
    assert sorted(r['slot'] for r in resources)==sorted([*SLOTS.values(),1,45,*range(46,51)])
    assert all(TAG in r['path'] for r in resources)
    q.emit(NX,f'arc/enemy/{TAG}.arc',arc)
    return resources

def quest():
    number=11915001
    titles={
        'chS':('雪山冻王','讨伐一头冻王龙','雪山8区的岩壁结满了冰。\r\n带上热饮，留意脚下的冰雾！'),
        'chT':('雪山凍王','討伐一頭凍王龍','雪山8區的岩壁結滿了冰。\r\n帶上熱飲，留意腳下的冰霧！'),
        'eng':('King of the Frozen Peaks','Slay a Toa Tesukatora','Bring Hot Drinks to Area 8.\r\nWatch for the ice below your feet!'),
        'fre':('Le roi des glaces','Tuer un Toa Tesukatora'),
        'spa':('El rey de las nieves','Abate a un Toa Tesukatora'),
        'ger':('Der Frostkönig','Erlege einen Toa Tesukatora'),
        'ita':('Il re dei ghiacci','Uccidi un Toa Tesukatora')}
    template=q.ArenaQuest(11408,number,None,84,materials.rem(150),stat_ranks=(86,84),star=14,
                          payout=q.Payout(1200,21600,0,880,0))
    q.build_arena_quests(NATIVE,NX,[template],150,TAG,3,(1100.,274.,1772.),titles,fixed_size_percent=100)
    source=NATIVE/'loc/arc/quest/q0011353.arc'
    spawn,={read()[12:] for name,t,_,_,read in q.members(source.read_bytes())
            if t==q.BOSS_SET and len(read())==32 and combat.u32(read(),12)==8}
    assert unpack_from('<I4f',spawn)==(8,-176.,1100.,274.,1772.)
    dest=NX/f'loc/arc/quest/q{number}.arc'
    def place(n,t,read):
        if t==q.BOSS_SET and n.endswith(TAG):return n,read()[:12]+spawn
    dest.write_bytes(q.archive(dest,place))
    return dict(quest_id=number,category='hub',star=14,prowler=False,group=[0,0,1],
                unlock=dict(kind='mirror',quest_id=11408),required_species=150,player_start_area=0,icons=[19850])

def build():
    OUT.mkdir(parents=True,exist_ok=True)
    NX.mkdir(parents=True,exist_ok=True)
    inputs={name:checked(SRC/name,digest) for digest,name in
            (line.split() for line in (SRC/'SHA256SUMS').read_text().splitlines())}
    data=json.loads(inputs['events.json'],object_hook=int_keys)
    original=inputs[TAG+'.arc']
    emd=checked(ASSETS/'shiginryu/mhfemd.bin',fz_ai.EMD)
    sdt=checked(ASSETS/'shiginryu/mhfsdt.bin',combat.SDT)
    ai=behavior.compile_ai(OUT,emd,data)
    rows,directions,tables=frost.strikes(q,original,data,sdt)
    resources=enemy(original,tables,data)
    moves=behavior.moves(data,rows)
    ids={m['id'] for m in moves}
    shots=frost.patterns(rows,emd,data)
    assert all(s['clip'] in ids and 0<=s['frame']<data['clips'][s['clip']] and s['delay']>=0 for s in shots)
    cues,audio=frost.emit_sound(q,original,MOD,OUT,data,ids)
    fx=frost.emit_scene(q,original,MOD,OUT,data,inputs,cues,shots)
    audit=dict(ai=ai,shots=shots,src=rows,particles=fx,audio=audio,cues=cues)
    (OUT/'combat.json').write_text(json.dumps(audit,separators=(',',':'),allow_nan=False)+'\n')
    # Retain GU's jump solver after an airborne kill. A separate terminal
    # node shares the death clip so ordinary ground deaths stay unchanged.
    moves.append(dict(id=169,clip=68,next=169))
    cfg=dict(initial=32,reaction=61,slain=68,callback=True,actions=True,pose_joints=list(range(54)),
             jump_slain=dict(move=169,gravity=3.25,speed=80.,impact=46),
             preserve_area=True,attack_rows=len(rows),directions=directions,moves=moves,
             encounter=dict(attack=4.6,defense=.88,enraged_attack=round(4.6*ai['multiplier'],2)),
             detachable_tail=True,rewards=materials.rewards(150))
    # Optional data import for the new Relink host. Loading a track bank never
    # starts a hold or selects a pose. Source gameplay triggers are unconfirmed.
    if mot := os.environ.get('FZ_TOA_HUNTER_MOT'):
        from hunter_tracks import import_tracks
        relink = os.environ.get('FZ_RELINK', HERE.parents[2] / 'MHGUXX-Relink')
        tracks = import_tracks(mot, relink)
        cfg.update(grip_pose=True, grip_frames=180, watch_joints=[0], grip_tracks=tracks)
        print('Imported', len(tracks), 'hunter tracks,', sum(t['frames'] for t in tracks), 'frames')
    q.emit(NX,f'GUI/toa/{TAG}.tex',icon_tex.from_png(ASSETS/'icons'/f'{TAG}.png'))
    en='Toa Tesukatora'
    monster=dict(id=150,name=en,names=['トア・テスカトラ',en,None,None,None,None,None,'凍王龍','冻王龙'],
                 actor='common',resources=resources,texture=dict(code=19850,path=r'GUI\toa\em150_00'),
                 alerts_hunters=True,ailments=dict(allow_capture=False,base_thresholds=True),controller=cfg)
    content=dict(items=materials.items(150),monsters=[monster],quests=[quest()])
    text=json.dumps(content,ensure_ascii=False,separators=(',',':'))
    if len(text.encode()) > 1 << 20:
        raise ValueError('Relink controller registration exceeds 1 MiB')
    for target in (MOD,OUT):(target/'content.json').write_bytes(text.encode())
    (OUT/'hunt.h').write_text('static const char content[]='+json.dumps(text,ensure_ascii=False)+';\n',encoding='utf8')
    shutil.copyfile(HERE/'mod.ini',MOD/'mod.ini')
    compile_guest(HERE/'main.c',OUT,MOD/'toa.wasm')
    print('Built',MOD.name)

if __name__=='__main__':build()
