"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson63) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 63: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    its parent holds keep63/: README.md, expected.spec)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson63')
APP = W / 'apps' / 'lesson63'
# The subgroup size, confirmed in the run itself (12 November): Mesa's shader cache does not key on
# LP_NATIVE_VECTOR_WIDTH, so a run at 128-bit vectors may reuse an 8-wide shader compiled before. Every run whose
# size matters therefore has the cache off (MESA_SHADER_CACHE_DISABLE=true), and its shader one line more that writes
# gl_SubgroupSize as a grey at (254, 0) of row 0, a pixel no kept value reaches and no check reads; the script prints that pixel after the run.
EIGHT = {'MESA_SHADER_CACHE_DISABLE': 'true'}
FOUR = {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}   # llvmpipe with 128-bit vectors: subgroups of 4
SIZE_AT = (254, 0)
SIZE = [('    const uint column = group * 64u;\n', '    const uint column = group * 64u;\n    if (group == 3u && place == 0u) imageStore(outImage, ivec2(254, 0), vec4(vec3(float(gl_SubgroupSize) / 255.0), 1.0));   // the size, for variants.py\n')]
# The probe (the independent review's, 11 November): place 0 of each group also writes the group's total kept, the sum of
# all gl_NumSubgroups counts, at its column 63 of row 0, a column no kept value reaches. Subgroup 0 then reads counts
# that the subgroups after it write, so the probe needs the barrier where the compaction itself does not (Step 3).
PROBE = ('    if (keep)\n        imageStore(outImage, ivec2(int(column + before + slotInSubgroup), 0), Grey(place + 1u));',
         '    if (keep)\n        imageStore(outImage, ivec2(int(column + before + slotInSubgroup), 0), Grey(place + 1u));\n'
         '    if (place == 0u) { uint total = 0u; for (uint k = 0u; k < gl_NumSubgroups; ++k) total += kept[k]; imageStore(outImage, ivec2(int(column + 63u), 0), Grey(total)); }')
NOBAR = ('    barrier();                                                   // every subgroup', '    //                                                           every subgroup')
INIF = ('        kept[gl_SubgroupID] = subgroupBallotBitCount(mask);\n    barrier();', '    {\n        kept[gl_SubgroupID] = subgroupBallotBitCount(mask);\n        barrier();\n    }')
LOCAL = ('const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', 'const uint place = gl_LocalInvocationIndex;')
def probe_spec(spec):
    """expected.spec without the barrier's method check (so that a probe without a barrier reaches stage 5), and with the
    four groups' totals: 21, 21, 22 and 21 kept."""
    i = spec.index('requires OpControlBarrier'); spec = spec[:i].rstrip() + '\n'
    for x, n in ((63, 21), (127, 21), (191, 22), (255, 21)):
        spec += f'\npixel {x} 0 rgb {n} {n} {n} tol 0\ntitle The probe: group {x // 64} kept {n} in all\nwhy probe\nhint probe\n'
    return spec
def sizes_spec(spec, size, count):
    """Only the first lines of expected.spec and two pixels: the number of subgroups in a group (row 1) and their size
    (row 2), at column 0, as greys: a check of what LP_NATIVE_VECTOR_WIDTH does to the subgroups."""
    head = '\n'.join(spec.splitlines()[:3]) + '\n'
    return head + (f'\npixel 0 1 rgb {count} {count} {count} tol 0\ntitle {count} subgroups in a group of 64\nwhy measured\nhint measured\n'
                   f'\npixel 0 2 rgb {size} {size} {size} tol 0\ntitle subgroups {size} wide\nwhy measured\nhint measured\n')
