"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson120) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 120: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, the four shaders among them, comes from the reference app (job D, 11 November: the learner writes
    the shaders, so the course no longer ships them); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson120')
APP = W / 'apps' / 'lesson120'
V = [
    ('the reference app, unchanged', [], 1),
    ('rays through pixel corners', [('shader.rgen', '(vec2(gl_LaunchIDEXT.xy) + 0.5)', 'vec2(gl_LaunchIDEXT.xy)')], 1),
    ('launch y not flipped', [('shader.rgen', '-p.y * k', 'p.y * k')], 1),
    ('the shadow ray to miss index 0', [('hit.rchit', '0xFF, 0, 1, 1, p,', '0xFF, 0, 1, 0, p,')], 1),
    ('the shadow ray from distance 0', [('hit.rchit', 'p, 0.001, normalize(toLight)', 'p, 0.0, normalize(toLight)')], 1),
    ('the miss groups in the other order', [('main.cpp', '    rt.AddGeneralGroup(sky);\n    rt.AddGeneralGroup(shadow);', '    rt.AddGeneralGroup(shadow);\n    rt.AddGeneralGroup(sky);')], 1),
    # Added 11 November (job D): the rules of the shaders the learner now writes.
    ('the direction not normalised', [('shader.rgen', 'normalize(vec3(p.x * k, -p.y * k, -1.0))', 'vec3(p.x * k, -p.y * k, -1.0)')], 1),
    ('a 90-degree field of view, k = 1', [('shader.rgen', 'const float k = 0.57735027;', 'const float k = 1.0;')], 1),
    ('the camera at z 3', [('shader.rgen', 'vec3 origin = vec3(0.0, 0.0, 2.0);', 'vec3 origin = vec3(0.0, 0.0, 3.0);')], 1),
    ('no shadow ray: the colour is the base', [('hit.rchit', '''  lit = 0.0;                                                 // assume shadowed; the shadow miss says otherwise
  traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
              0xFF, 0, 1, 1, p, 0.001, normalize(toLight), length(toLight), 1);
  colour = base * (0.35 + 0.65 * lit);''', '  colour = base;')], 1),
    ('lit not set before the shadow ray', [('hit.rchit', '  lit = 0.0;                                                 // assume shadowed; the shadow miss says otherwise\n', '')], 5),
    ('the shadow miss leaves lit alone', [('shadow.rmiss', 'void main() { lit = 1.0; }', 'void main() { }')], 1),
    ('the instance index for the custom index', [('hit.rchit', 'int i = gl_InstanceCustomIndexEXT;', 'int i = gl_InstanceID;')], 1),
    ('the sky by the direction not halved, up = y', [('sky.rmiss', 'float up = gl_WorldRayDirectionEXT.y * 0.5 + 0.5;', 'float up = gl_WorldRayDirectionEXT.y;')], 1),
    ('the sky miss at #version 450', [('sky.rmiss', '#version 460', '#version 450')], 1),
    # Added 12 November (REVIEW_D of Lesson 120): the scene has a blocker out of view and the arrows out of order.
    ('the shadow ray without SkipClosestHitShader', [('hit.rchit', ' | gl_RayFlagsSkipClosestHitShaderEXT', '')], 1),
    ('the shadow ray without TerminateOnFirstHit', [('hit.rchit', ' | gl_RayFlagsTerminateOnFirstHitEXT', '')], 1),
    ('the pipeline without the set layout', [('main.cpp', '.AddDescriptorSetLayout(layout.Handle())', '')], 1),
    ('the instances in custom-index order, and the instance index for the custom index',
     [('main.cpp', '{2u, 0u, 1u, 3u}', '{0u, 1u, 2u, 3u}'), ('hit.rchit', 'int i = gl_InstanceCustomIndexEXT;', 'int i = gl_InstanceID;')], 1),
    ('no blocker', [('main.cpp', '{2u, 0u, 1u, 3u}', '{2u, 0u, 1u}')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson120' / g, APP / g)
    for g in ('main.cpp', 'shader.rgen', 'sky.rmiss', 'shadow.rmiss', 'hit.rchit'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '120'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
