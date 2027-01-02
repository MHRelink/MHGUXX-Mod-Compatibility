"""Use native GU armor growth, spheres and other materials alongside ZX drops."""
from hashlib import sha256
from struct import unpack_from as read

SERIES = (996, 997)
NEW_SERIES = (1586, 1587)
CAP = 300
# Both GU's on-disk field and the native growth function use one byte.
# Preserve every stock delta below 256. The per-series getter adds the offset.
BIAS = 50

# One original ingredient per level in addition to the template's armor sphere.
# (armorProcessA00 row, material slot, expected simplified Chinese label).
# The item ID and quantity both come from the local GU recipe.
GU_EXTRAS = {
    2: (2719, 2, '白鸠石'),
    3: (2710, 2, '狱炎石'),
    4: (2268, 2, '纯水晶'),
    5: (3455, 1, '终极结晶'),
    6: (4447, 2, '霸王之证'),
}


def progression(nx, gmd, drops, names):
    provenance = {}

    def table(name, count, stride):
        data = (nx/'table'/name).read_bytes()
        assert len(data) == 8 + count * stride and read('<I',data,4)[0] == count, name
        provenance[name] = sha256(data).hexdigest()
        return [data[i:i+stride] for i in range(8, len(data), stride)]

    rows = table('armorSeriesData.asd',1287,127)
    recipes = table('armorProcessA00.apd',5162,38)
    curves = table('armorBuildData.abd',22,20)
    item_rows = table('itemData.itm',2991,44)
    labels = gmd(nx/'chS/table/armorSeriesData_chS.gmd')
    item_text = nx/'chS/table/itemData_chS.gmd'
    items = gmd(item_text)
    provenance[item_text.name] = sha256(item_text.read_bytes()).hexdigest()
    assert [labels[i*5] for i in SERIES] == ['钢龙X强力','钢龙X围城']
    assert [items[k] for k in (351,352)] == ['王铠玉','真铠玉']
    by_level = {}
    indexes = []
    for index, raw in enumerate(recipes):
        original = read('<4H',raw,0)
        if not set(SERIES).intersection(original):
            continue
        assert original == (*SERIES,0,0)
        lv = read('<H',raw,8)[0]
        pairs = [list(read('<HB',raw,k)) for k in (10,13,16,19)]
        category, rank = read('<HH',raw,22)
        # This stock series has no by-products. Don't guess a layout for a
        # different template with populated piece columns.
        assert not any(raw[26:]) and lv not in by_level
        by_level[lv] = dict(level=lv, no=[*NEW_SERIES,0,0],
                            materials=[p for p in pairs if p[0]],
                            category=category, rank=rank)
        indexes.append(index)
    assert sorted(by_level) == [2,3,4,5,6]
    assert [(r['category'],r['rank']) for r in by_level.values()] == [(0,0),(0,0),(271,10),(271,6),(0,0)]
    # Clear the stock Kushala points. Each payment has two native materials
    # and two monster drops. None of these IDs are redeclared by this module.
    assert set(drops) == set(by_level) == set(GU_EXTRAS)
    extra_sources = []
    material_names = {}
    for lv, recipe in by_level.items():
        sphere = [pair for pair in recipe['materials'] if pair[0] in (351,352)]
        assert sphere == [[351 if lv==2 else 352, 1]]
        index, slot, label = GU_EXTRAS[lv]
        example = recipes[index]
        sid = read('<H',example,0)[0]
        item, qty = read('<HB',example,10 + 3*slot)
        assert items[item] == label and len(drops[lv]) == 2
        native = sphere + [[item,qty]]
        for key, amount in native:
            assert read('<I',item_rows[key],0)[0] == key and key not in names
            assert 0 < amount <= item_rows[key][6]
            material_names[key] = items[key]
        for key, amount in drops[lv]:
            assert key >= len(item_rows) and key in names and 0 < amount <= 99
            material_names[key] = names[key]
        extra_sources.append(dict(level=lv,row=index,slot=slot,series=sid,
                                  head=labels[sid*5],source_level=read('<H',example,8)[0],
                                  item=item,name=label,count=qty))
        recipe.update(materials=native+drops[lv], category=0, rank=0)
    series = []
    details = []
    for kind, source in enumerate(SERIES):
        row = rows[source]
        assert read('<I',row,0)[0] == source and list(row[15:17]) == [1-kind,kind]
        price = read('<I',row,17)[0]
        rarity, normal, limit, original_base, curve = row[103:108]
        assert (price,rarity,normal,limit,curve) == (13200,9,4,2,(13,15)[kind])
        count = normal + limit
        increments = list(curves[curve][:count-1])
        assert all(increments) and not any(curves[curve][count-1:])
        visible = [CAP - sum(increments[n:]) for n in range(count)]
        assert all(1 <= n-BIAS <= 255 for n in visible) and visible[-1] == CAP
        levels = []
        for lv, defense in enumerate(visible,1):
            level = dict(defense=defense-BIAS)
            if lv > normal:
                level['limit'] = True
            # The first series owns the paired processing rows, like GU's APD.
            # Relink merges the five parts with an identical series definition.
            if not kind and lv < count:
                level['upgrade_recipe'] = by_level[lv+1]
            levels.append(level)
        series.append(dict(price=price,rarity=rarity,levels=levels))
        details.append(dict(source=source,head=labels[source*5],target=NEW_SERIES[kind],price=price,
                            normal=normal,limit=limit,stock_defense=original_base,curve=curve,
                            increments=increments,defense=visible))
    return series, dict(files=provenance,series=details,upgrade_rows=indexes,offset=BIAS,
                        upgrades=list(by_level.values()),extra_sources=extra_sources,
                        materials=dict(sorted(material_names.items())))
