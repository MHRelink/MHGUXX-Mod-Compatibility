"""Validate generated GU tables, skinning, materials and slot/recipe cross-references."""
from collections import Counter
import json
import math
from pathlib import Path
from struct import unpack_from as read
import zlib

from armor_data import SLOTS


def check_arc(path, model):
    data = path.read_bytes()
    assert data[:6] == b'ARC\0\x11\0'
    assets = {}
    for i in range(read('<H', data, 6)[0]):
        name, kind, clen, ulen, pos = read('<64s4I', data, 12+80*i)
        name = name.rstrip(b'\0').decode('ascii')
        assert pos+clen <= len(data)
        raw = zlib.decompress(data[pos:pos+clen])
        assert len(raw) == ulen & 0x1fffffff
        key = (name, raw[:4])
        assert key not in assets
        assets[key] = raw
    mesh = assets.pop((model, b'MOD\0'))
    mrl = assets.pop((model, b'MRL\0'))
    assert mesh[:6] == b'MOD\0\xd4\0' and mrl[:8] == b'MRL\0\x22\0\0\0'
    bones, draws, mats, nv, ni = read('<3H2I', mesh, 6)
    start, groups, names, calls, vb, ib, end = read('<7I', mesh, 36)
    assert 0 < bones < 256 and draws == mats > 0 and nv > 2 and ni > 2
    assert start+152*bones+256 == groups and names+128*mats == calls
    assert calls+48*draws <= vb and vb+nv*28 == ib and ib+ni*2 == end == len(mesh)
    for i in range(bones):
        parent = mesh[start+i*24+1]
        assert parent == 255 or parent < i
    for p in range(vb, ib, 28):
        assert max(mesh[p+16:p+20]) < bones
        w = read('<H', mesh, p+6)[0]/32767
        u, v, x, y = read('<4e', mesh, p+20)
        assert math.isfinite(u) and math.isfinite(v) and min(w,x,y) >= 0 and w+x+y <= 1.00001
    idx = read(f'<{ni}H', mesh, ib)
    assert all(i == 0xffff or i < nv for i in idx)
    nm, nt, _, tex_start, mat_start = read('<5I', mrl, 8)
    assert nm == mats and nt == len(assets) and nt in (2, 3)
    assert mat_start == tex_start+76*nt and mat_start+60*nm <= len(mrl)
    for i in range(mats):
        mat = mesh[names+i*128:names+(i+1)*128].rstrip(b'\0')
        assert mat.startswith(b'HZ_') and read('<I', mrl, mat_start+i*60+4)[0] == (0xffffffff ^ zlib.crc32(mat))
        draw = calls+48*i
        assert (read('<I',mesh,draw+4)[0] >> 12) & 4095 == i
        assert mesh[draw+10] == 28
        first, count = read('<II',mesh,draw+24)
        assert count >= 3 and first+count < ni and idx[first+count] == 0xffff
    textures = []
    for i in range(nt):
        p = tex_start+76*i+12
        path = mrl[p:p+64].rstrip(b'\0').decode('ascii')
        tex = assets.pop((path,b'TEX\0'))
        wh, fmt, size = read('<3I',tex,8)
        w,h,mips = (wh>>6) & 8191, wh>>19, wh & 63
        assert min(w,h,mips) > 0 and fmt == 0x10701 and len(tex) == 20+4*mips+size
        offsets = read(f'<{mips}I',tex,20)
        assert offsets[0] == 0 and offsets[-1] < size and all(a < b for a,b in zip(offsets,offsets[1:]))
        textures.append([w,h])
    assert not assets
    return dict(model=model, vertices=nv, indices=ni, bones=bones, draws=draws, textures=textures)


def verify(mod, data, source, rows_file, loot_file):
    content = json.loads(rows_file.read_bytes())['armor']
    items = {i['id']:i['name']['chS'] for i in json.loads(loot_file.read_bytes())['items']}
    assert len(content) == 10 and {(r['id'],r['part']) for r in content} == {
        (s,p) for s in (1586,1587) for p in range(5)}
    assets, prices, materials = {}, [], Counter()
    for row in content:
        s = row['id']-1586
        part = row['part']
        assert row['slots'] == 3 and row['resistances'] == [3,2,4,0,5]
        assert row['skills'] == [[75,2],[94,3],[72,2]]
        assert row['blade_wearable'] == (s == 0) and row['gunner_wearable'] == (s == 1)
        assert row['rarity'] == 9 and row['price'] == 13200
        levels = row['levels']
        actual = [lv['defense']+source['gu']['offset'] for lv in levels]
        assert actual == ([262,268,274,282,290,300],[276,280,284,289,294,300])[s]
        assert [i for i,lv in enumerate(levels,1) if lv.get('limit')] == [5,6]
        if s == 0:
            recipe = row['forge_recipe']
            assert recipe['keys'] == [2,0,0,0] and recipe['no'] == [1586,1587,0,0]
            rows = recipe['materials']
            assert len(rows) == 4 and rows[0][0] == 23157 and len(dict(rows)) == 4
            assert all(0 < n <= 99 and item in items for item,n in rows)
            prices.append(dict(part=part, materials=[[item,items[item],n] for item,n in rows]))
            materials.update(dict(rows))
            assert [lv['upgrade_recipe'] for lv in levels[:-1]] == source['gu']['upgrades']
            assert 'upgrade_recipe' not in levels[-1]
        else:
            assert 'forge_recipe' not in row and not any('upgrade_recipe' in lv for lv in levels)
        for gender in ('male','female'):
            arc = row['archive'][gender].replace('\\','/')+'.arc'
            assert arc not in assets and arc.endswith('/'+SLOTS[part]+'.arc')
            assert not (data/arc).exists()
            assets[arc] = check_arc(mod/'romfs/nativeNX'/arc,row['model'][gender])
    assert len(assets) == 20
    costs = Counter()
    native = source['gu']['extra_sources']
    assert len(native) == 5 and len({r['item'] for r in native}) == 5
    for lv,r in enumerate(source['gu']['upgrades'],2):
        assert r['no'] == [1586,1587,0,0] and r['level'] == lv
        assert r['category'] == r['rank'] == 0 and len(r['materials']) == len(dict(r['materials'])) == 4
        first, extra, *part_drops = r['materials']
        assert first == [351 if lv == 2 else 352,1]
        expected = native[lv-2]
        assert expected['level'] == lv and extra == [expected['item'],expected['count']]
        assert extra[0] not in items and source['gu']['materials'][extra[0]] == expected['name']
        assert part_drops == [[p['item'],p['count']] for p in source['zx_upgrade']['selection'] if p['level']==lv]
        for k,n in part_drops:
            assert items[k] == source['gu']['materials'][k] and 0 < n <= 99
        costs.update(dict(r['materials']))
    return dict(archives=assets, forge=prices, per_set={items[k]:n for k,n in sorted(materials.items())},
                upgrade_per_set={source['gu']['materials'][k]:n*5 for k,n in sorted(costs.items())},
                max_set={source['gu']['materials'].get(k,items.get(k)):materials[k]+costs[k]*5
                         for k in sorted(set(materials)|set(costs))})
