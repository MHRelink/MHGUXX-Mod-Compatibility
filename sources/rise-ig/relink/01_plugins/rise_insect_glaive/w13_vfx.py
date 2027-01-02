"""Build W13-only GU group-two sprites/line and authored cue ranges.
Input is the producer's extracted source_events.csv. No original EFX,
common ARC override or persistent install is generated here.
"""
import csv
import struct
import sys
from collections import defaultdict
from pathlib import Path
import numpy as np

ROOT = next(d for d in Path(__file__).resolve().parents if (d/'01_plugins/rise_insect_glaive').is_dir())
sys.path.insert(0,str(ROOT/'01_plugins/rise_charge_blade'))
from rebuild_gu_vfx import NATIVE_ARC, entries, EFX, PEL, EAN, TEX, pel_groups
from polish_fx import tex, put, finish, rgba, stationary_card
from build_wire_fx import glow_effect
from build_wire_line import line_effect, line_atlas

DIR='effect/rise_ig/'
KEY='effect/pel/rise_ig/core'
UID=0x4800
# World diameter, duration before decay, decay in GU ticks.
STYLES=(
    ('BUG','bug0','e5fffdff',92,5,2),
    ('PULL','streak','79fff2dd',146,1,8),
    ('PUFF','vent','d8f3ffb4',131,1,7),
    ('JET','spiral','c8ecffb0',178,1,8),
    ('KICK','kick','b5faffd5',208,2,8),
    ('WAVE','echo','defffacd',241,2,11),
    ('BOOK_RED','scroll','ff443df3',297,2,13),
    ('BOOK_BLUE','scroll','379bfff3',297,2,13),
    ('RETURN','petal','68f9bdcb',158,2,10),
    ('FLARE','streak','fff4bbbb',202,1,11),
    ('RED','pulse','ff3d2af9',128,1,12),
    ('WHITE','pulse','f3fcfff1',128,1,12),
    ('ORANGE','pulse','ff9730f4',128,1,12),
    ('TRIPLE','wings','ffda76ed',146,3,15),
    # Each lingering receiver has a silhouette as well as a hue.
    # A bright ring is reserved for an actual explosion, not a new mark.
    ('VENOM','bubble','ca79ffd6',205,8,9),
    ('PARA','bolt','ffde4bdc',203,8,9),
    ('BLAST','ember','ff8055d9',208,8,9),
    ('MEND','bloom','62ffc4dc',202,8,9),
    ('DRAW_VENOM','trail','e09affc7',112,2,9),
    ('DRAW_PARA','trail','fff586c7',112,2,9),
    ('DRAW_BLAST','trail','ff9a5ec9',112,2,9),
    ('DRAW_MEND','trail','90ffdae4',112,2,9),
    ('POP_VENOM','ring','d093ffdb',471,1,11),
    ('POP_PARA','ring','ffea7fde',471,1,11),
    ('POP_BLAST','burst','ff6e30fe',534,2,14),
    ('POP_MEND','healing','88ffd8e1',452,2,15),
    ('VORTEX','whorl','79fff2f2',338,3,12),
    ('MERGE','nova','ffe2a5ce',546,2,16),
    ('HARVEST','triad','fffffff4',226,12,14),
)
# Append after LINE so the original 30 local indices do not change.
ACCENTS=(
    ('SILK_SPARK','spark','64ffefd9',67,1,8),
    ('RED_SPARK','spark','ff4939fe',99,1,11),
    ('BLUE_SPARK','spark','43bafffe',99,1,11),
    ('PARRY','nova','ffde76f4',355,2,12),
    ('SAND','sand','ebd8b9aa',157,0,17),
    ('AWAKE','charge','ff5948cf',124,1,7),
    ('STRIKE','crackle','ffbf86e5',240,1,9),
    ('SLASH','wind','94fff2ae',159,1,7),
    ('PLUNGE','shaft','a5efffb0',269,1,6),
    ('COLLECT','pickup','ffffffff',288,2,12),
    ('SWEEP','sweep','9beaffc0',72,0,6),
    ('GOLD','sweep','ffeb9c78',65,0,5),
    ('OUTBOUND','flight','80fff4d0',53,1,7),
    ('HOME','flight','ffda8dbd',48,1,6),
    ('SEAL','seal','f130ffdf',147,2,11),
    ('GLOW','aura','ffb044a0',72,2,5),
    ('WING','bug1','e5fffdff',92,5,2),
)
def brushes(src):
    y,x=(np.indices((256,256),dtype=float)+.5-128.)/128.
    r=np.hypot(x,y)
    t=np.arctan2(y,x)
    def fade(d,w):
        return np.exp(-np.square(d/w))
    def mask(f):
        image=np.ones((256,256,4))
        image[:,:,3]=np.clip(f,0,1)*np.clip((1-r)*8,0,1)
        return tex(image)
    def arc(radius,angle,spread,width):
        return fade(r-radius,width)*fade(np.sin((t-angle)*.5),spread)
    dot=fade(r,.116)+.36*fade(r,.365)
    # Fit both wing pairs inside the alpha falloff. The long pair has
    # translucent membranes; the narrow pair curves away from the tail.
    wings=.80*fade(r,.127)+.22*fade(r,.35)
    wings+=.68*fade(x,.050)*fade(y-.045,.29)+.48*fade(x,.086)*fade(y+.17,.084)
    wings+=.48*fade(x,.024)*fade(y-.27,.17)+.36*fade(x,.040)*fade(y-.405,.054)
    for start,end,dy,bend,width in ((-.060,.733,-.392,-.091,.151),(.018,.498,.228,-.032,.091)):
        u=np.abs(x)/end
        spread=np.sin(np.pi*np.clip(u,0,1))
        v=y-start-dy*u-4*bend*u*(1-u)
        half=width*spread**.67*(.56+.72*u)
        inside=np.clip(9*u,0,1)*np.clip(20*(1-u),0,1)
        membrane=.31*fade(v,half+.012)+.27*fade(v+.17*half,.026)
        edge=.57*fade(v+half,.024)+.25*fade(v-half,.019)
        wings+=inside*(membrane+edge+.085*fade(v,half+.085))
    yield 'wings',mask(wings)
    rays=fade(y+.24*x,.025)*fade(x,.67)+.71*fade(x-.11*y,.024)*fade(y,.37)
    yield 'streak',mask(dot+rays+.63*fade(y+.24*x,.087)*fade(x,.56))
    yield 'sand',mask(src['sand'])
    smoke=src['vent']*.92
    yield 'vent',mask(smoke+.66*arc(.48,-1.9,1.1,.06)+.58*arc(.68,1.2,.78,.044)+.54*dot)
    spiral=sum(fade(r-.49-.16*np.sin(2.0*t+phase),.029)*(.55+.44*np.cos(t-phase)) for phase in (0,2.25))
    yield 'spiral',mask(spiral+src['jet']+arc(.79,1.,.7,.039))
    yield 'kick',mask(.86*spiral+src['kick']+.4*dot)
    yield 'echo',mask(.82*src['wave']+.55*dot+.55*fade(r-.31,.037)+.85*arc(.58,.34,.98,.025)+arc(.74,3.8,.81,.022)+.34*fade(r-.63,.07))
    lobes=fade(r-.46-.19*np.cos(3*t+3*r),.04)
    # Split arcs leave a clear centre and readable outer fragments.
    sweep=np.zeros_like(r)
    for j in range(3):
        a=t-2*np.pi*j/3
        u=x*np.cos(2*np.pi*j/3)+y*np.sin(2*np.pi*j/3)
        v=y*np.cos(2*np.pi*j/3)-x*np.sin(2*np.pi*j/3)
        w=fade(np.sin(a*.5),.48)
        band=r-.61-.19*np.sin(a)
        sweep+=w*(.92*fade(band,.021)+.34*fade(band,.083)+
                  .67*fade(band+.078,.011)+.45*fade(band-.125,.013))
        sweep+=.95*fade(u-.70-.39*v,.025)*fade(v-.12,.13)
    yield 'scroll',mask(sweep+.27*fade(r-.53,.21))
    flecks=np.zeros_like(r)
    for j in range(11):
        a=2.4*j
        b=.34+.45*((j*5)%11)/10
        flecks+=fade(np.hypot(x-b*np.cos(a),y-b*np.sin(a)),.024+.01*(j%3))
    yield 'spark',mask(dot+rays+.9*flecks)
    yield 'petal',mask(dot+lobes+.44*fade(r-.5,.15)+.49*fade(r-.76,.027))
    yield 'pulse',mask(src['essence']+.65*src['mist']+rays*.55+arc(.67,-.35,.9,.034)+arc(.67,2.8,.85,.03))
    haze=.62*src['cloud']+.67*src['haze']
    edge=.42*arc(.76,-1.42,.55,.024)+.38*arc(.71,1.71,.62,.03)
    def bead(x0,y0,radius):
        rr=np.hypot(x-x0,y-y0)
        return .62*fade(rr-radius,.034)+.54*fade(rr,radius*.9)+.41*fade(rr-radius,.09)
    yield 'bubble',mask(haze+edge+bead(-.15,.09,.24)+bead(.24,-.19,.15)+bead(.20,.32,.08))
    def segment(x1,y1,x2,y2,width):
        dx,dy=x2-x1,y2-y1
        u=np.clip(((x-x1)*dx+(y-y1)*dy)/(dx*dx+dy*dy),0,1)
        return fade(np.hypot(x-x1-u*dx,y-y1-u*dy),width)
    bolt=segment(.14,-.55,-.25,.04,.06)+segment(-.25,.04,.21,-.06,.06)+segment(.21,-.06,-.16,.53,.055)
    yield 'bolt',mask(haze+edge+bolt+.35*rays)
    ember=.34+.66*np.cos(t*3+.35)**12
    yield 'ember',mask(haze+edge+ember*fade(r-.31,.34)+.5*dot+.57*fade(r-.25,.035))
    bloom=fade(np.minimum(np.abs(x),np.abs(y)),.096)*fade(r,.53)
    yield 'bloom',mask(haze+edge+bloom+.55*fade(r-.37-.10*np.cos(4*t),.04))
    yield 'healing',mask(.84*src['pop']+.65*src['fire']+bloom)
    yield 'trail',mask(.92*src['draw']+.45*src['haze'])
    ring=fade(r-.67,.025)+.38*fade(r-.71,.105)
    yield 'ring',mask(src['pop']+.72*src['fire']+ring*(.68+.24*np.cos(5*t))+.73*ember*fade(r-.36,.24))
    # A tapered three-arm core and separate streaks leave the middle
    # transparent enough to see a small monster through a mixed vortex.
    phase=3*t+12*r
    lane=np.sin(phase*.5)
    arms=fade(lane,.18)*fade(r-.48,.28)
    spray=fade(np.sin(phase+.52),.12)*fade(r-.65,.21)
    yield 'whorl',mask(.72*src['core']+.6*src['spin']+.68*arms+.38*spray+.33*fade(lane,.58)*fade(r-.48,.32)+.65*dot)
    # Split hot blast fragments from the light, broken outer shock front.
    shards=np.zeros_like(r)
    sparks=np.zeros_like(r)
    for i in range(27):
        a=i*2.39996
        u=x*np.cos(a)+y*np.sin(a)
        v=x*np.sin(a)-y*np.cos(a)
        tip=.52+.37*((i*17)%27)/26
        shards+=fade(v,.009+.011*(i%3))*fade(u-tip*.74,.10+.07*(i%2))
        sparks+=fade(v,.012)*fade(u-tip,.045)
    yield 'burst',mask(src['pop']+.65*src['fire']+.86*shards+.44*fade(r-.37,.20)*(.6+.4*np.sin(9*t+4*r)))
    front=.72+.017*np.sin(7*t)+.012*np.sin(13*t+1.1)
    breaks=.24+.76*np.square(np.cos(3*t+.7*np.sin(5*t)))
    yield 'nova',mask(.75*src['burst']+.75*src['glint']+breaks*(fade(r-front,.016)+.45*fade(r-front,.076))+
                      .95*sparks+.38*shards+.63*arc(.62,2.7,.56,.013)+
                      .83*arc(.84,-.53,.58,.014)+.74*dot)
    triad=sum(bead(.32*np.sin(2*np.pi*j/3),-.32*np.cos(2*np.pi*j/3),.12) for j in range(3))
    # Keep three identifiable lights in the persistent cloud. The spectrum
    # belongs to the pickup, independent of ordinary triple-buff activation.
    rgb=np.array([[1,.24,.14],[1,.66,.11],[.85,.98,1]])
    sector=((np.arctan2(x,-y)+np.pi/3)%(2*np.pi)*3/(2*np.pi)).astype(int)%3
    alpha=.52*src['stock']+.86*src['halo']+triad+.48*fade(r-.69,.022)
    yield 'triad',tex(np.dstack((rgb[sector],alpha*np.clip(8*(1-r),0,1))))
    hot=src['chips']+src['star']
    yield 'pickup',tex(np.dstack((.5+src['spectrum']+hot[:,:,None],
                                   (hot+src['prism']+.45*triad)*np.clip(8*(1-r),0,1))))
    yield 'charge',mask(src['cross']+.52*src['wake']+.72*src['stream']+.55*dot)
    yield 'crackle',mask(src['sparkle']+src['arc']+src['arc'].T+.7*rays)
    # Remap the longitudinal profile onto an annulus for the air current.
    radius=np.clip(((r-.43)*490+128).astype(int),0,255)
    angle=((t+np.pi)*(128/np.pi)).astype(int)%256
    wind=src['flow'][angle,radius]*fade(r-.43,.21)
    yield 'wind',mask(wind+.68*arc(.61,1.2,.89,.032)+.51*src['glow'])
    # Preserve the narrow source aspect ratio, even on GU's square cards.
    def column(layer,width):
        return layer[:,np.clip((x[0]*128/width+128).astype(int),0,255)]*(abs(x)<width)
    yield 'sweep',mask(.65*src['sweep']+.88*src['aura']+.4*src['edge'])
    yield 'flight',mask(.85*src['grain']+.6*src['flight']+.52*src['tail'])
    yield 'seal',mask(.84*src['ink']+src['edge']+src['edge'].T+
                      .9*fade(r-.66,.045)+.42*fade(r-.54,.026))
    yield 'aura',mask(src['aura']+.58*src['charge']+.75*src['edge']+.55*src['edge'].T)
    yield 'shaft',mask(column(src['stream'],.21)+.63*column(src['arc'],.31)+
                       .42*column(src['glow'],.36))

