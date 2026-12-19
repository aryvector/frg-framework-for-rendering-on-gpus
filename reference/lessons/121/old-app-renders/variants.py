"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson121) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 121: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, the four shaders among them, comes from the reference app (job D, 11 November: the learner writes
    the shaders, so the course no longer ships them); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson121')
APP = W / 'apps' / 'lesson121'
FILES = ('main.cpp', 'gen.rgen', 'sky.rmiss', 'hit.rchit', 'shader.rahit')
# Lesson 120's scene, as a learner who copies Lesson 120's app brings it: the blocker out of view, and the instances
# stored as custom indices 2, 0, 1, then the blocker, 3.
SCENE = '''    // Its three instances, custom indices 0, 1 and 2, each a turn about z, then a move.
    const std::array<float, 16> places[3] = {TurnAndMove(0.f, -0.45f, 0.45f), TurnAndMove(90.f, 0.45f, 0.40f), TurnAndMove(225.f, 0.f, -0.45f)};
    std::vector<VkAccelerationStructureInstanceKHR> instances;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        FRG::RayTracing::AsInstanceDesc id;
        id.transform = places[k];
        id.customIndex = k;
        id.blas = arrow;'''
def lesson120(opaque): return f'''    const VkDeviceAddress blocker = bottom({{0.69f, 0.55f, 1.5f, 0.76f, 0.55f, 1.5f, 0.69f, 0.73f, 1.5f, 0.76f, 0.73f, 1.5f}},
                                           {{0u, 1u, 2u, 1u, 3u, 2u}}, {opaque});
    const std::array<float, 16> places[4] = {{TurnAndMove(0.f, -0.45f, 0.45f), TurnAndMove(90.f, 0.45f, 0.40f), TurnAndMove(225.f, 0.f, -0.45f),
                                             TurnAndMove(0.f, 0.f, 0.f)}};
    std::vector<VkAccelerationStructureInstanceKHR> instances;
    for (const uint32_t k : {{2u, 0u, 1u, 3u}})
    {{
        FRG::RayTracing::AsInstanceDesc id;
        id.transform = places[k];
        id.customIndex = k;
        id.blas = k < 3u ? arrow : blocker;'''
V = [
    ('the reference app, unchanged', [], 1),
    ('the geometry left opaque', [('main.cpp', '                                         {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u}, false);', '                                         {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u}, true);')], 1),
    ('the camera\'s ray opaque', [('gen.rgen', 'gl_RayFlagsNoneEXT', 'gl_RayFlagsOpaqueEXT')], 1),
    ('terminateRayEXT in place of ignoreIntersectionEXT', [('shader.rahit', 'ignoreIntersectionEXT;', 'terminateRayEXT;')], 1),
    ('the weights given to the wrong vertices', [('hit.rchit', 'vec3 w = vec3(1.0 - bary.x - bary.y, bary.x, bary.y);', 'vec3 w = vec3(bary.x, bary.y, 1.0 - bary.x - bary.y);')], 1),
    ('shader.rahit not made yet, the app and the other three shaders written', [('shader.rahit', None, None)], 1),
    # Added 11 November (job D): the shaders the learner now writes, and the reasons of the rules.
    ('the other bands cut', [('shader.rahit', 'if (fract(bary.x * 4.0) < 0.5) ignoreIntersectionEXT;', 'if (fract(bary.x * 4.0) >= 0.5) ignoreIntersectionEXT;')], 1),
    ('the bands of bary.y', [('shader.rahit', 'if (fract(bary.x * 4.0) < 0.5) ignoreIntersectionEXT;', 'if (fract(bary.y * 4.0) < 0.5) ignoreIntersectionEXT;')], 1),
    ('the camera in shader.rgen, not gen.rgen', [('main.cpp', 'rt.AddShader(folder / "gen.rgen");', 'rt.AddShader(folder / "shader.rgen");'), ('gen.rgen', 'RENAME', 'shader.rgen')], 1),
    ('the hit group\'s two shaders the other way round', [('main.cpp', 'rt.AddTriangleHitGroup(hit, cut);', 'rt.AddTriangleHitGroup(cut, hit);')], 1),
    ('the hit group without the any hit', [('main.cpp', 'rt.AddTriangleHitGroup(hit, cut);', 'rt.AddTriangleHitGroup(hit);')], 1),
    ('recursion depth 2, as Lesson 120\'s', [('main.cpp', 'SetMaxRecursionDepth(1u)', 'SetMaxRecursionDepth(2u)')], 1),
    ('binding 1 for the closest-hit stage too, as Lesson 120\'s', [('main.cpp', '.AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)', '.AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)')], 1),
    ('Lesson 120\'s scene carried over: the blocker not opaque, the order 2, 0, 1, 3', [('main.cpp', SCENE, lesson120('false'))], 1),
    ('Lesson 120\'s scene carried over: the blocker opaque, the order 2, 0, 1, 3', [('main.cpp', SCENE, lesson120('true'))], 1),
    ('rays through pixel corners', [('gen.rgen', '(vec2(gl_LaunchIDEXT.xy) + 0.5)', 'vec2(gl_LaunchIDEXT.xy)')], 1),
    ('launch y not flipped', [('gen.rgen', '-p.y * k', 'p.y * k')], 1),
    ('the sky by the direction not halved, up = y', [('sky.rmiss', 'float up = gl_WorldRayDirectionEXT.y * 0.5 + 0.5;', 'float up = gl_WorldRayDirectionEXT.y;')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(C / 'apps' / 'lesson121' / g, APP / g)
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
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '121'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
