#!/usr/bin/env python3
"""Read reference rates from the user's unpacked GU data. Never writes into the game."""
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
from statistics import median
from struct import iter_unpack, unpack_from
import argparse
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'src/shared'))
import frontier_quest as arc
from gu_profiles import COUNTERPART, BODY, TAIL, SHINY, BREAK, BASIC, LOWER

DEFAULT = ROOT/'assets/balance/gu.json'


def need(condition, label):
    if not condition:
        raise ValueError(label)


def item_rows(itm, gmd):
    signature, count = unpack_from('<II', itm)
    need(signature == 0x41aa6666 and count==2991 and len(itm)==8+44*count,'itemData.itm')
    entries, labels, length, name_size = unpack_from('<4I',gmd,24)
    start=41+name_size
    need(gmd[:4]==b'GMD\0' and gmd[40:start]==b'itemData\0' and labels==0
         and entries==2*count and len(gmd)==start+length, 'itemData_chS.gmd')
    strings=gmd[start:].decode('utf-8').split('\0')
    need(len(strings)==2*count+1 and strings[-1]=='','itemData text pairs')
    items={}
    for i in range(count):
        pos=8+44*i
        need(unpack_from('<I',itm,pos)[0]==i and 0<=itm[pos+5]<=8,('itemData row',i))
        items[i]={'name':strings[2*i], 'rare':itm[pos+5]+1}
    need([(items[i]['name'],items[i]['rare']) for i in (9,276,457,1202,1203,1204,1215)] ==
         [('回复药',1),('眠草',1),('睡眠袋',4),('火龙的鳞',4),('火龙的上等鳞',6),('火龙的厚鳞',8),('火龙的天鳞',9)],
         'GU rarity anchors')
    return items


def combine(rows):
    # Multiple quantities of a native item count towards one probability of
    # receiving this item. Never multiply percent by number of units.
    odds=Counter()
    for w,qty,i in rows:
        need(1<=i<=2990 and 1<=qty<=99 and 1<=w<=100,('reward',w,qty,i))
        odds[i]+=w
    need(sum(odds.values())==100, ('weight sum', odds))
    return dict(odds)


def psb(t, slot):
    need(len(t)==346 and unpack_from('<I',t)[0]==0x14120103 and 0<t[4]<=80,'hagi')
    index=t[slot]
    rows=[]
    for j in range(index,t[4]):
        w,qty,i=unpack_from('<BBH',t,26+4*j)
        if w==255:
            return combine(rows)
        rows.append((w,qty,i))
    raise ValueError(f'Missing HAGI slot {slot}')


def bui(t):
    signature, count=unpack_from('<II',t)
    need(signature==0x40000000 and len(t)==8+462*count,'bui_s4')
    for pos in range(8,len(t),462):
        em=unpack_from('<H',t,pos)[0]
        at=pos+38
        for code,size in iter_unpack('<BB',t[pos+2:pos+38]):
            if not code:
                need(not size,('bui empty',em))
                continue
            end=at+size*4
            need(end+4<=pos+462 and t[end:end+4]==b'\xff\0\0\0',('bui end',em,code))
            if code>=20:
                yield (em,code),combine(iter_unpack('<BBH',t[at:end]))
            at=end+4


def main_rewards(nx, items):
    # Standard G★1–4 monster basic REMs. Deduplicate shared reward tables
    # per star. Skip supply, subquest, special and multi-purpose payout IDs.
    sets={}
    task_ids={}
    for f in sorted((nx/'loc/arc/quest').glob('q0011[1-4][0-9][0-9].arc')):
        ext=None
        tables={}
        for name,kind,_,__,read in arc.members(f.read_bytes()):
            if kind==arc.EXT:
                ext=read()
            if kind!=0x5b3c302d:
                continue
            num=int(name.rsplit('_',1)[1])
            if not 130000<=num<140000:
                continue
            t=read()
            if t[8]!=1:
                continue
            need(len(t)==184 and 0<t[9]<40 and t[24+t[9]*4:28+t[9]*4]==b'\0\0\0\xff',num)
            tables[num]=combine((w,q,i) for i,q,w in iter_unpack('<HBB',t[24:24+4*t[9]]))
        if ext is None or not 11<=ext[18]<=14 or ext[48]!=4:
            continue
        star=ext[18]-10
        for num,odds in tables.items():
            need(sets.setdefault((star,num),odds)==odds,('REM collision',num))
            task_ids.setdefault((star,num),int(f.stem[1:]))
    stats=defaultdict(list)
    checks={}
    direct={}
    for (star,num),odds in sorted(sets.items()):
        need(direct.setdefault(num,odds)==odds,('cross-rank REM collision',num))
        checks[f'{star}/{num}']=[task_ids[(star,num)],sha256(json.dumps(odds,sort_keys=True).encode()).hexdigest()]
        for item,weight in odds.items():
            stats[(star,items[item]['rare'])].append(weight)
    for odds in direct.values():
        for item,weight in odds.items():
            stats[(0,items[item]['rare'])].append(weight)
    need(set(s for s,n in sets)=={1,2,3,4} and len(direct)>=60,'GU G-rank sample')
    summary={f'{s}/{r}':{'n':len(v),'min':min(v),'median':median(v),'max':max(v)}
             for (s,r),v in sorted(stats.items())}
    return direct,summary,checks


