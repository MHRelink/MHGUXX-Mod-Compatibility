"""Sunbreak 16.0.1 Dual Blades. Resolve the material event separately from sprites."""
import struct
from sunbreak_fx import DUMP, read_dump
from file_handlers.clip.clip_file import ClipFile
import source

def extract(scenes):
    aura=list(scenes[1].layers())
    name,node=aura[1]
    event=node['PtBehavior']
    attrs={item['behaviorProperty']:item['variable'] for item in event['properties']}
    mask=int.from_bytes(bytes(attrs['_partsEnable']['data']),'little')
    path=bytes(attrs['_materialChangeClip']['data']).decode('utf-16-le').rstrip('\0')+'.43'
    if (name!='rim_light_red' or event['behaviorString']!='snow.MeshMaterialEffectEvent' or
            mask!=0x1ff or attrs['_loopClip']['value']!=1 or node['Spawn']['EmitterDelayFrame']!=[0,0] or
            node['Life']['Flags']!=1 or path!='vfx/clip/clip_pl/clip_0004_pl_01_0004.clip.43'):
        raise ValueError('unrecognised 150:110 material event')
    clip=ClipFile()
    clip.read(read_dump(DUMP,[path])[path])
    doc=clip.parsed
    if ([n.name for n in doc.nodes]!=['player','PlayerMaterialParts'] or
            [p.name for p in doc.properties]!=['_RimEmissive','_Blur','_Intensity','_Blend','_Color',*'xyzw']):
        raise ValueError('unexpected material targets')
    tracks={}
    for p in doc.properties:
        if not p.keys:continue
        if [k.interpolation_type for k in p.keys]!=[2]*(len(p.keys)-1)+[1] or any(k.interpolation_ref for k in p.keys):
            raise ValueError('nonlinear rim track')
        tracks[p.name]=[(k.frame,struct.unpack('<d',struct.pack('<II',k.raw0,k.raw1))[0]) for k in p.keys]
    frames=[t for t,_ in tracks['_Blend']]
    if (len(frames)!=3 or frames[0]!=0 or not 0<frames[1]<frames[2] or frames[2]!=doc.header.total_frame or
            any([t for t,_ in tracks[k]]!=(frames if k.startswith('_') else [0,frames[-1]]) for k in tracks) or
            any(len({v for _,v in a})!=1 for k,a in tracks.items() if k!='_Blend') or tracks['w'][0][1]!=1):
        raise ValueError('unsupported rim curve')
    arms=[d for n,d in list(scenes[10].layers())[1:]]
    if ([o['ParentOptions']['BoneName'] for o in arms]!=['L_Arm_03','R_Arm_03'] or
        any(not o['ParentOptions']['ParticleUseLocal'] or any(o['Transform3D']['LocalPosition']) or
            o['Spawn']['IntervalFrame']!=[10,40] or o['Spawn']['MaxParticles']!=2 or
            o['Life']['KeepFrame']!=[0,10] or o['Life']['VanishFrame']!=[30,30] for o in arms)):
        raise ValueError('unrecognised 150:120 sockets')
    orbit=[]
    for i in (4,5):
        d=aura[i][1]
        a=d['AngularVelocity3D']
        orbit.append((a['Radius'][0],*a['AddRadius'],a['AddRadiusCoef'],
                      *[a['RotationAxis'+c][1] for c in 'XYZ'],*a['AddRotationAxisY'],a['AddRotationCoef']))
    if 'TypeRibbonFollow' not in aura[5][1] or aura[5][1]['Spawn']['EmitterDelayFrame']!=[30,30]:
        raise ValueError('unrecognised 150:110 follow trail')
    return mask,path,tracks,orbit

def emit(run,scenes,out,fmt):
    mask,path,tracks,orbit=extract(scenes)
    source.s.table(run/'db_rim.csv','provider effect mask loop file channel frame value',
                   [(150,110,hex(mask),1,path,k,t,v) for k,a in tracks.items() for t,v in a])
    print('enum { DB_RIM_PARTS=%#x };'%mask,file=out)
    print('static const ReVec db_rim_rgb='+fmt([tracks[c][0][1] for c in 'xyz'])+';',file=out)
    for name in ('Blur','Intensity'):
        print('static const float db_rim_'+name.lower()+'='+fmt(tracks['_'+name][0][1])+';',file=out)
    print('static const float db_rim_curve[3][2]='+fmt(tracks['_Blend'])+';',file=out)
    print('static const float db_orbit[2][10]='+fmt(orbit)+';',file=out)
