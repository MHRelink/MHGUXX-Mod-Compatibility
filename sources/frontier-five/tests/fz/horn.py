"""w08 recital particles from the supplied PC installation. No executable is loaded."""

from hashlib import sha256
from math import pi, radians
from struct import unpack_from as get, pack, iter_unpack, unpack_from

from . import reference as s
from .particles import EFFECT
from .strips import MOD, MRL, TEX
from tools.banks import u32, PEL, EFL

DLL = "69b65205b1f23a6989395cd811c414d410fe43d7acd3c33a565e2c564ad184f4"
# GU: white, purple, red, blue, green, yellow, sky, orange, sakura.
# FZ: white, purple, blue, yellow, red, green, sky, sakura.
PALETTE = {1: 1, 2: 2, 3: 5, 4: 3, 5: 6, 6: 4, 7: 7, 9: 8}
ROOT = "effect\\twinsmod_hh\\"
PEL_KEY = (r"effect\pel\pl\w12_000", PEL)


def original():
    dll = s.checked(s.FZ.parent / "mhfo.dll", DLL)
    raw = s.checked(s.FZ / "effect.bin", EFFECT)

    def rd(a, fmt="I"):
        assert 0x10001000 <= a < 0x11A20000
        base = 0x10000C00 if a < 0x115DD000 else 0x10001A00 if a < 0x119DC000 else 0x10001C00
        return get("<" + fmt, dll, a - base)

    def curve(i, color):
        (at,) = rd((0x119FE5E8 if color else 0x119FE4E0) + 4 * i)
        result = []
        for j in range(12):
            (t,) = rd(at, "i" if color else "f")
            if t == -1:
                assert result and result[0][0] == 0
                return result
            assert t == int(t) and (not result or result[-1][0] < t)
            if color:
                b, g, r, a = rd(at + 4, "4B")
                result.append([t, [r, g, b, a]])
                at += 8
            else:
                x, y = rd(at + 4, "2f")
                result.append([int(t), [x, y, 1]])
                at += 12
        raise ValueError(i)

    assert rd(0x114377E8) == (0x11618B4C,) and rd(0x114377F3) == (0x11618B54,)
    assert rd(0x11618B4C, "6B") == (0, 0, 0, 1, 12, 0) and rd(0x11618B54, "6H") == (0, 2, 4, 0, 147, 146)
    assert rd(0x11438D50, "4B") == (0x66, 0x83, 0xC0, 5) and rd(0x11438D68, "2B") == (0x66, 0x48)
    keys = {}
    for c in PALETTE.values():
        k = 18 if c == 8 else 11
        (n,) = rd(0x11618FCC + 2 * k, "H")
        (end,) = rd(0x11618FF4 + 2 * k, "H")
        assert (n, end) == ((6, 24) if k == 18 else (4, 18))
        assert rd(0x11437C18 + 4 * k) == (0x114377D4,) and rd(0x11439F9C + 4 * k) == (0x11439C51,)
        life = rd(rd(0x119FE7B8 + 4 * k)[0], "2H")
        mesh = rd(rd(0x119FE738 + 4 * k)[0], "2H")
        assert mesh == (38, 88) and life == ((16, 14) if k == 18 else (12, 8))
        (size,) = rd(0x1161901C + 2 * k, "H")
        (base,) = rd(0x11619044 + 2 * k, "H")
        assert (size, base) == ((64, 82) if k == 18 else (40, 46))
        for i in range(n):
            (delay,) = rd(0x11618B54 + 2 * i, "H")
            if delay >= end:
                continue
            (kind,) = rd(0x11618B4C + i, "B")
            tint = base + kind if c == 8 else base + c + (5 if kind else -1)
            key = 156 + (c - 1) * 4 + i
            keys[str(key)] = dict(
                event=f"41/{k}",
                mesh=mesh[kind],
                size=size,
                tint=tint,
                fps=30,
                delay=delay,
                life=life[kind],
                scale=curve(size, False),
                colors=curve(tint, True),
                rotation=[[0, [0, 0, 0]]],
                spread=[0, 0, 0 if kind else pi],
                blend=0,
                order=4,
            )
    assert len(keys) == 32
    # 102B920D only creates 4009/0 on a failed encore. Its bank has a
    # different clock, native RGBA tracks and local rotations in degrees.
    lib = s.member(raw, 18)
    assert get("<H", s.member(lib, 0), 26 * 4 + 2) == (4009,)
    g = s.member(lib, 26)
    assert sha256(g).hexdigest() == "296f3a67a647bfdb764197eeb150601aaf5d990e07dfc5879561fac2fdc2ab84"
    tabs = []
    p = 28
    for n, stride in zip(get("<6H", g, 2), (112, 24, 16, 16, 56, 140)):
        tabs.append([g[p + j * stride : p + (j + 1) * stride] for j in range(n)])
        p += n * stride
    assert p == len(g)
    for i, row in enumerate(tabs[0]):
        selector, delay, event, _, bits, _, count = get("<7H", row, 76)
        if event != 0:
            continue
        (d,) = [x for x in tabs[4] if s.u32(x, 4) == selector]
        mesh, track, life, move, rot, size = get("<6H", d, 8)
        tint, depth, _, local = get("<4H", d, 32)
        assert (bits, count, delay, track, move, rot, depth, d[21], life) == (6, 1, 0, 0, 0, 0, 0, 0, 32)
        assert not any(row[:24] + row[60:76]) and get("<f", row, 92)[0] in (0, 1)

        def vectors(code):
            return [(s.u32(k, 12), get("<3f", k)) for k in tabs[1] if k[18] == code]

        scale = [[t, [a * b for a, b in zip(v, get("<3f", row, 48))]] for t, v in vectors(size)]
        angles = vectors(local) if local else [(0, [0, 0, 0])]
        rotation = [[t, [a + radians(b) for a, b in zip(get("<3f", row, 24), v)]] for t, v in angles]
        keys[str(188 + i)] = dict(
            event="4009/0",
            mesh=mesh,
            size=size,
            tint=tint,
            fps=60,
            delay=0,
            life=life,
            scale=scale,
            colors=[[s.u32(k, 0), list(k[8:12])] for k in tabs[2] if k[6] == tint],
            rotation=rotation,
            spread=list(get("<3f", row, 36)),
            blend=1,
            order=0,
        )
    assert [keys[str(j)]["mesh"] for j in range(188, 193)] == [330, 331, 332, 88, 88]
    _, meshes, materials, textures = children(s.member(s.member(raw, 0), 0))
    meshes, materials, textures = [list(children(x)) for x in (meshes, materials, textures)]
    models = {str(i): mesh_data(meshes[i], materials, textures) for i in (38, 88, 330, 331, 332)}
    assert {m["atlas"] for m in models.values()} == {3}
    return dict(models=models, entries={str(i): keys[str(i)] for i in range(156, 193)})


