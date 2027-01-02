#!/usr/bin/env python3
from pathlib import Path
import frontier, upgrade
import csv, json, struct
MOD='frontier-five'
SLOTS=('helm','body','arm','wst','leg')
NAMES=[('头盔','铠甲','腕甲','腰甲','护腿'),('战帽','轻甲','手甲','护腰','胫甲')]
RECIPE=(
    ((16423,3),(16438,1),(16425,1),(16427,1)),
    ((16423,3),(16424,4),(16431,2),(16428,1)),
    ((16423,2),(16433,2),(16424,3),(16426,1)),
    ((16423,3),(16429,1),(16424,4),(16426,1)),
    ((16423,2),(16424,4),(16425,2),(16433,1)),
)
def table(p):
    with p.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def gmd(p):
    raw=p.read_bytes()
    assert raw[:4]==b'GMD\0'
    return raw[41+struct.unpack_from('<I',raw,36)[0]:].decode('utf-8').split('\0')[::2]
def writejson(path,data):
    path.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
def generate(fz,nx,output):
    output.mkdir(parents=True,exist_ok=True)
    provenance=frontier.load(fz)
    zx=[r for r in table(fz/'assets/frontier/素材编号对照.csv') if r['来源']=='辿异种司银龙']
    items={int(r['FZ_ID']):int(r['GU_ID']) for r in zx}
    names={int(r['GU_ID']):r['简中'] for r in zx}
    loot={int(r['GU_ID']) for r in table(fz/'docs/素材获取.csv') if r['任务号']=='11914002' and int(r['GU_ID'])>0}
    materials,provenance['zx_upgrade']=frontier.zx_costs(fz,provenance['models'],items,names,loot)
    growth,provenance['gu']=upgrade.progression(nx,gmd,materials,names)
    trees=gmd(nx/'chS/table/skillTypeData_chS.gmd')
    effects=gmd(nx/'chS/table/skillData_chS.gmd')
    skt=(nx/'table/skillTypeData.skt').read_bytes()
    skd=(nx/'table/skillData.skd').read_bytes()
    abilities=[]
    for name,points,active in [('会心强化',10,'超会心'),('斗魂',15,'挑战者+2'),('连击',10,'连击的心得')]:
        key=trees.index(name)
        index=struct.unpack_from('<H',skt,8+19*key+11+2*((points-10)//5))[0]
        assert effects[index]==active and struct.unpack_from('<I',skd,8+18*index)[0]==index
        abilities.append([key,points//5])
    rows=[]
    for kind in range(2):
        fid=2247+kind
        for part,slot in enumerate(SLOTS):
            arc={g2:f'arc\\player\\com\\hzx\\{g}\\{fid}\\{slot}' for g,g2 in [('m','male'),('f','female')]}
            model={g2:f'player\\mod\\hzx\\{g}\\{g}_{slot}{fid}' for g,g2 in [('m','male'),('f','female')]}
            row=dict(id=1586+kind,part=part,sort_id=1586+kind,archive=arc,model=model,
                     **growth[kind],blade_wearable=kind==0,gunner_wearable=kind==1,
                     resistances=[3,2,4,0,5],slots=3,skills=abilities,
                     name='辿异司银龙ZX'+NAMES[kind][part],
                     details='辿异种司银龙的防具。满级防御300。\n集齐五件发动剑神+3、幕无强化。')
            if kind==0:
                mats=[[items[i],n] for i,n in RECIPE[part]]
                assert all(i in loot for i,n in mats)
                row['forge_recipe']=dict(no=[1586,1587,0,0],materials=mats,keys=[2,0,0,0])
            rows.append(row)
    writejson(output/'armor.json',dict(armor=rows))
    return provenance


def emit_tables(work, source):
    """Two compatible catalogs. Both keep the existing series and level IDs."""
    import copy
    full = json.loads((work/'armor.json').read_bytes())
    gear_only = copy.deepcopy(full)
    for row in gear_only['armor']:
        row.pop('forge_recipe', None)
        for level in row['levels']:
            level.pop('upgrade_recipe', None)
    writejson(work/'armor-owned.json', gear_only)
    assert not any(b in (work/'armor-owned.json').read_bytes() for b in (b'forge_recipe',b'upgrade_recipe',b'materials'))
    lines = ['/* Generated from the local GU and Frontier tables. */',
             f'#define ZX_BIAS {source["gu"]["offset"]}u',
             'static const unsigned char points[2] = {'+','.join(str(v//5) for v in source['thresholds'])+'};',
             'static const int affinity[3] = {'+','.join(map(str,source['affinity']))+'};',
             'static const float critical[3] = {'+','.join(f'{n:.2f}f' for n in source['crit'])+'};',
             'static const Timing timings[18] = {']
    for w in source['weapons']:
        lines.append('    [%d] = {{%d,%d,%d}, %d},' % (w['kind'], *w['hits'], w['timeout'] * 60))
    lines.append('};')
    for name, bundle in (('zx_full',full),('zx_owned',gear_only)):
        text = json.dumps(bundle,ensure_ascii=False,separators=(',',':'))
        assert text.startswith('{"armor":') and len(text.encode('utf-8')) < 65536
        lines.append('static const char '+name+'[] = '+json.dumps(','+text[1:],ensure_ascii=False)+';')
    (work/'zx_tables.h').write_text('\n'.join(lines)+'\n',encoding='utf8')
