#!/usr/bin/env python3
r"""App B's picture on the CPU: the same keys (PCG32, as Common/CpuRandom.hpp makes them), the same eight stable splits,
each band painted as the shader paints it, the frame in the verdict's colour. Compares with a capture at every pixel.
    python model64b.py CAPTURE.png [seed]
RunApps.bat 64b writes its capture to Apps\64b\Output\RunApps\capture.png in your course folder."""
import sys
from PIL import Image

M64 = (1 << 64) - 1
class CpuRandom:
    def __init__(self, seed, stream=0xda3e39cb94b95bdb):
        self.inc = ((stream << 1) | 1) & M64; self.state = 0
        self.next(); self.state = (self.state + seed) & M64; self.next()
    def next(self):
        old = self.state
        self.state = (old * 6364136223846793005 + self.inc) & M64
        xs = (((old >> 18) ^ old) >> 27) & 0xFFFFFFFF
        rot = old >> 59
        return ((xs >> rot) | (xs << ((-rot) & 31))) & 0xFFFFFFFF
    def below(self, bound):
        threshold = ((1 << 32) - bound) % bound
        while True:
            r = self.next()
            if r >= threshold: return r % bound

BARS, BAND, BG = 256, 52, (18, 20, 28)
GREEN = (0x2E, 0x9E, 0x5B)

def keys_for(seed):
    r = CpuRandom(seed); return [r.below(256) for _ in range(BARS)]

def passes(keys):
    """Each band's (key, from) at each place: the keys as given, then after each pass."""
    state = [(k, i) for i, k in enumerate(keys)]
    out = [state]
    for b in range(8):
        state = [s for s in state if not (s[0] >> b) & 1] + [s for s in state if (s[0] >> b) & 1]
        out.append(state)
    return out

def colour(k): return (k, 255 - abs(2 * k - 255), 255 - k)

def draw(keys, frame=GREEN, W=512, H=512):
    img = [[frame for _ in range(W)] for _ in range(H)]
    y0 = (H - 9 * BAND) // 2
    for band, state in enumerate(passes(keys)):
        for place, (k, f) in enumerate(state):
            h = 4 + k * 44 // 255
            for x in range(2):
                for y in range(BAND):
                    c = BG
                    if y < 48 and y >= 48 - h: c = colour(k)
                    elif y in (48, 49): c = (f, f, f)
                    img[y0 + band * BAND + y][2 * place + x] = c
    return img

if __name__ == '__main__':
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 64
    keys = keys_for(seed); model = draw(keys)
    im = Image.open(sys.argv[1]).convert('RGB'); W, H = im.size
    diff = [(x, y, im.getpixel((x, y)), model[y][x]) for y in range(H) for x in range(W) if im.getpixel((x, y)) != model[y][x]]
    evens = sum(1 for k in keys if k % 2 == 0)
    print(f'{sys.argv[1].split("/")[-1]}: seed {seed}: keys {min(keys)} to {max(keys)}, {evens} even; '
          f'{len(diff)} of {W*H} pixels differ from the capture')
    for d in diff[:10]: print('  differs', d)