def verify_atlas(tf):
    from io import BytesIO
    from PIL import Image

    img = s.member(s.member((s.FZ / "effect.bin").read_bytes(), 1), 3)
    with Image.open(BytesIO(img)) as f:
        assert f.size == (256, 256)
        pixels = f.convert("RGBA").tobytes()
    tex = tf[ROOT + "t3", TEX]
    assert len(tex) == 24 + len(pixels)
    for y in range(256):
        for x in range(0, 256, 4):
            p = 24 + 4 * (
                y // 128 * 256 * 128
                + x // 16 * 2048
                + y // 8 % 16 * 128
                + x // 8 % 2 * 64
                + y // 2 % 4 * 16
                + x // 4 % 2 * 8
                + y % 2 * 4
            )
            off = (y * 256 + x) * 4
            assert pixels[off : off + 16] == tex[p : p + 16]


def children(data):
    assert u32(data, 8) == len(data)
    p = 12
    for _ in range(u32(data, 4)):
        size = u32(data, p + 8)
        assert 12 <= size <= len(data) - p
        yield data[p : p + size]
        p += size
    assert p == len(data)


def mesh_data(block, materials, textures):
    """Single-material, rigid FMOD strips. Preserve order and strip parity."""
    channels = {u32(buf, 0): buf for buf in children(block)}
    assert 12 << 16 not in channels

    def read(tag, fmt):
        chunk = channels[tag << 16]
        values = list(iter_unpack("<" + fmt, chunk[12:]))
        assert len(values) == u32(chunk, 4)
        return values

    slot = u32(channels[5 << 16], 12)
    assert set(read(6, "I")) == {(0,)}
    material = materials[slot]
    pic = u32(textures[u32(material, len(material) - 4)], 12)
    vertices = [
        list(x + n + uv + col)
        for x, n, uv, col in zip(read(7, "3f"), read(8, "3f"), read(10, "2f"), read(11, "4f"), strict=True)
    ]
    index = []
    for chunk in children(channels[5]):
        assert u32(chunk, 0) in (0x30000, 0x40000)
        p = 12
        for _ in range(u32(chunk, 4)):
            n = u32(chunk, p)
            p += 4
            assert 3 <= n < 65535
            strip = unpack_from(f"<{n}I", chunk, p)
            assert max(strip) < len(vertices)
            index.extend((*strip, 65535))
            p += 4 * n
        assert p == len(chunk)
    assert index.count(65535) == len(read(6, "I"))
    return dict(material=slot, atlas=pic, vertices=vertices, index=index)


