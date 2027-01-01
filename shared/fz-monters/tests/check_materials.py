"""Validate the six hunts against the saved Frontier rows without needing a game install."""
from collections import Counter
from hashlib import sha256
import json
from struct import unpack_from
from verify_payloads import HUNTS, check
from build_support import RUNTIME, ASSETS, ROOT, int_keys
import frontier_quest as quest
import gu_balance as balance
import frontier_loot as compiled

def load(path):
    return json.loads(path.read_bytes(),object_hook=int_keys)

# GU species -> Frontier source, Zenith flag, all five ranks, last-rank tables
FORMS = {
    174:(74,False,[7,0,1,7,7],[982,None,983],[1175]),
    430:(78,False,[7,0,1,7,7],[1017,None,1018],[1220]),
    686:(82,False,[7,0,1,7,7],[1083,None,1084],[1303]),
    330:(140,False,[7,3,3,7,7],[1025,None,None],[1231,1233,1233,1232,1234]),
    586:(140,True,[0,0,1,2,3],[1355,1356,None],[1672,1673,1673,1674]),
    150:(150,False,[7,3,3,7,7],[1102,1103,None],[1327,1328]),
}
PARTS = {
    174:[(6,2,1),(7,1,0)],430:[(6,2,1),(7,1,0)],686:[(6,2,1),(7,1,0)],
    330:[(0,3,1),(4,2,2),(3,2,3),(5,2,4),(2,2,5)],
    586:[(0,2,1),(4,2,2),(3,2,3),(5,2,4)],
    150:[(0,2,1),(2,2,2)],
}

