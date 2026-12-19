"""Lesson 127: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson127, main.cpp and shader.comp, which the
    learner writes, so the course has no copy) and a scratch course whose engine is the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson127')
APP = W / 'apps' / 'lesson127'
CAMERA = 'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF'
INSTANCE_ID = ('rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)', 'rayQueryGetIntersectionInstanceIdEXT(q, true)')
V = [
    ('the reference app, unchanged', [], 1),
    ('the backdrop\'s branch for custom index 0', [('shader.comp', '    if (inst == 2u) {', '    if (inst == 0u) {')], 1),
    ('the custom indices left 0', [('main.cpp', '        id.customIndex = row.custom;\n', '')], 1),
    ('the shadow query without its first-hit flag', [('shader.comp', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, p, 0.001', 'gl_RayFlagsOpaqueEXT, 0xFF, p, 0.001')], 1),
    ('the shadow query from tmin 0', [('shader.comp', '0xFF, p, 0.001, normalize(toLight)', '0xFF, p, 0.0, normalize(toLight)')], 1),
    ('the camera\'s query ended at its first hit', [('shader.comp', CAMERA, CAMERA.replace('gl_RayFlagsOpaqueEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT'))], 1),
    ('the instance\'s own index for its custom index', [('shader.comp',) + INSTANCE_ID], 1),
    ('no shadow query: the backdrop lit everywhere', [('shader.comp', 'colour = vec3(0.6) * (InShadow(hit) ? 0.35 : 1.0);', 'colour = vec3(0.6);')], 1),
    ('the branch on the geometry index first: geometry 0 the head\'s colour, whatever the instance', [('shader.comp', '    if (inst == 2u) {', '    if (geom == 0u) {\n      colour = vec3(0.9, 0.2, 0.2);\n    } else if (inst == 2u) {')], 1),
    ('the pipeline without the set layout', [('main.cpp', '.SetShader(code).AddDescriptorSetLayout(layout).Build(device)', '.SetShader(code).Build(device)')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson127' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '127'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
