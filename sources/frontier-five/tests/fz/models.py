"""Compare the supplied PC FMOD geometry and PNGs with GU models and TEX data."""

from io import BytesIO
from math import ceil, floor, isqrt
from struct import iter_unpack, pack
import re
from PIL import Image
from . import reference as s, particles, direct
from .strips import MOD, MRL, TEX

fp = particles.fp32

# The source object index is the m-number within the corresponding GU folder.
ARCHIVES = [(name, "frontier/" + token, "frontier_" + token) for _, name, token, *_ in direct.FILES] + [
    ("磁斩锤", "frontier/magnet_spike", "frontier_ms"),
    ("穿龙棍", "frontier/tonfa", "frontier_tf"),
    ("大锤", "player/quest/w02", "twinsmod_hm"),
    ("长枪", "player/quest/w03", "twinsmod_la"),
    ("狩猎笛", "player/quest/w12", "twinsmod_hh"),
]


def blocks(data):
    pos = 0
    while pos < len(data):
        kind, n, size = s.get("<III", data, pos)
        assert 12 <= size <= len(data) - pos
        yield kind, n, data[pos + 12 : pos + size]
        pos += size


def objects(data):
    (root,) = blocks(data)
    assert root[0] == 1
    nodes = {k: (n, p) for k, n, p in blocks(root[2])}

    def rows(kind):
        n, q = nodes[kind]
        a = [body for _, _, body in blocks(q)]
        assert len(a) == n
        return a

    materials, images = rows(9), rows(10)
    for obj in rows(2):
        node = {key: d for key, _, d in blocks(obj)}
        if 0xF0000 not in node:
            yield None
            continue
        basis = s.get("<18I", node[0xF0000])
        assert basis[0] == 65536 and basis[1] in (0, 1) and basis[9] in (0, 1) and basis[17] in (0, 1)
        binding = []
        for (i,) in iter_unpack("<I", node[0x50000]):
            mat = materials[i]
            if s.u32(mat, 52) != 1:
                binding.append(None)
                continue
            binding.append(s.u32(images[s.u32(mat, 256)], 0))
        yield node, basis, binding


def png(data, index):
    with Image.open(BytesIO(s.member(data, index))) as picture:
        return picture.convert("RGBA")


