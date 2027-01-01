#!/usr/bin/env python3
"""Read the effective G-rank drops and quest rewards back from the built GU files."""
import argparse
from base64 import b64encode
from collections import Counter, defaultdict
import csv
import io
import json
from pathlib import Path
from struct import unpack_from
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from verify_payloads import HUNTS, check, quest
from build_support import RUNTIME
import frontier_loot as source
import gu_balance as balance

PARTS = {
    174: {6:'嘴'}, 430: {6:'嘴'}, 686: {6:'嘴'},
    330: {0:'头角', 4:'前肢（4）', 3:'前肢（3）', 5:'翼', 2:'尾部'},
    586: {0:'头部', 4:'前肢（4）', 3:'前肢（3）', 5:'翼'},
    150: {0:'角', 2:'翼'},
}
ORDER = (11914001,11974001,11974002,11974003,11914002,11915001)


def collect(runtime):
    by_quest = {}
    for path in sorted(runtime.glob('*/content.json')):
        obj = json.loads(path.read_bytes())
        actors = {a['id']:a for a in obj['monsters']}
        for q in obj['quests']:
            key = q['quest_id']
            check(key not in by_quest, key)
            by_quest[key] = (actors[q['required_species']], path.parent / 'romfs/nativeNX')
    check(set(by_quest) == set(ORDER), 'six hunts needed')
    names = {r['gu']['id']: r for r in source.SOURCE['rows']}
    rows = []
    for q in ORDER:
        sid, stars, *_, tag, title = HUNTS[q]
        group = source.GROUPS[sid]
        monster = group['name']
        actor, base = by_quest[q]
        check(actor['id'] == sid, q)
        runtime_rare={r['id']:r['rarity']+1 for r in json.loads((base.parents[1]/'content.json').read_bytes())['items']}
        def emit(label, origin, index, records):
            check(sum(r[0] for r in records) == 100, (q,label))
            if origin in ('carve','bonus'):
                check(records==source.lookup(sid,index,origin),(q,label,'weight mismatch'))
                prior={r['id']:r['weight'] for r in source.LOOT[origin][index]['entries']}
                samples,fixed=balance.profile(origin,index,prior)
            else:
                prior=source.PREVIOUS_PAYOUTS[sid]
                samples=balance.basic_scores(sid,prior)
                fixed=set()
            check(len(records)==len(prior),(q,label,'item count'))
            for weight,n,item in records:
                r=names[item]
                fz=r['source']['id']
                native=balance.COUNTERPART[fz]
                ref=balance.NATIVE[native]
                check(runtime_rare[item]==ref['rare'],(item,'rarity mismatch'))
                score,key=samples[fz]
                if key.startswith('median/'):
                    code=key.split('/',1)[1]
                    sample=balance.MEDIANS[code]
                    text=('全 G 级' if code.startswith('0/') else 'G★'+code[0])+' 同稀有度中位数'
                    value=sample['median']
                    use='补充素材按中位数的一半配重'
                elif key=='source':
                    text='唯一破坏报酬'
                    value=prior[fz]
                    use='必得'
                else:
                    parts=key.split('/')
                    item_id=int(parts[-1])
                    name=balance.NATIVE[item_id]['name']
                    check(balance.NATIVE[item_id]['rare']==ref['rare'],(fz,key))
                    bank={'shiny':'落物','body':'本体','tail':'断尾','break':'破坏','base':'基本报酬'}[parts[0]]
                    group='REM '+parts[1] if origin=='REM' else 'em'+parts[1].zfill(3)
                    if parts[0]=='break':group+=' 条件 '+parts[2]
                    text=f'{group} {bank} · {name}'
                    value=score
                    use='沿用参照率' if fz in fixed else '按比例分配'
                if origin=='REM' and ref['rare']==9:
                    use+='，受 RARE 9 上限约束'
                rows.append(dict(星级=stars,任务号=q,任务=title,目标=monster,GU_ID=item,
                            FZ_ID=fz,素材=r['gu']['name']['chS'],原名=r['source']['name'],
                            获取方式=label,单次权重=weight,数量=n,数据来源='GU 参照配重',
                            表类型=origin,表号=index,GU稀有度=runtime_rare[item],原服稀有度索引=r['source']['rarity_index'],
                            原版参照编号=native,原版参照=ref['name'],调整前权重=prior[fz],差值百分点=weight-prior[fz],
                            调整前来源='原整合包' if origin=='REM' else '逍遥服',原版权重样本=text,
                            样本权重=f'{value:g}',计算方式=use,样本键=key))
        arc = (base / f'arc/enemy/{tag}.arc').read_bytes()
        psb, = (read() for name,kind,_,__,read in quest.members(arc)
                if kind==0x33a84e14 and 'hagi_s4_' in name)
        points = source.harvest(sid,4)
        for offset,kind,where in ((5,'body','本体'),(8,'tail','断尾'),(14,'shiny','落物')):
            index = psb[offset]
            if index == 255:
                check(kind not in points,(q,kind))
                continue
            records = []
            for j in range(index,psb[4]):
                w,n,i = unpack_from('<BBH',psb,26+4*j)
                if w == 255:
                    check((n,i)==(255,0),q)
                    break
                records.append([w,n,i])
            else:
                raise ValueError(f'No terminator in {q} {kind}')
            emit(where, 'carve', points[kind], records)
        for bonus in actor['controller']['rewards']:
            bit = bonus['parts']
            check(bit.bit_count()==1,(q,bit))
            part = PARTS[sid][bit.bit_length()-1]
            index = group['parts'][bonus['slot']]['indices'][source.SLOTS[sid][4]]
            emit('破坏'+part,'bonus',index,bonus['items'])
        arc = (base/f'loc/arc/quest/q{q}.arc').read_bytes()
        number = 700000 + q%100000
        rem, = (read() for name,kind,_,__,read in quest.members(arc)
                if kind==0x5b3c302d and name.endswith('_'+str(number)))
        check(rem[8]==1 and 1<=rem[9]<40,q)
        records = []
        for i in range(rem[9]):
            item,n,w = unpack_from('<HBB',rem,24+4*i)
            records.append([w,n,item])
        check(records==[[w,1,source.GU[fz]] for fz,w in source.PAYOUTS[sid].items()],(q,'REM'))
        emit('基本报酬','REM',number,records)
    check({r['GU_ID'] for r in rows} == names.keys() and len(names)==101,'incomplete guide')
    return rows


