"""Crop Frontier particle sprites for the six Relink Effekseer groups."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]/'assets/vfx'
# Boundaries are the UV islands of the unscaled Frontier sheets.
TILES = {
    'flake': ('em150-t0', (0,96,32,128)),
    'chip': ('em150-t0', (32,96,64,128)),
    'frost': ('em150-t2', (94,64,128,96)),
    'snow': ('em150-t0', (0,10,64,64)),
    'spray': ('em140-t3', (64,64,128,128)),
    'streak': ('em140-t3', (0,32,64,64)),
    'shine': ('em140-t3', (32,64,64,96)),
    'cloud': ('em074-t0', (0,0,64,64)),
    'drift': ('em074-t0', (64,0,128,32)),
    'swirl': ('em074-t0', (64,64,128,128)),
    'dust': ('em074-t0', (0,64,64,128)),
}
GROUPS = (
    ('flake','chip','frost'), ('snow','frost'),
    ('spray','shine'), ('streak','shine'),
    ('cloud','dust','swirl'), ('drift','dust'),
)


def build(destination=ROOT/'effects'):
    for port, group in enumerate(GROUPS):
        folder=destination/str(port)
        folder.mkdir(parents=True,exist_ok=True)
        for name in group:
            sheet,box=TILES[name]
            with Image.open(ROOT/'source'/(sheet+'.png')) as image:
                tile=image.convert('RGBA').crop(box)
            # Transparent padding isolates the border under linear sampling.
            padded=Image.new('RGBA',(tile.width+4,tile.height+4),(255,255,255,0))
            padded.paste(tile,(2,2))
            padded.save(folder/(name+'.png'),compress_level=9)


if __name__=='__main__':
    build()
