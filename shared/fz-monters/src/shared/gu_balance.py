"""Grade by actual GU rarity. Preserve all original item IDs, quantities and access routes."""
from fractions import Fraction
import json

from build_support import ASSETS, int_keys
from gu_profiles import COUNTERPART, STARS, BODY, SHINY, TAIL, LOWER, BREAK, BASIC, PRIMARY

REFERENCE = json.loads((ASSETS/'balance/gu.json').read_bytes(), object_hook=int_keys)
NATIVE = REFERENCE['items']
RARE = {fz:NATIVE[gu]['rare'] for fz,gu in COUNTERPART.items()}
RATES = REFERENCE['rates']
MEDIANS = REFERENCE['sample']


def apportion(scores, amount=100):
    """Hamilton allocation, with a floor of one for every eligible material."""
    if not scores or len(scores)>amount or any(s<=0 for s in scores.values()):
        raise ValueError(('invalid probability pool',amount,scores))
    left=dict(scores)
    out={}
    while left:
        total=sum(left.values())
        shares={i:Fraction(v)*amount/total for i,v in left.items()}
        small=[i for i,v in shares.items() if v<1]
        if not small:
            break
        for i in small:
            out[i]=1
            amount-=1
            del left[i]
    if left:
        whole={i:int(v) for i,v in shares.items()}
        order=sorted(left,key=lambda i:(whole[i]-shares[i],i))
        for i in order[:amount-sum(whole.values())]:
            whole[i]+=1
        out.update(whole)
    return {i:out[i] for i in scores}


def benchmark(category,ref):
    key='/'.join(map(str,(category,*ref)))
    return (RATES[key],key)


def sample_key(sid,rare):
    key=f'{STARS[sid]}/{rare}'
    return key if MEDIANS.get(key,{}).get('n',0)>=5 else f'0/{rare}'


def basic_scores(sid,items):
    result={}
    for i in items:
        ref=BASIC[sid].get(i)
        if ref:
            result[i]=benchmark('base',ref)
        else:
            scope=sample_key(sid,RARE[i])
            # The mixed-tier REM is longer than a retail monster REM. Retain
            # earlier tiers and extra materials as half-sized secondary rolls.
            result[i]=(Fraction(MEDIANS[scope]['median'])/2,'median/'+scope)
    return result


def payout(sid,prior):
    refs=basic_scores(sid,prior)
    # A short reward list must not inflate a RARE 9 roll beyond its matched
    # native rate or median. Reallocate integer surplus to the other entries.
    scores={i:v for i,(v,k) in refs.items()}
    ceiling=int(MEDIANS[sample_key(sid,9)]['median'])
    fixed={}
    while scores:
        result=apportion(scores,100-sum(fixed.values()))
        over={i:min(ceiling,max(1,int(scores[i]))) for i,v in result.items()
              if RARE[i]==9 and v>min(ceiling,max(1,int(scores[i])))}
        if not over:
            fixed.update(result)
            break
        fixed.update(over)
        for i in over:
            del scores[i]
    return {i:fixed[i] for i in prior}


def profile(kind,index,prior):
    """Produce per-item reference scores plus fixed chances for PSB and BUI."""
    fixed=set()
    if kind=='bonus':
        key,refs='break',BREAK[index]
    elif index in BODY:
        key,refs='body',BODY[index]
    elif index in SHINY:
        key,refs='shiny',SHINY[index]
    elif index in TAIL:
        key,refs='tail',TAIL[index]
    elif index in LOWER:
        bank,slot,refs=LOWER[index]
        key=f'lower/{bank}/{slot}'
        fixed.update(set(prior)-refs.keys())
    elif index in (1349,1351,1353,1350,1352,1354):
        # Zenith 1–3 use the same items with different common-material
        # priorities. Only apply the G reference to the uncommon rolls.
        key='body' if index%2 else 'tail'
        target=BODY[1355] if index%2 else TAIL[1356]
        refs={i:v for i,v in target.items() if RARE[i] in (7,9)}
    else:
        raise ValueError(('unreviewed drop table',kind,index))
    if key in ('body','tail','shiny','break') and index not in range(1349,1355):
        if set(prior)!=refs.keys():
            raise ValueError(('wrong GU counterparts',index))
    if not refs.keys()<=prior.keys():
        raise ValueError(('unused item benchmark',index))
    rates={}
    for i,original in prior.items():
        rate=benchmark(key,refs[i]) if refs.get(i) else (original,'source')
        rates[i]=rate
        if i==PRIMARY.get(index) or RARE.get(i) in (7,9) or (key=="shiny" and i==6635):
            fixed.add(i)
    return rates,fixed


def rebalance(kind,index,rows):
    prior={x['id']:x['weight'] for x in rows}
    if len(prior)!=len(rows) or sum(prior.values())!=100:
        raise ValueError(('bad source roll',kind,index))
    rates,fixed=profile(kind,index,prior)
    if len(prior)==1:
        return prior
    chosen={i:rates[i][0] for i in prior if i in fixed}
    rest={i:v for i,(v,_) in rates.items() if i not in fixed}
    chosen.update(apportion(rest,100-sum(chosen.values())))
    return {i:chosen[i] for i in prior}