def timing(source):
    groups=defaultdict(list)
    generic={'0-0','0-20','0-50'}
    roles={'50-500':'SAND','50-0':'WAVE','50-1':'WAVE','50-10':'PUFF','50-11':'JET','50-12':'KICK'}
    with source.open(encoding='utf-8-sig') as fh:
        for v in csv.DictReader(fh):
            if v['kind']!='VFXRangeTrack' or v['property']!='EffectId':continue
            key=v['value']
            if key not in generic|roles.keys():raise ValueError(('unassigned effect',key))
            groups[int(v['MOT']),key].append(float(v['frame']))
    cues=[];audit=[]
    for (mid,key),times in sorted(groups.items()):
        role=roles.get(key)
        # Foot dust and the fine sand hit follow the existing GU policy.
        if role:
            if len(times)!= (2 if role in ('PUFF','JET','KICK') else 1):
                raise ValueError((mid,key,times))
            if len(times)==2 and times[1]-times[0]!=4:raise ValueError(times)
            cues.append((mid,times[0],times[-1],role,{'50-0':150,'50-10':-10}.get(key,0),-20 if key=='50-10' else 0))
        audit.append((mid,key,'/'.join(f'{v:g}' for v in times),role or 'omit-fine-debris'))
    if not cues:raise ValueError('No W13 motion effects')
    return cues,audit

