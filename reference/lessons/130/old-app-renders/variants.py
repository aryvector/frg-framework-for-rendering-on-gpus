"""Lesson 130: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson130, main.cpp and shader.comp, which the
    learner writes, so the course has no copy) and a scratch course whose engine is the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson130')
APP = W / 'apps' / 'lesson130'
ARROW = '{2.f, 0.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, -2.f, 0.f, 0.f, 0.f, 0.f, -0.14f, 1.f}'
ROWS = ('''    const Row rows[2] = {{arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, -2.f, 0.f, 0.f, 0.f, 0.f, -0.14f, 1.f}, 1u},
                         {floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u}};''',
        '''    const Row rows[2] = {{floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u},
                         {arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, -2.f, 0.f, 0.f, 0.f, 0.f, -0.14f, 1.f}, 1u}};''')
INSTANCE_ID = ('rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)', 'rayQueryGetIntersectionInstanceIdEXT(q, true)')
ORIGIN = 'Hit rh = Trace(OffsetRayOrigin(h.p, n), 0.0, r);'
CAMERA = 'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF'
OFFSET = "vec3 OffsetRayOrigin(vec3 p, vec3 n) {                                       // Lesson 129's, in GLSL\n  ivec3 of = ivec3(256.0 * n);\n  vec3 stepped = intBitsToFloat(floatBitsToInt(p) + ivec3(p.x < 0.0 ? -of.x : of.x, p.y < 0.0 ? -of.y : of.y,\n                                                          p.z < 0.0 ? -of.z : of.z));\n  return vec3(abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x,\n              abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y,\n              abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z);\n}\n"
V = [
    ('the reference app, unchanged', [], 1),
    ('reflect(-dir, n)', [('shader.comp', 'vec3 r = reflect(dir, n);', 'vec3 r = reflect(-dir, n);')], 1),
    ('the reflection ray from the hit point, tmin 0', [('shader.comp', ORIGIN, 'Hit rh = Trace(h.p, 0.0, r);')], 1),
    ('a constant reflectance in place of Fresnel', [('shader.comp', 'float F = 0.3 + 0.7 * pow(1.0 - max(dot(-dir, n), 0.0), 5.0);', 'float F = 0.3;')], 1),
    ('a hit\'s values read when there is none', [('shader.comp', '  if (!h.found) return h;', '')], 5),
    ('the arrow lying flat, not stood upright', [('main.cpp', ARROW, '{2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, -0.14f, 1.f}')], 1),
    ('the custom indices left 0', [('main.cpp', '        id.customIndex = row.custom;\n', '')], 1),
    ('the instance\'s own index for its custom index', [('shader.comp',) + INSTANCE_ID], 1),
    ('the same, with the floor stored first', [('shader.comp',) + INSTANCE_ID, ('main.cpp',) + ROWS], 1),
    ('both queries ended at their first hit', [('shader.comp', CAMERA, CAMERA.replace('gl_RayFlagsOpaqueEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT'))], 1),
    ('the reflection ray from the hit point, tmin 0.001, no offset', [('shader.comp', ORIGIN, 'Hit rh = Trace(h.p, 0.001, r);')], 1),
    ('the offset origin without its rule near zero', [('shader.comp', 'abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x', 'stepped.x'), ('shader.comp', 'abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y', 'stepped.y'), ('shader.comp', 'abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z', 'stepped.z')], 1),
    ('the camera\'s rows not flipped: + p.y times up', [('shader.comp', '(p.x * right - p.y * up)', '(p.x * right + p.y * up)')], 1),
    ('the pipeline without the set layout', [('main.cpp', '.SetShader(code).AddDescriptorSetLayout(layout).Build(device)', '.SetShader(code).Build(device)')], 1),
    ('no offset origin in the file: the reflection ray from the hit point, tmin 0.001', [('shader.comp', ORIGIN, 'Hit rh = Trace(h.p, 0.001, r);'), ('shader.comp', OFFSET, '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson130' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '130'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
