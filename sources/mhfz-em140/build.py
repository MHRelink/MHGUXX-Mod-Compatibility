"""Compile both Harudomerugu forms, their particle banks, sounds and quests."""
from pathlib import Path
from struct import pack, pack_into, unpack_from
import json
import shutil
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'shared'))
from build_support import (ASSETS, BUILD, RUNTIME, NATIVE as GU,
                           compile_guest, checked as verified)
import frontier_quest as q
import icon_tex
import fz_ai, combat, effects

OUT = BUILD/'shiginryu'
MOD = RUNTIME/'mhfz-em140'
NX = MOD/'romfs/nativeNX'
SRC = ASSETS/'shiginryu'

import frontier_loot as materials

ITEMS = materials.items(330)
SLOTS={0x58a15856:0,0x76820d81:4,0x70bb64ba:26,0x5653c1b0:28,0x1ac7b52d:30,0x59d9c3da:32,0x48e8ac29:33,0x1bbc291e:34,0x4bf84f6f:40,0x56d892d0:41,0x197e4d7a:42,0x15e98d21:43,0x947f3c8:44}
def extras(tag,attacks,sid):
    hde,hts,_=attacks
    return [(rf'enemy\hit_data\{tag}_attackdata',0x70bb64ba,hde),
            (rf'enemy\hit_data\{tag}_hitsize',0x5653c1b0,hts)]+materials.extra_tables(sid,tag)


def zenith_tune(raw):
    # em140_e has its own ninth cut threshold. Keep the existing quest
    # HP, status and hitzone banks and add the independent cut channel.
    emd = (SRC/'mhfemd.bin').read_bytes()
    directory = unpack_from('<I',emd,4)[0]
    bank = unpack_from('<I',emd,directory+4*9)[0]
    sever = unpack_from('<h',emd,bank+34*140+16)[0]
    assert sever==3500 and raw[:4]==b'DTT\0' and raw[8]==0 and len(raw)==434
    data=bytearray(raw)
    data[8]=3
    pack_into('<4Bh2x',data,60+2*10+2,1,0,1,255,sever)
    data[140:140]=bytes([1,255,255])
    return data


def enemy(variant,tag,sid,attacks):
    file,digest=[('em074_01_audio.arc','2aac9c44ec4f61b91c526ac95f87e543e39397113a47aa6cf18188f39044ffc3'),('em074_02_audio_plus.arc','9a5f5b88440d0c71c46b29b556d28ed83cccd31a6dd0b8159111c19ae080e570')][variant-1]
    src=SRC/file; original=verified(src,digest)
    omit={name for name,*_ in q.members(original) if not name.startswith('enemy\\')}
    def add(name,kind,read):
        if kind==0x1ac7b52d:
            body=materials.dragon_body(read(),sid)
            return [(name,kind,body)]+extras(tag,attacks,sid)
        if variant==2:
            if kind==0x48e8ac29:
                return name,zenith_tune(read())
            if kind==0x2749c8a8:
                return [(name,kind,read()),(name+'_tail',kind,read())]
            if kind==0x58a15856:
                model=verified(SRC/'em074_02.mod','779839fafab24624f366b500776512631951c3c668d475e4c2b22b4a3d83ed20')
                tail=verified(SRC/'em074_02_tail.mod','31ec6603face89f6e75280fb518dbd91a5f947056804e1d691425666d84f03fe')
                option=verified(SRC/'em074_02_option.lmt','fc5586298ffc89e029b5c6d49ebb6569586b39178254b644a7678fb4f8c44d79')
                return [(name,kind,model),(name+'_tail',kind,tail),
                        (r'enemy\em_option\mot\em074_02_option',0x76820d81,option)]
    arc=q.archive(src,add,omit=omit)
    resources=[]
    for name,t,_,_,read in q.members(arc):
        if name.endswith('_option'):
            resources.append(dict(slot=45,path=name))
            continue
        if t==0x58a15856 and name.endswith('_tail'):
            resources.append(dict(slot=1,path=name))
            continue
        if t==0x76820d81: lmt=read()
        if t in SLOTS: resources.append(dict(slot=SLOTS[t],path=name))
        if t==0x33a84e14: resources.append(dict(slot=46+int(name.split('hagi_s')[1][0]),path=name))
    assert sorted(r['slot'] for r in resources)==sorted([*SLOTS.values(),*range(46,51)]+([1,45] if variant==2 else []))
    assert all(tag in r['path'] for r in resources)
    q.emit(NX,'arc/enemy/'+tag+'.arc',arc)
    return resources,lmt,original

def icon(tag,variant):
    # Both forms use the same FZ portrait, with distinct GU keys and codes.
    assert tag == f'em074_{variant:02}' and variant in (1, 2)
    tex = icon_tex.from_png(ASSETS/'icons'/f'{tag}.png')
    q.emit(NX, f'GUI/shiginryu/{tag}.tex', tex)
    return dict(code=19840+variant, path=rf'GUI\shiginryu\{tag}')


