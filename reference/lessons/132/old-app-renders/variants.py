"""Lesson 132: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference/reference_apps/lesson132) and a scratch course
    with the reference engine, as run_reference_apps.sh builds it. The first four changes are the measurement's modes
    (shaders/seams.comp's MODE 0, 1 and 3) written into the reference app's shader.comp. The scratch course's path is
    taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson132')
APP = W / 'apps' / 'lesson132'
GIVEN = ('README.md', 'expected.spec')
FILES = ('main.cpp', 'shader.comp')
SHIFT = 'vec3 o = OffsetRayOrigin(w0 * (A + tA) + b.x * (B + tB) + b.y * (C + tC), ng);'
LIT = '  float lit = max(dot(ns, L), 0.0);\n'
FLAT = ('  vec3 nf = normalize(cross(B - A, C - A)); if (dot(nf, ns) < 0.0) nf = -nf;\n'
        '  float lit = max(dot(nf, L), 0.0);\n')
SHADOW = '    if (Blocked(o, L)) lit = 0.0;\n'
FLIP = '    vec3 ng = normalize(cross(B - A, C - A)); if (dot(ng, ns) < 0.0) ng = -ng;         // the flat one, outward\n'
NOFLIP = '    vec3 ng = normalize(cross(B - A, C - A));\n'
V = [
    ('the reference app, unchanged', []),
    ('the offset origin alone: MODE 0', [('shader.comp', SHIFT, 'vec3 o = OffsetRayOrigin(p, ng);')]),
    ('flat shading: MODE 1', [('shader.comp', LIT, FLAT)]),
    ('a big offset of 0.05: MODE 3', [('shader.comp', SHIFT, 'vec3 o = p + ns * 0.05;')]),
    ('the small sphere left out', [('main.cpp', '    sphere(0.7f / sl + 0.25f / ll, -0.6f / sl - 0.0625f / ll, 0.3f / sl + 0.05f / ll, 0.22f, 32, 16);\n', ''),
                                   ('main.cpp', 'indices.size() / 3u != 224u + 960u', 'indices.size() / 3u != 224u')]),
    ('the positions 12 bytes apart', [('main.cpp', '    mesh.vertexStride = 16u;', '    mesh.vertexStride = 12u;')]),
    ('the positions and normals bound the other way round', [('main.cpp', '        .WriteBuffer(2, pb.Handle()', '        .WriteBuffer(2, nb.Handle()'),
                                                             ('main.cpp', '        .WriteBuffer(3, nb.Handle()', '        .WriteBuffer(3, pb.Handle()')]),
    ('no shadow ray (shader.comp)', [('shader.comp', SHADOW, '')]),
    ('the shift lifting every point, max for min (shader.comp)', [('shader.comp', 'tA -= min(dot(tA, nA), 0.0) * nA; tB -= min(dot(tB, nB), 0.0) * nB; tC -= min(dot(tC, nC), 0.0) * nC;',
                                                                  'tA -= max(dot(tA, nA), 0.0) * nA; tB -= max(dot(tB, nB), 0.0) * nB; tC -= max(dot(tC, nC), 0.0) * nC;')]),
    ('the flat normal not turned outward (shader.comp)', [('shader.comp', FLIP, NOFLIP)]),
    ("the barycentrics as vertex 0's and 1's weights (shader.comp)", [('shader.comp', '  float w0 = 1.0 - b.x - b.y;\n', '  float w0 = 1.0 - b.x - b.y; b = vec2(b.y, w0); w0 = 1.0 - b.x - b.y;\n')]),
    ('the image rows not flipped: + q2.y * up (shader.comp)', [('shader.comp', '(q2.x * right - q2.y * up)', '(q2.x * right + q2.y * up)')]),
    ('the pole triangles kept', [('main.cpp', '                if (j != 0) indices.insert', '                indices.insert'),
                                 ('main.cpp', '                if (j != rings - 1) indices.insert', '                indices.insert'),
                                 ('main.cpp', 'indices.size() / 3u != 224u + 960u', 'indices.size() / 3u != 256u + 1024u')]),
    ('the mesh buffers without the storage buffer usage', [('main.cpp', 'const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;',
                                                            'const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;')]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson132' / g, APP / g)
    for g in FILES:
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '132'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
