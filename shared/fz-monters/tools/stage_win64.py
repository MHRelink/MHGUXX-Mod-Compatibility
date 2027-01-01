"""Assemble an isolated Windows payload from a clean WASM build and three linked DLLs."""
from pathlib import Path
import configparser
import shutil
import sys


def stage(build: Path, target: Path):
    source = build / 'runtime_mods'
    if target.exists():
        raise FileExistsError(f'Choose a new, empty destination: {target}')
    shutil.copytree(source, target)
    for mod, lib in [('hypnoc-forest', 'hypnoc.dll'), ('mhfz-em140', 'shiginryu.dll'), ('mhfz-em150', 'toa.dll')]:
        directory = target / mod
        ini = directory / 'mod.ini'
        cfg = configparser.ConfigParser(interpolation=None)
        cfg.read_string(ini.read_text(encoding='utf-8-sig'))
        section = cfg['mod']
        if section['id'] != mod or section['kind'] != 'wasm':
            raise ValueError(f'Unexpected source module: {mod}')
        wasm = section.pop('wasm')
        if wasm not in ('mod.wasm', 'shiginryu.wasm', 'toa.wasm'):
            raise ValueError(f'Unexpected entry point: {wasm}')
        (directory / wasm).unlink()
        shutil.copyfile(build / 'win64' / lib, directory / lib)
        section.update(kind='native', native=lib, native_windows_x86_64=lib,
                       native_abi_min='17', native_abi_max='17')
        # Match the original order and CRLF without an extra blank section.
        ini.write_bytes(('[mod]\r\n' + ''.join(f'{k} = {v}\r\n' for k, v in section.items())).encode('utf-8'))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: stage_win64.py BUILD_DIR NEW_RUNTIME_MODS_DIR')
    stage(Path(sys.argv[1]), Path(sys.argv[2]))
