"""Lesson 135: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference/reference_apps/lesson135) and a scratch course
    with the reference engine, as run_reference_apps.sh builds it. The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson135')
APP = W / 'apps' / 'lesson135'
GIVEN = ('README.md', 'expected.spec')
NOBOUNCE = """    rayQueryEXT b;
    rayQueryInitializeEXT(b, scene, gl_RayFlagsOpaqueEXT, 0xFF, hitPoint, 0.0, w, 100.0);
    while (rayQueryProceedEXT(b)) {}
    const float incoming = rayQueryGetIntersectionTypeEXT(b, true) == gl_RayQueryCommittedIntersectionNoneEXT ? Sky(w) : 0.0;
"""
NEARZERO = [('shader.comp', f'abs(p.{c}) < 1.0 / 32.0 ? p.{c} + n.{c} / 65536.0 : pi.{c}', f'pi.{c}') for c in 'xyz']
# The camera ray's distance one float step further than this GPU reports it, as another GPU's rounding may give it.
T = 'eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true)'
T1 = 'eye + vec3(0, -1, 0) * uintBitsToFloat(floatBitsToUint(rayQueryGetIntersectionTEXT(q, true)) + 1u)'
V = [
    ('the reference app, unchanged', []),
    ('the albedo alone as the weight, in both halves', [('shader.comp', 'sum += f * incoming * cosTheta / pdf;', 'sum += kAlbedo * incoming;')]),
    ('the uniform pdf written 1 / pi', [('shader.comp', 'pdf = 1.0 / (2.0 * kPi); }', 'pdf = 1.0 / kPi; }')]),
    ('the cosine term left out', [('shader.comp', 'sum += f * incoming * cosTheta / pdf;', 'sum += f * incoming / pdf;')]),
    ('cosine-weighted directions in both halves', [('shader.comp', 'if (uniformHalf) { w = UniformDirection', 'if (false) { w = UniformDirection')]),
    ('the bounce ray from the hit point itself, not offset',
     [('shader.comp', 'const vec3 hitPoint = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));',
       'const vec3 hitPoint = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);')]),
    ('16 samples pushed, not 256', [('main.cpp', 'const uint32_t pushed[2] = {1u, 256u};', 'const uint32_t pushed[2] = {1u, 16u};')]),
    ('no push constants recorded', [('main.cpp', '        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);\n', '')]),
    ('no push constants recorded, maintenance4 enabled',
     [('main.cpp', '    rqFeatures.rayQuery = VK_TRUE;\n',
       '    rqFeatures.rayQuery = VK_TRUE;\n    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};\n    v13.maintenance4 = VK_TRUE;\n'),
      ('main.cpp', '.AddExtensionStruct(&rqFeatures)', '.AddExtensionStruct(&rqFeatures).AddExtensionStruct(&v13)'),
      ('main.cpp', '        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);\n', '')]),
    ('maxBounces 0 pushed, not 1', [('main.cpp', 'const uint32_t pushed[2] = {1u, 256u};', 'const uint32_t pushed[2] = {0u, 256u};')]),
    ('the random state without the constant: pixel (0, 0) seeded 0', [('shader.comp', 'uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint(px.y) * 6271u);')]),
    ('the same random state at every pixel', [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(0x9E3779B9u);')]),
    ('cosine-weighted directions with r, not sqrt(r), for the radius', [('shader.comp', 'const float r = Random(state), phi = 2.0 * kPi * Random(state), s = sqrt(r);', 'const float r = Random(state), phi = 2.0 * kPi * Random(state), s = r;')]),
    ('the uniform half the right half: px.x >= size.x / 2', [('shader.comp', 'const bool uniformHalf = px.x < size.x / 2;', 'const bool uniformHalf = px.x >= size.x / 2;')]),
    ('the camera ray not confirmed: the floor assumed at distance 2', [('shader.comp', 'eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true)', 'eye + vec3(0, -1, 0) * 2.0')]),
    ('another seed for each pixel: other multipliers and constant', [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(uint(px.x) * 1973u ^ uint(px.y) * 9277u ^ 0x2545F491u);')]),
    ("another seed for each pixel: the pixel's index plus 1", [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(uint(px.y) * 256u + uint(px.x) + 1u);')]),
    ("the seed a Hash of the pixel's index", [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(uint(px.y) * 256u + uint(px.x));')]),
    ('no bounce ray: the sky taken for every direction', [('shader.comp', NOBOUNCE, '    const float incoming = Sky(w);\n')]),
    ('OffsetRayOrigin without its rule near zero', NEARZERO),
    ('the camera ray\'s distance one float step past 2', [('shader.comp', T, T1)]),
    ('OffsetRayOrigin without its rule near zero, the distance one float step past 2', NEARZERO + [('shader.comp', T, T1)]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson135' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '135'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
