"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson136) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 136: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    Both files of the app, shader.comp among them, come from the reference app (job D, 11 November: the learner writes the
    shader, so the course no longer ships estimate.comp); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson136')
APP = W / 'apps' / 'lesson136'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('the pixel left out of the seed', [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(0x9E3779B9u);')]),
    ('every band 4 samples', [('shader.comp', 'const uint samples = pc.samples << (2u * band);', 'const uint samples = pc.samples;')]),
    ('the sum divided by N - 1', [('shader.comp', 'vec4(vec3(sum / float(samples)), 1.0)', 'vec4(vec3(sum / float(samples - 1u)), 1.0)')]),
    ('the sum divided by 4 whatever N', [('shader.comp', 'vec4(vec3(sum / float(samples)), 1.0)', 'vec4(vec3(sum / float(pc.samples)), 1.0)')]),
    ('16 samples pushed, not 4', [('main.cpp', 'const uint32_t pushed[2] = {1u, 4u};', 'const uint32_t pushed[2] = {1u, 16u};')]),
    ('the seed without its constant', [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u);')]),
    ('the bounce from the hit point itself, not offset', [('shader.comp', 'const vec3 hitPoint = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));', 'const vec3 hitPoint = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);')]),
    ('the uniform pdf written 1 / pi', [('shader.comp', 'w.y / (1.0 / (2.0 * kPi));', 'w.y / (1.0 / kPi);')]),
    ('the cosine left out of the sample', [('shader.comp', 'sum += (kAlbedo / kPi) * incoming * w.y / (1.0 / (2.0 * kPi));', 'sum += (kAlbedo / kPi) * incoming / (1.0 / (2.0 * kPi));')]),
    ('the albedo alone for f', [('shader.comp', 'sum += (kAlbedo / kPi) * incoming * w.y / (1.0 / (2.0 * kPi));', 'sum += kAlbedo * incoming * w.y / (1.0 / (2.0 * kPi));')]),
    ('no push constants recorded', [('main.cpp', '        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);\n', '')]),
    ('the build barrier without the compute stage', [('main.cpp', 'mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;', 'mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;')]),
    ('the shader at #version 450', [('shader.comp', '#version 460', '#version 450')]),
    ('the camera ray left out: the floor point from the pixel alone', [('shader.comp', '  rayQueryEXT q;\n  rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF, eye, 0.0, vec3(0, -1, 0), 100.0);\n  while (rayQueryProceedEXT(q)) {}\n  if (rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT) { imageStore(frame, px, vec4(1, 0, 1, 1)); return; }\n  const vec3 hitPoint = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));\n', '  const vec3 hitPoint = OffsetRayOrigin(vec3(eye.x, 0.0, eye.z), vec3(0, 1, 0));\n')]),
    ('the bounce ray left out: the sky always', [('shader.comp', '    rayQueryEXT b;\n    rayQueryInitializeEXT(b, scene, gl_RayFlagsOpaqueEXT, 0xFF, hitPoint, 0.0, w, 100.0);\n    while (rayQueryProceedEXT(b)) {}\n    const float incoming = rayQueryGetIntersectionTypeEXT(b, true) == gl_RayQueryCommittedIntersectionNoneEXT ? Sky(w) : 0.0;\n', '    const float incoming = Sky(w);\n')]),
    ('the state passed by value, not inout', [('shader.comp', 'float Random(inout uint state) {', 'float Random(uint state) {'), ('shader.comp', 'vec3 UniformDirection(inout uint state) {', 'vec3 UniformDirection(uint state) {')]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson136' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '136'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