def browser(rows):
    """Embed just the six hunts and their existing portraits, independent of the local client."""
    portrait = {q:b64encode((ROOT/'assets/icons'/f'{HUNTS[q][6]}.png').read_bytes()).decode('ascii')
                for q in ORDER}
    checks = {q:sum(1 for r in rows if r['任务号']==q and r['获取方式']=='本体') for q in ORDER}
    check(all(checks.values()),'empty body table')
    counts = {q:next(p['count'] for p in source.GROUPS[HUNTS[q][0]]['points'] if p['kind']=='body')
              for q in ORDER}
    check(all(n==(3 if q//1000==11974 else 4) for q,n in counts.items()),'body carve count')
    payload = json.dumps(dict(rows=rows,portrait=portrait,counts=counts),ensure_ascii=False,
                         separators=(',',':')).replace('<',r'\u003c')
    template = (ROOT/'tools/drop_guide.html').read_text(encoding='utf8')
    check(template.count('@@HUNTS@@')==1,'drop browser template')
    return template.replace('@@HUNTS@@',payload).encode()


def render(rows):
    bio = io.StringIO(newline='')
    writer = csv.DictWriter(bio, fieldnames=rows[0].keys())
    writer.writeheader()
    writer.writerows(sorted(rows,key=lambda r:(r['GU_ID'],r['任务号'])))
    lines = [
        '# 六只怪物的素材获取方式','',
        '共 101 种素材。打开[掉落查询页](掉落查询.html)，可以按怪物、稀有度和获取途径查找并估算多次抽取的入手率。也可直接在本页搜索或在 [CSV 明细](素材获取.csv) 中筛选。共享素材会列在多个任务下。','',
        '百分比是每次抽取该表时的权重。每项均为 1 个。一次任务有多次抽取机会，整场狩猎的入手率会随剥取次数和部位破坏情况变化。','',
        '素材池来自逍遥服。显示稀有度、剥取、落物、破坏和基本报酬的权重参照 GU 原版同类素材，详见[配重方法和原版样本](稀有度与权重.md)。[CSV 明细](素材获取.csv)中保留调整前的权重与来源。','',
        '- 三种眠鸟本体各可剥取 3 次，三只古龙各 4 次。三种眠鸟破嘴后各有一次普通落物。断尾每条可剥取 1 次。',
        '- 普通司银龙的尾部走破坏报酬。两种司银龙的两个前肢分别抽取同一张表，表中数字是 GU 部位编号。凍王龍破角有 70% 权重抽到苍锐角，断尾有 75% 权重抽到韧尾。',
        '- 基本报酬是本工程为这六条任务配置的 GU 报酬，包含低等级和 HC 素材。原服的捕获表、特殊落物和装备生产配方只供查阅。','',
        '[编号与旧版名称](../assets/frontier/素材编号对照.csv) · [安装和接取任务](安装与切换.md) · [导出工具](../tools/item_export/README.md)','']
    check(all(r['数量']==1 for r in rows),'guide quantity assumption changed')
    for q in ORDER:
        picks = [r for r in rows if r['任务号']==q]
        h = picks[0]
        lines.extend([f"## G★{h['星级']} {h['任务']} · {h['目标']} · {q}",'',
                     '| GU 编号 | FZ 编号 | 素材 | GU 稀有度 | 剥取、落物或部位报酬 | 基本报酬 |',
                     '|---:|---:|---|---:|---|---:|'])
        by_item = defaultdict(list)
        for r in picks:
            by_item[r['GU_ID']].append(r)
        for item,entries in sorted(by_item.items()):
            e = entries[0]
            where = '、'.join(f"{r['获取方式']} {r['单次权重']}%" for r in entries if r['表类型']!='REM') or '—'
            base = next((f"{r['单次权重']}%" for r in entries if r['表类型']=='REM'),'—')
            lines.append(f"| {item} | {e['FZ_ID']} | {e['素材']} | {e['GU稀有度']} | {where} | {base} |")
        lines.append('')
    return {'稀有度与权重.md':balance_note(rows),'素材获取.md':'\n'.join(lines).encode(),
            '素材获取.csv':bio.getvalue().encode('utf-8-sig'),'掉落查询.html':browser(rows)}


def balance_note(rows):
    data=balance.REFERENCE
    pairs=Counter(r['GU稀有度'] for r in {r['GU_ID']:r for r in rows}.values())
    rates=defaultdict(list)
    for r in rows:
        rates[r['任务号'],r['获取方式']].append(r)
    for k,roll in rates.items():
        check(sum(r['单次权重'] for r in roll)==sum(r['调整前权重'] for r in roll)==100,k)
    lines=[
        '# GU 素材稀有度与掉落权重','',
        '六条任务的 '+str(len(rates))+' 组抽取表共 '+str(len(rows))+' 行。调整前后各组总和均为 100%。每行仍给 1 个，保留全部 101 个物品编号及原有获取途径。','',
        '[离线掉落查询](掉落查询.html) · [按怪物查看](素材获取.md) · [逐项比较调整前后](素材获取.csv) · [物品与原版参照](../assets/frontier/素材编号对照.csv) · [原版样本摘要](../assets/balance/gu.json)','',
        '对照调整前的同一条记录，'+str(sum(r['差值百分点']>0 for r in rows))+' 条上调、'+str(sum(r['差值百分点']<0 for r in rows))+' 条下调、'+str(sum(r['差值百分点']==0 for r in rows))+' 条不变。查询页可按怪物、稀有度或途径筛选，并分别设置各途径的抽取次数。','',
        '## 稀有度怎么确定','',
        '逍遥服 DAT 有 93 项的稀有度索引是 4，另外 8 项是 3。同一索引里既有鳞、壳，也有宝玉。这里按原服的获取等级、素材类型和用途，为每一项选择 GU 参照物。原版没有同名素材时，参照物是本工程的取舍。例如，眠鸟的重胃石参照毒怪鸟的石头，稀宝玉参照古龙的大宝玉。','',
        '从原版 `table/itemData.itm` 的 2,991 条记录读取稀有度，用 `chS/table/itemData_chS.gmd` 核对物品编号和名称。GU 记录里存的是从 0 开始的索引，表中显示值为该字节加 1。逍遥服原始索引单独保留。','',
        '| GU 显示稀有度 | 素材数 | 示例 |','|---:|---:|---|']
    for rare,num in sorted(pairs.items()):
        examples=list(dict.fromkeys(r['素材'] for r in rows if r['GU稀有度']==rare))
        lines.append(f"| RARE {rare} | {num} | {'、'.join(examples[:3])} |")
    lines.extend(['','## 同一素材在不同途径的几率','',
        '表中百分比指单次抽取。每次本体剥取都是一次机会。以冻王龙的稀宝玉为例，单次剥取 2%，如果 4 次独立抽取，至少取得一次的概率约为 7.76%。破角报酬和任务基本报酬各自抽取，不计入这个数字。','',
        '| 任务目标 | 素材 | 途径 | 调整前 | GU 成品 | 原版权重样本 |',
        '|---|---|---|---:|---:|---|'])
    for q,i in [(11974001,9614),(11974002,11263),(11974003,12380),(11914001,11348),
                (11914002,16430),(11915001,12836),(11915001,12839)]:
        for r in rows:
            if (r['任务号'],r['FZ_ID'])==(q,i):
                lines.append(f"| {r['目标']} | {r['素材']} | {r['获取方式']} | {r['调整前权重']}% | {r['单次权重']}% | {r['原版权重样本']} {r['样本权重']}% |")
    lines.extend(['','## 配重规则','',
        '1. 本体、断尾、落物和部位奖励沿用逍遥服的素材池。普通种用 G 级表，辿异种用四星表。CSV 的调整前数值来自相应的原服表。基本报酬由 GU 工程配置，调整前一列是本次修改前的整合包数值。','',
        '2. 读取 `loc/arc/result.arc` 中的 PSB 和 BUI。PSB 的本体、断尾和普通落物分别取偏移 5、8、14 的入口，另与相应怪物 ARC 逐字节比较。BUI 只取部位破坏条件。同一物品有多种数量时，把各行概率相加，一次抽取仍按一次计。','',
        '3. 在对应途径选同稀有度的参照物。保留 RARE 7 和 9 的参照率、落物中的泪水几率以及部分破坏和断尾的主素材几率。其余物品按参照权重分享余量。辿异种四星破头池只有极绝头，仍为 100%。大颗龙泪虽然是 RARE 5，却是落物中最常见的道具。','',
        '4. 基本报酬取集会所 G★1 至 G★4 的标准怪物报酬，筛选任务编号 11100–11499、等级槽 4、第一栏 13xxxx 的 REM。按星级和 REM 编号去重，共 '+str(len(data['main_rewards']))+' 组，跨星级去重后为 '+str(data['unique_rem'])+' 张。主素材优先匹配同类原版道具，个别同类怪物的星级不同。补充素材以同星级、同稀有度的中位数减半作为配重，样本少于 5 条时改取全部星级的去重中位数。','',
        '5. 每组按比例换算为整数百分比，用最大余数法补齐至 100%，同余数时优先较小的 FZ 编号。每个保留项至少 1%。基本报酬中，RARE 9 的上限取参照分值与所在星级中位数的较小者，向下取整且至少为 1%。超出部分重新分给其余素材。','',
        '6. 六条任务都明确使用第 4 号资源槽。其他等级槽只用于兼容。低、上位表使用相应等级原版 PSB，未找到同类项时保留原率。辿异种的前三档按原表比例分配普通素材，稀有项参考 G 级。','',
        '## 原版基本报酬样本','',
        '下表按单次获得某种物品统计，单元格依次为抽取权重中位数和样本行数。每张表里同一物品的不同数量已合并。','',
        '| 样本 | RARE 4 | RARE 5 | RARE 6 | RARE 7 | RARE 8 | RARE 9 |','|---|---:|---:|---:|---:|---:|---:|'])
    for star in (1,2,3,4,0):
        cells=['G★'+str(star) if star else '全 G 级去重']
        for grade in range(4,10):
            stat=data['sample'].get(f'{star}/{grade}')
            cells.append(f"{stat['median']:g}%（{stat['n']}）" if stat else '—')
        lines.append('| '+' | '.join(cells)+' |')
    lines+=['','[原版取样工具](../tools/gu_reference.py) · [参照物与取样位置](../src/shared/gu_profiles.py) · [整数配重实现](../src/shared/gu_balance.py) · [重建方法](重建与校验.md)','']
    return '\n'.join(lines).encode()


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--runtime',type=Path,default=RUNTIME)
    ap.add_argument('--out',type=Path,default=ROOT/'docs')
    ap.add_argument('--check',action='store_true')
    args = ap.parse_args()
    records=collect(args.runtime)
    for name,data in render(records).items():
        dest=args.out/name
        if args.check:
            check(dest.read_bytes()==data,f'Check the material guide against the build: {name}')
        else:
            dest.parent.mkdir(parents=True,exist_ok=True)
            dest.write_bytes(data)
    print('PASS: guide covers all 101 items in 6 hunts,',len(records),'rows,',dict(Counter(r['表类型'] for r in records)))


if __name__ == '__main__':
    main()
