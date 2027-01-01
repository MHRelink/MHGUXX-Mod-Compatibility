"""Assemble gu-levels from WAT. Only optional packaging uses local resources."""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parent
VARIANTS = json.loads((ROOT / "release.json").read_text(encoding="utf-8"))
SECTIONS = ("frame", "skills", "combat", "weapons", "shop", "craft", "sigils",
            "menu", "save", "registry")
PREFIX = "runtime_mods/gu-levels/"
WASM = PREFIX + "points.wasm"
MANIFEST = PREFIX + "mod.ini"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def verify(data, expected, name):
    actual = hashlib.sha256(data).hexdigest()
    require(actual == expected, f"{name}: expected {expected}, got {actual}")


def assemble_source(variant):
    folder = ROOT / variant
    paths = [ROOT / "rm.wat", *(folder / f"{name}.wat" for name in SECTIONS)]
    paths.extend([ROOT / "exports.wat", folder / "data.wat"])
    parts = [path.read_text(encoding="utf-8") for path in paths]
    return "(module\n" + "\n".join(parts) + ")\n"


def uleb(value):
    out = bytearray()
    while value >= 128:
        out.append((value & 127) | 128)
        value >>= 7
    out.append(value)
    return bytes(out)


def read_size(data, pos):
    """Read an unsigned 32-bit WebAssembly section or body length."""
    value = 0
    for shift in range(0, 35, 7):
        require(pos < len(data), "truncated LEB128 length")
        byte = data[pos]
        pos += 1
        value |= (byte & 127) << shift
        if byte < 128:
            require(value < 2**32, "LEB128 length overflow")
            return value, pos
    raise ValueError("invalid LEB128 length")


def read_chunk(data, pos):
    length, start = read_size(data, pos)
    end = start + length
    require(end <= len(data), "truncated WebAssembly section or body")
    return data[start:end], end


def pad_body(body, events):
    """Restore redundant sign/zero-extension bytes at known LEB128 ends."""
    result = bytearray()
    start = 0
    for offset, extra, fill in events:
        require(start <= offset < len(body) and body[offset] < 128,
                "bad or unordered LEB128 offset")
        require(1 <= extra <= 4 and fill in (0, 127), "bad LEB128 padding")
        result.extend(body[start:offset])
        result.append(body[offset] | 128)
        result.extend(bytes([fill | 128]) * (extra - 1))
        result.append(fill)
        start = offset + 1
    result.extend(body[start:])
    return bytes(result)


def restore_release(compact, layout):
    """Only the code section differs between a compact build and 0.9.28."""
    require(compact[:8] == b"\0asm\1\0\0\0", "unexpected WebAssembly header")
    pos = 8
    while pos < len(compact):
        section = compact[pos]
        payload, end = read_chunk(compact, pos + 1)
        if section == 10:
            count, cursor = read_size(payload, 0)
            require(count == len(layout), "wrong function count for layout")
            result = bytearray(uleb(count))
            for events in layout:
                body, cursor = read_chunk(payload, cursor)
                padded = pad_body(body, events)
                result.extend(uleb(len(padded)))
                result.extend(padded)
            require(cursor == len(payload), "trailing data in code section")
            return compact[:pos + 1] + uleb(len(result)) + result + compact[end:]
        pos = end
    raise ValueError("missing WebAssembly code section")


def compile_variant(variant, out, dev):
    folder = ROOT / variant
    release = VARIANTS[variant]
    out.mkdir()
    wat, binary = out / "points.wat", out / "points.wasm"
    wat.write_text(assemble_source(variant), encoding="utf-8", newline="\n")
    manifest = (folder / "mod.ini").read_text(encoding="utf-8").encode()
    subprocess.run(["wat2wasm", wat, "-o", binary], check=True)
    if not dev:
        compact = binary.read_bytes()
        verify(compact, release["compact_sha256"], f"{variant} compact WASM (use --dev for edits)")
        verify(manifest, release["manifest_sha256"], f"{variant} mod.ini (use --dev for edits)")
        layout = json.loads((folder / "layout.json").read_text(encoding="utf-8"))
        wasm = restore_release(compact, layout)
        verify(wasm, release["wasm_sha256"], f"{variant} release WASM")
        binary.write_bytes(wasm)
    subprocess.run(["wasm-validate", binary], check=True)
    (out / "mod.ini").write_bytes(manifest)
    return {WASM: binary.read_bytes(), MANIFEST: manifest}


