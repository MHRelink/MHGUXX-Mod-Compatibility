"""Read only the W13 provider chain and the UV cells used by GU."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
import texture2ddecoder
from sunbreak_fx import DUMP, read_dump, load

BASE='vfx/provider/epv_pl/epv_i-gla/'
PARENT=BASE+'epvc_0004_i-gla_00_0000.pfb.17'
PLAYER='player/prefab/playerinsectglaive.pfb.17'
EDIT='vfx/editor/efd_pl/efd_i-gla/efd_0004_i-gla_'
# Provider, ID, resource, named EFX layers and sampled UV pattern
BANK=(
 ('-prg',10,'00_0000',{'tail':('シェル余韻煙',0)}),
 ('',10,'00_0001',{'ink':('シェル煙',0)}),
 ('',60,'00_0080',{'tow':('トレイル01',0),'flight':('トレイル００',0),'grain':('gpu0',0)}),
 ('-prg',9000,'05_0000',{'edge':('weaponVertical_shine2',0),'aura':('発動5',0)}),
 ('-prg',200,'30_0000',{'charge':('右腕',0)}),
 ('',50,'00_0060',{'stock':('中心ループ煙',0),'halo':('インパクト0',0)}),
 ('-prg',400,'00_0061',{'chips':('砕け粒',0),'star':('きらきら',0),'prism':('虹',0)}),
 ('-prg',4000,'00_4000',{'cross':('十字',0),'stream':('軌跡',0)}),
 ('-prg',4001,'00_0090',{'strike':('インパクト',0),'swarm':('発射粉',0),'needle':('軌跡2',0),'sparkle':('imapct',0),'arc':('電気_拡散0',0)}),
 ('-prg',4005,'00_0100',{'rush':('ブラー0',0),'wake':('余韻煙',0)}),
 ('-prg',20,'00_0040',{'pierce':('粒子(大)',0),'sweep':('軌跡',0),'flow':('軌跡0',0),'glow':('エネルギーグロー',0)}),
 ('-mot',0,'00_0050',{'blur':('ブラー',0),'wave':('インパクト',0)}),
 ('-mot',10,'10_0000',{'vent':('方向余韻煙',2),'jet':('余韻煙',9),'kick':('余韻煙',17)}),
 ('-mot',500,'20_0000',{'grit':('砂/小',1),'sand':('滞留煙/小',5)}),
 ('',20,'00_0010',{'essence':('インパクト',0),'mist':('反転煙',0)}),
 ('',30,'00_0020',{'cloud':('中心ループ煙',0),'haze':('ループ煙',0)}),
 ('',40,'00_0030',{'pop':('インパクト',0),'fire':('インパクト火の粉',0)}),
 ('-prg',300,'00_0110',{'mote':('粒子(小)',0),'draw':('軌跡0',0)}),
 ('-prg',310,'00_0120',{'core':('core',0),'spin':('中心ループ煙0',0)}),
 ('',65,'00_0121',{'bokeh':('インパクトボケ',0),'scatter':('拡散小',0),'cinder':('インパクト火の粉',0),'burst':('インパクト',0),'glint':('余韻火花',0)}),
)

def astc(data,w,h,bx,by,srgb,out):
    buf=texture2ddecoder.decode_astc(data,w,h,bx,by)
    out.raw=Image.frombytes('RGBA',(w,h),buf,'raw','BGRA').tobytes()

def source():
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'hbg_mobile_repair/rise_audio_source_20261115'))
    from inspect_rise_fsm import parse_rsz
    files={k:BASE+'epvs'+k+'_0004_i-gla_00_0000.pfb.17' for k in ('','-mot','-prg')}
    blobs=read_dump(DUMP,[PLAYER,PARENT,*files.values()])
    rows={}
    for k,path in files.items():
        for parent,child in ((PLAYER,PARENT),(PARENT,path)):
            if child[:-3] not in blobs[parent].decode('utf-16le','ignore').lower():
                raise ValueError(child)
        raw=blobs[path]
        objects,_=parse_rsz(raw,raw.index(b'RSZ\0'))
        rows[k]={f['ID']:f for o in objects if 'ID' in (f:=o.get('fields',{}))}
    for k,i,code,_ in BANK:
        if rows[k][i]['v0']!=[EDIT+code+'.efx']:raise ValueError((k,i,code))
    for i in (1,11,12):
        if rows['-mot'][i]['v0']!=rows['-mot'][0 if i==1 else 10]['v0']:raise ValueError(i)
    scenes=load([EDIT+code+'.efx.2818730' for _,_,code,_ in BANK],geometry=False)
    masks={}
    for scene,(k,i,code,names) in zip(scenes,BANK,strict=True):
        layers=dict(scene.layers())
        for tag,(name,frame) in names.items():
            layer=layers[name]
            uv=layer['UVSequence']
            if uv['SequenceNo']!=[0,1] or not 0<=frame<uv['PatternNo'][1]:raise ValueError(tag)
            seq=scene.sequences[uv['UVSPath'].lower()+'.7']
            pat=seq.sequences[0].patterns[uv['PatternNo'][0]+frame]
            from sunbreak_fx import crop,unpack_effect_texture
            path=seq.textures[pat.texture_index].path.lower()+'.28'
            img=crop(unpack_effect_texture(scene.blobs[path],astc),pat)
            # GU tints these luminance/alpha masks at emission time.
            rgba=np.asarray(img.resize((256,256),Image.Resampling.LANCZOS),float)/255
            masks[tag]=rgba[:,:,3]*np.sqrt(rgba[:,:,1])
            if tag=='prism':masks['spectrum']=rgba[:,:,:3]
            if masks[tag].max()<.1:raise ValueError(tag)
            print('W13',code,name,tag,frame,path,img.size)
    colors={tag:bytes(rows[''][i]['Color']).hex() for tag,i in
            zip(('RED','ORANGE','WHITE','BLAST','MEND','PARA','VENOM'),(20,21,22,30,31,32,33),strict=True)}
    for label,k,i in [('SEAL','',10),('GOLD','-prg',9000)]:
        colors[label]=bytes(rows[k][i]['Color']).hex()
    return masks,colors
