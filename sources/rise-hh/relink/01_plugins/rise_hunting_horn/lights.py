"""Private HH world emitters. Switch textures and GU masks, native GU sprite and
polyline formats. No replacement of the equipment's effect banks."""
from pathlib import Path
import sys,struct
import numpy as np
from source import HERE,task
sys.path.insert(0,str(HERE.parent/'rise_charge_blade'))
from rebuild_gu_vfx import NATIVE_ARC,entries,EFX,PEL,EAN,TEX,pel_groups
# Some Linux builds of REasy omit the optional fastmesh extension.
# These transcoders import its name but only use EFX, TEX and UVS readers.
try:
    from file_handlers.mesh.mesh_file import MeshFile
except ImportError as exc:
    if 'fastmesh could not be loaded' not in str(exc):raise
    import types
    def no_mesh(*a,**kw):raise RuntimeError('REasy fastmesh required for generic meshes')
    unused=types.ModuleType('file_handlers.mesh.mesh_file')
    unused.MeshFile=no_mesh
    sys.modules[unused.__name__]=unused
from build_wire_fx import glow_effect
from build_wire_line import line_effect,line_atlas
from polish_fx import tex,put,finish,rgba,stationary_card
PREFIX='effect/rise_hh/'
PEL_KEY='effect/pel/rise_hh/voice'
START=0x4c00

def masks(d):
    from source_fx import artwork
    for name,art in artwork(d):
        if name in ('aiki_line','shard'):
            # Compensate for the narrow HDR core on GU's alpha pass.
            art[:,:,3]=art[:,:,3]**.45
        if name in ('line','flash'):
            # EFX scales these round UVs anisotropically on the horizontal axis.
            from PIL import Image
            strip=np.asarray(Image.fromarray(np.uint8(255*art)).resize((256,20),Image.Resampling.LANCZOS))/255.
            art[:,:,3]=0
            art[118:138]=strip
        yield name,tex(art)
    y,x=(np.mgrid[:256,:256]+.5-128)/128
    r=np.hypot(x,y);a=np.arctan2(y,x)
    def soft(t,w):return np.exp(-(t/w)**2)
    def ring(d,w=.018):
        return soft(r-d,w)+.25*soft(r-d,3*w)
    def light(q):
        alpha=np.clip(q,0,1)*np.clip(8*(1-r),0,1)
        return tex(np.stack([np.ones_like(q)]*3+[alpha],axis=-1))
    def arc(d,offset,half,thick):
        intensity=np.clip((np.cos(a-offset)-np.cos(half))/(1-np.cos(half)),0,1)
        return (intensity**.42)*ring(d,thick)
    # The strike wave has open ends. The paired rings in the pulse
    # distinguish a successful melody from an ordinary physical hit.
    wave=arc(.77,1.1,1.8,.022)+arc(.65,4.6,1.9,.027)+arc(.55,.3,1.2,.011)
    wave+=.48*ring(.83,.012)+.28*soft(r-.48,.16)
    yield 'wave',light(wave)
    yield 'pulse',light(.62*ring(.78)+ring(.6,.025)+.54*soft(r,.36)+.25*soft(r-.67,.13))
    blade=soft(x,.018)*soft(y,.57)+soft(y,.018)*soft(x,.68)
    yield 'focus',light(blade+.2*soft(r,.55)+.84*soft(r,.14)+.54*ring(.33,.024))
    # Woven strands around a glowing, distinct centre. Stationary
    # position stays visible without filling the area with particles.
    weave=np.zeros_like(x)
    for angle in (0,np.pi/3,-np.pi/3):
        u=x*np.cos(angle)+y*np.sin(angle)
        v=y*np.cos(angle)-x*np.sin(angle)
        ell=np.hypot(u/.36,v/.77)
        weave+=.73*soft(ell-1,.043)+.2*soft(ell-1,.12)
    yield 'seed',light(weave+.57*ring(.69,.018)+.73*soft(r,.43)+soft(r,.15))
    yield 'egg',light(weave+.82*ring(.82,.02)+.64*ring(.4,.021)+.91*soft(r,.34))
    yield 'burst',light(arc(.83,.3,2.2,.021)+arc(.74,3.5,1.75,.035)+.55*ring(.51,.019)
             +soft(r,.35)+.84*soft(np.sin(5*a+1.5*r)*r,.03)*soft(r,.52))
