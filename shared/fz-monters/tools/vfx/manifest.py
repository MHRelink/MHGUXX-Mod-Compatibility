"""Review Relink EFKE roots and their PNG dependencies before packing."""
from hashlib import sha256
import json
from pathlib import Path
from struct import unpack_from
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TREE = ROOT / 'assets/vfx/effects'


def main():
    reviewed = json.loads((ROOT / 'tests/expected-vfx.json').read_bytes())
    expected = {k.removeprefix('effects/'): v for k, v in reviewed.items() if k.startswith('effects/')}
    inventory = {}
    for file in TREE.rglob('*'):
        if file.is_symlink():
            raise ValueError(f'Unexpected symlink {file}')
        if file.is_file():
            inventory[file.relative_to(TREE).as_posix()] = sha256(file.read_bytes()).hexdigest()
    if expected != inventory:
        raise ValueError([k for k in expected.keys() | inventory.keys() if expected.get(k) != inventory.get(k)])
    for port in range(6):
        folder = TREE / str(port)
        effect, = folder.glob('*.efkefc')
        raw = effect.read_bytes()
        if unpack_from('<4sI4sI4sI',raw) != (b'EFKE',1,b'BIN_',len(raw)-16,b'SKFE',1810):
            raise ValueError(f'Unexpected Effekseer format in {effect}')
        # SKFE 1810 stores a count and zero-terminated UTF-16LE color paths.
        count, = unpack_from('<I', raw, 24)
        pos = 28
        textures = []
        for _ in range(count):
            length, = unpack_from('<I', raw, pos)
            pos += 4
            name = raw[pos:pos+length*2].decode('utf-16-le')
            if not name.endswith('\0'):
                raise ValueError(effect)
            textures.append(name[:-1])
            pos += length*2
        if sorted(textures) != sorted(p.name for p in folder.glob('*.png')):
            raise ValueError(f'Incorrect texture references in {effect}')
        for name in textures:
            with Image.open(folder/name) as image:
                if image.mode != 'RGBA' or not image.getchannel('A').getbbox():
                    raise ValueError(name)
    print(f'PASS Effekseer files | {len(inventory)} files, 6 effects, 14 texture references')


if __name__ == '__main__':
    main()
