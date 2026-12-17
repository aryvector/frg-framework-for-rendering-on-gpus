"""Lesson 121, Step 16: App B's sky at pixel (320, 40), worked out as camera.rgen and sky.rmiss work it out (the
README's numbers, in 32-bit floats), against the same pixel of the finished app's capture (reference-b.png, kept by
appvariants.py).  python skypixel.py > skypixel.out"""
from pathlib import Path
import numpy as np
from PIL import Image

f = np.float32
here = Path(__file__).resolve().parent
image = Image.open(here / 'reference-b.png').convert('RGB')
W, H, TAN_HALF = 640, 480, f(0.40)
HORIZON, ZENITH = np.array([0.62, 0.72, 0.84], f), np.array([0.12, 0.28, 0.66], f)


def encode(light):
    """Lesson 120's sRGB curve, as camera.rgen stores each channel."""
    light = f(min(max(light, f(0)), f(1)))
    return f(12.92) * light if light <= f(0.0031308) else f(1.055) * f(light ** f(1 / 2.4)) - f(0.055)


x, y = 320, 40
screen = np.array([x + 0.5, y + 0.5], f) / np.array([W, H], f) * f(2) - f(1)
direction = np.array([screen[0] * f(W / H) * TAN_HALF, -screen[1] * TAN_HALF, f(-1)], f)
direction /= np.linalg.norm(direction)
up = f(np.sqrt(f(min(max(direction[1] * f(2.5), f(0)), f(1)))))
sky = HORIZON * (f(1) - up) + ZENITH * up
worked = tuple(int(round(float(encode(c)) * 255)) for c in sky)
captured = image.getpixel((x, y))
print(f'pixel ({x}, {y}): direction ({direction[0]:.3f}, {direction[1]:.3f}, {direction[2]:.3f}), up {up:.3f}, '
      f'sky ({sky[0]:.3f}, {sky[1]:.3f}, {sky[2]:.3f})')
print(f'worked out: rgb{worked}')
print(f'the capture: rgb{captured}')
print('the same' if worked == captured else 'different')
