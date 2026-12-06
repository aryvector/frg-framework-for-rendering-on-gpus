"""unlike.py A.png B.png: how many pixels of two pictures of one size differ in any channel, and the box they are in."""
import sys
from PIL import Image, ImageChops
a, b = (Image.open(p).convert('RGB') for p in sys.argv[1:3])
diff = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v else 0)
box = diff.getbbox()
n = a.width * a.height - diff.histogram()[0]
print(f'pixels unlike the reference picture: {n} of {a.width * a.height}' + (f', within x {box[0]} to {box[2] - 1}, y {box[1]} to {box[3] - 1}' if box else ''))