def build(run,source):
    run=Path(run).resolve(strict=True)
    if not (run/'.mhgu-task').is_file() or run.parent!=(ROOT/'02_build/latest/runs').resolve():
        raise ValueError(run)
    out=run/'stage/mods/RiseInsectGlaive/romfs/nativeNX/arc/forge/rise_ig_fx.arc'
    header=run/'ig_vfx.h';log=run/'w13-vfx-ranges.csv'
    if any(i.exists() or i.is_symlink() for i in (out,header,log)) or out.resolve()!=out:
        raise FileExistsError(out)
    cues,audit=timing(Path(source))
    gu=entries((NATIVE_ARC/'shell/pl/w07.arc').read_bytes())
    cm=entries((NATIVE_ARC/'shell/pl/com.arc').read_bytes())
    native=gu['effect/pel/pl/w07_800',PEL][1]
    row,=(k for k in pel_groups(native)[2] if k['uid']==800)
    template=bytearray(row['raw'][row['payload']:])
    if len(template)!=160 or template[54:56]!=b'\x01\x04':raise ValueError('group-two payload')
    parts={};names=[]
    count=len(STYLES)+1+len(ACCENTS)
    if count>48:raise ValueError('IG PEL budget')
    table=bytearray(native[:8]+struct.pack('<III',0,0,count))
    def emit(tag,data):
        path=DIR+tag.lower()
        if tag in names or len(path)>63:raise ValueError(path)
        put(parts,path,EFX,data)
        struct.pack_into('<H',template,48,UID+len(names))
        table.extend(bytes([len(path)])+path.encode('ascii')+b'\x01\x00'+template)
        names.append(tag)
    page=cm['effect/base/cm300_101',EAN]
    if page[1][:4]!=b'EAN\x00' or struct.unpack_from('<2I',page[1],24)!=(128,128):raise ValueError('EAN')
    dot=cm['effect/cm/cm139_000',EFX][1]
    from weapon_masks import source
    src,colors=source()
    # The right 768 x 384 pixels next to acc027 hold eighteen UV cells.
    # Store only normalized coverage. The scene renderer supplies the hue.
    tiles=('flow','blur','wave','grit','tow','mote','draw','spin','core','scatter','cinder','burst','strike','swarm','needle','rush','bokeh','pierce')
    with (run/'ig_cells.h').open('x') as f:
        print('enum { '+', '.join('CELL_'+k.upper() for k in tiles)+' };',file=f)
        print('static const unsigned char cells[18][16384]={',file=f)
        for key in tiles:
            data=src[key].reshape(128,2,128,2).mean(axis=(1,3))
            print('cell',key,round(data.mean(),4),round(data.max(),4))
            alpha=np.rint(255*data/data.max()).astype('uint8')
            print('{',file=f)
            for row in alpha:print(','.join(map(str,row))+',',file=f)
            print('},',file=f)
        print('};',file=f)
    sys.path.insert(0,str(ROOT/'01_plugins/rise_hunting_horn'))
    from source_fx import bug
    from tempfile import TemporaryDirectory
    with TemporaryDirectory(dir=run) as tmp:
        cards={tag:tex(data) for tag,data in bug(Path(tmp))}
    for tag,data in (*cards.items(),*brushes(src)):
        path=DIR+'tex_'+tag
        put(parts,path,TEX,data)
        parts[path,EAN]=page
    for tag,shape,color,size,hold,fade in STYLES:
        key=tag.removeprefix('DRAW_').removeprefix('POP_')
        if key in colors:color=colors[key][:6]+color[6:]
        atlas=DIR+'tex_'+shape
        if (atlas,TEX) not in parts:raise ValueError(shape)
        emit(tag,stationary_card(glow_effect(dot,hold,fade,rgba(color),1.,atlas),size))
    strip=DIR+'strand'
    for kind,data in zip((TEX,EAN),line_atlas((110,232,255,232,110)),strict=True):put(parts,strip,kind,data)
    emit('LINE',line_effect(dot,gu['effect/cm/cm120_070',EFX][1],128,strip,13,4.25,3,0xffdcff61))
    for tag,shape,color,size,hold,fade in ACCENTS:
        if tag in colors:color=colors[tag][:6]+color[6:]
        emit(tag,stationary_card(glow_effect(dot,hold,fade,rgba(color),1.,DIR+'tex_'+shape),size))
    put(parts,KEY,PEL,bytes(table))
    out.parent.mkdir(parents=True,exist_ok=True)
    finish(parts,KEY,out)
    with header.open('x',encoding='ascii') as f:
        print('#pragma once\nenum { '+', '.join('IGV_'+k for k in names)+', IGV_N };',file=f)
        print(f'enum {{ IGV_BASE={UID}, IGV_PARTS={len(parts)} }};',file=f)
        print('static const struct IGVisualCue { unsigned short mid,at,end,fx; short z,x; } ig_visual_cues[]={',file=f)
        for mid,at,end,role,z,x in cues:
            if not(at.is_integer() and end.is_integer() and 0<=at<=end<65536):raise ValueError((mid,at,end))
            print(' {%u,%u,%u,IGV_%s,%d,%d},'%(mid,at,end,role,z,x),file=f)
        print('};',file=f)
    with log.open('x',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows([('MOT','EffectId','source_frames','gu'),*audit])
    print('W13',len(cues),'cues',len(parts),'members',hex(UID),hex(UID+len(names)-1))
if __name__=='__main__':build(*sys.argv[1:])
