"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson71) and a scratch course with the
    reference engine, as variants.py does. A learner's course has neither; this script is here so that what the page
    cites can be read.
Lesson 71: the subject's race at two subgroup sizes. llvmpipe's subgroups are 8 wide by default and 4 wide with
LP_NATIVE_VECTOR_WIDTH=128; Mesa's shader cache ignores that variable, so every run here has MESA_SHADER_CACHE_DISABLE=true.
The shader is the reference detector with the subject's barrier left out, and its verdict written so that it can be
read: red = gl_SubgroupSize, green = the count / 256, blue = the count % 256 (each over 255). Also the reference app,
unchanged, at both sizes.
    python3 race71.py SCRATCH_COURSE > race.out"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson71'); APP = W / 'apps' / 'lesson71'
ref = (REF / 'shader.comp').read_text()
race = ref
for a, b in [('#version 450\n', '#version 450\n#extension GL_KHR_shader_subgroup_basic : require\n'),
             ("        barrier();                                               // the subject's barrier: every value published\n", ''),
             ('vec4(1.0, violations == 0u ? 1.0 : 0.0, float(min(violations, 255u)) / 255.0, 1.0)',
              'vec4(float(gl_SubgroupSize) / 255.0, float(violations / 256u) / 255.0, float(violations % 256u) / 255.0, 1.0)')]:
    assert race.count(a) == 1, a
    race = race.replace(a, b)
for label, shader, width in [('the reference app, subgroups of 8', ref, None), ('the reference app, subgroups of 4', ref, '128'),
                             ("the subject's race, read out, default width", race, None), ("the subject's race, read out, LP_NATIVE_VECTOR_WIDTH=128", race, '128')]:
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'): shutil.copy(W / '..' / 'keep71' / g, APP / g)
    shutil.copy(REF / 'main.cpp', APP / 'main.cpp'); (APP / 'shader.comp').write_text(shader)
    env = {'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', 'MESA_SHADER_CACHE_DISABLE': 'true'}
    if width: env['LP_NATIVE_VECTOR_WIDTH'] = width
    r = subprocess.run(['./RunApps.sh', '71'], cwd=W, capture_output=True, text=True, env=env)
    log = (APP / 'build' / 'run.log').read_text() if (APP / 'build' / 'run.log').exists() else ''
    dev = re.search(r'Selected (llvmpipe \([^)]*\))', log)
    print(f'== {label}')
    print(f'  device: {dev.group(1) if dev else "?"}')
    for line in r.stdout.splitlines():
        if 'passing' in line or 'pixel (0, 0)' in line or 'pixel (7, 0)' in line or 'All five' in line: print('  ' + line.strip())
        m = re.search(r'pixel \((\d), 0\) is rgb\((\d+), (\d+), (\d+)\)', line)
        if m and shader is race:
            print(f'    column {m.group(1)}: subgroup size {m.group(2)}, count {int(m.group(3)) * 256 + int(m.group(4))}, '
                  f'{(int(m.group(3)) * 256 + int(m.group(4))) / 200:g} a trial')
