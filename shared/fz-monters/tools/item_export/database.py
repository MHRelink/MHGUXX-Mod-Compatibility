"""Make one portable offline SQLite catalogue with explicit source and table IDs."""
import csv
import json
import re
import sqlite3
from tempfile import TemporaryDirectory
from pathlib import Path


COLUMNS_TEXT=set(('name monster acquisition description record_hex category variant bank materials '
    'parameters_hex equipment_name item_name control label_a label_b condition text header '
    'kind scope substring description_offsets production meaning').split())


def as_sqlite(folder,metadata,mapping,simple,balance):
    tables={}
    def csv_to_table(db,p,table):
        with p.open(encoding='utf-8-sig',newline='') as source:
            reader=csv.reader(source)
            header=next(reader)
            if not all(re.fullmatch('[a-z_0-9]+',s) for s in [table,*header]):
                raise ValueError('Unexpected CSV schema')
            text=COLUMNS_TEXT.copy()
            if table.endswith('_header'):text.update(['header_offset','value'])
            if table.startswith('mhfdat_') or table=='selected_uses':text.add('group')
            if table=='selected_drops':text.add('point')
            if table=='selected_uses':text.add('quantity')
            cols=','.join(f'"{key}" '+('TEXT' if key in text else 'INTEGER') for key in header)
            def rows():
                for row in reader:
                    if len(row)!=len(header):raise ValueError(f'{p.name} row width')
                    yield tuple(v if key in text else (int(v) if v else None)
                                for key,v in zip(header,row,strict=True))
            db.execute(f'CREATE TABLE "{table}" ({cols})')
            db.executemany(f'INSERT INTO "{table}" VALUES ('+','.join('?'*len(header))+')',rows())
            tables[table]=db.execute(f'SELECT COUNT(*) FROM "{table}"').fetchone()[0]

    with TemporaryDirectory(dir=folder,prefix='.index-') as temp:
        filename='逍遥服物品与文本.sqlite3'
        dbpath=Path(temp)/filename
        db=sqlite3.connect(dbpath)
        try:
            with db:
                for p in sorted(folder.glob('mhf*.csv')):
                    csv_to_table(db,p,p.stem)
                for p,table in [('六种怪物素材用途.csv','selected_uses'),('六种怪物掉落表.csv','selected_drops')]:
                    csv_to_table(db,folder/p,table)
                db.execute('CREATE TABLE sources (file TEXT PRIMARY KEY, version INTEGER, sha256 TEXT, bytes INTEGER)')
                db.executemany('INSERT INTO sources VALUES (?,?,?,?)',
                               [(a['source'],a['version'],a['sha256'],a['bytes']) for a in (metadata['dat'],metadata['pac'])])
                db.execute('CREATE TABLE simplified (id INTEGER PRIMARY KEY, name TEXT)')
                db.executemany('INSERT INTO simplified VALUES (?,?)',[(int(k),n) for k,n in simple.items()])
                db.execute('CREATE TABLE gu_mapping (fz_id INTEGER PRIMARY KEY, gu_id INTEGER UNIQUE, species INTEGER, port TEXT, name TEXT)')
                db.executemany('INSERT INTO gu_mapping VALUES (?,?,?,?,?)',[(x['source']['id'],x['gu']['id'],x['species'],
                                    x['port'],x['gu']['name']['chS']) for x in mapping])
                db.execute("""CREATE TABLE gu_drops (
                    quest_id INTEGER, stars INTEGER, title TEXT, monster TEXT,
                    gu_id INTEGER, fz_id INTEGER, name TEXT, route TEXT, rarity INTEGER,
                    weight INTEGER, quantity INTEGER, prior INTEGER, prior_origin TEXT,
                    ref_id INTEGER, ref_name TEXT, benchmark TEXT, ref_weight REAL,
                    bank TEXT, table_id INTEGER, PRIMARY KEY(quest_id,route,gu_id))""")
                fields=('任务号 星级 任务 目标 GU_ID FZ_ID 素材 获取方式 GU稀有度 单次权重 数量 调整前权重 '
                        '调整前来源 原版参照编号 原版参照 原版权重样本 样本权重 表类型 表号').split()
                db.executemany('INSERT INTO gu_drops VALUES ('+','.join('?'*len(fields))+')',
                               [tuple(e[key] for key in fields) for e in balance])
                db.executescript("""
                    CREATE INDEX gu_item_routes ON gu_drops(fz_id,quest_id);
                    CREATE INDEX gu_rare ON gu_drops(rarity,quest_id);
                    CREATE UNIQUE INDEX items_id ON mhfdat_items(id);
                    CREATE INDEX items_name ON mhfdat_items(name);
                    CREATE UNIQUE INDEX equipment_id ON mhfdat_equipment("group",id);
                    CREATE INDEX equipment_name ON mhfdat_equipment(name);
                    CREATE INDEX slot_species ON mhfdat_loot_slots(species,variant,slot);
                    CREATE INDEX carve_key ON mhfdat_carve("index");
                    CREATE INDEX bonus_key ON mhfdat_bonus("index");
                    CREATE INDEX selected_uses_id ON selected_uses(item_id);
                    CREATE INDEX ingredients_id ON mhfdat_ingredients(item_id);
                    CREATE INDEX levels_id ON mhfdat_armor_levels(item_id);
                    CREATE INDEX links_table ON mhfdat_armor_links(level_table);
                    CREATE INDEX ui_header ON mhfpac_ui(header,"group","index");
                    CREATE INDEX dialogue_group ON mhfpac_dialogue(header,"group","index");
                    CREATE VIEW items AS SELECT a.id AS fz_id,a.name,coalesce(s.name,a.name) AS simple_name,
                        g.gu_id,g.name AS gu_name,a.monster,a.acquisition,a.description,a.rarity_index,
                        a.max_carry,a.sell_price,a.buy_price,a.name_offset,a.record_offset,a.record_hex,
                        (SELECT rarity FROM gu_drops d WHERE d.fz_id=a.id LIMIT 1) AS gu_rare
                        FROM mhfdat_items a LEFT JOIN simplified s ON s.id=a.id
                        LEFT JOIN gu_mapping g ON g.fz_id=a.id;
                    CREATE VIEW drops AS SELECT s.species,s.variant,s.category,s.point,s.slot,s.bank,
                        s.table_id,v.id AS fz_id,v.name,v.weight,v.quantity,s.record_offset,s.table_offset
                        FROM mhfdat_loot_slots s JOIN (
                            SELECT 'carve' AS bank,* FROM mhfdat_carve
                            UNION ALL SELECT 'bonus' AS bank,* FROM mhfdat_bonus
                        ) v ON v.bank=s.bank AND v."index"=s.table_id;
                    CREATE VIEW material_uses AS
                        SELECT item_id, item_name,category,"group",equipment_id,equipment_name,
                               quantity AS quantity_low,0 AS high_byte,NULL AS level,record_offset
                        FROM mhfdat_ingredients
                        UNION ALL
                        SELECT v.item_id,v.item_name,'防具强化',a."group",a.equipment_id,a.equipment_name,
                               v.quantity_low,v.high_byte,v.level,v.record_offset
                        FROM mhfdat_armor_levels v JOIN mhfdat_armor_links a ON v.level_table=a.level_table;
                """)
            if db.execute('PRAGMA integrity_check').fetchall()!=[('ok',)]:
                raise ValueError('SQLite integrity check failed')
            if db.execute('SELECT count(*) FROM items').fetchone()!=(metadata['items']['count'],):
                raise ValueError('SQLite items table changed in join')
            if db.execute('SELECT count(*) FROM drops WHERE species=150 AND slot=7 AND category="body" AND table_id=1102').fetchone()[0]<1:
                raise ValueError('Missing Toa drops')
            if db.execute('SELECT count(*) FROM material_uses WHERE item_id IN (SELECT DISTINCT item_id FROM selected_uses)').fetchone()!=(tables['selected_uses'],):
                raise ValueError('SQLite ingredient join mismatch')
        finally:db.close()
        dbpath.replace(folder/filename)
        return tables
