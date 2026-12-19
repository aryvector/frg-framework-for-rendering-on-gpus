"""Lesson 147: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files: every app file, main.cpp and shader.comp, comes from the reference app
    (reference/reference_apps/lesson147); only README.md and expected.spec come from the course."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson147')
APP = W / 'apps' / 'lesson147'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('no depth test', [('shader.comp', "if (h.y < 0.0 || abs(h.y - expected) > 0.01 * expected) {", "if (h.y < 0.0) {")]),
    ("projected with frame 1's eye", [('shader.comp', "const vec2 old = Project(kEye0, p);", "const vec2 old = Project(kEye1, p);")]),
    ('an absolute depth tolerance', [('shader.comp', "abs(h.y - expected) > 0.01 * expected", "abs(h.y - expected) > 0.000001")]),
    ('the old position truncated', [('shader.comp', "const ivec2 op = ivec2(floor(old + 0.5));", "const ivec2 op = ivec2(old);")]),
    ('only pass 1 dispatched', [('main.cpp', "        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pass0, pass0);\n        vkCmdDispatch(cb, groups.x, groups.y, groups.z);\n", "")]),
    ('the history not written into the set', [('main.cpp', "        .WriteImage(2, history.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)\n", "")]),
    ("the box's transform left out", [('main.cpp', "        if (k == 1u) id.transform = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.4f, 0.f, 1.f};   // column-major\n", "")]),
    ('the barrier between the passes left out', [('main.cpp', "        vkCmdPipelineBarrier2(cb, &dependency);\n", "")]),
    # Added 11 November (job D: the learner writes the shader).
    ('the checker by % 2, not & 1', [('shader.comp', "+ int(floor(p.z * 4.0))) & 1) == 0", "+ int(floor(p.z * 4.0))) % 2) == 0")]),
    ("the camera's rays through the pixels' corners", [('shader.comp', "const float u = (2.0 * (pixel.x + 0.5) / kSize - 1.0) * t, v = (1.0 - 2.0 * (pixel.y + 0.5) / kSize) * t;",
                                                       "const float u = (2.0 * pixel.x / kSize - 1.0) * t, v = (1.0 - 2.0 * pixel.y / kSize) * t;")]),
    ('the projection without its half pixel', [('shader.comp', "return vec2((u + 1.0) * 0.5 * kSize - 0.5, (1.0 - v) * 0.5 * kSize - 0.5);",
                                               "return vec2((u + 1.0) * 0.5 * kSize, (1.0 - v) * 0.5 * kSize);")]),
    ("the camera's up the world's y, not at right angles to forward", [('shader.comp', "vec3 TrueUp() { return cross(Right(), Forward()); }", "vec3 TrueUp() { return vec3(0, 1, 0); }")]),
    ('each frame looking at the target from its own eye', [
        ('shader.comp', "vec3 Forward() { return normalize(kTarget - 0.5 * (kEye0 + kEye1)); }", "vec3 gEye = kEye0;\nvec3 Forward() { return normalize(kTarget - gEye); }"),
        ('shader.comp', "    const vec3 d = CameraDirection(vec2(px)); const float t = Trace(kEye0, d);", "    gEye = kEye0; const vec3 d = CameraDirection(vec2(px)); const float t = Trace(kEye0, d);"),
        ('shader.comp', "  const vec3 d = CameraDirection(vec2(px)); const float t = Trace(kEye1, d);", "  gEye = kEye1; const vec3 d = CameraDirection(vec2(px)); const float t = Trace(kEye1, d); gEye = kEye0;")]),
    ("the camera's direction not normalised", [('shader.comp', "  return normalize(Forward() + u * Right() + v * TrueUp());", "  return Forward() + u * Right() + v * TrueUp();")]),
    ('the error not limited to 1', [('shader.comp', "err = min(1.0, 4.0 * abs(h.x - Checker(p)));", "err = 4.0 * abs(h.x - Checker(p));")]),
    ('no test for a history that saw nothing', [('shader.comp', "if (h.y < 0.0 || abs(h.y - expected) > 0.01 * expected) {", "if (abs(h.y - expected) > 0.01 * expected) {")]),
    ('the history not moved to GENERAL', [('main.cpp', "        FRG::Resources::TransitionImage(cb, history.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n", "")]),
    ("Lesson 146's plan, 256 by 128, for each pass", [('main.cpp', "FRG::PathTracing::PlanPathTracer({128, 128}, 1u, 0u, local);", "FRG::PathTracing::PlanPathTracer({256, 128}, 1u, 0u, local);")]),
    ('the pipeline without the set layout', [('main.cpp', "FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout)", "FRG::Pipelines::ComputePipelineBuilder().SetShader(code)")]),
    ('the allocator with one storage image a set', [('main.cpp', "SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2)", "SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson147' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '147'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
