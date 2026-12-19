"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson77), the lesson's answer and a
    scratch course with the reference engine. A learner's course has none of them; this script is here so that what the
    page cites can be read.
    Lesson 77: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    After RunApps' own lines, the picture's five pixels when the app wrote one, then the app's log lines of the benchmark
    (its times), as app-run.sh prints them.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    SCRATCH_COURSE/../keep77 holds the course's apps/lesson77, README.md and expected.spec)"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson77')
APP = W / 'apps' / 'lesson77'
V = [
    ('the reference app, unchanged', None, None, None),
    ('the loop run once (4 FMAs), not a quarter of the pushed count of times', 'shader.comp', 'k < push.fmas / 4u;', 'k < 1u;'),
    ('a * b + c, not fma', 'shader.comp', 'a = fma(a, vec4(0.999, 0.998, 0.997, 0.996), vec4(0.001));', 'a = a * vec4(0.999, 0.998, 0.997, 0.996) + vec4(0.001);'),
    # added 11 November (job D): the rules of Steps 7 to 9, each left out
    ('no timing at all: main.cpp as the page has it after Step 7', 'main.cpp', 'STEP 7', None),
    ('no vkCmdResetQueryPool', 'main.cpp', '            vkCmdResetQueryPool(cb, queries, 0, 2);\n', ''),
    ('the timestamps read without VK_QUERY_RESULT_WAIT_BIT', 'main.cpp', 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_64_BIT'),
    ('the timestamps read without VK_QUERY_RESULT_64_BIT', 'main.cpp', 'VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_WAIT_BIT'),
    ('no Invalidate of the output', 'main.cpp', '        if (!output.Invalidate()) Fail("Reading the output back failed");\n', ''),
    ('no barrier to the host', 'main.cpp', '            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};\n            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);\n', ''),
    ('the device without shaderInt64', 'main.cpp', '    int64.features.shaderInt64 = VK_TRUE;\n', ''),
    ('Lesson 75\'s alignment check kept', 'main.cpp', "    Push push{Take(input.DeviceAddress(), \"Asking the input\'s address\"), Take(output.DeviceAddress(), \"Asking the output\'s address\"), 0, 0};\n", "    Push push{Take(input.DeviceAddress(), \"Asking the input\'s address\"), Take(output.DeviceAddress(), \"Asking the output\'s address\"), 0, 0};\n    if (first % 16u != 0u || tableAddress % 16u != 0u) Fail(\"An address is not 16-byte aligned\");\n"),
    ('the second stamp written before the dispatch', 'main.cpp', '            vkCmdDispatch(cb, groups.x, groups.y, groups.z);\n            vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, 1);\n', '            vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, 1);\n            vkCmdDispatch(cb, groups.x, groups.y, groups.z);\n'),
    ('the shader without GL_EXT_shader_explicit_arithmetic_types_int64', 'shader.comp', '#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require\n', ''),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep77', APP) if (W / '..' / 'keep77').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep77' / g, APP / g) if (W / '..' / 'keep77' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g and a == 'STEP 7':   # the answer as it stands after Step 7: lessonkit's own split of its markers
            sys.path.insert(0, f'{REF_DIR}/lessonkit'); import appsim
            t = appsim.at_step(appsim.split(Path(f'{REF_DIR}/lessons/77/answer/main.cpp').read_text()), 7)
        elif f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '77'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip():   # the time of day and the reference engine's line numbers change from run to run: taken out
            line = re.sub(r'^(\s*)\d\d:\d\d:\d\d\.\d{3}  ', r'\1', line.rstrip().replace(str(W) + '/', ''))
            print('  ' + re.sub(r'refimpl\.cpp:\d+', 'refimpl.cpp', line))
    png = APP / 'build' / 'out.png'
    if png.exists():   # RunApps deletes it before the run: it is this run's
        from PIL import Image
        im = Image.open(png).convert('RGB')
        print('  the picture: ' + ' '.join(str(im.getpixel((x, 0))).replace(' ', '') for x in range(im.size[0])))
    log = APP / 'build' / 'run.log'
    if log.exists():
        print('  the app\'s log:')
        for line in log.read_text().splitlines():
            if 'Lesson77' in line:
                line = re.sub(r'^[0-9:.]*  [A-Z]*  *Lesson77  *', '', line)
                print(re.sub(r' *main\.cpp:[0-9]*$', '', line).rstrip())   # as long as 86 columns: not indented
