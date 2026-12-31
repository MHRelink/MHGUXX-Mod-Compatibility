"""W13's 9150 natural recharge and 9110 Switch Skill Swap evade.
Build only the two referenced local effects. Their textures and geometry
live in the same native library as their keys, never in a shared ARC."""
import sys
from ig_source import HERE,checked
from re_efx.assets import prepare,load

FILES={f'ig_{k}.efx.2818730':f'vfx/editor/efd_cm/efd_0004_cm_{k}.efx.2818730'
       for k in ('00_9150','00_9110')}

def generate(root):
    root=checked(root)
    out=root/'wrist'
    header=root/'ig_wrist_assets.h'
    if out.resolve()!=out or header.resolve()!=header or header.exists():
        raise ValueError('A private unbuilt wrist output is required')
    if out.exists():
        entries=[out/n for n in (*FILES,'textures.rxa')]
        if not all(p.is_file() and p.resolve()==p for p in entries):
            raise ValueError('Incomplete W13 wrist input')
        scenes=load(list(FILES.values()))
    else:
        scenes=prepare(out,FILES)
    # SA already validates this exact pair of shared player emitters and
    # the 3x3 scale curve. Use its checks unchanged in our private output.
    sys.path.insert(0,str(HERE.parent/'rise_switch_axe/runtime'))
    from prepare_efx import recall_keys
    if (out/'sa_return.h').exists():raise ValueError('Unfinished W13 wrist extraction')
    recall_keys(out,*scenes)
    keys=(out/'sa_return.h').read_text(encoding='ascii').replace('sa_','ig_').replace('SA_','IG_')
    data=[(out/k).read_bytes() for k in (*FILES,'textures.rxa')]
    if not (all(0<len(b)<=32768 for b in data[:2]) and 0<len(data[2])<=1048576):
        raise ValueError('W13 wrist geometry, textures or effects changed')
    with header.open('x',encoding='ascii') as f:
        print(keys,file=f)
        # The evade needs just its bag keys and the shared ribbon texture.
        for name,b in (('arrival',data[0]),('atlas',data[2])):
            print(f'static const unsigned char ig_blob_{name}[{len(b)}]=',file=f)
            for i in range(0,len(b),128):
                print('"'+''.join('\\x%02x'%x for x in b[i:i+128])+'"',file=f)
            print(';',file=f)
    print('W13 return, evade and mesh atlas bytes',*[len(b) for b in data])

if __name__=='__main__':generate(sys.argv[1])
