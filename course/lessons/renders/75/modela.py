"""App A's bodies at a time t, worked out on the CPU from the README's chain, and the colour the capture has at the
pixel under each centre: python modela.py CAPTURE [t], CAPTURE a PNG of App A's frame t (512 by 512). Needs Pillow.
Prints one line a body."""
import math, sys
from PIL import Image

CHAIN = [('the sun', 0, 34, 0.0, 0.0, 0xFFC94A), ('the planet', 150, 18, 0.4, 0.011, 0x4FA3FF),
         ('its moon', 58, 10, 2.0, -0.047, 0xE5E9F0), ("the moon's moon", 24, 6, 4.0, 0.13, 0xFF6B6B),
         ('the last', 11, 3, 1.0, -0.29, 0xA3E635)]


def centres(t, middle=(256.0, 256.0)):
    x, y = middle
    out = []
    for _, orbit, _, phase, speed, _ in CHAIN:
        a = phase + speed * t
        x, y = x + orbit * math.cos(a), y + orbit * math.sin(a)
        out.append((x, y))
    return out


if __name__ == '__main__':
    image = Image.open(sys.argv[1]).convert('RGB')
    t = float(sys.argv[2]) if len(sys.argv) > 2 else 59.0
    print(f'App A at time {t:g}: each body\'s centre, its colour, and the capture at that pixel')
    for (name, *_, colour), (x, y) in zip(CHAIN, centres(t)):
        want = ((colour >> 16) & 255, (colour >> 8) & 255, colour & 255)
        got = image.getpixel((int(x), int(y)))
        print(f'    {name:16s} ({x:7.2f}, {y:7.2f})  colour {want}  the capture at ({int(x)}, {int(y)}): {got}'
              f'{"  the same" if got == want else "  DIFFERENT"}')
    # The trail check's box, as shadertool's region mean reads it: (r + g + b) / 3 / 255, averaged.
    x0, y0, x1, y1 = 380, 130, 480, 190
    total = sum(sum(image.getpixel((x, y))) for x in range(x0, x1) for y in range(y0, y1))
    print(f'    the box ({x0}, {y0}) to ({x1}, {y1}) of the capture: mean brightness {total / 3 / 255 / ((x1 - x0) * (y1 - y0)):.4f};'
          f' the sky alone (10, 14, 31): {(10 + 14 + 31) / 3 / 255:.4f}')