def check(e, model, params):
    assert len(e) == s.u32(e, 8) + 48 and get("<f", e, 12)[0] == params["fps"]
    _, m, l, mv = [48 + (x >> 8) for x in get("<4I", e, 48)]
    j = 48 + s.u32(e, 64)
    assert e[m + 80 : m + 116].split(b"\0")[0] == model.encode()
    assert s.u32(e, l + 4) == params["life"] and s.u32(e, j + 100) == params["delay"] and j + 112 == len(e)
    assert l + 16 == mv and mv + 128 == j and s.u32(e, m) >> 24 == params["blend"]
    for field, label in [(304, "rotation"), (306, "scale"), (66, "colors")]:
        offset = m + get("<H", e, m + field)[0]
        keys = params[label]
        assert m + 320 <= offset < l and e[offset] == len(keys)
        offset += 4
        for t, v in keys:
            assert s.u32(e, offset) == t
            if field == 66:
                assert e[offset + 4 : offset + 12] == bytes(v) * 2
                offset += 12
            else:
                a = get("<6f", e, offset + 4)
                for n in range(3):
                    assert abs(a[n * 2] + a[n * 2 + 1] * 0.5 - v[n]) < 1e-5
                    assert abs(a[n * 2 + 1] - (2 * params["spread"][n] if field == 304 else 0)) < 1e-5
                offset += 28
            assert offset <= l


def verify():
    info = original()
    files = s.contents("player/quest/w12")
    verify_atlas(files)
    selectors = s.particles(files)[PEL_KEY[0], 0]
    audit = []
    for key, row in info["entries"].items():
        name = ROOT + "e" + key
        assert selectors[int(key)] == name
        model = ROOT + "m" + str(row["mesh"])
        check(files[name, EFL], model, row)
        colors = " ".join(str(t) + "/" + bytes(v).hex() for t, v in row["colors"])
        scale = " ".join(f"{t}/{x:.6g}/{y:.6g}" for t, (x, y, z) in row["scale"])
        pc = (int(key) - 156) // 4 + 1 if int(key) < 188 else None
        gu = next((c for c, v in PALETTE.items() if v == pc), "")
        audit.append(
            [
                key,
                row["event"],
                gu,
                pc,
                row["mesh"],
                row["fps"],
                row["delay"],
                row["life"],
                row["size"],
                row["tint"],
                scale,
                colors,
            ]
        )
    for i, data in info["models"].items():
        model = ROOT + "m" + i
        mat = files[model, MRL]
        assert mat[40:104].split(b"\0")[0] == (ROOT + "t3").encode()
        mod = files[model, MOD]
        n, ni = get("<II", mod, 12)
        assert n == len(data["vertices"]) and ni == len(data["index"])
        assert get(f"<{ni}H", mod, u32(mod, 56)) == tuple(data["index"])
        for at, vertex in enumerate(data["vertices"]):
            xyz, normal, uv, rgba = vertex[:3], vertex[3:6], vertex[6:8], vertex[8:]
            normal_bits = (3 << 30) | sum(round((x + 1) * 511.5) << (10 * j) for j, x in enumerate(normal))
            color = [round(c * 128 / 255) for c in rgba[:3]] + [round(rgba[3])]
            offset = u32(mod, 52) + 24 * at
            assert mod[offset : offset + 24] == pack("<3fI2e4B", *xyz, normal_bits, *uv, *color)
    s.csvout("笛光逐层核验", "PEL 事件 GU色号 PC色号 模型 时钟Hz 延迟 寿命 尺寸表 颜色表 帧/X/Y 帧/RGBA", audit)
    print("w08 -> w12: 37 layers, 5 meshes, 65536 RGBA pixels")
