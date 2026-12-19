#!/usr/bin/env bash
R="$(cd "$(dirname "$0")/../../.." && pwd)"   # the reference folder
# Needs the maintainer's files: the reference app (reference/reference_apps/lesson76) and a scratch course with
# the reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
# Lesson 76: the reference app with the sampler blending two levels, run on a scratch course (run_reference_apps.sh's
# copy), and both rows of its picture printed: linear.sh SCRATCH_COURSE > linear.txt
set -u
S=$1
cp $R/reference_apps/lesson76/* "$S/apps/lesson76/"
sed -i 's/SetMipmapMode(FRG::Resources::MipmapMode::Nearest)/SetMipmapMode(FRG::Resources::MipmapMode::Linear)/' "$S/apps/lesson76/main.cpp"
(cd "$S" && FRG_NO_RECORD=1 ./RunApps.sh 76 > /dev/null 2>&1)
python3 - "$S/apps/lesson76/build/out.png" <<'P'
import sys, zlib, struct
d = open(sys.argv[1], 'rb').read(); i = 8; idat = b''; w = h = 0
while i < len(d):
    n = struct.unpack('>I', d[i:i + 4])[0]; t = d[i + 4:i + 8]; c = d[i + 8:i + 8 + n]
    if t == b'IHDR': w, h = struct.unpack('>II', c[:8])
    if t == b'IDAT': idat += c
    i += 12 + n
raw = zlib.decompress(idat); stride = w * 4 + 1; prev = bytearray(w * 4)
for y in range(h):
    f = raw[y * stride]; line = bytearray(raw[y * stride + 1:(y + 1) * stride])
    for x in range(len(line)):
        a = line[x - 4] if x >= 4 else 0; b = prev[x]; c = prev[x - 4] if x >= 4 else 0
        if f == 1: line[x] = (line[x] + a) & 255
        elif f == 2: line[x] = (line[x] + b) & 255
        elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
        elif f == 4:
            p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
            line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
    prev = line
    if y == 1:
        print('the feedback row, the sampler blending two levels: red, not resident')
        for x in range(w):
            print(f'    column {x:2d}, level {x / 2:3.1f}: {"red" if line[4 * x] == 255 else "black"}')
P
cp $R/reference_apps/lesson76/* "$S/apps/lesson76/"
