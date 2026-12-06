"""shader-specs/checks-256x4.png, for Lesson 29's second spec: 256 by 4, checks.png's two greys in squares of 4 texels,
texel (i, j) = 230 if (i div 4 + j div 4) is even, else 30.  python3 make_textures.py COURSE"""
import sys
from pathlib import Path
from PIL import Image
im = Image.new('RGBA', (256, 4))
for i in range(256):
    for j in range(4):
        g = 230 if (i // 4 + j // 4) % 2 == 0 else 30
        im.putpixel((i, j), (g, g, g, 255))
im.save(Path(sys.argv[1]) / 'shader-specs' / 'checks-256x4.png')
