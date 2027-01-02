"""Build the single graded GU 1.4.0 Runtime Mods test package."""
from pathlib import Path
import argparse
import csv
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import build
from newtype.link import integrate
from newtype.catalog import BASELINE, asset_dir, retired_ids
from newtype.resources import update_resources

VERSION = "0.10.0-test.4"


def skill_index():
    """Only IDs accepted by the public parser. Keep game effects out of this list."""
    source = asset_dir() / "对照清单" / "技能对照.csv"
    entries = {203: ["胴系统倍加", 1]}
    with source.open(encoding="utf-8-sig", newline="") as file:
        rows = csv.reader(file)
        next(rows)
        for row in rows:
            tree = int(row[0])
            entries.setdefault(tree, [row[1], 0])[1] += 1
    buffer = io.StringIO(newline="")
    writer = csv.writer(buffer)
    writer.writerow(["tree", "技能树", "单件可配置最高等级"])
    for key, (name, level) in sorted(entries.items()):
        writer.writerow([key, name, level])
    return buffer.getvalue().encode("utf-8-sig")


def instructions(root):
    # Keep the examples opt-in. Installing the ZIP alone must never alter the
    # defaults or enable another author's sample equipment.
    (root / "测试说明.txt").write_bytes((HERE / "说明.txt").read_bytes())
    (root / "装备配置说明.md").write_bytes((HERE / "装备配置说明.md").read_bytes())
    (root / "技能树索引.csv").write_bytes(skill_index())
    examples = root / "examples"
    examples.mkdir(exist_ok=True)
    for name in ("armor_levels.json", "weapon_levels.json"):
        (examples / name).write_bytes((HERE / "examples" / name).read_bytes())


def package(root):
    prefix = build.PREFIX
    source = asset_dir()
    # Only the 39 release inputs are eligible, even if a user has placed
    # extra files in their own asset directory. Verify before compilation.
    members = json.loads((HERE.parent / "members.json").read_text(encoding="utf-8"))
    inputs = [n for n in members if n not in (build.WASM, build.MANIFEST)]
    if not source.is_dir():
        raise ValueError("Set GRADED_ASSETS to the exported assets directory containing levels-free/")
    assets = build.read_assets(source.parent, BASELINE, inputs, dev=False)
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        wat = work / 'graded.wat'
        wasm = work / 'graded.wasm'
        registry = work / 'gu_levels_rm.json'
        wat.write_text(integrate(build.assemble_source(BASELINE), registry_out=registry), encoding='utf-8')
        subprocess.run(["wat2wasm", wat, "-o", wasm], check=True)
        subprocess.run(["wasm-validate", wasm], check=True)
        ini = (HERE.parent / BASELINE / 'mod.ini').read_text(encoding='utf-8')
        ini = '\n'.join(
            'name = 分级装饰品｜测试版' if line.startswith('name = ') else
            'wasm = graded.wasm' if line.startswith('wasm = ') else
            f'version = {VERSION}' if line.startswith('version = ') else line
            for line in ini.splitlines()
        ) + '\n'
        files = {name: data for name, data in assets.items()
                 if name.startswith(prefix) and name not in (prefix + "recipes.bin", prefix + "gu_levels_rm.json")}
        files[prefix + registry.name] = registry.read_bytes()
        files[prefix + 'secret.json'] = (work/'secret.json').read_bytes()
        files[prefix + 'LICENSE-mhgu-ui.txt'] = (HERE/'vendor/mhgu-ui/LICENSE').read_bytes()
        files[prefix + 'NOTICE-mhgu-mods.txt'] = (HERE/'NOTICE').read_bytes()
        files[build.MANIFEST] = ini.encode()
        files[prefix + wasm.name] = wasm.read_bytes()
        update_resources(files, prefix, retired_ids(source))
        allow = ("romfs/", "levels.bin", "graded.wasm", "LICENSE", "LICENSE-mhgu-ui.txt", "NOTICE-mhgu-mods.txt",
                 "mod.ini", "secret.json", "gu_levels_rm.json")
        if any(not n.startswith(prefix) or not n[len(prefix):].startswith(allow) for n in files):
            raise ValueError('unexpected package member')
        dest = root / f'分级装饰品-{VERSION}.zip'
        with zipfile.ZipFile(dest.with_suffix('.part'), 'w') as archive:
            for name, data in sorted(files.items()):
                info = zipfile.ZipInfo(name, (2027, 1, 2, 0, 0, 0))
                info.external_attr = 0o100644 << 16
                archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        with zipfile.ZipFile(dest.with_suffix('.part')) as archive:
            if archive.testzip() or len(archive.namelist()) != len(files):
                raise ValueError('unexpected ZIP contents')
        dest.with_suffix('.part').replace(dest)
        print(f"{dest.name}    {len(files)} files    {len(files[prefix + wasm.name])} WASM bytes")
        return dest


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, required=True, help='local output folder outside the source tree')
    root = parser.parse_args().out.resolve()
    root.mkdir(exist_ok=True, parents=True)
    os.environ.pop('GRADED_DIAG', None)
    dest = package(root)
    (root/'SHA256SUMS.txt').write_text(
        hashlib.sha256(dest.read_bytes()).hexdigest()+'  '+dest.name+'\n', encoding='utf-8')
    instructions(root)
    print(root)


if __name__ == '__main__':
    main()