def check_materials(runtime=RUNTIME):
    materials=load(ASSETS/'frontier/materials.json')
    loot=load(ASSETS/'frontier/loot.json')
    check(materials['sha256']==loot['source_sha256']=='cdbb4e3d7028ee658060c1e2ac7d7a554e225d015e02a1e7822a163aa41e5597','source')
    check(sha256((ASSETS/'balance/gu.json').read_bytes()).hexdigest() ==
          '4ad29cbd3315eb36296257f20a4429f7733002d833fbd9a329232141f88e113d', 'GU reference revision')
    check(len(balance.REFERENCE['main_rewards'])==81 and balance.REFERENCE['unique_rem']==72,'G sample')
    check(balance.apportion({1:1,2:999,3:1})=={1:1,2:98,3:1},'minimum drop weight')
    check(balance.apportion({3:1,2:1,1:1})=={1:34,2:33,3:33},'stable tie breaker')
    rows=materials['rows']
    check(Counter(r['source']['rarity_index'] for r in rows)=={3:8,4:93},'FZ rarity indices')
    check(Counter(r['gu']['rarity']+1 for r in rows)=={4:14,5:1,6:22,7:9,8:34,9:21},'GU rarity classes')
    ids={r['source']['id']:r['gu']['id'] for r in rows}
    check(len(rows)==len(ids)==len(set(ids.values()))==101,'duplicate registrations')
    check([ids[i] for i in (11337,11336,11340,11345,11341,16438)]==list(range(23140,23146)),'legacy ids')
    check(set(ids.values())==set(range(23140,23172))|set(range(23200,23242))|set(range(23249,23276)),'claims')
    ids.update({187:276,236:364})
    items={r['gu']['id']:r for r in rows}
    for row in rows:
        src,gu=row['source'],row['gu']
        check(gu['rarity']+1==balance.NATIVE[balance.COUNTERPART[src['id']]]['rare'],('GU grade',src['id']))
        check(src['rarity_index']==bytes.fromhex(src['record_hex'])[2],('original rarity',src['id']))
        check(src['name']==gu['name']['chT'] and gu['name']['chS'] and gu['name']['eng'],gu['id'])
        check(all(gu[k]==src[k] for k in ('buy_price','sell_price','max_carry')),gu['id'])
        check(gu['description']['chS'] and 0<=gu['icon_color']<256 and 0<=gu['icon_type']<256,gu['id'])
    ports={r['port']:load(ROOT/'vendor/registry/ports'/r['port']/'port.json') for r in rows}
    for name,port in ports.items():
        check(port['items']==sorted(r['gu']['id'] for r in rows if r['port']==name),name)
        check(port['ranks']==list(range(5)) and port['species'] in FORMS,name)
    decoded=ROOT/'local/逍遥服/decoded'
    if (decoded/'target_loot.json').exists():
        original=load(decoded/'target_loot.json')
        check(loot==original,'The local decoded drops differ from the build snapshot')
    def unit(kind,num):
        t=loot[kind][num]
        weights=balance.rebalance(kind,num,t['entries'])
        table=[(weights[r['id']],r['quantity'],ids[r['id']]) for r in t['entries']]
        check(set(weights)=={r['id'] for r in t['entries']},('unchanged pool',kind,num))
        anchors={982:[56,20,5,2,17],983:[20,5,75],1018:[30,5,65],1084:[21,5,74],
                 1102:[27,44,25,2,2],1103:[25,75],1025:[31,56,11,2],1355:[33,44,6,10,5,2],
                 1356:[85,15],1327:[10,16,4,70],1328:[20,20,60],1672:[100],1673:[90,10],
                 1175:[36,30,24,10],1220:[36,30,24,10],1303:[36,30,24,10]}
        if num in anchors:check(list(weights.values())==anchors[num],('reviewed odds',kind,num))
        check(t['index']==num and sum(w for w,n,i in table)==100 and all(w>0 and 0<n<100 for w,n,i in table),num)
        return table
    stocked=set()
    earned=set()
    seen=set()
    for path in sorted(runtime.glob('*/content.json')):
        data=load(path)
        mod=path.parent.name
        base=path.parent/'romfs/nativeNX'
        current={r['id'] for r in data['items']}
        check(len(current)==len(data['items']) and not current&stocked,mod)
        stocked.update(current)
        for item in data['items']:
            row=items[item['id']]
            port=ports[row['port']]
            check(item==row['gu'] and port['species']==row['species'] and port.get('runtime_module',port['module'])==mod,item['id'])
        legal=current|{276,364}
        for actor,q in zip(data['monsters'],data['quests'],strict=True):
            sid=actor['id']
            check(sid not in seen,sid)
            seen.add(sid)
            source,zen,ranks,g_rank,bonuses=FORMS[sid]
            front,=(f for f in loot['monsters'] if (f['species'],f['zenith'])==(source,zen))
            qid=q['quest_id']
            tag=HUNTS[qid][6]
            check(sid==HUNTS[qid][0],qid)
            arc=(base/f'arc/enemy/{tag}.arc').read_bytes()
            table={(n,k):read() for n,k,_,__,read in quest.members(arc)}
            def one(kind):
                entry,=(v for (name,k),v in table.items() if k==kind)
                return entry
            psb={int(n.split('hagi_s')[1][0]):v for (n,k),v in table.items() if k==0x33a84e14}
            check(set(psb)==set(range(5)),sid)
            points={p['kind']:p for p in front['points']}
            if front['ground']:points['shiny']=front['ground'][0]
            for rank,bank in enumerate(ranks):
                raw=psb[rank]
                check(len(raw)==346 and unpack_from('<I',raw)[0]==0x14120103 and 0<raw[4]<=80,tag)
                used=set()
                for slot,(off,key) in enumerate([(5,'body'),(8,'tail'),(14,'shiny')]):
                    idx=points[key]['indices'][bank] if key in points else None
                    if rank==4:check(idx==g_rank[slot],(tag,key,idx))
                    if idx is None:
                        check(raw[off]==255,(tag,rank,key))
                        continue
                    pos=raw[off]
                    rows_read=[]
                    while True:
                        check(pos<raw[4] and pos not in used,(tag,rank,pos))
                        used.add(pos)
                        w,n,item=unpack_from('<BBH',raw,26+4*pos)
                        pos+=1
                        if (w,n,item)==(255,255,0):break
                        check(item in legal,(tag,rank,item))
                        rows_read.append((w,n,item))
                        if rank==4:earned.add(item)
                    check(rows_read==unit('carve',idx),(sid,rank,key))
                check(used==set(range(raw[4])) and raw[26+raw[4]*4:]==b'\xff\xff\0\0'*(80-raw[4]),tag)
            base_table=one(0x59d9c3da)
            check(base_table[:8]==bytes.fromhex('4454420001260215'),('DTB',sid))
            if front['ground']:
                old=(ASSETS/'hypnoc/romfs/nativeNX/arc/enemy'/f'{tag}.arc').read_bytes()
                dtb,=(read() for _,k,_,__,read in quest.members(old) if k==0x59d9c3da)
                check(len(dtb)==246 and not dtb[20] and base_table==dtb[:20]+bytes([1])+dtb[21:54]+bytes([1])+dtb[54:],
                      ('DTB one native shiny, variable data intact',sid))
                try:
                    compiled.bird_base(base_table)
                except ValueError:
                    pass
                else:
                    raise ValueError('double insertion of DTB shiny count')
            else:
                check(not base_table[20],('unexpected shiny quota',sid))
            dtp=one(0x1bbc291e)
            tails=sid in (586,150)
            parts=PARTS[sid]
            check(dtp[:4]==b'DTP\0' and (dtp[8],dtp[10],dtp[13])==(len(parts),1+tails,int(tails)),tag)
            pay=actor['controller']['rewards']
            check(len(pay)==len(bonuses),tag)
            for j,(part,count,slot) in enumerate(parts):
                check(unpack_from('4B',dtp,77+4*j)==(part,count,count,slot),tag)
                if not slot:continue
                b=front['parts'][slot]['indices'][ranks[-1]]
                check(b==bonuses[slot-1],(tag,slot,b))
                expected=unit('bonus',b)
                check(pay[slot-1]==dict(slot=slot,parts=1<<part,items=[list(x) for x in expected]),tag)
                check(all(i in legal for w,n,i in expected),tag)
                earned.update(i for w,n,i in expected)
            at=77+4*len(parts)
            for key in (['tail','body'] if tails else ['body']):
                p=points[key]
                cnt=1 if key=='tail' else 3 if source in (74,78,82) else 4
                check(unpack_from('<BB2xfBB',dtp,at)==(int(key=='tail'),cnt,p['radius'],0,p['joint'] or 255),tag)
                check(cnt==p['count'],sid)
                at+=12
            check(len(dtp)==at+24*tails,tag)
            check(bool(actor['controller'].get('detachable_tail'))==tails,tag)
            bdd=one(0x1ac7b52d)
            chunks=[unpack_from('<8H',bdd,i) for i in range(16,len(bdd)-44,44)]
            check(len(chunks)==unpack_from('<I',bdd,8)[0] and len(chunks)>0,tag)
            check(all(r[6] & 0xfffc == 1<<14 for r in chunks),tag)
            if not tails:check(all(r[6]==1<<14 for r in chunks),tag)
            if tails:
                joint,part=(17,5) if sid==150 else (21,2)
                slots={r['slot']:r['path'] for r in actor['resources']}
                tail=table[slots[1],0x58a15856]
                opt=table[slots[45],0x76820d81]
                check(tail.startswith(b'MOD\0') and len(tail)>30000 and slots[1].endswith('_tail'),tag)
                check(opt.startswith(b'LMT\0') and unpack_from('<HII',opt,6)==(2,0,16) and unpack_from('<I',opt,24)[0]>1,tag)
                tune=one(0x48e8ac29)
                check(tune[8]==3 and unpack_from('<H',tune,66+part*10)[0]==3500,tag)
                check({(r[0],r[4]) for r in chunks if r[6]&1}=={(joint,part),(joint+1,part)},tag)
                if sid==150:check([r[0] for r in chunks if r[6]&2]==[37,37],tag)
            raw=(base/f'loc/arc/quest/q{qid}.arc').read_bytes()
            ext,=(read() for n,k,_,__,read in quest.members(raw) if k==quest.EXT)
            check(ext[48]==4,tag)
            found=set()
            for n,k,_,__,read in quest.members(raw):
                if k!=0x5b3c302d:continue
                rem=read()
                rid=int(n.split('_')[-1])
                found.add(rid)
                check(len(rem)==184 and rem[9]<40,tag)
                if not rem[9]:
                    check(not any(rem[8:]),tag)
                    continue
                a=[unpack_from('<HBB',rem,24+4*j) for j in range(rem[9])]
                check(unpack_from('<I',rem,24+4*len(a))[0]==0xff000000,tag)
                if rid==530034:
                    check(all(0<i<=2990 and n>0 and w>0 for i,n,w in a),tag)
                    continue
                check(rid==700000+qid%100000 and rem[8]==1,tag)
                check(sum(w for i,n,w in a)==100 and all(i in current and w>0 and n==1 for i,n,w in a),tag)
                check(len({i for i,n,w in a})==len(a),tag)
                expect=balance.payout(sid,compiled.PREVIOUS_PAYOUTS[sid])
                check(a==[(ids[i],1,w) for i,w in expect.items()],('GU base odds',sid))
                check(all(i in balance.RARE and 1<=w<=100 and (balance.RARE[i]!=9 or w<=3)
                          for i,w in expect.items()),('rare reward cap',sid))
                earned.update(i for i,n,w in a)
            check(found=={530034,*(i*100000+qid%100000 for i in (7,8,9))},tag)
    check(seen==FORMS.keys() and stocked==items.keys() and earned>=stocked,('missing materials',stocked-earned))
    print('PASS: 101 GU rarity mappings, 72 native REM tables, 85 reference rates, 3 DTB shiny quotas')
    print('PASS: 101 unique obtainable items, 30 PSB banks, 14 break rewards, 2 independent tails, 24 REMs')

if __name__=='__main__':check_materials()
