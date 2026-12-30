"""Build a private GU group-2 bank for the Dual Blades wire and rotating ribbons."""
import struct,sys
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/'rise_charge_blade'))
from rebuild_gu_vfx import NATIVE_ARC,entries,EFX,PEL,EAN,TEX,pel_groups,load_mask,sprite
from build_wire_fx import glow_effect
from build_wire_line import line_effect,line_atlas
from polish_fx import finish,put,tex,rgba,stationary_card

def build(run):
    src=entries((NATIVE_ARC/'shell/pl/w07.arc').read_bytes())
    common=entries((NATIVE_ARC/'shell/pl/com.arc').read_bytes())
    pel=src['effect/pel/pl/w07_800',PEL][1]
    row=next(x for x in pel_groups(pel)[2] if x['uid']==800)
    payload=bytearray(row['raw'][row['payload']:])
    struct.pack_into('<3f',payload,32,1,1,1)
    bank=bytearray(pel[:8]+struct.pack('<3I',0,0,0))
    parts={}
    root='effect/rise_db/'
    flash=common['effect/cm/cm139_000',EFX][1]
    strip=src['effect/cm/cm120_070',EFX][1]
    ids=[]
    def request(name,data):
        path=root+name
        put(parts,path,EFX,data)
        struct.pack_into('<H',payload,48,0x4b80+len(ids))
        ids.append(path)
        bank.extend(bytes([len(path)])+path.encode()+b'\x01\0'+payload)
    for name,alpha in [('thread',(108,235,255,248,184)),('spin',(0,32,115,202,255,247,100,0))]:
        for k,raw in zip((TEX,EAN),line_atlas(alpha)):
            put(parts,root+name+'_map',k,raw)
    for name,color,width,gain in [('thread','bafff7ff',3.1,3.1),('thread','35e9cac8',9.4,.86),
                                 ('spin','c2fff9fb',5.1,2.6),('spin','34eedcc8',14.,1.1)]:
        request('strand%d'%len(ids),line_effect(flash,strip,104,root+name+'_map',25,width,gain,rgba(color)))
    # Core and four short wings use the resident GU light mask. Both
    # are world-space cards, never attached to the camera or HUD.
    lights=entries((NATIVE_ARC/'shell/pl/w02.arc').read_bytes())
    core=load_mask(lights,'cm100_000_GSM')
    bloom=load_mask(lights,'cm120_000_GSM')
    bug=sprite((bloom,(250,230),(128,128),0,.65),(core,(97,97),(128,128),0,1.4),
               *[(core,(30,91),(128+33*sign,99),sign*50,1.1) for sign in (-1,1)],
               *[(core,(19,64),(128+25*sign,146),sign*112,.7) for sign in (-1,1)])
    pixels=np.ones((256,256,4));pixels[:,:,3]=np.asarray(bug)/255.
    put(parts,root+'bug_map',TEX,tex(pixels))
    parts[root+'bug_map',EAN]=common['effect/base/cm300_101',EAN]
    for name,color,size,span in [('bug','8affedff',92,12),('touch','acfff4ff',138,8)]:
        request(name,stationary_card(glow_effect(flash,2,span,rgba(color),1.,root+'bug_map'),size))
    # Scene geometry has no colour-buffer sampler. Let GU sample its
    # own frame on route 12, using the EFX vector maps (not their alpha
    # as a flash). Neutral edges keep the card outline out of the image.
    from PIL import Image
    from sunbreak_fx.gu import soft_lens
    for tag,gain in [('05_0055',.78),('05_0052',.98)]:
        path=root+'wind_'+tag
        with Image.open(run/('warp_'+tag+'.png'))as im:
            mask=soft_lens(im,strength=gain,taper=.4)
        put(parts,path,TEX,tex(np.asarray(mask,dtype=float)/255.))
        parts[path,EAN]=common['effect/base/cm300_101',EAN]
    for name,tag,size,alpha,life in [('wind','05_0055',213,114,(16,4,8)),
                                     ('impact','05_0052',264,146,(0,0,16)),
                                     ('grind','05_0052',143,90,(0,0,10)),
                                     ('snap','05_0052',126,85,(0,0,8)),
                                     # 00_9900 triggers at F9. The two shell
                                     # profiles use 00_9180/81 at contact.
                                     ('swap','05_0052',157,83,(0,0,10)),
                                     ('pin','05_0052',74,65,(0,0,10)),
                                     ('detonate','05_0052',186,118,(0,0,10))]:
        appear,hold,fade=life
        sample=glow_effect(flash,hold,fade,rgba('ffffff%02x'%alpha),1.,
                           root+'wind_'+tag,appear=appear,refraction=True)
        request(name,stationary_card(sample,size))
    struct.pack_into('<I',bank,16,len(ids))
    path='effect/pel/pl/rise_db'
    put(parts,path,PEL,bytes(bank))
    if len(parts)!=24 or len(ids)!=13:raise ValueError('silk resource count')
    out=run/'RiseDualBlades/romfs/nativeNX/arc/rise_db/silk.arc'
    out.parent.mkdir(parents=True,exist_ok=True)
    finish(parts,path,out)

if __name__=='__main__':
    r=Path(sys.argv[1]).resolve()
    if r.parent!=HERE.parents[1]/'02_build/latest/runs' or not (r/'.mhgu-task').is_file():raise ValueError(r)
    build(r)