def read_assets(base, variant, names, dev):
    """Use only the named resources. Never copy a prebuilt module or manifest."""
    release = VARIANTS[variant]
    folder = base / variant
    if folder.is_dir():
        files = {name: (folder / name).read_bytes() for name in names}
    else:
        package = base / release["package"]
        verify(package.read_bytes(), release["package_sha256"], package.name)
        with zipfile.ZipFile(package) as src:
            files = {name: src.read(name) for name in names}
    if not dev:
        digest = hashlib.sha256()
        for name, data in files.items():
            digest.update(name.encode() + b"\0" + hashlib.sha256(data).digest())
        require(digest.hexdigest() == release["assets_sha256"],
                f"{variant}: resources differ from 0.9.28 (use --dev for edits)")
    return files


def package_variant(variant, output, built, args):
    members = json.loads((ROOT / "members.json").read_text(encoding="utf-8"))
    require(len(members) == len(set(members)) == 41 and built.keys() <= set(members),
            "unexpected 0.9.28 package layout")
    for name in members:
        require(not any(c in name for c in "\\:") and not {"", ".", ".."}.intersection(name.split("/")),
                f"unsafe package member {name!r}")
    assets = read_assets(args.assets, variant, [n for n in members if n not in built], args.dev)
    if args.export_assets:
        for name, data in assets.items():
            path = output / "assets" / variant / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    files = assets | built
    release = VARIANTS[variant]
    filename = f"gu-levels-{variant}-dev.zip" if args.dev else release["package"]
    dest = output / "packages" / filename
    dest.parent.mkdir(exist_ok=True)
    with zipfile.ZipFile(dest, "x") as archive:
        for name in members:
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, files[name], compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(dest) as archive:
        require(archive.namelist() == members and all(archive.read(n) == files[n] for n in members),
                f"{filename}: package verification failed")
    if not args.dev and hashlib.sha256(dest.read_bytes()).hexdigest() != release["package_sha256"]:
        print(f"{filename}: all 41 entries match, compressed ZIP bytes differ")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, type=Path, help="new output directory")
    parser.add_argument("--variant", choices=VARIANTS, help="default: both standalone variants")
    parser.add_argument("--dev", action="store_true", help="compile edits without 0.9.28 layout or hashes")
    parser.add_argument("--assets", type=Path, help="package with local release ZIPs or exported asset folders")
    parser.add_argument("--export-assets", action="store_true", help="also save editable resources under OUT/assets")
    args = parser.parse_args()
    if args.export_assets and not args.assets:
        parser.error("--export-assets requires --assets")
    out = args.out.resolve()
    if out.exists() or out.is_relative_to(ROOT):
        parser.error("choose a new output directory outside the source tree")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        stage = Path(temp) / "build"
        stage.mkdir()
        for variant in ([args.variant] if args.variant else VARIANTS):
            built = compile_variant(variant, stage / variant, args.dev)
            if args.assets:
                package_variant(variant, stage, built, args)
            print(variant, hashlib.sha256(built[WASM]).hexdigest())
        checksums = [f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(stage).as_posix()}\n"
                     for p in sorted(stage.rglob("*")) if p.is_file()]
        (stage / "SHA256SUMS.txt").write_text("".join(checksums), encoding="utf-8", newline="\n")
        stage.rename(out)
    print("Verified", out)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError, zipfile.BadZipFile, KeyError) as error:
        raise SystemExit(f"gu-levels build failed: {error}") from error
