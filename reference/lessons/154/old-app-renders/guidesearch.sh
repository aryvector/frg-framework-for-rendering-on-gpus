#!/usr/bin/env bash
# Lesson 154: is there a window of the denoised panel that tells the variance guide from none, on every stream?
# bash guidesearch.sh COURSE SHADERS > guidesearch.out (COURSE and SHADERS as for make.sh). measure154's "dump" mode
# renders the real-time frames (no reference) with 40 frame offsets, with the guide and without it; then every window
# of 4 to 32 pixels a side, at even places, is scored by how far apart its two means are, in the larger of its two
# standard deviations over the 40 streams. The best fifteen are printed.
# Needs the maintainer's files (the reference app, and Lessons 134 and 55's answers); a learner's course does not have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure154.cpp" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../134/answer/src/PathTracing/PathTracer.cpp")" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../55/answer/src/Pipelines/Compute.cpp")" \
    -o "$B/m154" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m154" "$2" "$B" dump 40 > "$B/dump.log" 2>&1 || { cat "$B/dump.log" >&2; exit 1; }
python3 - "$B" <<'PY'
import sys
import numpy as np
B = sys.argv[1]
def load(n):   # the denoised panel, bottom left, red channel over 255
    return np.frombuffer(open(f'{B}/{n}.rgba', 'rb').read(), dtype=np.uint8).reshape(256, 256, 4)[128:, 0:128, 0].astype(float) / 255
G = np.array([load(f'guide{k}') for k in range(1, 41)]); N = np.array([load(f'noguide{k}') for k in range(1, 41)])
cg, cn = G.cumsum(1).cumsum(2), N.cumsum(1).cumsum(2)
def box(c, y, x, h, w):
    s = c[:, y + h - 1, x + w - 1].copy()
    if y > 0: s -= c[:, y - 1, x + w - 1]
    if x > 0: s -= c[:, y + h - 1, x - 1]
    if y > 0 and x > 0: s += c[:, y - 1, x - 1]
    return s / (h * w)
best = []
for h in (4, 6, 8, 10, 12, 16, 20, 24, 32):
    for w in (4, 6, 8, 10, 12, 16, 20, 24, 32):
        for y in range(0, 128 - h + 1, 2):
            for x in range(0, 128 - w + 1, 2):
                g, n = box(cg, y, x, h, w), box(cn, y, x, h, w)
                sd = max(g.std(ddof=1), n.std(ddof=1), 1e-4)
                best.append((abs(n.mean() - g.mean()) / sd, y, x, h, w, g.mean(), g.std(ddof=1), n.mean(), n.std(ddof=1)))
best.sort(reverse=True)
print('windows of the denoised panel (panel pixels, rows y to y + h - 1, columns x to x + w - 1), with the guide and')
print('without, over 40 streams each: how many standard deviations apart, the larger of the two')
for b in best[:15]:
    print('  %.1f apart: y %d x %d, %d x %d; with the guide %.4f, sd %.4f; without %.4f, sd %.4f' % (b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8]))
PY
rm -rf "$B"
