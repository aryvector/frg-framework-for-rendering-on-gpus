"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson122) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 122: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, the four shaders among them, comes from the reference app (job D, 11 November: the learner writes
    the shaders, so the course no longer ships them); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson122')
APP = W / 'apps' / 'lesson122'
FILES = ('main.cpp', 'gen.rgen', 'sky.rmiss', 'hit.rchit', 'shader.rint')
CENTRES = 'const float spheres[3][4] = {{-0.45f, 0.35f, 0.5f, 0.28f}, {0.45f, 0.35f, 0.5f, 0.28f}, {0.f, -0.40f, 0.5f, 0.33f}};'
CENTRES0 = 'const float spheres[3][4] = {{-0.45f, 0.35f, 0.f, 0.28f}, {0.45f, 0.35f, 0.f, 0.28f}, {0.f, -0.40f, 0.f, 0.33f}};'
S = 'const vec4 S[3] = vec4[](vec4(-0.45, 0.35, 0.5, 0.28), vec4(0.45, 0.35, 0.5, 0.28), vec4(0.0, -0.40, 0.5, 0.33));'
S0 = 'const vec4 S[3] = vec4[](vec4(-0.45, 0.35, 0.0, 0.28), vec4(0.45, 0.35, 0.0, 0.28), vec4(0.0, -0.40, 0.0, 0.33));'
MOVE = 'id.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, -0.5f, 1.f};'
IDENTITY = 'id.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};'
WORLD = [('shader.rint', 'gl_ObjectRayOriginEXT', 'gl_WorldRayOriginEXT'), ('shader.rint', 'gl_ObjectRayDirectionEXT', 'gl_WorldRayDirectionEXT')]
ANYHIT = '#version 460\n#extension GL_EXT_ray_tracing : require\nhitAttributeEXT vec3 normal;\nvoid main() {\n  if (abs(dot(normal, normal) - 1.0) > 0.01) ignoreIntersectionEXT;\n}\n'
ANYBASE = [('main.cpp', '    rt.AddProceduralHitGroup(sphere, hit);', '    const uint32_t any = rt.AddShader(folder / "any.rahit");\n    rt.AddProceduralHitGroup(sphere, hit, any);'),
           ('main.cpp', '    bg.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;\n', ''), ('gen.rgen', 'gl_RayFlagsOpaqueEXT', 'gl_RayFlagsNoneEXT')]
