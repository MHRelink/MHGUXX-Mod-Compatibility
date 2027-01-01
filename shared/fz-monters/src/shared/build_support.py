"""Workspace layout and Clang driver shared by the three independent WASM guests."""
import json
import os
import shutil
import subprocess
from hashlib import sha256
from pathlib import Path

if not __debug__:
    raise SystemExit('Enable Python assertions. Do not use -O.')
ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'assets'
NATIVE = ASSETS / 'templates'
BUILD = Path(os.getenv('FZ_BUILD', ROOT / 'build')).resolve()
RUNTIME = BUILD / 'runtime_mods'
SDK = ROOT / 'vendor' / 'relink'


def checked(path, digest):
    data = path.read_bytes()
    if sha256(data).hexdigest() != digest:
        raise ValueError(f'Input differs from reviewed resource: {path}')
    return data


def int_keys(obj):
    """Restore the integer keys (clip, row, slot, etc.) of reviewed JSON exports."""
    return {int(k) if k.isdecimal() else k: v for k, v in obj.items()}


def find_clang():
    if os.environ.get('CLANG'):
        return os.environ['CLANG']
    for name in ('clang', 'clang-21', 'clang-20', 'clang-19', 'clang-18'):
        if driver := shutil.which(name):
            return driver
    ndk = os.environ.get('ANDROID_NDK_HOME', os.environ.get('ANDROID_NDK_ROOT'))
    if ndk:
        for f in sorted(Path(ndk).glob('toolchains/llvm/prebuilt/*/bin/clang*')):
            if f.name in ('clang', 'clang.exe'):
                return str(f)
    raise SystemExit('Set CLANG to a Clang installation with the wasm32 target and wasm-ld.')


def compile_guest(source, out, wasm):
    clang = find_clang()
    version = subprocess.check_output([clang, '--version'], text=True).splitlines()[0]
    # Distro Clang may request a versioned wasm-ld outside a relocated SDK.
    bin_dir = Path(shutil.which(clang) or clang).absolute().parent
    linker = shutil.which('wasm-ld', path=str(bin_dir))
    link_flags = ['-fuse-ld=' + linker] if linker else []
    flags = ['--target=wasm32', '-std=c17', '-Oz', '-ffreestanding', '-nostdlib',
             '-Wall', '-Wextra', '-Werror', '-Wl,--no-entry,--export-memory,--strip-all']
    subprocess.run([clang, *flags, *link_flags, '-I', SDK, '-I', out, source, '-o', wasm], check=True)
    raw = wasm.read_bytes()
    if not raw.startswith(b'\0asm\x01\0\0\0') or raw.count((out/'content.json').read_bytes()) != 1:
        raise ValueError(f'Invalid WASM or wrong embedded content in {wasm.name}')
    report = dict(compiler=version, linker='wasm-ld', flags=flags, wasm_sha256=sha256(raw).hexdigest())
    (out/'toolchain.json').write_bytes((json.dumps(report, indent=2)+'\n').encode())
    print('WASM', wasm.name, version, len(raw), 'bytes', flush=True)