def read_tex(tex):
    # An uncompressed single-mip RGBA8 surface in Tegra block-linear order.
    assert tex[:8] == b"TEX\x00\xa0\x80\x00\x20" and tex[12:16] == b"\x01\x07\x01\x00"
    spec = s.u32(tex, 8)
    assert spec & 63 == 1 and s.u32(tex, 20) == 0 and s.u32(tex, 16) + 24 == len(tex)
    w, h = (spec >> 6) & 8191, spec >> 19
    assert w and h
    gob = min(16, 1 << (ceil(h / 8) - 1).bit_length())
    columns = ceil(w / 16)
    assert 24 + 512 * gob * columns * ceil(h / (8 * gob)) == len(tex)
    result = bytearray()
    for y in range(h):
        base = (y // (8 * gob) * columns) * gob + (y // 8) % gob
        start = 24 + 512 * base + (y % 8 // 2) * 64 + (y % 2) * 16
        for x in range(0, w * 4, 16):
            p = start + (x // 64) * 512 * gob + (x % 64 // 32) * 256 + (x % 32 // 16) * 32
            result.extend(tex[p : p + min(16, 4 * w - x)])
    return (w, h), bytes(result)


def source_color(node, style, i):
    if style[1] or 0xB0000 not in node:
        return bytes((128, 128, 128, 255))
    *rgb, alpha = s.get("<4f", node[0xB0000], i * 16)
    assert all(0 <= v <= 255 for v in rgb + [alpha])
    return bytes([int(255 * 1.001 * x / (255 + x) + 0.5) for x in rgb] + [int(alpha + 0.5)])


def geometry(model, source, strip=None, recital=False):
    node, style, _ = source
    count = s.u32(model, 12)
    assert model[:4] == b"MOD\0" and s.u32(model, 24) == count * 24
    positions, uv = node[0x70000], node[0xA0000]
    indices = range(count)
    if strip == 0:
        assert count == 48 and len(positions) == 50 * 12
        indices = [*range(34, 48), *range(34)]
    else:
        assert count * 12 == len(positions)
    for j, i in enumerate(indices):
        p = s.u32(model, 52) + 24 * j
        xyz = positions[i * 12 : i * 12 + 12]
        u, v = s.get("<2f", uv, i * 8)
        if strip is not None:
            xyz = bytes(4) + xyz[4:]
            if strip == 0 and i < 34:
                v = fp(v - 1)
        assert xyz == model[p : p + 12], (i, "position")
        assert pack("<2e", u, v) == model[p + 16 : p + 20], (i, "uv")
        if recital:
            # Original trio's horn exporter uses linear 0..128, as
            # verified independently in horn.py for the five models.
            *rgb, alpha = s.get("<4f", node[0xB0000], i * 16)
            color = bytes([round(x * 128 / 255) for x in rgb] + [round(alpha)])
        else:
            color = source_color(node, style, i)
        assert color == model[p + 20 : p + 24], (i, "vertex RGBA")
    return count


def blade_index(tag, mid):
    if tag == "frontier_tf" and 600 <= mid <= 615:
        return 0 if mid >= 608 else 1
    if tag == "frontier_db" and 501 <= mid <= 545:
        return 2 if mid % 10 in (2, 3) else 1
    if tag in ("frontier_sns", "frontier_ls") and 501 <= mid <= 512:
        return 1
    raise ValueError((tag, mid))


def coverage(image):
    # charge_aura_texture in the source port attenuates near-black texels.
    data = bytearray(image.tobytes())
    for i in range(0, len(data), 4):
        t = fp(max(0, min(1, (max(data[i : i + 3]) - 12) / 84)))
        alpha = fp(fp(t * t) * fp(3 - 2 * t))
        data[i + 3] = int(fp(data[i + 3] * alpha) + 0.5)
    return bytes(data)


def check():
    data = s.checked(s.FZ / "effect.bin", particles.EFFECT)
    refs = {}
    pixels = {}
    for block in (0, 8):
        refs[block] = list(objects(s.member(s.member(data, block), 0)))
        images = s.member(data, block + 1)
        for i in range(s.u32(images, 0)):
            pixels[block, i] = png(images, i)
    common = s.contents("frontier/common")
    checked = {}
    report = []
    for name, path, tag in ARCHIVES:
        files = s.contents(path)
        folder = "effect\\" + tag + "\\"
        before = len(report)
        for (key, kind), model in sorted(files.items()):
            leaf = key.removeprefix(folder)
            if kind != MOD or not re.fullmatch("m[0-9]+", leaf):
                continue
            mid = int(leaf[1:])
            block = 0 if mid < len(refs[0]) else 8
            source = mid if block == 0 else blade_index(tag, mid)
            info = refs[block][source]
            assert info is not None, (mid, tag)
            try:
                count = geometry(model, info, None if not block else source, tag == "twinsmod_hh")
            except AssertionError as exc:
                raise AssertionError((tag, mid, exc.args)) from exc
            mrl = files[key, MRL]
            assert s.u32(mrl, 8) == len(info[2])
            names = []
            for j, img in enumerate(info[2]):
                assert img is not None
                pos = 40 + j * 76
                atlas = mrl[pos : pos + 64].split(b"\0")[0].decode()
                names.append(atlas)
                raw = common[atlas, TEX] if (atlas, TEX) in common else files[atlas, TEX]
                masked = mid == 66 and tag.startswith("frontier_") and tag != "frontier_gs"
                if atlas in checked:
                    assert checked[atlas] == (block, img, masked, raw)
                    continue
                image = pixels[block, img]
                assert read_tex(raw) == (image.size, coverage(image) if masked else image.tobytes()), (
                    tag,
                    mid,
                    atlas,
                    block,
                    img,
                )
                checked[atlas] = (block, img, masked, raw)
            report.append(
                [
                    name,
                    tag,
                    leaf,
                    block,
                    source,
                    count,
                    len(info[2]),
                    " / ".join(map(str, info[2])),
                    " / ".join(names),
                ]
            )
        print(name, len(report) - before, "effect models,", sum(x[5] for x in report[before:]), "vertices")
    assert (
        len(checked) == 48
        and sum(pixels[b, i].width * pixels[b, i].height for b, i, _, _ in checked.values()) == 1486848
    )
    assert len(report) == 546 and sum(x[5] for x in report) == 36218
    print(
        len(checked),
        "TEX files",
        sum(pixels[b, i].width * pixels[b, i].height for b, i, _, _ in checked.values()),
        "texels",
    )
    print("Models", len(report), sum(x[5] for x in report), "vertices")
    s.csvout("武器特效模型与贴图", "武器 库 模型 FMOD组 源对象 顶点数 材质数 源图号 GU图集", report)
    return refs[0], pixels


def tint_keys(colours, meta):
    _, v, wide, rate, _, _, _ = meta
    key = s.get("<H", v, 110 if wide else 32)[0]
    return [(int(fp(s.u32(k, 0) * rate)), k[8:12]) for k in colours if k[6] == key] or [(0, bytes([255] * 4))]


def tint_at(keys, frame):
    # Several scaled source keys can fall on one tick. The last wins.
    after = next((i for i, (when, _) in enumerate(keys) if when > frame), len(keys))
    t, lo = keys[max(0, after - 1)]
    if after == len(keys) or frame <= t:
        return lo
    end, hi = keys[after]
    weight = fp((frame - t) / (end - t))
    return bytes(int(fp(a + fp((b - a) * weight)) + 0.5) for a, b in zip(lo, hi))


def tile(src, origin, cell, wrap, slide, tint):
    def address(p, size):
        return p % size if wrap else min(size - 1, max(0, p))

    a, b = (floor(p) for p in slide)
    x = origin[0] + a
    y = origin[1] + b
    fx, fy = slide[0] - a, slide[1] - b
    assert not (fx and fy)
    width, height = src.size
    w, h = cell
    if fx or fy:
        # Only 234 and 238 scroll here. Compare the blended sample before
        # byte rounding, since interpolating an already rounded PNG differs.
        out = bytearray()
        for j in range(y, y + h):
            sy = address(j, height)
            dy = address(j + int(bool(fy)), height)
            for i in range(x, x + w):
                sx = address(i, width)
                dx = address(i + int(bool(fx)), width)
                lo = src.getpixel((sx, sy))
                hi = src.getpixel((dx, dy))
                for aa, bb, c in zip(lo, hi, tint):
                    v = fp(aa + fp((fx + fy) * (bb - aa)))
                    out.append(int(fp(fp(v * c) / 255) + 0.5))
        return Image.frombytes("RGBA", cell, bytes(out))
    if wrap:
        out = Image.new("RGBA", cell)
        for i in range(-(x % width), w, width):
            for j in range(-(y % height), h, height):
                out.paste(src, (i, j))
    else:
        out = Image.new("RGBA", cell)
        out.putdata(
            [
                src.getpixel((address(i, width), address(j, height)))
                for j in range(y, y + h)
                for i in range(x, x + w)
            ]
        )
    if tint == b"\xff" * 4:
        return out
    return out.point([(x * v + 127) // 255 for v in tint for x in range(256)])


def sheet(ref, files, path, mesh, meta, colours):
    # Derive UV grid, gutters and pixels entirely from PC source data.
    objects, images = ref
    node, style, (img,) = objects[mesh]
    src = images[0, img]
    uv = [
        tuple(fp(coord * size) for coord, size in zip(coord_pair, src.size))
        for coord_pair in iter_unpack("<2f", node[0xA0000])
    ]
    origin = tuple(floor(min(a)) - 1 for a in zip(*uv))
    cell = tuple(ceil(max(a)) + 1 - b for a, b in zip(zip(*uv), origin))
    _, v, wide, rate, life, begin, windows = meta
    assert begin == 0 and windows == 1
    mode = v[108 if wide else 22]
    assert mode in (0, 2, 3)
    speed = [0.0, 0.0]
    if mode:
        axis = mode - 2
        assert not wide
        period = s.get("<i", v, 24 + 4 * axis)[0]
        speed[axis] = fp(fp(0.5 / fp(period * rate)) * src.size[axis])
    columns = isqrt(life) + 1
    rows = ceil((life + 1) / columns)
    size = cell[0] * columns, cell[1] * rows
    surface = Image.new("RGBA", size)
    model = files[path, MOD]
    assert len(uv) == s.u32(model, 12)
    for j, point in enumerate(uv):
        start = s.u32(model, 52) + 24 * j + 16
        values = [fp(fp(a - b) / c) for a, b, c in zip(point, origin, size)]
        assert model[start : start + 4] == pack("<2e", *values)
    keys = tint_keys(colours, meta)
    for age in range(life + 1):
        rgba = tint_at(keys, age) if not style[9] else b"\xff" * 4
        pixel_offset = [fp(age * value) for value in speed]
        piece = tile(src, origin, cell, not style[17], pixel_offset, rgba)
        surface.paste(piece, ((age % columns) * cell[0], (age // columns) * cell[1]))
    actual, raw = read_tex(files[path, TEX])
    assert size == actual and surface.tobytes() == raw, (path, mesh, img)
    return [path, mesh, img, life + 1, len(keys), mode, *size, size[0] * size[1]]
