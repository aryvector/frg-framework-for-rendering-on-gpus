"""Lesson 152: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files (the reference app, reference/reference_apps/lesson152); a learner's course does not
    have them. ONLY='name|name' runs only the variants named."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson152')
APP = W / 'apps' / 'lesson152'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('the variance guide off', [('shader.comp', "const bool byVariance = band >= 2u;", "const bool byVariance = false;")]),
    ('the variance not carried through the passes', [('shader.comp', "img.v[vdst + index] = vsum / (weights * weights);", "img.v[vdst + index] = vp;")]),
    ('no accumulation', [('shader.comp', "const float alpha = max(1.0 / (n + 1.0), 0.2);", "const float alpha = 1.0;")]),
    ('the variance E[x^2] - E[x]', [('shader.comp', "sum += w * max(img.v[kSquare + qi] - m * m, 0.0);", "sum += w * max(img.v[kSquare + qi] - m, 0.0);")]),
    ('the guide dividing by the variance, not its root', [('shader.comp', "(kSigmaLuminance * sqrt(max(variance, 0.0)) + 1e-4)", "(kSigmaLuminance * max(variance, 0.0) + 1e-4)")]),
    ('the sum not divided by the weights', [('shader.comp', "    img.v[dst + index] = sum / weights;", "    img.v[dst + index] = sum;")]),
    ('the output told 4 passes, not 5', [('main.cpp', "        dispatch(3, 5);", "        dispatch(3, 4);")]),
    ('one frame, not 8', [('main.cpp', "        for (uint32_t frame = 0; frame < 8; ++frame) dispatch(0, frame);", "        for (uint32_t frame = 0; frame < 1; ++frame) dispatch(0, frame);")]),
    ('the images not written into the set', [('main.cpp', "        .WriteBuffer(2, images.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n", "")]),
    ('no barrier after any dispatch', [('main.cpp', "            vkCmdPipelineBarrier2(cb, &dependency);\n", "")]),
    ('the frames numbered 1 to 8, never 0', [('main.cpp', "frame < 8; ++frame) dispatch(0, frame);", "frame < 8; ++frame) dispatch(0, frame + 1);")]),
    ('the buffer not filled', [('main.cpp', "        vkCmdFillBuffer(cb, images.Handle(), 0, VK_WHOLE_SIZE, 0x3F800000u);\n", "")]),
    ('the buffer not filled, and the frames numbered 1 to 8', [('main.cpp', "        vkCmdFillBuffer(cb, images.Handle(), 0, VK_WHOLE_SIZE, 0x3F800000u);\n", ""),
                                                              ('main.cpp', "frame < 8; ++frame) dispatch(0, frame);", "frame < 8; ++frame) dispatch(0, frame + 1);")]),
    ('the buffer filled with 0, and the frames numbered 1 to 8', [('main.cpp', "0, VK_WHOLE_SIZE, 0x3F800000u);", "0, VK_WHOLE_SIZE, 0u);"),
                                                                 ('main.cpp', "frame < 8; ++frame) dispatch(0, frame);", "frame < 8; ++frame) dispatch(0, frame + 1);")]),
    ('no shadow ray: every light visible', [('shader.comp', "  return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 1.0 : 0.0;", "  return 1.0;")]),
    ('the depth weight left out', [('shader.comp', "{ return exp(-abs(zp - zq) / max(0.0 * distance, 1e-4)); }", "{ return 1.0; }")]),
    ('taps from other bands', [('shader.comp', "bool InBand(ivec2 q, uint band) { return q.x >= int(band * 64u) && q.x < int(band * 64u + 64u) && q.y >= 0 && q.y < 128; }",
                                 "bool InBand(ivec2 q, uint band) { return q.x >= 0 && q.x < 256 && q.y >= 0 && q.y < 128; }")]),
    ('alpha without its floor of 0.2: a plain average of all 8', [('shader.comp', "const float alpha = max(1.0 / (n + 1.0), 0.2);", "const float alpha = 1.0 / (n + 1.0);")]),
    ('the variance not prefiltered: the pixel\'s own', [('shader.comp', "    img.v[kVarPing + index] = sum / weights;", "    img.v[kVarPing + index] = max(img.v[kSquare + index] - img.v[kMean + index] * img.v[kMean + index], 0.0);")]),
    ('a finished band\'s later passes not copying', [('shader.comp', "    if (pc.value >= passes) { img.v[dst + index] = img.v[src + index]; img.v[vdst + index] = img.v[vsrc + index]; return; }", "    if (pc.value >= passes) return;")]),
    ('the seed without the frame', [('shader.comp', "PixelRng(uint(px.x), uint(px.y), 256u, pc.value);", "PixelRng(uint(px.x), uint(px.y), 256u, 0u);")]),
    ('the shader at #version 450', [('shader.comp', "#version 460", "#version 450")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson152' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '152'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
