"""Lesson 117: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson117) and a scratch course with
    the reference engine, as run_reference_apps.sh assembles it; a learner's copy of the course has neither.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson117')
APP = W / 'apps' / 'lesson117'
V = [
    ('the reference app, unchanged', [], 1),
    ('the opaque ray flag', [('shader.comp', 'rayQueryInitializeEXT(q, scene, gl_RayFlagsNoneEXT,', 'rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT,')], 1),
    ('the panel built opaque', [('main.cpp', 'FRG::RayTracing::BlasGeometry panel = triangles(vb, 4u, ib, 6u, false);', 'FRG::RayTracing::BlasGeometry panel = triangles(vb, 4u, ib, 6u, true);')], 1),
    ('the first candidate confirmed, the query terminated', [('shader.comp', '        if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) ++count;', '        if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) { ++count; rayQueryConfirmIntersectionEXT(q); rayQueryTerminateEXT(q); }')], 1),
    # Added 11 November (job D): the panel flagged NO_DUPLICATE_ANY_HIT_INVOCATION, and what passes.
    ('without NO_DUPLICATE_ANY_HIT_INVOCATION on the panel', [('main.cpp', '    panel.geometry.flags |= VK_GEOMETRY_NO_DUPLICATE_ANY_HIT_INVOCATION_BIT_KHR;\n', '')], 1),
    ('the type asked of the committed hit, against the candidate triangle constant', [('shader.comp', 'rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT', 'rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCandidateIntersectionTriangleEXT')], 1),
    ('the type asked of the committed hit, against the committed triangle constant', [('shader.comp', 'rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT', 'rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT')], 1),
    ('every candidate counted, its type not tested', [('shader.comp', '        if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) ++count;', '        ++count;')], 1),
    ("the panels' depths left out, all at z 0", [('main.cpp', 'x, y, z, 1.f};', 'x, y, 0.f, 1.f};')], 1),
    ('both levels built with ALLOW_UPDATE', [('main.cpp', 'panel.range.primitiveCount, 0u);', 'panel.range.primitiveCount, VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR);'),
                                             ('main.cpp', 'uint32_t(records.size()), 0u);', 'uint32_t(records.size()), VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR);')], 1),
    ("rays through the pixels' corners", [('shader.comp', '(vec2(p) + 0.5) / 64.0', 'vec2(p) / 64.0')], 1),
    # Added in the fix round (11 November): the records' address 4 bytes off a multiple of 16, with the app's check and without it.
    ("the instances' address 4 bytes on, off the 16", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;')], 1),
    ("the instances' address 4 bytes on, and no check", [('main.cpp', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address");', 'Take(instanceBuffer.DeviceAddress(), "Reading the instances\' address") + 4u;'),
                                                       ('main.cpp', '    if (instancesAt % 16u != 0u) Fail("The instances\' address is not 16-byte aligned");\n', '')], 1),
    ('the floor not forced opaque', [('main.cpp', '        fd.flags = VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR;\n', '')], 1),
    ('no floor', [('main.cpp', '        records.push_back(*made);\n    }\n    FRG::Resources::Buffer& instanceBuffer', '    }\n    FRG::Resources::Buffer& instanceBuffer')], 1),
    ('no floor, and the type asked of the committed hit, against the candidate triangle constant', [('main.cpp', '        records.push_back(*made);\n    }\n    FRG::Resources::Buffer& instanceBuffer', '    }\n    FRG::Resources::Buffer& instanceBuffer'),
        ('shader.comp', 'rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT', 'rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCandidateIntersectionTriangleEXT')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson117' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '117'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
