"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson76) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 76: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    After each run that wrote a picture, its two rows: row 0 as the level whose colour each column holds (a number), or
    its rgba when it is no level's; row 1 as R (red, not resident) or . (black, resident).
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson76')
APP = W / 'apps' / 'lesson76'
V = [
    ('the reference app, unchanged', None, None, None),
    ('no clamp: the texture at the level wanted', 'shader.comp', 'max(wanted, push.firstResident)', 'wanted'),
    ('the residency asked at the level drawn', 'shader.comp', ['    vec4 unused;\n    const int code = sparseTextureLodARB(streamed, vec2(0.5), wanted, unused);   // asks about the level wanted\n'], ['    vec4 unused;\n    const int code = sparseTextureLodARB(streamed, vec2(0.5), max(wanted, push.firstResident), unused);\n']),
    ('the sampler blending two levels', 'main.cpp', 'SetMipmapMode(FRG::Resources::MipmapMode::Nearest)', 'SetMipmapMode(FRG::Resources::MipmapMode::Linear)'),
    ('the first bound level pushed as 0', 'main.cpp', '    const float firstResident = 2.25f;', '    const float firstResident = 0.0f;'),
    ('the feedback one level off: resident only above the first bound level', 'shader.comp', '    const bool resident = sparseTexelsResidentARB(code);', '    const bool resident = sparseTexelsResidentARB(code) && wanted > push.firstResident;'),
    ('the feedback from the push constant, the code asked and not used', 'shader.comp', '    const bool resident = sparseTexelsResidentARB(code);', '    const bool asked = sparseTexelsResidentARB(code);\n    const bool resident = (asked || !asked) && wanted >= push.firstResident;'),
    # added 11 November (job D): the rules of Steps 7 to 9, each left out
    ('the device without shaderResourceResidency', 'main.cpp', '    sparse.features.shaderResourceResidency = VK_TRUE;\n', ''),
    ('the device without sparseResidencyImage2D', 'main.cpp', '    sparse.features.sparseResidencyImage2D = VK_TRUE;\n', ''),
    ('the texture made without SPARSE_RESIDENCY', 'main.cpp', 'ci.flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;', 'ci.flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT;'),
    ('the view from level 2, not level 0', 'main.cpp', 'vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, kLevels, 0, 1};', 'vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, kFirstBound, kLevels - kFirstBound, 0, 1};'),
    ('the texture left in TRANSFER_DST_OPTIMAL', 'main.cpp', '        FRG::Resources::TransitionImage(cb, texture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);\n', ''),
    ('the pipeline without the push constant range', 'main.cpp', '\n                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(float))', ''),
    ('no vkCmdPushConstants', 'main.cpp', '        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(firstResident), &firstResident);\n', ''),
    ('the pipeline without the set layout', 'main.cpp', '.AddDescriptorSetLayout(setLayout)', ''),
    ('groups of 8 in the shader', 'shader.comp', 'layout(local_size_x = 16) in;', 'layout(local_size_x = 8) in;'),
    ('Lesson 75\'s alignment check kept', 'main.cpp', "    const VkDevice d = device.Handle();\n", "    const VkDevice d = device.Handle();\n    if (first % 16u != 0u || tableAddress % 16u != 0u) Fail(\"An address is not 16-byte aligned\");\n"),
    ('the shader without GL_ARB_sparse_texture2', 'shader.comp', '#extension GL_ARB_sparse_texture2 : require\n', ''),
    # why the clamp is pushed as 2.25 (fix round, 11 November): the two mistakes that pass with 2 pushed
    ('pushed as 2: the sampler blending two levels', 'main.cpp', ['    const float firstResident = 2.25f;', 'SetMipmapMode(FRG::Resources::MipmapMode::Nearest)'], ['    const float firstResident = 2.0f;', 'SetMipmapMode(FRG::Resources::MipmapMode::Linear)']),
    ('pushed as 2: the feedback from the push constant', ['main.cpp', 'shader.comp'], ['    const float firstResident = 2.25f;', '    const bool resident = sparseTexelsResidentARB(code);'], ['    const float firstResident = 2.0f;', '    const bool asked = sparseTexelsResidentARB(code);\n    const bool resident = (asked || !asked) && wanted >= push.firstResident;']),
    ('pushed as 2, nothing else changed', 'main.cpp', '    const float firstResident = 2.25f;', '    const float firstResident = 2.0f;'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep76', APP) if (W / '..' / 'keep76').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep76' / g, APP / g) if (W / '..' / 'keep76' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g or isinstance(f, list) and g in f:   # a list of files: each change made in the file that has it
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                if isinstance(f, list) and a1 not in t: continue
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '76'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip():   # the time of day and the reference engine's line numbers change from run to run: taken out
            line = re.sub(r'^(\s*)\d\d:\d\d:\d\d\.\d{3}  ', r'\1', line.rstrip().replace(str(W) + '/', ''))
            print('  ' + re.sub(r'refimpl\.cpp:\d+', 'refimpl.cpp', line))
    png = APP / 'build' / 'out.png'
    if png.exists():   # RunApps deletes it before the run: it is this run's
        from PIL import Image
        im = Image.open(png).convert('RGBA')
        colour = {(20 + 25 * k, 200, 100 - 10 * k, 255): str(k) for k in range(9)}
        print('  row 0: ' + ' '.join(colour.get(im.getpixel((x, 0)), 'rgba' + str(im.getpixel((x, 0))).replace(' ', '')) for x in range(16)))
        print('  row 1: ' + ' '.join({(255, 0, 0, 255): 'R', (0, 0, 0, 255): '.'}.get(im.getpixel((x, 1)), 'rgba' + str(im.getpixel((x, 1))).replace(' ', '')) for x in range(16)))
