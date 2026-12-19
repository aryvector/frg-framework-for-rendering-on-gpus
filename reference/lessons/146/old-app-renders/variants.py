"""Lesson 146: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files: every app file, main.cpp and shader.comp, comes from the reference app
    (reference/reference_apps/lesson146); only README.md and expected.spec come from the course."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson146')
APP = W / 'apps' / 'lesson146'
GIVEN = ('README.md', 'expected.spec')
# The box's corners as the reference app lists them, four a face, in order round it; and the same with each face's third and
# fourth corners swapped: reading order, (-1, -1), (1, -1), (-1, 1), (1, 1) on the face, for which 0, 1, 2 and 0, 2, 3 are
# not the face's two halves.
BOX = (REF / 'main.cpp').read_text().split('    const float boxVertices[] = {', 1)[1].split('};', 1)[0]
def _reading(block):
    out = []
    for line in block.split('\n'):
        body, _, note = line.partition('//')
        nums = [n.strip() for n in body.split(',') if n.strip()]
        assert len(nums) == 12, line
        c = [nums[0:3], nums[3:6], nums[9:12], nums[6:9]]
        lead = line[:len(line) - len(line.lstrip())]
        out.append(lead + ',  '.join(', '.join(f'{v:>2}' for v in k) for k in c) + (',     //' + note if note else ''))
    return '\n'.join(out)
READING = _reading(BOX)
V = [
    ('the reference app, unchanged', []),
    ('W without M', [('shader.comp', "const float W = weightSum / (float(m) * keptTarget);", "const float W = weightSum / keptTarget;")]),
    ('candidates weighed by p_hat alone', [('shader.comp', "weight = target * 32.0;", "weight = target;")]),
    ('the weight added after the keep test', [('shader.comp', "        weightSum += weight;\n        if (NextFloat(state) * weightSum < weight) { kept = k; keptTarget = target; }",
                                              "        if (NextFloat(state) * weightSum < weight) { kept = k; keptTarget = target; }\n        weightSum += weight;")]),
    ('no shadow ray', [('shader.comp', "  return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 1.0 : 0.0;", "  return 1.0;")]),
    ('power sampling not normalised', [('shader.comp', "* totalPower / kLights[k].w;", "/ kLights[k].w;")]),
    ("the box's transform left out", [('main.cpp', "        if (k == 1u) id.transform = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.4f, 0.f, 1.f};   // column-major\n", "")]),
    ('the box left out of the top level', [('main.cpp', "    for (uint32_t k = 0; k < 2u; ++k)\n    {\n        FRG::RayTracing::AsInstanceDesc id;", "    for (uint32_t k = 0; k < 1u; ++k)\n    {\n        FRG::RayTracing::AsInstanceDesc id;")]),
    ('16 samples pushed, not 4', [('main.cpp', "const uint32_t pushed[2] = {1u, 4u};", "const uint32_t pushed[2] = {1u, 16u};")]),
    ("the box's corners in reading order, not round each face", [('main.cpp', BOX, READING)]),
    ("the box's transform written row-major", [('main.cpp', "id.transform = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.4f, 0.f, 1.f};",
                                                "id.transform = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.f, 0.4f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.f, 0.f, 1.f};")]),
    # Added 11 November (job D: the learner writes the shader).
    ('the shading point not offset, the shadow ray from it with tmin 0', [('shader.comp', "const vec3 p = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));",
                                                                        "const vec3 p = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);")]),
    ('the shadow ray as long as the distance to the light', [('shader.comp', "d / dist, dist * (1.0 - 1e-4));", "d / dist, dist);")]),
    ('the shadow ray without gl_RayFlagsTerminateOnFirstHitEXT', [('shader.comp', "gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT", "gl_RayFlagsOpaqueEXT")]),
    ('every pixel seeded alike', [('shader.comp', "uint state = PixelRng(uint(px.x), uint(px.y), uint(size.x), 0u);", "uint state = PixelRng(0u, 0u, uint(size.x), 0u);")]),
    ('the contribution without its cosine', [('shader.comp', "return kAlbedo / kPi * kLights[k].w * max(d.y, 0.0) / sqrt(d2) / d2;", "return kAlbedo / kPi * kLights[k].w / d2;")]),
    ('one camera across the whole width, not one a band', [('shader.comp', "const vec3 eye = vec3((float(px.x % 64) + 0.5) / 64.0 * 2.0 - 1.0, 2.0,", "const vec3 eye = vec3((float(px.x) + 0.5) / 256.0 * 2.0 - 1.0, 2.0,")]),
    ("the samples' sum not divided by their number", [('shader.comp', "imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));", "imageStore(frame, px, vec4(vec3(sum), 1.0));")]),
    ('no guard for a reservoir that kept nothing', [('shader.comp', "      if (keptTarget > 0.0) {", "      if (true) {")]),
    ('the push constants not recorded', [('main.cpp', "        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);\n", "")]),
    ('the pipeline without the set layout', [('main.cpp', "FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout)", "FRG::Pipelines::ComputePipelineBuilder().SetShader(code)")]),
    ('no reservoir: bands C and D choose uniformly, as band A', [('shader.comp', "    if (band == 0u) {", "    if (band == 0u || band >= 2u) {")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson146' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '146'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
