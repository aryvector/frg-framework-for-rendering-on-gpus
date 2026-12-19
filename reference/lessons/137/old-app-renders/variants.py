"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson137) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 137: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    Both files of the app, shader.comp among them, come from the reference app (job D, 11 November: the learner writes the
    shader, so the course no longer ships importance.comp); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson137')
APP = W / 'apps' / 'lesson137'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('lobe directions weighed with the cosine pdf', [('shader.comp', 'pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }', 'pdf = w.y / kPi; }')]),
    ('the lobe pdf without its normalisation', [('shader.comp', 'pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }', 'pdf = pow(w.y, kShininess); }')]),
    ('the lobe pdf normalised with n', [('shader.comp', 'pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }', 'pdf = kShininess / (2.0 * kPi) * pow(w.y, kShininess); }')]),
    ('the cosine term left out of the weight', [('shader.comp', 'sum += Brdf(w.y) * incoming * w.y / pdf;', 'sum += Brdf(w.y) * incoming / pdf;')]),
    ('cosine-weighted directions in both halves', [('shader.comp', 'if (lobeHalf) { w = LobeDirection(state);', 'if (false) { w = LobeDirection(state);')]),
    ('16 samples pushed, not 256', [('main.cpp', 'const uint32_t pushed[2] = {1u, 256u};', 'const uint32_t pushed[2] = {1u, 16u};')]),
    ("the lobe's draw from u, not 1 - u", [('shader.comp', 'pow(1.0 - Random(state), 1.0 / (kShininess + 1.0))', 'pow(Random(state), 1.0 / (kShininess + 1.0))')]),
    ('the pdf guard left out', [('shader.comp', '    if (pdf <= 0.0) continue;                                  // a direction the pdf never chooses: nothing to weigh\n', '')]),
    ("the lobe's draw by exp2 and log2, not pow", [('shader.comp', 'pow(1.0 - Random(state), 1.0 / (kShininess + 1.0))', 'exp2(log2(1.0 - Random(state)) / (kShininess + 1.0))')]),
    ('no pow at all: exp2 and log2 in the draw, the BRDF and the pdf', [('shader.comp', 'pow(1.0 - Random(state), 1.0 / (kShininess + 1.0))', 'exp2(log2(1.0 - Random(state)) / (kShininess + 1.0))'), ('shader.comp', 'kRho * (kShininess + 2.0) / (2.0 * kPi) * pow(cosAlpha, kShininess)', 'kRho * (kShininess + 2.0) / (2.0 * kPi) * exp2(kShininess * log2(cosAlpha))'), ('shader.comp', 'pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }', 'pdf = (kShininess + 1.0) / (2.0 * kPi) * exp2(kShininess * log2(w.y)); }')]),
    ('the BRDF without its normalisation', [('shader.comp', 'kRho * (kShininess + 2.0) / (2.0 * kPi) * pow(cosAlpha, kShininess)', 'kRho * pow(cosAlpha, kShininess)')]),
    ('the cosine pdf written 1 / pi', [('shader.comp', 'else          { w = CosineDirection(state); pdf = w.y / kPi; }', 'else          { w = CosineDirection(state); pdf = 1.0 / kPi; }')]),
    ('the bounce from the hit point itself, not offset', [('shader.comp', 'const vec3 hitPoint = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));', 'const vec3 hitPoint = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);')]),
    ('the shader at #version 450', [('shader.comp', '#version 460', '#version 450')]),
    ('the seed without its constant', [('shader.comp', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);', 'uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u);')]),
    ('the seed constant 0x85EBCA6B, whose stream draws a u of exactly 0 once', [('shader.comp', '^ 0x9E3779B9u);', '^ 0x85EBCA6Bu);')]),
    ("the lobe's draw from u, not 1 - u, seed constant 0x85EBCA6B", [('shader.comp', '^ 0x9E3779B9u);', '^ 0x85EBCA6Bu);'), ('shader.comp', 'pow(1.0 - Random(state), 1.0 / (kShininess + 1.0))', 'pow(Random(state), 1.0 / (kShininess + 1.0))')]),
    ("the lobe's draw from u and no pdf guard, seed constant 0x85EBCA6B", [('shader.comp', '^ 0x9E3779B9u);', '^ 0x85EBCA6Bu);'), ('shader.comp', 'pow(1.0 - Random(state), 1.0 / (kShininess + 1.0))', 'pow(Random(state), 1.0 / (kShininess + 1.0))'), ('shader.comp', '    if (pdf <= 0.0) continue;                                  // a direction the pdf never chooses: nothing to weigh\n', '')]),
    ('no pdf guard, seed constant 0x85EBCA6B', [('shader.comp', '^ 0x9E3779B9u);', '^ 0x85EBCA6Bu);'), ('shader.comp', '    if (pdf <= 0.0) continue;                                  // a direction the pdf never chooses: nothing to weigh\n', '')]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson137' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '137'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
