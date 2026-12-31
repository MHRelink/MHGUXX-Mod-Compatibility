"""Compare original blade width channels and texture data."""

from . import reference as s

TEX, MOD, MRL = 0x241F5DEB, 0x58A15856, 0x2749C8A8


def linear(texture):
    assert s.get("<4sIIBBHI", texture) == (b"TEX\0", 0x200080A0, 1 + 64 * 64 + (64 << 19), 1, 7, 1, 16384)
    assert len(texture) == 16408 and s.u32(texture, 20) == 0
    for y in range(64):
        row = bytearray()
        for x in range(0, 256, 16):
            p = (
                24
                + 512 * (x // 64 * 8 + y // 8)
                + (x % 64 // 32) * 256
                + (y % 8 // 2) * 64
                + (x % 32 // 16) * 32
                + (y % 2) * 16
            )
            row.extend(texture[p : p + 16])
        yield bytes(row)


def source(files, foot):
    id = 608 if foot else 600
    path = r"effect\frontier_tf" + "\\"
    name = path + "m" + str(id)
    mod = files[name, MOD]
    mat = files[name, MRL]
    for j in range(8):
        copy = path + "m" + str(id + j)
        assert files[copy, MOD] == mod and files[copy, MRL] == mat
    assert mat[:4] == b"MRL\0" and s.u32(mat, 116) == 0x23BAF188  # SRC_ALPHA, INV_SRC_ALPHA
    atlas = mat[40:104].split(b"\0")[0].decode()
    assert atlas == path + "blade_atlas" + str(int(not foot))
    assert mod[:4] == b"MOD\0" and s.u32(mod, 12) == 48 and s.u32(mod, 24) == 24 * 48
    index = s.get("<%dH" % s.u32(mod, 16), mod, s.u32(mod, 56))
    # The two foot strips share a pair at their seam, cover all 46 triangles.
    assert list(index) == ([*range(14, 48), 65535, *range(16), 65535] if foot else [*range(48), 65535])
    vertices = [s.get("<f4x2e4B", mod, s.u32(mod, 52) + 24 * i + 8) for i in range(48)]
    return vertices, list(linear(files[atlas, TEX]))


def check(files):
    """Check both blade strips against the FZ reference."""
    from io import BytesIO
    from PIL import Image

    data = (s.FZ / "effect.bin").read_bytes()
    fmod = s.member(s.member(data, 8), 0)
    images = s.member(data, 9)
    # FMOD vertex blocks and the original bone-18 seam. FZ stores X as
    # bind-pose spacing, Z as the width used by 81F8B4F8.
    for foot, (off, n) in enumerate(((3740, 48), (332, 50))):
        points, image = source(files, foot)
        assert s.get("<II", fmod, off - 8) == (n, 12 + 12 * n)
        raw = [s.get("<f", fmod, off + 12 * i + 8)[0] for i in range(n)]
        if foot:
            raw = raw[34:48] + raw[:34]
        assert raw == [row[0] for row in points]
        with Image.open(BytesIO(s.member(images, 1 - foot))) as png:
            assert png.size == (64, 64) and png.convert("RGBA").tobytes() == b"".join(image)
    print("w11 blade strips matched both PC FMOD width channels, 96 vertices, 8192 RGBA texels")
