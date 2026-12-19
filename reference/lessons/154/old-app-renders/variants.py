"""Lesson 154: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files (the reference app, reference/reference_apps/lesson154); a learner's course does not
    have them. ONLY='name|name' runs only the variants named."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson154')
APP = W / 'apps' / 'lesson154'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('roulette without dividing by the survival chance', [('shader.comp', "      throughput /= survive;\n", "")]),
    ('every normal pointing up', [('shader.comp', "  n = a.x >= a.y && a.x >= a.z ? vec3(sign(p.x), 0, 0) : a.y >= a.z ? vec3(0, sign(p.y), 0) : vec3(0, 0, sign(p.z));", "  n = vec3(0, 1, 0);")]),
    ('a bounce not multiplied by the albedo', [('shader.comp', "    throughput *= kAlbedo;\n", "")]),
    ('the denoiser without variance guidance', [('shader.comp', "\n                  * NormalWeight(index, qi) * exp(-abs(cp - img.v[src + qi]) / (kSigmaLuminance * sqrt(max(vp, 0.0)) + 1e-4));", "\n                  * NormalWeight(index, qi);")]),
    ('the reference not divided by its frames', [('main.cpp', "        for (float& x : r) x /= float(frames);\n", "")]),
    ('the frame never made GENERAL', [('main.cpp', "            if (firstSubmit) {   // every pass", "            if (false) {   // every pass")]),
    ('the variance not carried through the passes', [('shader.comp', "img.v[vdst + index] = vsum / (weights * weights);", "img.v[vdst + index] = vp;")]),
    ('the depth weight without its gradient of 0.02', [('shader.comp', "max(0.02 * distance, 1e-4)", "max(0.0 * distance, 1e-4)")]),
    ('the normal weight left out', [('shader.comp', "  return pow(max(dot(na, nb), 0.0), kSigmaNormal);", "  return 1.0;")]),
    ('the references with the frames\' own random numbers', [('shader.comp', "pc.value + (pc.mode != 0u ? 100000u : 0u)", "pc.value")]),
    ('roulette from the first bounce', [('shader.comp', "if (bounce >= 1u && pc.mode != 3u) {", "if (pc.mode != 3u) {")]),
    ('the camera aimed along Lesson 147\'s line, not at the target', [('shader.comp', "kTarget = vec3(0.0, 0.2, 0.0);", "kTarget = vec3(0.3, 0.2, 0.0);")]),
    ('the shader at #version 450', [('shader.comp', "#version 460", "#version 450")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson154' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '154'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
