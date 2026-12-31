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
    ('BUG','wings','aafff6d5',78,4,11),
    ('PULL','streak','79fff2dd',146,1,8),
    ('PUFF','vent','d8f3ffb4',131,1,7),
    ('JET','spiral','c8ecffb0',178,1,8),
    ('KICK','spiral','b5faffd5',208,2,8),
    ('WAVE','echo','defffacd',241,2,11),
    ('BOOK_RED','petal','ff5148eb',212,2,13),
    ('BOOK_BLUE','petal','40c8ffeb',212,2,13),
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
    ('DRAW_VENOM','bubble','e09affc7',126,1,8),
    ('DRAW_PARA','bolt','fff586c7',126,1,8),
    ('DRAW_BLAST','ember','ff9a5ec9',126,1,8),
    ('DRAW_MEND','bloom','90ffdae4',126,1,8),
    ('POP_VENOM','ring','d093ffdb',471,1,11),
    ('POP_PARA','ring','ffea7fde',471,1,11),
    ('POP_BLAST','ring','ff9955e6',482,1,11),
    ('POP_MEND','bloom','88ffd8e1',452,2,15),
    ('VORTEX','spiral','8affe4dd',255,3,12),
    ('MERGE','ring','fff6d2df',780,1,15),
    ('HARVEST','triad','ffdf71e5',226,12,14),
)
def brushes():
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
    smoke=fade(r-.32,.27)*(.29+.16*np.cos(3*t+6*r))
    yield 'vent',mask(smoke+.66*arc(.48,-1.9,1.1,.06)+.58*arc(.68,1.2,.78,.044)+.54*dot)
    spiral=sum(fade(r-.49-.16*np.sin(2.0*t+phase),.029)*(.55+.44*np.cos(t-phase)) for phase in (0,2.25))
    yield 'spiral',mask(spiral+smoke+arc(.79,1.,.7,.039))
    yield 'echo',mask(dot+.55*fade(r-.31,.037)+.85*arc(.58,.34,.98,.025)+arc(.74,3.8,.81,.022)+.34*fade(r-.63,.07))
    lobes=fade(r-.46-.19*np.cos(3*t+3*r),.04)
    yield 'petal',mask(dot+lobes+.44*fade(r-.5,.15)+.49*fade(r-.76,.027))
    yield 'pulse',mask(dot+rays*.55+arc(.67,-.35,.9,.034)+arc(.67,2.8,.85,.03))
    haze=.16*fade(r,.64)+.21*fade(r-.31-.05*np.cos(6*t),.23)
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
    ring=fade(r-.67,.025)+.38*fade(r-.71,.105)
    yield 'ring',mask(.5*dot+ring*(.68+.24*np.cos(5*t))+.73*ember*fade(r-.36,.24))
    triad=sum(bead(.32*np.sin(2*np.pi*j/3),-.32*np.cos(2*np.pi*j/3),.12) for j in range(3))
    yield 'triad',mask(haze+triad+.75*wings+.66*fade(r-.69,.022))

def timing(source):
    groups=defaultdict(list)
    generic={'0-0','0-20','0-50','50-500'}
    roles={'50-0':'WAVE','50-1':'WAVE','50-10':'PUFF','50-11':'JET','50-12':'KICK'}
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
    count=len(STYLES)+1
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
    for tag,data in brushes():
        path=DIR+'tex_'+tag
        put(parts,path,TEX,data)
        parts[path,EAN]=page
    for tag,shape,color,size,hold,fade in STYLES:
        atlas=DIR+'tex_'+shape
        if (atlas,TEX) not in parts:raise ValueError(shape)
        emit(tag,stationary_card(glow_effect(dot,hold,fade,rgba(color),1.,atlas),size))
    strip=DIR+'strand'
    for kind,data in zip((TEX,EAN),line_atlas((110,232,255,232,110)),strict=True):put(parts,strip,kind,data)
    emit('LINE',line_effect(dot,gu['effect/cm/cm120_070',EFX][1],128,strip,13,2.85,3,0xffe5ff91))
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
