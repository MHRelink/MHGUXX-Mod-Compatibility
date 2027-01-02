"""Build the shared sleep atlas from the original em074/em078/em082 sheet."""
from functools import cache

from PIL import Image
from build_support import ASSETS, checked

SIDE = 128
SHEET = ASSETS/'vfx/source/em074-t0.png'
# The three t0 sheets have identical alpha, including the smoke, pinpoints
# and spiral. Only the RGB values of transparent texels differ in em078.
MASKS = ((0,0,64,64), (64,0,128,32), (0,64,64,128), (64,64,128,128))


@cache
def atlas():
    import io
    data = checked(SHEET, '944f41949c7661e2b21ae9452e9f8b949f42ea4acc9382377769e69f4060c6b5')
    sheet = Image.open(io.BytesIO(data)).convert('RGBA').getchannel('A')
    image = Image.new('L', (2*SIDE,2*SIDE))
    for i, box in enumerate(MASKS):
        # Leave the one-pixel filtering footprint on each side inside the
        # transparent gutter. Preserve the source coverage, even on sparks.
        patch = sheet.crop(box).resize((SIDE-6,SIDE-6), Image.Resampling.LANCZOS)
        image.paste(patch, (3+(i&1)*SIDE,3+(i>>1)*SIDE))
    return image.tobytes()


def header():
    data=atlas()
    lines=[','.join(map(str,data[i:i+64])) for i in range(0,len(data),64)]
    return (f'enum {{ MIST_SIDE={2*SIDE} }};\n'
            'static const unsigned char vapor[MIST_SIDE*MIST_SIDE]={\n'+',\n'.join(lines)+'\n};\n')
