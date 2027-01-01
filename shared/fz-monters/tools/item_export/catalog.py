#!/usr/bin/env python3
"""Make a standalone searchable local catalogue and verify its source data."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path

from decode_dat import DEF_DATA, MAGIC, check, dump, readable, rebuild
from database import as_sqlite

TOOL = Path(__file__).resolve().parent


def catalogue(d,stats):
    items = json.loads((d/"mhfdat_items.json").read_bytes())["items"]
    simple = d/"物品名称表_简体.txt"
    names = {}
    if simple.exists():
        names = dict(line.split("\t",1) for line in simple.read_text("utf8").splitlines())
        check(len(names)==len(items),"simplified item count")
    # The optional GU crosswalk is a separate, labelled project layer.
    mapping=[]
    source=TOOL.parents[1]/"assets/frontier/materials.json"
    if source.is_file():
        manifest=json.loads(source.read_bytes())
        if manifest['sha256']==stats['dat']['sha256']:
            mapping=manifest['rows']
            check(all(x['source']==items[x['source']['id']] for x in mapping),'GU source mismatch')
    lookup={x['source']['id']:[x['gu']['id'],x['gu']['name']['chS']] for x in mapping}
    hunts={}
    balance=[]
    counterparts={}
    guide=TOOL.parents[1]/'docs/素材获取.csv'
    if lookup and guide.exists():
        with guide.open(encoding='utf-8-sig', newline='') as f:
            for entry in csv.DictReader(f):
                i=int(entry['FZ_ID'])
                check(lookup.get(i)==[int(entry['GU_ID']),entry['素材']], 'GU guide ID mismatch')
                native=[int(entry['GU稀有度']),entry['原版参照'],int(entry['原版参照编号'])]
                check(counterparts.setdefault(i,native)==native,'ambiguous GU rarity')
                balance.append(entry)
                index=entry['任务号']
                label='G★'+entry['星级']+' '+entry['任务']
                hunt=hunts.setdefault(i,{}).setdefault(index,[label,entry['目标'],[]])
                check(hunt[:2]==[label,entry['目标']], 'GU guide quest mismatch')
                hunt[2].append(entry['获取方式']+' '+entry['单次权重']+'%')
        check(hunts.keys()==lookup.keys(),'incomplete GU guide')
        for x in mapping:
            i=x['source']['id']
            check(x['gu']['rarity']+1==counterparts[i][0],'GU rarity differs from build')
            lookup[i].extend(counterparts[i])
    usages={}
    with (d/'六种怪物素材用途.csv').open(encoding='utf-8-sig',newline='') as f:
        for line in csv.DictReader(f):
            i=int(line['item_id'])
            usages.setdefault(i,[]).append([line[k] for k in ('group','equipment_id','equipment_name','category','quantity')])
    with (d/"六种怪物掉落表.csv").open(encoding="utf-8-sig",newline="") as f:
        drops = list(csv.DictReader(f))
    sources = {}
    for r in drops:
        if int(r["slot"])!=(3 if "辿异" in r["monster"] else 7):
            continue
        place = {"body":"本体","tail":"尾巴","128":"捕获"}.get(r["point"])
        if not place:
            place = ("落物 " if r["category"]=="落物" else "部位 ")+r["point"]
        label = f'{r["monster"]} · {place}　{r["weight"]}% × {r["quantity"]}　#{r["index"]}'
        sources.setdefault(int(r["id"]),[]).append(label)
    rows = [[i["id"],i["name"],names.get(str(i["id"]),i["name"]),i["monster"],
             readable(i["description"]),readable(i["acquisition"]),i["max_carry"],
             i["sell_price"],i["buy_price"],sources.get(i["id"],[]),lookup.get(i["id"]),
             usages.get(i["id"],[]),hunts.get(i["id"],{}),i["rarity_index"]] for i in items]
    check(all(i==row[0] for i,row in enumerate(rows)), "nonsequential IDs")
    data = json.dumps(rows,ensure_ascii=False,separators=(",",":")).replace("<",r"\u003c")
    page = (TOOL/"catalog.html").read_text("utf8").replace("@@DATA@@",data)
    (d/"物品查询.html").write_text(page,encoding="utf8")
    return as_sqlite(d,stats,mapping,names,balance)


def fileinfo(root,p):
    return dict(path=p.relative_to(root).as_posix(),bytes=p.stat().st_size,
                sha256=sha256(p.read_bytes()).hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root",type=Path,default=DEF_DATA)
    parser.add_argument("--client",type=Path,required=True)
    args = parser.parse_args()
    root = args.root.resolve()
    d = root/"decoded"
    stats = json.loads((d/"summary.json").read_bytes())
    for stem in MAGIC:
        data = (root/"plain"/(stem+".bin")).read_bytes()
        check(rebuild(d,stem)==data,stem+" failed roundtrip")
        check(sha256(data).hexdigest()==stats[stem[3:]]["sha256"],"stale summary")
    sql_tables=catalogue(d,stats)
    files = [fileinfo(root,p) for folder in ["original","plain"]
             for p in sorted((root/folder).glob("*.bin"))]
    decoded = [fileinfo(root,p) for p in sorted(d.iterdir()) if p.is_file()]
    plugin = TOOL/"mods/fz.item-export/1.1.0/export.dll"
    manifest = dict(source=str(args.client.resolve()),generated_without_modifying_source_client=True,
                    files=files,decoded_summary=stats,verified_roundtrip=list(MAGIC),sql_csv_tables=sql_tables,
                    plugin="tools/item_export/"+plugin.relative_to(TOOL).as_posix(),
                    plugin_sha256=sha256(plugin.read_bytes()).hexdigest(),decoded_files=decoded)
    dump(root/"MANIFEST.json",manifest)
    (root/"SHA256SUMS").write_text("".join(f'{r["sha256"]}  {r["path"]}\n' for r in files+decoded),
                                 encoding="utf8")
    print(f"Verified {len(files)} resources and indexed {len(decoded)} decoded files.")


if __name__=="__main__":
    main()
