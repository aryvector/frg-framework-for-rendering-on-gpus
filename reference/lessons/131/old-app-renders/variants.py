"""Lesson 131: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference/reference_apps/lesson131) and a scratch course
    with the reference engine, as run_reference_apps.sh builds it. The scratch course's path is taken out of what is
    printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson131')
APP = W / 'apps' / 'lesson131'
GIVEN = ('README.md', 'expected.spec')
FILES = ('main.cpp', 'shader.comp', 'trace.comp')
ROT = 'vec2 rotate = vec2(Hash(uint(px.x) * 1973u + uint(px.y) * 9277u), Hash(uint(px.x) * 26699u + uint(px.y) * 3181u)) * 2.3283064365386963e-10;'
ONE = """  vec2 u = fract(vec2(0.5, 0.0) + rotate);
  float r = sqrt(u.x), phi = 6.2831853 * u.y;
  vec3 d = vec3(r * cos(phi), r * sin(phi), sqrt(1.0 - u.x));   // cosine-weighted about the normal, +z
  rayQueryEXT a;
  rayQueryInitializeEXT(a, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit, 0.001, d, 0.3);
  while (rayQueryProceedEXT(a)) {}
  g.ao[k] = rayQueryGetIntersectionTypeEXT(a, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 1.0 : 0.0;
"""
SIXTEEN = """  int open = 0;
  for (int i = 0; i < 16; ++i) {
    vec2 u = fract(vec2((float(i) + 0.5) / 16.0, float(bitfieldReverse(uint(i))) * 2.3283064365386963e-10) + rotate);
    float r = sqrt(u.x), phi = 6.2831853 * u.y;
    vec3 d = vec3(r * cos(phi), r * sin(phi), sqrt(1.0 - u.x));
    rayQueryEXT a;
    rayQueryInitializeEXT(a, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, hit, 0.001, d, 0.3);
    while (rayQueryProceedEXT(a)) {}
    if (rayQueryGetIntersectionTypeEXT(a, true) == gl_RayQueryCommittedIntersectionNoneEXT) ++open;
  }
  g.ao[k] = float(open) / 16.0;
"""
ROWS = """    const Row rows[2] = {{arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, -0.5f, 1.f}, 1u},
                         {floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u}};
"""
FLOOR_FIRST = """    const Row rows[2] = {{floor, {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}, 0u},
                         {arrow, {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, -0.5f, 1.f}, 1u}};
"""
CUSTOM = 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true) * 2u'
OWN = 'uint(rayQueryGetIntersectionInstanceIdEXT(q, true)) * 2u'
DEPTH = '        w *= exp(-abs(g.depth[j] - g.depth[k]) / (0.02 * g.depth[k]));        // a depth step\n'
REBIND2 = '        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, filterPass.Layout(), 0, 1, &set, 0, nullptr);\n'
RANGE1 = """    auto tracePass = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(traceCode).AddDescriptorSetLayout(layout)
                              .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 8).Build(device), "Building pass 1");
"""
NORANGE1 = """    auto tracePass = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(traceCode).AddDescriptorSetLayout(layout)
                              .Build(device), "Building pass 1");
"""
BARRIER = '        di.pMemoryBarriers = &between;\n        vkCmdPipelineBarrier2(cb, &di);\n'
PUSH = '        vkCmdPushConstants(cb, filterPass.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, 8, &filter);\n'
V = [
    ('the reference app, unchanged', []),
    ('no filter: radius 0', [('main.cpp', 'filter{4, 1u};', 'filter{0, 1u};')]),
    ('a plain Gaussian filter: the edge flag 0', [('main.cpp', 'filter{4, 1u};', 'filter{4, 0u};')]),
    ('the edge-aware filter of radius 8', [('main.cpp', 'filter{4, 1u};', 'filter{8, 1u};')]),
    ('the same direction at every pixel (trace.comp)', [('trace.comp', ROT, 'vec2 rotate = vec2(0.0);')]),
    ('no barrier between the passes', [('main.cpp', BARRIER, '        di.pMemoryBarriers = &between;\n')]),
    ('the depth factor left out (shader.comp)', [('shader.comp', DEPTH, '')]),
    ("the filter's sigma the radius, not half of it (shader.comp)", [('shader.comp', 'sigma = max(float(pc.radius) * 0.5, 0.5);', 'sigma = max(float(pc.radius), 0.5);')]),
    ("the instance's own index for its custom index (trace.comp)", [('trace.comp', CUSTOM, OWN)]),
    ('the same, with the instances stored floor first', [('trace.comp', CUSTOM, OWN), ('main.cpp', ROWS, FLOOR_FIRST)]),
    ('the occlusion ray from tmin 0 (trace.comp)', [('trace.comp', 'hit, 0.001, d, 0.3);', 'hit, 0.0, d, 0.3);')]),
    ('the occlusion ray to tmax 100 (trace.comp)', [('trace.comp', 'hit, 0.001, d, 0.3);', 'hit, 0.001, d, 100.0);')]),
    ("sixteen occlusion rays, Lesson 126's (trace.comp)", [('trace.comp', ONE, SIXTEEN)]),
    ('pass 1 at a group of 4 by 4 (trace.comp)', [('trace.comp', 'layout(local_size_x = 8, local_size_y = 8) in;', 'layout(local_size_x = 4, local_size_y = 4) in;')]),
    ('no push constants recorded', [('main.cpp', PUSH, '')]),
    ('pass 1 without the push-constant range', [('main.cpp', RANGE1, NORANGE1)]),
    ('the set not bound again for pass 2', [('main.cpp', REBIND2, '')]),
    ('the set not bound again for pass 2, pass 1 without the push-constant range', [('main.cpp', REBIND2, ''), ('main.cpp', RANGE1, NORANGE1)]),
    ('the set layout without binding 2', [('main.cpp', '\n                           .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)', '')]),
    ('the allocator without a storage buffer descriptor', [('main.cpp', '\n                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)', '')]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson131' / g, APP / g)
    for g in FILES:
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '131'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
