"""Recreate the private Dual Blades table set on Linux from the full workspace.

Keep the existing Relink resource overlay. A fresh directory is mandatory so
no cached source, generated table or mixed-version fragment can leak in.
"""
from contextlib import contextmanager
import argparse
import ctypes
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

from build_relink import HERE, ROOT, TABLES


class MeshAttributes:
    """Portable REasy fallback for the two packed Switch vertex streams."""
    @staticmethod
    def unpack_colors(data):
        import numpy as np
        return np.frombuffer(data, dtype=np.uint8).copy()

    @staticmethod
    def unpack_normals_tangents(data):
        import numpy as np
        vectors = np.frombuffer(data, dtype=np.int8).reshape(-1, 8)
        return ((vectors[:, :3] / 127.).flatten(), vectors[:, 3].copy(),
                (vectors[:, 4:7] / 127.).flatten(), vectors[:, 7].copy())


@contextmanager
def astc_decoder(work):
    # Use the same ASTC implementation as the Windows atlas builder.
    src = ROOT / "05_reference/MHGURecomp/runtime/nvn/astc.c"
    lib = work / "rise_astc.so"
    subprocess.run([os.environ.get("MHGU_HOST_GCC", "cc"), "-O2", "-shared",
                    "-fPIC", src, "-o", lib], check=True)
    decode = ctypes.CDLL(str(lib)).astc_decode_ldr
    decode.argtypes = [ctypes.c_char_p, *[ctypes.c_uint32] * 4, ctypes.c_bool, ctypes.c_void_p]
    decode.restype = None
    yield decode


def effect_headers(work, atlas, silk):
    import utils.native_build as native
    from unittest.mock import patch
    # Only the import needs an alternative to the Windows-only fastmesh build.
    with patch.object(native, "ensure_fastmesh", return_value=MeshAttributes):
        import effects
        import silk_fx
    with patch.object(effects, "astc_decoder", astc_decoder):
        effects.prepare(work)
    if (work / "db_effects.rgba").read_bytes() != atlas.read_bytes():
        raise ValueError("The installed atlas does not match the regenerated tables")
    # GU resolves texture references as it loads emitters. Match both the
    # decompressed members and their order across zlib versions.
    silk_fx.build(work)
    fresh = work / "RiseDualBlades/romfs/nativeNX/arc/rise_db/silk.arc"
    expected = silk_fx.entries(fresh.read_bytes())
    current = silk_fx.entries(silk.read_bytes())
    if current != expected or list(current) != list(expected):
        raise ValueError("Different wire effect bank or member order")


def check_w11(fresh, overlay, lmt):
    """Compare the two modified W11 members. Permit only translation roundoff."""
    from arc_pack import parse
    import numpy as np
    def fields(path):
        version, rows = parse(path)
        if version != 17:
            raise ValueError(path)
        return {row["name"].replace(chr(92), "/"): zlib.decompress(row["blob"])
                for row in rows}
    new, current = fields(fresh), fields(overlay)
    hit, motion = "player/hit/pl_we11_hitsize", "player/mot/w11/w11"
    if set(current) != {hit, motion} or new[hit] != current[hit]:
        raise ValueError("Different Dual Blades overlay or hit geometry")
    a, b = new[motion], current[motion]
    if len(a) != len(b) or lmt.anims(a) != lmt.anims(b):
        raise ValueError("Different Dual Blades motion slots")
    mask = np.zeros(len(a) // 4, dtype=bool)
    for header in lmt.anims(a):
        if not header:
            continue
        start, count = struct.unpack_from("<II", a, header)
        for track in range(start, start + count * lmt.TRACK, lmt.TRACK):
            if a[track:track+2] != b"\x03\x01":
                continue
            size, buf = struct.unpack_from("<II", a, track + 8)
            # Only the three XYZ values of each 16-byte sample and reference.
            mask[(track+16)//4:(track+28)//4] = True
            if buf:
                mask[buf//4:(buf+size)//4].reshape(-1, 4)[:, :3] = True
    x, y = (np.frombuffer(data, dtype="<u4") for data in (a, b))
    changed = x != y
    if np.any(changed & ~mask):
        raise ValueError("Unexpected changes to W11 track data")
    left, right = (data[changed].view("<f4") for data in (x, y))
    # Linux/Windows scalar math may differ by one float step or near zero.
    equal = (np.abs(left - right) <= 1e-10) | (np.nextafter(left, right) == right)
    if not np.all(np.isfinite(left) & np.isfinite(right) & equal):
        raise ValueError("Translation data differs beyond float rounding")
    print("Matched W11 overlay, translation roundoff values:", len(left))


def prepare(out, resources):
    if out.exists() or out.is_symlink():
        raise FileExistsError(out)
    if not __debug__:
        raise RuntimeError("Asset validation requires Python assertions")
    work = Path(tempfile.mkdtemp(prefix="db-assets-", dir=out.parent))
    arc = resources / "mods/RiseDualBlades/romfs/nativeNX/arc"
    # Resolve the Linux extension before REasy adds its own Windows module path.
    import mmh3
    if not hasattr(mmh3, "hash"):
        raise ImportError("Install mmh3 in the Linux Python environment")
    import source
    import motions
    import port
    import signals
    source.unpack(work)
    source.emit(work)
    motions.generate(work, True)
    check_w11(work / "RiseDualBlades/romfs" / motions.REL,
              arc / "player/quest/w11.arc", motions.bm.gu_lmt)
    signals.tracks(work)
    signals.camera(work)
    signals.voices(work, reuse=arc / "rise_db/actions.arc")
    effect_headers(work, resources / "runtime_mods/rise-db/effects.rgba", arc / "rise_db/silk.arc")
    sys.path.insert(0, str(HERE.parent))
    import build_scroll_hud as gui
    gui.write_scroll_hud(work / "hm_scroll_source.h", guide_back=False, item_wheel=False)
    port.whet_glyph(work)
    port.asset_headers(work)
    result = work / "inputs"
    result.mkdir()
    for name in (*TABLES, "db_effects.rgba"):
        shutil.copyfile(work / name, result / name)
    result.rename(out)
    print("Private build inputs", out)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("output", type=Path, help="New directory in an isolated build run")
    p.add_argument("--resources", type=Path, default=ROOT / "Windows-MHGUXX-Relink",
                   help="Read-only resource root with the matching Dual Blades overlay")
    args = p.parse_args()
    prepare(args.output.absolute(), args.resources.resolve())
