"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson141) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 141: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    Both files of the app come from the reference app (job D, 11 November: the learner writes the shader, so the course
    no longer ships it); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson141')
APP = W / 'apps' / 'lesson141'
GIVEN = ('README.md', 'expected.spec')
MIS = "      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y));"
V = [
    ('the reference app, unchanged', []),
    ('MIS: both samples added, each over its own pdf', [('shader.comp', MIS, "      sum += g1 / PdfBrdf(k, w1.y) + g2 / PdfLight(k, w2.y);")]),
    ("MIS: the lobe's sample over its own pdf alone", [('shader.comp', MIS, "      sum += g1 / PdfBrdf(k, w1.y) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y));")]),
    ("MIS: the light's sample over its own pdf alone", [('shader.comp', MIS, "      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / PdfLight(k, w2.y);")]),
    ("MIS: the other pdf taken at the other sample's direction", [('shader.comp', MIS, "      sum += g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w2.y)) + g2 / (PdfBrdf(k, w1.y) + PdfLight(k, w2.y));")]),
    ("the light's pdf over the hemisphere", [('shader.comp', "return mu >= k.cosMax ? 1.0 / (2.0 * kPi * (1.0 - k.cosMax)) : 0.0; }", "return mu >= k.cosMax ? 1.0 / (2.0 * kPi) : 0.0; }")]),
    ("the lobe's pdf normalised with n", [('shader.comp', "return (k.n + 1.0) / (2.0 * kPi) * pow(mu, k.n); }", "return k.n / (2.0 * kPi) * pow(mu, k.n); }")]),
    ('32 pairs pushed, not 16', [('main.cpp', "const uint32_t pushed[2] = {1u, 16u};", "const uint32_t pushed[2] = {1u, 32u};")]),
    ("Lesson 135's size left, 256 x 128", [('main.cpp', "constexpr uint32_t W = 384, H = 256;", "constexpr uint32_t W = 256, H = 128;")]),
    # Added 11 November (job D): the technique left out, the other heuristic, the pair halved, the offset, the layout.
    ('MIS left out: one sample of each, averaged, each over its own pdf', [('shader.comp', MIS, "      sum += 0.5 * (g1 / PdfBrdf(k, w1.y) + g2 / PdfLight(k, w2.y));")]),
    ("the power heuristic in place of the balance heuristic", [('shader.comp', MIS,
        "      { const float a1 = PdfBrdf(k, w1.y), b1 = PdfLight(k, w1.y), a2 = PdfBrdf(k, w2.y), b2 = PdfLight(k, w2.y);\n"
        "        sum += g1 * a1 / (a1 * a1 + b1 * b1) + g2 * b2 / (a2 * a2 + b2 * b2); }")]),
    ("MIS's pair halved, as the single strategies' are", [('shader.comp', MIS, "      sum += 0.5 * (g1 / (PdfBrdf(k, w1.y) + PdfLight(k, w1.y)) + g2 / (PdfBrdf(k, w2.y) + PdfLight(k, w2.y)));")]),
    ("the floor's rays from the hit point itself, not offset", [('shader.comp',
        "const vec3 p = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));",
        "const vec3 p = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);")]),
    ("the pipeline without the set's layout", [('main.cpp', ".SetShader(code).AddDescriptorSetLayout(layout)", ".SetShader(code)")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson141' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '141'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
