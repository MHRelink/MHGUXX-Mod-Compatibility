"""Workspace layout and Clang driver shared by the Relink WASM controllers."""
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
UNIFIED = os.getenv('FZ_UNIFIED') == '1'
RUNTIME = BUILD / ('parts' if UNIFIED else 'runtime_mods')
SDK = ROOT / 'vendor' / 'relink'
RELINK = Path(os.environ['FZ_RELINK_SOURCE']).resolve() if os.getenv('FZ_RELINK_SOURCE') else None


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


CFLAGS = ['--target=wasm32', '-std=c17', '-Oz', '-ffreestanding', '-nostdlib',
          '-Wall', '-Wextra', '-Werror']


def includes(out, relink):
    # Generated voice.h is a monster sound bank. Relink also has runtime/voice.h.
    paths = [relink/'runtime', relink/'sdk/runtime-mod/wasm'] if relink else [SDK]
    return ['-iquote', out, *(arg for path in paths for arg in ('-I', path))]


def compile_object(source, out, relink):
    obj = out/'controller.o'
    subprocess.run([find_clang(), *CFLAGS, '-DFZ_UNIFIED', *includes(out, relink),
                    '-c', source, '-o', obj], check=True)
    return obj


def compile_controller(source, out, wasm):
    if UNIFIED:
        compile_object(source, out, RELINK)
    else:
        shutil.copyfile(source.with_name('mod.ini'), wasm.with_name('mod.ini'))
        compile_guest(source, out, wasm)


def compile_guest(source, out, wasm, *, objects=(), relink=RELINK):
    clang = find_clang()
    version = subprocess.check_output([clang, '--version'], text=True).splitlines()[0]
    # Distro Clang may request a versioned wasm-ld outside a relocated SDK.
    bin_dir = Path(shutil.which(clang) or clang).absolute().parent
    linker = shutil.which('wasm-ld', path=str(bin_dir))
    link_flags = ['-fuse-ld=' + linker] if linker else []
    flags = [*CFLAGS, '-Wl,--no-entry,--export-memory,--strip-all']
    if objects:
        flags.append('-DFZ_UNIFIED')
    subprocess.run([clang, *flags, *link_flags, *includes(out, relink),
                    source, *objects, '-o', wasm], check=True)
    raw = wasm.read_bytes()
    if not raw.startswith(b'\0asm\x01\0\0\0') or raw.count((out/'content.json').read_bytes()) != 1:
        raise ValueError(f'Invalid WASM or wrong embedded content in {wasm.name}')
    report = dict(compiler=version, linker='wasm-ld', flags=flags, wasm_sha256=sha256(raw).hexdigest())
    (out/'toolchain.json').write_bytes((json.dumps(report, indent=2)+'\n').encode())
    print('WASM', wasm.name, version, len(raw), 'bytes', flush=True)