ANY = ANYBASE + [('any.rahit', 'NEW', ANYHIT)]
ANY_ALL = ANYBASE + [('any.rahit', 'NEW', ANYHIT.replace('  if (abs(dot(normal, normal) - 1.0) > 0.01) ignoreIntersectionEXT;', '  ignoreIntersectionEXT;'))]
LATE = [('shader.rint', '  normal = normalize(o + t * d);\n  reportIntersectionEXT(t, 0u);\n', '  reportIntersectionEXT(t, 0u);\n  normal = normalize(o + t * d);\n')]
V = [
    ('the reference app, unchanged', [], 1),
    ('the far root of the quadratic', [('shader.rint', 'float t = (-b - sqrt(disc)) / a;', 'float t = (-b + sqrt(disc)) / a;')], 1),
    ('the hit attribute never written', [('shader.rint', '  normal = normalize(o + t * d);\n', '')], 5),
    ('the boxes at 60% of the radius', [('main.cpp', 'z = spheres[k][2], r = spheres[k][3];', 'z = spheres[k][2], r = spheres[k][3] * 0.6f;')], 1),
    ('a triangles hit group for the boxes', [('main.cpp', '    rt.AddProceduralHitGroup(sphere, hit);', '    rt.AddTriangleHitGroup(hit);')], 1),
    ('reportIntersectionEXT left out', [('shader.rint', '  reportIntersectionEXT(t, 0u);\n', '')], 1),
    ('shader.rint not made yet, the app and the other three shaders written', [('shader.rint', None, None)], 1),
    # Added 11 November (job D): the object-space scene, the shaders the learner now writes, and the reasons of the rules.
    ('the normal written after reportIntersectionEXT', [('shader.rint', '  normal = normalize(o + t * d);\n  reportIntersectionEXT(t, 0u);\n', '  reportIntersectionEXT(t, 0u);\n  normal = normalize(o + t * d);\n')], 5),
    ('the ray in world space, not object space', WORLD, 1),
    ('the scene before the move (centres at z 0, the identity), the ray in world space',
     [('main.cpp', CENTRES, CENTRES0), ('main.cpp', MOVE, IDENTITY), ('shader.rint', S, S0)] + WORLD, 1),
    ('the instance not moved', [('main.cpp', MOVE, IDENTITY)], 1),
    ('the boxes at the world centres, z 0', [('main.cpp', CENTRES, CENTRES0)], 1),
    ('the normal not normalised', [('shader.rint', 'normal = normalize(o + t * d);', 'normal = o + t * d;')], 1),
    ('the light by the normal without max(..., 0)', [('hit.rchit', 'float lambert = max(dot(normal, normalize(vec3(0.5, 0.7, 0.6))), 0.0);', 'float lambert = dot(normal, normalize(vec3(0.5, 0.7, 0.6)));')], 1),
    ('the light direction not normalised', [('hit.rchit', 'normalize(vec3(0.5, 0.7, 0.6))', 'vec3(0.5, 0.7, 0.6)')], 1),
    ('the colour by the custom index, not the primitive', [('hit.rchit', 'vec3 base = gl_PrimitiveID == 0 ? vec3(0.9, 0.2, 0.2) : (gl_PrimitiveID == 1 ? vec3(0.2, 0.8, 0.2) : vec3(0.2, 0.4, 0.9));', 'vec3 base = gl_InstanceCustomIndexEXT == 0 ? vec3(0.9, 0.2, 0.2) : (gl_InstanceCustomIndexEXT == 1 ? vec3(0.2, 0.8, 0.2) : vec3(0.2, 0.4, 0.9));')], 1),
    ('the procedural hit group\'s two shaders the other way round', [('main.cpp', 'rt.AddProceduralHitGroup(sphere, hit);', 'rt.AddProceduralHitGroup(hit, sphere);')], 1),
    ('the camera in shader.rgen, not gen.rgen', [('main.cpp', 'rt.AddShader(folder / "gen.rgen");', 'rt.AddShader(folder / "shader.rgen");'), ('gen.rgen', 'RENAME', 'shader.rgen')], 1),
    ('the boxes not opaque', [('main.cpp', '    bg.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;\n', '')], 1),
    ('Lesson 121\'s camera, gl_RayFlagsNoneEXT', [('gen.rgen', 'gl_RayFlagsOpaqueEXT', 'gl_RayFlagsNoneEXT')], 1),
    # Added 11 November (the review's experiment, exp/run122.sh, made a variant here; run with ONLY= and appended): an
    # any-hit shader in the procedural group that ignores a hit whose normal is not one long; the boxes not opaque and
    # the camera's ray not opaque, so that it runs. Written late, the normal would reach it only by this GPU's grace.
    ('an any hit in the group, the normal written before the report', ANY, 1),
    ('an any hit in the group, the normal written after the report', ANY + LATE, 3),
    ('an any hit in the group that ignores every hit (the control)', ANY_ALL, 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson122' / g, APP / g)
    for g in FILES:
        if any(f == g and a is None for f, a, b in pairs): continue      # a file the learner has not made yet
        t = (REF / g).read_text()
        out = g
        for f, a, b in pairs:
            if f == g and a == 'RENAME': out = b
            elif f == g and a is not None:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / out).write_text(t)
    for f, a, b in pairs:
        if a == 'NEW': (APP / f).write_text(b)                        # a file the reference app does not have
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '122'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
