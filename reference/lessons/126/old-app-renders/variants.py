"""Lesson 126: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson126, main.cpp and shader.comp, which the
    learner writes, so the course has no copy) and a scratch course whose engine is the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson126')
APP = W / 'apps' / 'lesson126'
ROTATE = 'vec2(Hash(uint(px.x) * 1973u + uint(px.y) * 9277u), Hash(uint(px.x) * 26699u + uint(px.y) * 3181u)) * 2.3283064365386963e-10'
CAMERA = 'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF'
ROWS = ('''    const Row rows[2] = {{arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, -0.5f, 1.f}, 1u},
                         {floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u}};''',
        '''    const Row rows[2] = {{floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u},
                         {arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, -0.5f, 1.f}, 1u}};''')
RADICAL = 'float Radical(uint i) { return float(bitfieldReverse(i)) * 2.3283064365386963e-10; }   // van der Corput\n'
PCG = [('shader.comp', RADICAL, RADICAL + 'uint Pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }\n'),
       ('shader.comp', ROTATE, 'vec2(Pcg(uint(px.x) + uint(px.y) * 128u), Pcg(uint(px.x) + uint(px.y) * 128u + 16384u)) * 2.3283064365386963e-10')]
UNIFORM = [('shader.comp', 'float r = sqrt(u.x), phi', 'float r = sqrt(1.0 - (1.0 - u.x) * (1.0 - u.x)), phi'), ('shader.comp', 'sqrt(1.0 - u.x));', '1.0 - u.x);')]
INSTANCE_ID = ('rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)', 'rayQueryGetIntersectionInstanceIdEXT(q, true)')
V = [
    ('the reference app, unchanged', [], 1),
    ('the occlusion rays\' tmin 0', [('shader.comp', 'kTmin = 0.001;', 'kTmin = 0.0;')], 1),
    ('the same directions at every pixel', [('shader.comp', ROTATE, 'vec2(0.0)')], 1),
    ('a radius of 100', [('shader.comp', 'kRadius = 0.3;', 'kRadius = 100.0;')], 1),
    ('four rays a pixel', [('shader.comp', 'kSamples = 16;', 'kSamples = 4;')], 1),
    ('the camera\'s ray ended at its first hit', [('shader.comp', CAMERA, CAMERA.replace('gl_RayFlagsOpaqueEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT'))], 1),
    ('the arrow\'s custom index left 0', [('main.cpp', '        id.customIndex = row.custom;\n', '')], 1),
    ('the arrow\'s geometries in the other order', [('main.cpp', '{geometry(av, 7u, {0u, 1u, 2u}), geometry(av, 7u, {3u, 4u, 5u, 5u, 4u, 6u})}, {1u, 2u}', '{geometry(av, 7u, {3u, 4u, 5u, 5u, 4u, 6u}), geometry(av, 7u, {0u, 1u, 2u})}, {2u, 1u}')], 1),
    ('the instance\'s own index for its custom index', [('shader.comp',) + INSTANCE_ID], 1),
    ('the same, with the floor stored first', [('shader.comp',) + INSTANCE_ID, ('main.cpp',) + ROWS], 1),
    ('no occlusion: the colour is the base', [('shader.comp', 'float ao = float(open) / float(kSamples);', 'float ao = 1.0;')], 1),
    ('the occlusion rays not cosine-weighted: uniform over the hemisphere', UNIFORM, 1),
    ('the occlusion rays without gl_RayFlagsTerminateOnFirstHitEXT', [('shader.comp', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit', 'gl_RayFlagsOpaqueEXT, 0xFF, hit')], 1),
    ('the pipeline without the set layout', [('main.cpp', '.SetShader(code).AddDescriptorSetLayout(layout).Build(device)', '.SetShader(code).Build(device)')], 1),
    ('the shader at #version 450', [('shader.comp', '#version 460', '#version 450')], 1),
    ('another hash for the rotation: PCG', PCG, 1),
    ('the same PCG hash, the occlusion rays uniform over the hemisphere', PCG + UNIFORM, 1),
    ('the acceleration structures not destroyed', [('main.cpp', '    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson126' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '126'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
