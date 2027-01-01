"""Audit the published route weights independently of the Python build and the local client."""
from collections import Counter, defaultdict
import csv
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
# Sorted tuples from the previous six-hunt build, including its mixed-tier REMs.
PRIOR_SHA256 = 'bc872130d80905203b17116de3d0348fd1eea46b91bcb2acc65d635a451202b9'


def require(ok, problem):
    if not ok:
        raise ValueError(problem)


def read(name):
    return json.loads((ROOT/name).read_bytes())


def allocate(score, remaining):
    """Use integer divmod, in quarter points, instead of the build's fractional allocation."""
    values = {i:int(s*4) for i,s in score.items()}
    require(all(v>0 and v==score[i]*4 for i,v in values.items()),'invalid allocation score')
    result = {}
    while values:
        total = sum(values.values())
        shares = {i:divmod(remaining*v,total) for i,v in values.items()}
        below = [i for i,(n,_) in shares.items() if n==0]
        if not below:
            extra = remaining-sum(n for n,r in shares.values())
            favoured = set(sorted(values,key=lambda x:(-shares[x][1],x))[:extra])
            result.update({i:n+int(i in favoured) for i,(n,r) in shares.items()})
            return result
        for i in below:
            result[i] = 1
            del values[i]
            remaining -= 1
    require(remaining==0,'unallocated weights')
    return result


def main():
    gu = read('assets/balance/gu.json')
    items = {r['source']['id']:r for r in read('assets/frontier/materials.json')['rows']}
    native = read('assets/frontier/loot.json')
    with (ROOT/'docs/素材获取.csv').open(encoding='utf-8-sig',newline='') as f:
        rows = list(csv.DictReader(f))
    prior = sorted([int(r['任务号']),r['获取方式'],int(r['GU_ID']),int(r['FZ_ID']),int(r['数量']),
                    r['表类型'],int(r['表号']),int(r['调整前权重'])] for r in rows)
    digest = sha256(json.dumps(prior,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
    require(digest==PRIOR_SHA256,'previous IDs, sources, probabilities or amounts changed')
    pools = defaultdict(dict)
    counts = Counter()
    chg = Counter()
    for r in rows:
        key = (int(r['任务号']),r['获取方式'])
        fid = int(r['FZ_ID'])
        entry = items[fid]
        require(fid not in pools[key],('duplicate',key,fid))
        pools[key][fid] = r
        counts[r['表类型']] += 1
        rare = int(r['GU稀有度'])
        require(gu['items'][r['原版参照编号']]==dict(name=r['原版参照'],rare=rare) and
                entry['gu']['rarity']+1==rare and int(r['GU_ID'])==entry['gu']['id'],(fid,rare))
        require(entry['source']['name']==r['原名'] and entry['gu']['name']['chS']==r['素材'] and
                entry['source']['rarity_index']==int(r['原服稀有度索引']), (fid,'source'))
        rate,old = int(r['单次权重']),int(r['调整前权重'])
        require(1<=rate<=100 and rate-old==int(r['差值百分点']),key)
        chg[(rate>old)-(rate<old)] += 1
    require(len(rows)==183 and len(pools)==31 and len({q for q,_ in pools})==6,'group count')
    require(counts==dict(carve=43,bonus=41,REM=99) and chg=={1:83,0:15,-1:85},'route counts')
    require(set().union(*pools.values())==set(items) and len(items)==101,'unreachable material')
    def scope(star,grade):
        rank = f'{star}/{grade}'
        return rank if gu['sample'].get(rank,{}).get('n',0)>=5 else f'0/{grade}'
    for key,pool in pools.items():
        q,route = key
        base = route=='基本报酬'
        index, = {r['表号'] for r in pool.values()}
        bank, = {r['表类型'] for r in pool.values()}
        star, = {r['星级'] for r in pool.values()}
        if not base:
            origin = native[bank][index]['entries']
            require({r['id']:r['weight'] for r in origin}==
                    {i:int(r['调整前权重']) for i,r in pool.items()},(key,'raw Frontier pool'))
        else:
            require(bank=='REM' and int(index)==700000+q%100000,key)
        fixed,weights,caps = {},{},{}
        for i,r in pool.items():
            sample = r['样本键']
            value = Fraction(r['样本权重'])
            grade = int(r['GU稀有度'])
            if sample=='source':
                require(index=='1672' and len(pool)==1 and i==16438 and value==100,key)
                fixed[i] = 100
                continue
            if sample.startswith('median/'):
                ref = scope(star,grade)
                require(base and sample=='median/'+ref and value==gu['sample'][ref]['median'],(key,i))
                value /= 2
            else:
                cat = {'本体':'body','落物':'shiny','断尾':'tail','基本报酬':'base'}.get(route,'break')
                require(sample.startswith(cat+'/') and gu['rates'][sample]==value and
                        gu['items'][sample.rsplit('/',1)[1]]['rare']==grade,(key,i,sample))
            if not base and r['计算方式']=='沿用参照率':
                fixed[i] = int(value)
            else:
                require(base or grade not in (7,9),(key,'floating rare',i))
                weights[i] = value
                if base and grade==9:
                    caps[i] = max(1,int(min(value,gu['sample'][scope(star,9)]['median'])))
        while weights:
            result = allocate(weights,100-sum(fixed.values()))
            exceeded = {i for i,w in result.items() if w>caps.get(i,100)}
            if not exceeded:
                fixed.update(result)
                break
            for i in exceeded:
                fixed[i] = caps[i]
                del weights[i]
        require(fixed=={i:int(r['单次权重']) for i,r in pool.items()},(key,'recomputed weights'))
        require(sum(fixed.values())==sum(int(r['调整前权重']) for r in pool.values())==100,key)
    print('PASS: independently recomputed 183 weights in 31 pools, 83 raised, 85 lowered, 15 unchanged')
    print('PASS: prior six-hunt digest, all 101 IDs, unchanged routes and quantities, raw drops and rare caps')


if __name__=='__main__':
    main()