def controller(lmt,zenith,ai,timeline,directions):
    moves=[]
    ids={1,7,8,9,11,25,26,61,68}
    for slot,clips in ai['slots'].items():
        if zenith or slot<30: ids.update(clips)
    for i in sorted(ids):
        p=unpack_from('<I',lmt,8+i*4)[0];assert p
        frames=unpack_from('<I',lmt,p+8)[0]
        m=dict(id=i,clip=i,next=68 if i==68 else ai['chain'].get(i,1))
        if i==1: m['interrupt']=2
        if i in ai['cut']:
            m['end']=ai['cut'][i]
            assert m['end']<frames
        if i in (21,24,25,26,103) or i>=131: m['track']=True
        m['last']=m.get('end',frames-1)
        moves.append(m)
    hits=combat.windows(moves,zenith,timeline['src']);timeline['hits'].append(hits)
    timeline['moves'].append({m['id']:m['last'] for m in moves})
    for m in moves:
        m.pop('last');windows=[]
        for r in hits:
            if r['clip']==m['id']:
                r['row']=timeline['ids'].index(r['shell'])
                windows.append({k:r[k] for k in ('row','start','stop','channel')})
        if windows:m['hits']=windows
    assert all(m['next'] in ids for m in moves)
    return dict(initial=1,reaction=61,slain=68,callback=True,actions=True,pose_joints=list(range(62)),preserve_area=True,attack_rows=len(directions),directions=directions,moves=moves,
                encounter=dict(attack=5.3 if zenith else 4.,defense=.82 if zenith else .95,enraged_attack=6.7 if zenith else 5.),
                detachable_tail=zenith,rewards=materials.rewards(586 if zenith else 330))

def quest(tag,species,variant,code):
    hard=variant==2; number=11914000+variant; stage=16 if hard else 3
    titles={'chS':('圣域的银刃','讨伐一头辿异种司银龙','圣域里出现了巨角的司银龙。\r\n它腾空后，尽快离开正面！') if hard else ('雪山流银','讨伐一头司银龙','雪山8区有银色的巨龙出没。\r\n请带好热饮，小心它的扫尾。'),
      'chT':('聖域的銀刃','討伐一頭辿異種司銀龍') if hard else ('雪山流銀','討伐一頭司銀龍','請帶好熱飲，前往雪山8區。')}
    for lang in ['eng','fre','spa','ger','ita']:
        titles[lang]=('Blades of Silver','Slay a Zenith Harudomerugu') if hard else ('Silver on the Summit','Slay a Harudomerugu','Head for Area 8. Bring Hot Drinks!')
    rem=materials.rem(species)
    star=14 if hard else 11
    template=q.ArenaQuest(11408,number,None,84 if hard else 68,rem,stat_ranks=(86,84),star=star,payout=q.Payout(1200,21000 if hard else 12600,0,860,0))
    q.build_arena_quests(GU,NX,[template],species,tag,stage,None if hard else (1100.,274.,1772.),titles,fixed_size_percent=100)
    file=NX/f'loc/arc/quest/q{number}.arc'
    if not hard:
        # Area, yaw and coordinates match the original snowy mountain quest 11353.
        source=GU/'loc/arc/quest/q0011353.arc'
        spawn,={read()[12:] for name,t,_,_,read in q.members(source.read_bytes()) if t==q.BOSS_SET and len(read())==32 and unpack_from('<I',read(),12)[0]==8}
        assert unpack_from('<I4f',spawn)==(8,-176.,1100.,274.,1772.)
        def patch(name,t,read):
            if t==q.BOSS_SET and name.endswith(tag):return name,read()[:12]+spawn
        file.write_bytes(q.archive(file,patch))
    return dict(quest_id=number,category='hub',star=star,prowler=False,group=[0,0,1],unlock=dict(kind='mirror',quest_id=11408 if hard else 11106),required_species=species,player_start_area=0,icons=[code])

def build():
    OUT.mkdir(parents=True,exist_ok=True)
    NX.mkdir(parents=True,exist_ok=True)
    ai=fz_ai.generate(OUT,verified)
    timeline,attacks=combat.prepare(ai,verified)
    content=dict(items=ITEMS,monsters=[],quests=[])
    for v in (1,2):
        tag=f'em074_0{v}'; species=74+256*v; hard=v==2
        resources,lmt,original=enemy(v,tag,species,attacks); art=icon(tag,v)
        en=('Zenith ' if hard else '')+'Harudomerugu'
        names=[('辿異種' if hard else '')+'ハルドメルグ',en,None,None,None,None,None,('辿異種' if hard else '')+'司銀龍',('辿异种' if hard else '')+'司银龙']
        content['monsters'].append(dict(id=species,name=en,names=names,actor='common',resources=resources,texture=art,alerts_hunters=True,ailments=dict(allow_capture=False,base_thresholds=True),controller=controller(lmt,hard,ai,timeline,attacks[2])))
        content['quests'].append(quest(tag,species,v,art['code']))
    timeline['sounds']=combat.emit_audio(q,original,MOD,OUT)
    effects.compile(q,original,MOD,OUT,timeline,verified)
    (OUT/'combat.json').write_text(json.dumps(timeline,separators=(',',':'))+'\n',encoding='ascii')
    text=json.dumps(content,ensure_ascii=False,separators=(',',':'))
    for target in (OUT, MOD):
        (target/'content.json').write_bytes(text.encode())
    (OUT/'hunt.h').write_text('static const char content[]='+json.dumps(text,ensure_ascii=False)+';\n',encoding='utf8')
    shutil.copyfile(HERE/'mod.ini',MOD/'mod.ini')
    compile_guest(HERE/'main.c', OUT, MOD/'shiginryu.wasm')
    print('Built', MOD.name)

if __name__=='__main__':
    build()
