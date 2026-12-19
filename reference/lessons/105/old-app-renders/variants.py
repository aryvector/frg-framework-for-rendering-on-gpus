"""Lesson 105: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson105: main.cpp, layers.vert, shader.frag) and a
    scratch course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither.
    The given files (README.md, expected.spec, layers.bin) come from the course. layers.bin draws the foliage first,
    triangle 0, then the plane, triangles 1 and 2. The scratch course's path is taken out of what is printed, as appsim.py
    does: the paths read from the course folder. A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson105')
APP = W / 'apps' / 'lesson105'
PLANE_MASK = '        gl_SampleMask[0] = gl_SampleMaskIn[0];                   // every path writes the mask: the samples it covers\n'
FOLIAGE = '    o = vec4(kLeaf, 1.0);\n    gl_SampleMask[0] = (1 << n) - 1;'
PLANE_FIRST = [('main.cpp', '    if (!mf) Fail("Could not read layers.bin");\n',
                '    if (!mf) Fail("Could not read layers.bin");\n    std::rotate(indices.begin(), indices.begin() + 3, indices.end());   // the plane first\n'),
               ('main.cpp', '#include <vector>\n', '#include <vector>\n#include <algorithm>\n'),
               ('shader.frag', 'if (gl_PrimitiveID > 0)', 'if (gl_PrimitiveID < 2)')]
NO_DEPTH = [('main.cpp', '.SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true)', '.SetDepthTest(false, VK_COMPARE_OP_LESS).SetDepthWrite(false)')]
WHITE = [('main.cpp', 'VkClearColorValue{{0.0f, 0.0f, 0.0f, 1.0f}}', 'VkClearColorValue{{1.0f, 1.0f, 1.0f, 1.0f}}')]
V = [
    ('the reference app, unchanged', [], 1),
    ('the mask ANDed with gl_SampleMaskIn', [('shader.frag', '    gl_SampleMask[0] = (1 << n) - 1;', '    gl_SampleMask[0] = ((1 << n) - 1) & gl_SampleMaskIn[0];')], 1),
    ('the count written as the mask', [('shader.frag', '    gl_SampleMask[0] = (1 << n) - 1;', '    gl_SampleMask[0] = n;')], 1),
    ('the plane\'s path writing no mask', [('shader.frag', PLANE_MASK, '')], 1),
    ('the colour darkened, every sample kept', [('shader.frag', FOLIAGE, '    o = vec4(kLeaf * Alpha(), 1.0);\n    gl_SampleMask[0] = gl_SampleMaskIn[0];')], 1),
    ('discard below alpha 0.5', [('shader.frag', FOLIAGE, '    if (Alpha() < 0.5) discard;\n    o = vec4(kLeaf, 1.0);\n    gl_SampleMask[0] = gl_SampleMaskIn[0];')], 1),
    ('n truncated, not rounded', [('shader.frag', 'const int n = int(round(Alpha() * 4.0));', 'const int n = int(Alpha() * 4.0);')], 1),
    ('the plane\'s mask written as all four samples, 0xF', [('shader.frag', PLANE_MASK, '        gl_SampleMask[0] = 0xF;\n')], 1),
    ('no depth test', NO_DEPTH, 1),
    ('the depth test on, depth writes off', [('main.cpp', '.SetDepthWrite(true)', '.SetDepthWrite(false)')], 1),
    ('the plane drawn first, the depth test on', PLANE_FIRST, 1),
    ('the plane drawn first, no depth test', PLANE_FIRST + NO_DEPTH, 1),
    ('the colour cleared to white, as Lesson 97\'s albedo', WHITE, 1),
    ('the colour cleared to white, and the plane\'s path writing no mask', WHITE + [('shader.frag', PLANE_MASK, '')], 1),
    ('the device without geometryShader', [('main.cpp', 'core.features.geometryShader = VK_TRUE;', 'core.features.geometryShader = VK_FALSE;')], 1),
    ('the pipeline at one sample', [('main.cpp', '.SetSampleCount(kSamples)', '')], 1),
    ('the depth image at one sample', [('main.cpp', '.SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT).SetSamples(kSamples)', '.SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT)')], 1),
    ('the sample count not asked for first', [('main.cpp', '    if (Take(FRG::Rasterizer::ChooseSampleCount(device.PhysicalHandle(), formats, kSamples), "Asking for four samples") != kSamples)\n        Fail("This device cannot draw both attachments with four samples");\n', '')], 1),
    ('the builder\'s default cull mode', [('main.cpp', '.SetCullMode(FRG::Pipelines::CullMode::None)', '')], 1),
    ('the depth image\'s transition through the colour aspect', [('main.cpp', 'FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT,', 'FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_COLOR_BIT,')], 1),
    ('the resolve not checked with ResolveProblems', [('main.cpp', '    for (const std::string& problem : FRG::Rasterizer::ResolveProblems(resolve, FRG::Rasterizer::ReadMultisampleLimits(device.PhysicalHandle()))) Fail(problem.c_str());\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'layers.bin'):
        shutil.copy(C / 'apps' / 'lesson105' / g, APP / g)
    for g in ('main.cpp', 'layers.vert', 'shader.frag'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '105'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
