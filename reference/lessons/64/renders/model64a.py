#!/usr/bin/env python3
r"""App A's picture on the CPU: the same sparks, moved by the same integer rules, drawn as the same points, added with
saturation onto the same sky. Compares it with a capture at every pixel, and prints what the checks need.
    python model64a.py CAPTURE.png [frames] [seed]
RunApps.bat 64a writes its capture to Apps\64a\Output\RunApps\capture.png in your course folder."""
import sys
from PIL import Image

CAP, SPAWN, GRAVITY = 4096, 32, 4
FOUNTAIN, FLOOR = (256 * 16, 448 * 16), 480 * 16
SKY = (0x0B, 0x0E, 0x1A)
AGE = [(255, 236, 190), (255, 200, 110), (250, 160, 60), (230, 116, 32), (190, 76, 20), (140, 46, 14), (96, 26, 10), (60, 14, 8)]
M = 0xFFFFFFFF

def hash32(x):
    x ^= x >> 16; x = (x * 0x7feb352d) & M
    x ^= x >> 15; x = (x * 0x846ca68b) & M
    x ^= x >> 16
    return x

def spawn(number, seed):
    h = hash32((number ^ ((seed * 0x9e3779b9) & M)) & M)
    vx = (h % 81) - 40
    vy = -144 - ((h >> 8) % 56)
    life = 64 + (h >> 16) % 48
    return [FOUNTAIN[0], FOUNTAIN[1], vx, vy, 0, life, number]

def simulate(frames, seed):
    """The list each frame writes, frame by frame: [(frame, list)]."""
    lists, cur = [], []
    for f in range(frames):
        nxt = []
        for s in cur[:CAP]:
            x, y, vx, vy, age, life, n = s
            age += 1; vy += GRAVITY; x += vx; y += vy
            if age < life and y < FLOOR:
                nxt.append([x, y, vx, vy, age, life, n])
        for k in range(SPAWN):
            nxt.append(spawn(f * SPAWN + k, seed))
        assert len(nxt) <= CAP
        lists.append(nxt); cur = nxt
    return lists

def draw(lst, W=512, H=512):
    img = [[list(SKY) for _ in range(W)] for _ in range(H)]
    def add(px, py, c):
        if 0 <= px < W and 0 <= py < H:
            p = img[py][px]
            for i in range(3): p[i] = min(255, p[i] + c[i])
    for s in lst:
        px, py = s[0] >> 4, s[1] >> 4
        if not (0 <= px < W and 0 <= py < H): continue
        c = AGE[min(s[4] * 8 // s[5], 7)]
        for dy in range(-2, 3):
            for dx in range(-2, 3):
                if (dx / 5) ** 2 + (dy / 5) ** 2 > 0.25: continue
                add(px + dx, py + dy, c)
    rows = (CAP + W - 1) // W
    for t in range(len(lst)):
        add(t % W, H - rows + t // W, (255, 255, 255))
    return img

if __name__ == '__main__':
    cap = sys.argv[1]; frames = int(sys.argv[2]) if len(sys.argv) > 2 else 120; seed = int(sys.argv[3]) if len(sys.argv) > 3 else 64
    lists = simulate(frames, seed)
    model = draw(lists[-1])
    im = Image.open(cap).convert('RGB'); W, H = im.size
    diff = [(x, y, im.getpixel((x, y)), tuple(model[y][x])) for y in range(H) for x in range(W) if im.getpixel((x, y)) != tuple(model[y][x])]
    most = max(range(frames), key=lambda f: len(lists[f]))
    print(f'{cap.split("/")[-1]}: frames {frames}, seed {seed}: {len(lists[-1])} sparks live after the last frame '
          f'(the most, {len(lists[most])}, after frame {most}); {len(diff)} of {W*H} pixels differ from the capture')
    for d in diff[:10]: print('  differs', d)