# name, shape, colour, visible diameter in GU units, hold, fade
SPECS=(
    ('SOUND','wave','dafff8c4',260,2,11),
    ('REPEAT','wave','91ffd7aa',162,1,8),
    ('QUAKE','burst','ffcb71ee',490,4,15),
    ('QUAKE_WAVE','wave','fff1b0c8',636,3,14),
    ('WHITE','pulse','fff0ece2',175,3,14),
    ('PURPLE','pulse','cf95ffea',175,3,14),
    ('RED','pulse','ff7477ea',175,3,14),
    ('BLUE','pulse','58a4ffea',175,3,14),
    ('GREEN','pulse','98f282ea',175,3,14),
    ('YELLOW','pulse','ffea67ea',175,3,14),
    ('CYAN','pulse','78ebffea',175,3,14),
    ('ORANGE','pulse','ffb24eea',175,3,14),
    ('GOLD','pulse','ffda75df',175,3,14),
    ('TRIO','wave','ffee97e1',340,3,18),
    ('RAGE','burst','ff7e48f6',365,3,18),
    ('WIRE','bug0','e5fffdff',92,5,2),
    ('LINK','focus','a9ffead4',146,2,9),
    ('SPIKE','focus','ffe896f8',129,5,12),
    ('SEED','seed','7cffead9',123,10,4),
    ('WAIT','egg','93b3ceb8',104,10,4),
    ('EGG0','egg','69f5e4e4',128,10,4),
    ('EGG1','egg','94ffacf0',152,10,4),
    ('EGG2','egg','ffdb62f4',184,10,4),
    ('EGG3','egg','ff8266ff',209,10,4),
    ('BLAST0','burst','88ffcfdd',440,3,14),
    ('BLAST1','burst','a5ff9bee',508,3,15),
    ('BLAST2','burst','ffca76fb',600,4,17),
    ('BLAST3','burst','ff9464ff',740,4,18),
    ('SWAP_RED','focus','ff747bfe',240,5,15),
    ('SWAP_BLUE','focus','83b8fffe',240,5,15),
    ('AIKI','aiki_line','fff2bbff',520,6,7),
    ('AIKI_WAVE','aiki_core','eafffffa',195,6,7),
    ('IMPACT','hit','f4deb996',135,1,7),
)
# Append after LINE so every pre-existing local PEL number remains stable.
EXTRA=(
    ('WING','bug1','e5fffdff',92,5,2),
    ('DUST','powder','9effeff0',21,1,9),
    ('ARRIVE','finish','afffffd0',113,0,8),
    ('READY','ready','fff6cbe0',32,10,7),
    ('SIGN_RED','sign','ff424eac',192,0,30),
    ('SIGN_BLUE','sign','4886ffac',192,0,30),
    ('BOOK_LINE','line','f4f8ffe4',325,0,16),
    ('BOOK_CORE','core','fff9e5ea',104,0,6),
    ('NOTE','impact','defffbd7',138,1,8),
    ('COCOON','cocoon','81fff591',94,6,6),
    ('BLOOM','bloom','fcffe77d',110,6,6),
    ('FLASH','flash','feffeff2',340,0,9),
    ('SHARD','shard','82fffaff',216,1,6),
    ('SPRAY','spray','a8ffdbdd',15,0,20),
)
def build(d,out):
    horn=entries((NATIVE_ARC/'shell/pl/w12.arc').read_bytes())
    ref=entries((NATIVE_ARC/'shell/pl/w07.arc').read_bytes())
    com=entries((NATIVE_ARC/'shell/pl/com.arc').read_bytes())
    # Group 2, independent world coordinates. GU W12's 800 binds to the
    # equipped instrument. Use a free emitter row for world-space waves.
    src=ref['effect/pel/pl/w07_800',PEL][1]
    row,=(r for r in pel_groups(src)[2] if r['uid']==800)
    payload=bytearray(row['raw'][row['payload']:])
    if len(payload)!=160 or payload[54:56]!=b'\x01\x04':raise ValueError(('GU template',len(payload)))
    flash=com['effect/cm/cm139_000',EFX][1]
    members={}
    num=len(SPECS)+1+len(EXTRA)
    if num>48:raise ValueError('reserved PEL range')
    bank=bytearray(horn['effect/pel/pl/w12_000',PEL][1][:8]+struct.pack('<3I',0,0,num))
    ids=[]
    def add(name,effect):
        path=PREFIX+name.lower()
        put(members,path,EFX,effect)
        struct.pack_into('<H',payload,48,START+len(ids))
        ids.append('FX_'+name)
        bank.extend(bytes([len(path)])+path.encode()+b'\x01\0'+payload)
    # The cm139 sprite resolves a texture *and* a frame page by the
    # same key. A TEX-only entry still creates a GU effect handle.
    page=com['effect/base/cm300_101',EAN]
    if page[1][:4]!=b'EAN\x00' or struct.unpack_from('<2I',page[1],24)!=(128,128):
        raise ValueError('Expected single cm300_101 page with 256px mask')
    for name,data in masks(d):
        path=PREFIX+'map_'+name
        put(members,path,TEX,data)
        members[path,EAN]=page
    def card(name,shape,color,size,hold,fade):
        atlas=PREFIX+'map_'+shape
        if (atlas,TEX) not in members or (atlas,EAN) not in members:raise ValueError(atlas)
        effect=glow_effect(flash,hold,fade,rgba(color),1.,atlas)
        add(name,stationary_card(effect,size))
    for spec in SPECS:card(*spec)
    atlas=PREFIX+'thread'
    for kind,data in zip((TEX,EAN),line_atlas((140,255,255,255,140)),strict=True):put(members,atlas,kind,data)
    add('LINE',line_effect(flash,ref['effect/cm/cm120_070',EFX][1],128,atlas,13,3.85,3,0xffe6ff9d))
    for spec in EXTRA:card(*spec)
    put(members,PEL_KEY,PEL,bytes(bank))
    out.mkdir(parents=True,exist_ok=True)
    finish(members,PEL_KEY,out/'rise_hh_fx.arc')
    (d/'lights.h').write_text('#pragma once\nenum {'+','.join(ids)+',FX_TOTAL};\n'+
        'enum {FX_UID=0x%x,FX_PARTS=%d};\n'%(START,len(members)),encoding='utf8')

if __name__=='__main__':build(task(sys.argv[1]),task(sys.argv[1])/'light02/mods/RiseHuntingHorn/romfs/nativeNX/arc/forge')
