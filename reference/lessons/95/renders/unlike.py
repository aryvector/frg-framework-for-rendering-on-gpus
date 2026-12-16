"""unlike.py A.png B.png: how many pixels of two pictures of one size differ in any channel, and the box they are in."""
import sys
from PIL import Image, ImageChops
a, b = (Image.open(p).convert('RGB') for p in sys.argv[1:3])
r, g, bl = ImageChops.difference(a, b).split()
# a pixel differs when any one channel does: the largest of the three differences, not their weighted sum
diff = ImageChops.lighter(ImageChops.lighter(r, g), bl).point(lambda v: 255 if v else 0)
box = diff.getbbox()
n = a.width * a.height - diff.histogram()[0]
print(f'pixels unlike the reference picture: {n} of {a.width * a.height}' + (f', within x {box[0]} to {box[2] - 1}, y {box[1]} to {box[3] - 1}' if box else ''))
