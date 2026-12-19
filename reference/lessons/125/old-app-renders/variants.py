"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson125) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 125: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, the three shaders among them, comes from the reference app (job D, 11 November: the learner writes
    the shaders, so the course no longer ships them); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson125')
APP = W / 'apps' / 'lesson125'
FILES = ('main.cpp', 'shader.frag', 'scene.vert', 'arrow.frag')
LOOP = '  while (rayQueryProceedEXT(q)) {         // stops at every candidate the traversal cannot decide alone\n'
CONFIRM = '      if (fract(o.x * 10.0) >= 0.5) rayQueryConfirmIntersectionEXT(q);   // a solid stripe blocks the light\n'
BARRIER = 'VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;'
PANE = '{geometry(arrowIndices, 3u, true), geometry(shaftIndices, 6u, false), geometry(panes, 12u, false)},\n                                        {1u, 2u, 4u});'
V = [
    ('the reference app, unchanged', [], 1),
    ('candidates never confirmed', [('shader.frag', CONFIRM, '')], 1),
    ('the ray flagged gl_RayFlagsOpaqueEXT', [('shader.frag', 'gl_RayFlagsTerminateOnFirstHitEXT', 'gl_RayFlagsOpaqueEXT')], 1),
    ('the ray\'s origin without its depth', [('shader.frag', '0xFF, worldPos, 0.001,', '0xFF, vec3(worldPos.xy, 0.0), 0.001,')], 1),
    ('rayQueryProceedEXT called once', [('shader.frag', LOOP, '  rayQueryProceedEXT(q);\n  {\n')], 1),
    ('the shaft built opaque', [('main.cpp', 'geometry(shaftIndices, 6u, false)', 'geometry(shaftIndices, 6u, true)')], 1),
    ('the structure visible to the vertex stage only', [('main.cpp', '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)', '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_VERTEX_BIT)')], 1),
    ('the rayQuery feature not enabled', [('main.cpp', '    rqFeatures.rayQuery = VK_TRUE;', '    rqFeatures.rayQuery = VK_FALSE;')], 1),
    ('the build\'s barrier left at the compute stage', [('main.cpp', BARRIER, 'VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;')], 1),
    # Added 11 November (job D): the pane, the shaders the learner now writes, and the reasons of the rules.
    ('no barrier after the builds at all', [('main.cpp', '            vkCmdPipelineBarrier2(cb, &di);\n', '')], 1),
    ('the panes left out', [('main.cpp', PANE, '{geometry(arrowIndices, 3u, true), geometry(shaftIndices, 6u, false)}, {1u, 2u});')], 1),
    ('the stripes decided in world space', [('shader.frag', 'rayQueryGetIntersectionObjectRayOriginEXT(q, false)', 'rayQueryGetWorldRayOriginEXT(q)'),
                                             ('shader.frag', 'rayQueryGetIntersectionObjectRayDirectionEXT(q, false)', 'rayQueryGetWorldRayDirectionEXT(q)')], 1),
    ('the ray\'s tmin 0', [('shader.frag', 'worldPos, 0.001, normalize(toLight)', 'worldPos, 0.0, normalize(toLight)')], 1),
    ('the ray\'s tmax 100, past the light', [('shader.frag', 'normalize(toLight), length(toLight));', 'normalize(toLight), 100.0);')], 1),
    ('the instance placed without the model matrix', [('main.cpp', '    id.transform = model;\n', '    id.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};\n')], 1),
    ('objectPos written as the world position', [('scene.vert', 'worldPos = w.xyz; objectPos = inPos;', 'worldPos = w.xyz; objectPos = w.xyz;')], 1),
    ('arrow.frag cutting the other stripes', [('arrow.frag', 'if (fract(objectPos.x * 10.0) < 0.5) discard;', 'if (fract(objectPos.x * 10.0) >= 0.5) discard;')], 1),
    ('the backdrop shader at #version 450', [('shader.frag', '#version 460', '#version 450')], 1),
    ('shader.frag not written yet, the app and arrow.frag written', [('shader.frag', None, None)], 1),
    # Added 11 November (job D), run after the others with ONLY= and appended: Step 8's rules.
    ('culling left at the builder\'s default', [('main.cpp', '.SetCullMode(FRG::Pipelines::CullMode::None)', '')], 1),
    ('the arrow drawn with the identity for its model', [('main.cpp', '        pc[1] = model;\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson125' / g, APP / g)
    for g in FILES:
        if any(f == g and a is None for f, a, b in pairs): continue      # a file the learner has not made yet
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g and a is not None:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '125'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
