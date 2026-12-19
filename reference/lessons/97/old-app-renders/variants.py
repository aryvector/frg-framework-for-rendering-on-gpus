"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson97) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 97: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run (a barrier left out) is run three times.
    Every file of the app, its six shaders among them, comes from the reference app (job D, 11 November: the learner
    writes the shaders, so the course no longer ships layers.vert, gbuffer.frag, lighting.frag, vis.frag and
    fullscreen.vert); README.md, expected.spec, b2f.bin and f2b.bin from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson97')
APP = W / 'apps' / 'lesson97'
LOGGED = {'the depth image\'s first barrier through the colour aspect': 'InvalidImageAspect'}
EDGE = '''    // What only the ids know, as in Lesson 95: where the pixel to the right shows another triangle (not nothing), white.
    const ivec2 right = ivec2(gl_FragCoord.xy) + ivec2(1, 0);
    if (right.x < textureSize(visBuffer, 0).x) {             // inside the target: a fetch outside it is undefined
        const uint next = texelFetch(visBuffer, right, 0).r;
        if (next != 0u && next != id) o = vec4(1.0);
    }
'''
WHITE = '            if (colours[k] == albedo.View()) ca[k].clearValue.color = {{1.0f, 1.0f, 1.0f, 1.0f}};\n'
TEST = '    if (dot(n, n) < 0.25) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }   // cleared, or shorter than 0.5: nothing drawn\n'
V = [
    ('the reference app, unchanged', [], 1),
    ('the normal stored in RGBA8 UNORM', [('main.cpp', 'auto normal = target(VK_FORMAT_R16G16B16A16_SFLOAT, 0, "Creating the normal target");',
                                           'auto normal = target(VK_FORMAT_R8G8B8A8_UNORM, 0, "Creating the normal target");'),
                                          ('main.cpp', 'auto gGeometry = geometry("gbuffer.frag", {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT},',
                                           'auto gGeometry = geometry("gbuffer.frag", {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM},')], 1),
    ('the resolve mapping the id through the other draw order', [('shader.frag', 'o = vec4(Shade((id - 1u) / 2u), 1.0);', 'o = vec4(Shade(3u - (id - 1u) / 2u), 1.0);')], 1),
    ('no barrier on depth between the two first passes', [('main.cpp', '            FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);\n', '')], 3),
    ('no barrier on the frame between the lighting pass and the resolve', [('main.cpp', '            FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', '')], 3),
    # added 11 November (job D): the learner now writes every shader, and every rule of Steps 7 to 11 is measured
    ('the lighting pass without its test for nothing drawn', [('lighting.frag', TEST, '')], 1),
    ('the same, with the albedo cleared to 0 as the app did before 11 November', [('lighting.frag', TEST, ''), ('main.cpp', WHITE, '')], 1),
    ('the reference app, with the albedo cleared to 0 as before 11 November', [('main.cpp', WHITE, '')], 1),
    ('the resolve without its test for 0', [('shader.frag', '    if (id == 0u) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }   // nothing drawn here\n', '')], 1),
    ('the resolve with id / 2: the 1 not taken off', [('shader.frag', 'o = vec4(Shade((id - 1u) / 2u), 1.0);', 'o = vec4(Shade(id / 2u), 1.0);')], 1),
    ('the resolve\'s frame cleared, not loaded', [('main.cpp', 'keep.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;', 'keep.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;')], 1),
    ('the queries never reset', [('main.cpp', '            queries.Reset(cb);\n', '')], 1),
    ('the device without pipelineStatisticsQuery', [('main.cpp', '    core.features.pipelineStatisticsQuery = VK_TRUE;\n', '')], 1),
    ('gbuffer.frag\'s outputs in the other order: the normal at 0, the albedo at 1', [('gbuffer.frag', 'layout(location = 0) out vec4 outAlbedo;', 'layout(location = 1) out vec4 outAlbedo;'),
                                                                                       ('gbuffer.frag', 'layout(location = 1) out vec4 outNormal;', 'layout(location = 0) out vec4 outNormal;')], 1),
    # added in the fix round, 11 November: the resolve marks the ids' edges (the check at (210, 73))
    ('the G-buffer drawn into both halves, vis.frag and shader.frag unused but in the folder', [
        ('main.cpp', '            rendering(cb, {ids.View()}, depth.View(), 128);\n            vGeometry.Bind(cb);',
                     '            rendering(cb, {albedo.View(), normal.View()}, depth.View(), 128);\n            gGeometry.Bind(cb);'),
        ('main.cpp', '            vResolve.Bind(cb); vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);\n            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, vResolve.Layout(), 0, 1, &resolveSet, 0, nullptr);',
                     '            gLight.Bind(cb); vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);\n            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gLight.Layout(), 0, 1, &lightSet, 0, nullptr);')], 1),
    ('the resolve without its edges', [('shader.frag', EDGE, '')], 1),
    ('the id read through the sampler', [('shader.frag', 'const uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;', 'const uint id = texture(visBuffer, gl_FragCoord.xy / vec2(256.0, 128.0)).r;')], 1),
    ('the id read with textureLod', [('shader.frag', 'const uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;', 'const uint id = textureLod(visBuffer, gl_FragCoord.xy / vec2(256.0, 128.0), 0.0).r;')], 1),
    ('the depth image\'s first barrier through the colour aspect', [('main.cpp',
        'FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);',
        'FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'b2f.bin', 'f2b.bin'):
        shutil.copy(C / 'apps' / 'lesson97' / g, APP / g)
    for g in ('main.cpp', 'layers.vert', 'gbuffer.frag', 'lighting.frag', 'vis.frag', 'fullscreen.vert', 'shader.frag'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '97'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
        if name in LOGGED:   # what the run's own log says, which RunApps' summary leaves out (it lists VUID names only)
            hits = [l for l in (APP / 'build' / 'run.log').read_text().splitlines() if LOGGED[name] in l]
            print(f'  run.log: {len(hits)} line(s) with {LOGGED[name]}; the first: ' + (hits[0].split('ERROR', 1)[-1].strip()[:230] if hits else ''))
