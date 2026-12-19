"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson64) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 64: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    its parent holds keep64/: README.md, expected.spec)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson64')
APP = W / 'apps' / 'lesson64'
# The subgroup size, confirmed in the run itself (12 November): Mesa's shader cache does not key on
# LP_NATIVE_VECTOR_WIDTH, so a run at 128-bit vectors may reuse an 8-wide shader compiled before. Every run whose
# size matters therefore has the cache off (MESA_SHADER_CACHE_DISABLE=true), and its shader one line more that writes
# gl_SubgroupSize as a grey at (255, 0), over that invocation's own key, a pixel no check reads; the script prints that pixel after the run.
EIGHT = {'MESA_SHADER_CACHE_DISABLE': 'true'}
FOUR = {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}   # llvmpipe with 128-bit vectors: subgroups of 4
SIZE_AT = (255, 0)
SIZE = [('    imageStore(outImage, ivec2(int(column), 0), Grey(Key(place, group)));\n', '    imageStore(outImage, ivec2(int(column), 0), Grey(Key(place, group)));\n    if (column == 255u) imageStore(outImage, ivec2(255, 0), vec4(vec3(float(gl_SubgroupSize) / 255.0), 1.0));   // the size, for variants.py\n')]
V = [
    ('the reference app, unchanged', None, None, None),
    ('the highest bit first', 'shader.comp', 'const bool zero = ((key >> b) & 1u) == 0u;', 'const bool zero = ((key >> (2u - b)) & 1u) == 0u;'),
    ('the ones in reverse order', 'shader.comp', 'const uint to = zero ? zerosBefore : allZeros + (place - zerosBefore);', 'const uint to = zero ? zerosBefore : 63u - (place - zerosBefore);'),
    ('one pass only', 'shader.comp', 'for (uint b = 0u; b < 3u; ++b)', 'for (uint b = 0u; b < 1u; ++b)'),
    ('the ones from 0, not after the zeros', 'shader.comp', 'const uint to = zero ? zerosBefore : allZeros + (place - zerosBefore);', 'const uint to = zero ? zerosBefore : (place - zerosBefore);'),
    ('no barrier at the end of a pass', 'shader.comp', '        barrier();                                               // every key moved', '        //                                                       every key moved'),
    ('no barrier after the counts (between the reads and the writes)', 'shader.comp', '        barrier();                                               // every count written, and every key read, before any moves\n', ''),
    ('no clear', 'main.cpp', 'vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);', '(void)red; (void)all;'),
    ('the counts of 8 subgroups, written in', 'shader.comp', 'for (uint k = 0u; k < gl_NumSubgroups; ++k)', 'for (uint k = 0u; k < 8u; ++k)'),
    ('the place from gl_LocalInvocationIndex', 'shader.comp', 'const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', 'const uint place = gl_LocalInvocationIndex;'),
    ('the counts of 16 subgroups, written in (8 of them never written)', 'shader.comp', 'for (uint k = 0u; k < gl_NumSubgroups; ++k)', 'for (uint k = 0u; k < 16u; ++k)'),
    ('subgroups of 4: the reference app, unchanged', None, None, None, {'env': FOUR, 'size': True}),
    ('subgroups of 4: the counts of 8 subgroups, written in', 'shader.comp', 'for (uint k = 0u; k < gl_NumSubgroups; ++k)', 'for (uint k = 0u; k < 8u; ++k)', {'env': FOUR, 'size': True}),
    ('subgroups of 4: the place from gl_LocalInvocationIndex', 'shader.comp', 'const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', 'const uint place = gl_LocalInvocationIndex;', {'env': FOUR, 'size': True}),
]
# The same runs at this GPU's own subgroups of 8, the cache off too, so that both sizes are confirmed in their own runs.
V += [(nm.replace('subgroups of 4: ', 'subgroups of 8, the cache off: '), f, a, b, {**more[0], 'env': EIGHT})
      for nm, f, a, b, *more in list(V) if more and more[0].get('env') is FOUR and nm.startswith('subgroups of 4: ')]
V.append(('subgroups of 8, the cache off: the counts of 16 subgroups, written in (8 of them never written)', 'shader.comp', 'for (uint k = 0u; k < gl_NumSubgroups; ++k)', 'for (uint k = 0u; k < 16u; ++k)', {'env': EIGHT, 'size': True}))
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
        shutil.copy(W / '..' / 'keep64' / g, APP / g)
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
    r = subprocess.run(['./RunApps.sh', '64'], cwd=W, capture_output=True, text=True, env=env)
    out = r.stdout.strip().splitlines()
    print(f'== {name}' + ''.join(f'   ({k}={v})' for k, v in opt.get('env', {}).items()))
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    if opt.get('size'):
        png = APP / 'build' / 'out.png'
        print(f'  subgroup size in this run, written by the shader at {SIZE_AT}: ' + (str(png_rows(png)[SIZE_AT[1]][SIZE_AT[0]][0]) if png.exists() else 'no picture'))