def reference(game):
    nx=next((d for d in (game/'romfs/nativeNX',game/'nativeNX',game)
             if (d/'table/itemData.itm').is_file()),None)
    need(nx is not None,'Pass the directory containing romfs/nativeNX/table/itemData.itm')
    files={}
    def load(rel):
        data=(nx/rel).read_bytes()
        files[rel]=sha256(data).hexdigest()
        return data
    items=item_rows(load('table/itemData.itm'),load('chS/table/itemData_chS.gmd'))
    rem,summary,sample=main_rewards(nx,items)
    archive=load('loc/arc/result.arc')
    hagi={}
    broken={}
    for name,k,_,__,read in arc.members(archive):
        if k==0x33a84e14 and name[-11:-9] in ('s1','s2','s4') and name[-9:-6]=='_em' and name.endswith('_00'):
            hagi[int(name[-10]),int(name[-6:-3])]=read()
        if k==0xab54515 and name.endswith('bui_s4'):
            broken=dict(bui(read()))
    selected=set(COUNTERPART.values())
    observed={}
    for category,rules in [('body',BODY),('tail',TAIL),('shiny',SHINY),('break',BREAK),('base',BASIC)]:
        for refs in rules.values():
            for fz,ref in refs.items():
                if ref is None:
                    continue
                index=ref[-1]
                need(items[index]['rare']==items[COUNTERPART[fz]]['rare'],('tier mismatch',category,fz,ref))
                if category=='base':
                    odds=rem[ref[0]]
                elif category=='break':
                    odds=broken[ref[:2]]
                else:
                    odds=psb(hagi[4,ref[0]],{'body':5,'tail':8,'shiny':14}[category])
                key='/'.join(map(str,(category,*ref)))
                need(index in odds,('missing benchmark',key))
                observed[key]=odds[index]
                selected.add(index)
    for bank,slot,rows in LOWER.values():
        for fz,(em,index) in rows.items():
            need(items[index]['rare']==items[COUNTERPART[fz]]['rare'],('tier mismatch',bank,fz,index))
            observed[f'lower/{bank}/{slot}/{em}/{index}']=psb(hagi[bank,em],slot)[index]
            selected.add(index)
    enemies={r[0] for profiles in (BODY,TAIL,SHINY) for rows in profiles.values() for r in rows.values()}
    for em in enemies:
        path=f'arc/enemy/em{em:03}_00.arc'
        row,=(read() for name,k,_,__,read in arc.members(load(path))
              if k==0x33a84e14 and 'hagi_s4_' in name and name.endswith(f'em{em:03}_00'))
        need(row==hagi[4,em],('different in result.arc and EM',em))
    return {'schema':1,'inputs':files,'native_count':len(items),'items':{i:items[i] for i in sorted(selected)},
            'main_rewards':sample,'unique_rem':len(rem),'sample':summary,'rates':observed}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--game',type=Path,required=True,help='Unpacked GU data, romfs or nativeNX directory')
    ap.add_argument('--out',type=Path,default=DEFAULT)
    ap.add_argument('--check',action='store_true')
    args=ap.parse_args()
    data=reference(args.game)
    block=(json.dumps(data,ensure_ascii=False,indent=2,sort_keys=True)+'\n').encode()
    if args.check:
        need(args.out.read_bytes()==block,'The reference differs from the provided GU game')
    else:
        args.out.parent.mkdir(parents=True,exist_ok=True)
        args.out.write_bytes(block)
    print('PASS: 2991 item slots,',data['unique_rem'],'unique standard G REMs,',
          len(data['main_rewards']),'star/REM pairs,',len(data['rates']),'native rates, 101 counterparts')


if __name__=='__main__':main()
