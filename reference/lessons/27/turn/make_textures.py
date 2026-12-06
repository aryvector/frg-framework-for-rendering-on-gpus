"""shader-specs/texels-6x4.png, for Lessons 27 and 28's second specs: 6 by 4, the texel in column i, row j is
rgb(16 + 32 i, 16 + 32 j, 96), alpha 255, the same rule as texels.png.  python3 make_textures.py COURSE"""
import sys
from pathlib import Path
from PIL import Image
im = Image.new('RGBA', (6, 4))
for i in range(6):
    for j in range(4): im.putpixel((i, j), (16 + 32 * i, 16 + 32 * j, 96, 255))
im.save(Path(sys.argv[1]) / 'shader-specs' / 'texels-6x4.png')
