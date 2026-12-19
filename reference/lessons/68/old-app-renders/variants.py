"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson68) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 68: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    After each run it decodes the picture the app wrote, if it wrote one, and prints how many columns of A and B differ
    from what they should hold: the picture of a run that stage 4 stopped is still in apps/lesson68/build/out.png.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    its parent holds keep68/: README.md, expected.spec)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson68')
APP = W / 'apps' / 'lesson68'
# The subgroup size, confirmed in the run itself (12 November): Mesa's shader cache does not key on
# LP_NATIVE_VECTOR_WIDTH, so a run at 128-bit vectors may reuse an 8-wide shader compiled before. Every run whose
# size matters therefore has the cache off (MESA_SHADER_CACHE_DISABLE=true), and its shader one line more that writes
# gl_SubgroupSize as a grey at (62, 1), over B's value there, a pixel no check reads; the script prints that pixel after the run.
EIGHT = {'MESA_SHADER_CACHE_DISABLE': 'true'}
FOUR = {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}   # llvmpipe with 128-bit vectors: subgroups of 4
SIZE_AT = (62, 1)
SIZE = [('#version 450\n', '#version 450\n#extension GL_KHR_shader_subgroup_basic : require   // for the size line, variants.py\n'),
        ('    imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0)));\n', '    imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0)));\n    if (x == 62) imageStore(b, ivec2(62, 0), vec4(vec3(float(gl_SubgroupSize) / 255.0), 1.0));   // the size, for variants.py\n')]
V = [
    ('the reference app, unchanged', None, None, None),
    ('no barrier between the dispatches', 'main.cpp', '        Record(cb, a.Handle(), Between(Usage::StorageWrite, Usage::StorageRead));   // A written, then read by others\n', ''),
    ('the stages only, no access', 'main.cpp', 'Record(cb, a.Handle(), Between(Usage::StorageWrite, Usage::StorageRead));', 'Record(cb, a.Handle(), FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 0, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL});'),
    ('A read as if written: StorageWrite to StorageWrite', 'main.cpp', 'Between(Usage::StorageWrite, Usage::StorageRead)', 'Between(Usage::StorageWrite, Usage::StorageWrite)'),
    ('B copied out as if only read: StorageRead to TransferSource', 'main.cpp', 'Record(cb, b.Handle(), Between(Usage::StorageWrite, Usage::TransferSource));', 'Record(cb, b.Handle(), Between(Usage::StorageRead, Usage::TransferSource));'),
    ('A read at x, not x + 1', 'shader.comp', 'imageLoad(a, ivec2((x + 1) % 64, 0))', 'imageLoad(a, ivec2(x, 0))'),
    ('no % 64', 'shader.comp', 'imageLoad(a, ivec2((x + 1) % 64, 0))', 'imageLoad(a, ivec2(x + 1, 0))'),
    ('B without its first barrier', 'main.cpp', '        Record(cb, b.Handle(), First(Usage::StorageWrite));\n', ''),
    ('A and B declared neither readonly nor writeonly', 'shader.comp', ['uniform readonly image2D a;', 'uniform writeonly image2D b;', 'uniform writeonly image2D a;'], ['uniform image2D a;', 'uniform image2D b;', 'uniform image2D a;']),
    ('the barrier between typed by hand, the same masks', 'main.cpp', 'Record(cb, a.Handle(), Between(Usage::StorageWrite, Usage::StorageRead));', 'Record(cb, a.Handle(), FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL});'),
    ('subgroups of 4: the reference app, unchanged', None, None, None, {'env': FOUR, 'size': True}),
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
def picture_line(path):
    """What the app drew, when it wrote a picture: A against 4x + 3, B against A at (x + 1) % 64."""
    if not path.exists(): return '  picture: none written'
    rows = png_rows(path)
    a = [(4 * x + 3,) * 3 for x in range(64)]; bb = [a[(x + 1) % 64] for x in range(64)]
    da = sum(rows[0][x] != a[x] for x in range(64)); db = sum(rows[1][x] != bb[x] for x in range(64))
    return f'  picture: row 0 (A) differs from 4x + 3 at {da} of 64 columns; row 1 (B) from A at x + 1 at {db} of 64'
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b, *more in V:
    opt = more[0] if more else {}
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep68' / g, APP / g)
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
    r = subprocess.run(['./RunApps.sh', '68'], cwd=W, capture_output=True, text=True, env=env)
    out = r.stdout.strip().splitlines()
    print(f'== {name}' + ''.join(f'   ({k}={v})' for k, v in opt.get('env', {}).items()))
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    if opt.get('size'):
        png = APP / 'build' / 'out.png'
        print(f'  subgroup size in this run, written by the shader at {SIZE_AT}: ' + (str(png_rows(png)[SIZE_AT[1]][SIZE_AT[0]][0]) if png.exists() else 'no picture'))
    print(picture_line(APP / 'build' / 'out.png'))