V = [
    ('the reference app, unchanged', None, None, None),
    ('the inclusive bit count for the slot', 'shader.comp', 'subgroupBallotExclusiveBitCount(mask);', 'subgroupBallotInclusiveBitCount(mask);'),
    ('the slot without the subgroups before', 'shader.comp', 'imageStore(outImage, ivec2(int(column + before + slotInSubgroup), 0)', 'imageStore(outImage, ivec2(int(column + slotInSubgroup), 0)'),
    ('clusters of 8', 'shader.comp', 'subgroupClusteredAdd(v, 4u)', 'subgroupClusteredAdd(v, 8u)'),
    ('the shuffle by 2', 'shader.comp', 'subgroupShuffleXor(v, 1u)', 'subgroupShuffleXor(v, 2u)'),
    ('rows 1 and 2 without the column', 'shader.comp', ['ivec2(int(column + place), 1)', 'ivec2(int(column + place), 2)'], ['ivec2(int(place), 1)', 'ivec2(int(place), 2)']),
    ('no barrier', 'shader.comp', NOBAR[0], NOBAR[1]),
    ('no clear', 'main.cpp', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);', '(void)red; (void)all;'),
    ('the barrier inside the if', 'shader.comp', INIF[0], INIF[1]),
    ('the place from gl_LocalInvocationIndex', 'shader.comp', LOCAL[0], LOCAL[1]),
    ('groups of 32', 'shader.comp', 'layout(local_size_x = 64) in;', 'layout(local_size_x = 32) in;'),
    ('the probe, with the barrier', 'shader.comp', PROBE[0], PROBE[1], {'spec': probe_spec}),
    ('the probe, no barrier', 'shader.comp', [PROBE[0], NOBAR[0]], [PROBE[1], NOBAR[1]], {'spec': probe_spec}),
    ('the probe, the barrier inside the if', 'shader.comp', [PROBE[0], INIF[0]], [PROBE[1], INIF[1]], {'spec': probe_spec}),
    ('subgroups of 4: the reference app, unchanged', None, None, None, {'env': FOUR, 'size': True}),
    ('subgroups of 4: the barrier inside the if', 'shader.comp', INIF[0], INIF[1], {'env': FOUR, 'size': True}),
    ('subgroups of 4: the place from gl_LocalInvocationIndex', 'shader.comp', LOCAL[0], LOCAL[1], {'env': FOUR, 'size': True}),
    ('subgroups of 4: the probe, with the barrier', 'shader.comp', PROBE[0], PROBE[1], {'spec': probe_spec, 'env': FOUR, 'size': True}),
    ('subgroups of 4: the probe, no barrier', 'shader.comp', [PROBE[0], NOBAR[0]], [PROBE[1], NOBAR[1]], {'spec': probe_spec, 'env': FOUR, 'size': True}),
    ('subgroups of 4: the probe, the barrier inside the if', 'shader.comp', [PROBE[0], INIF[0]], [PROBE[1], INIF[1]], {'spec': probe_spec, 'env': FOUR, 'size': True}),
    ('the subgroups, measured: their size in row 2, their number in row 1', 'shader.comp', ['Grey(subgroupClusteredAdd(v, 4u))', 'Grey(subgroupShuffleXor(v, 1u))'], ['Grey(gl_NumSubgroups)', 'Grey(gl_SubgroupSize)'], {'spec': lambda s: sizes_spec(s, 8, 8), 'env': EIGHT, 'size': True}),
    ('subgroups of 4, measured: their size in row 2, their number in row 1', 'shader.comp', ['Grey(subgroupClusteredAdd(v, 4u))', 'Grey(subgroupShuffleXor(v, 1u))'], ['Grey(gl_NumSubgroups)', 'Grey(gl_SubgroupSize)'], {'spec': lambda s: sizes_spec(s, 4, 16), 'env': FOUR, 'size': True}),
]
# The same runs at this GPU's own subgroups of 8, the cache off too, so that both sizes are confirmed in their own runs.
V += [(nm.replace('subgroups of 4: ', 'subgroups of 8, the cache off: '), f, a, b, {**more[0], 'env': EIGHT})
      for nm, f, a, b, *more in list(V) if more and more[0].get('env') is FOUR and nm.startswith('subgroups of 4: ')]
import os, struct, zlib
def png_rows(path):
    """The RGB of each pixel of an 8-bit RGBA PNG, row by row (filters 0 to 4), with nothing but zlib."""
    b = path.read_bytes(); i = 8; idat = b''
    while i < len(b):
        n = struct.unpack('>I', b[i:i + 4])[0]; kind = b[i + 4:i + 8]; data = b[i + 8:i + 8 + n]
        if kind == b'IHDR': w, h = struct.unpack('>II', data[:8])
        if kind == b'IDAT': idat += data
        i += 12 + n
    raw = zlib.decompress(idat); stride = w * 4; rows = []; prev = bytearray(stride)
    for y in range(h):
        f = raw[y * (stride + 1)]; line = bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = line[x - 4] if x >= 4 else 0; up = prev[x]; c = prev[x - 4] if x >= 4 else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + up) & 255
            elif f == 3: line[x] = (line[x] + (a + up) // 2) & 255
            elif f == 4:
                q = a + up - c; pa, pb, pc = abs(q - a), abs(q - up), abs(q - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        rows.append([tuple(line[4 * x:4 * x + 3]) for x in range(w)]); prev = line
    return rows
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b, *more in V:
    opt = more[0] if more else {}
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep63' / g, APP / g)
    if 'spec' in opt:
        (APP / 'expected.spec').write_text(opt['spec']((APP / 'expected.spec').read_text()))
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        if opt.get('size') and g == 'shader.comp':
            for a1, b1 in SIZE:
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    env = {'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', **opt.get('env', {})}
    r = subprocess.run(['./RunApps.sh', '63'], cwd=W, capture_output=True, text=True, env=env)
    out = r.stdout.strip().splitlines()
    print(f'== {name}' + ''.join(f'   ({k}={v})' for k, v in opt.get('env', {}).items()))
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    if opt.get('size'):
        png = APP / 'build' / 'out.png'
        print(f'  subgroup size in this run, written by the shader at {SIZE_AT}: ' + (str(png_rows(png)[SIZE_AT[1]][SIZE_AT[0]][0]) if png.exists() else 'no picture'))
