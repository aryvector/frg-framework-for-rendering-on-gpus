"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson140) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 140: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    Both files of the app, shader.comp among them, come from the reference app (job D, 11 November: the learner writes the
    shader, so the course no longer ships nee.comp); README.md and expected.spec from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson140')
APP = W / 'apps' / 'lesson140'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('the lamp counted twice', [('shader.comp', "      Trace(p, b, 100.0, tb);                                      // hits the lamp or escapes: adds nothing here",
                                 "      if (Trace(p, b, 100.0, tb) == 2u) sum += kAlbedo * kEmission;")]),
    ('the shadow ray all the way to the lamp', [('shader.comp', "const bool visible = Trace(p, w, d * (1.0 - 1e-4), ts) == 0u;", "const bool visible = Trace(p, w, d, ts) == 0u;")]),
    ("cos(theta') left out", [('shader.comp', "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2;", "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * kLampArea / d2;")]),
    ("the lamp's area left out", [('shader.comp', "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2;", "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp / d2;")]),
    ('the lamp left out of the top level', [('main.cpp', "    for (uint32_t k : {1u, 0u})", "    for (uint32_t k : {0u})")]),
    ('both instances custom index 0', [('main.cpp', "        id.customIndex = k;", "        id.customIndex = 0u;")]),
    ('BRDF sampling in both halves', [('shader.comp', 'const bool neeHalf = px.x >= size.x / 2;', 'const bool neeHalf = false;')]),
    ('no shadow ray: every lamp point counted as seen', [('shader.comp', 'const bool visible = Trace(p, w, d * (1.0 - 1e-4), ts) == 0u;', 'const bool visible = true;')]),
    ('the bounce left out of the right half', [('shader.comp', '      // The path goes on, but if its bounce hits the lamp, that light was already counted by the next event.\n      const vec3 b = CosineDirection(state);\n      float tb;\n      Trace(p, b, 100.0, tb);                                      // hits the lamp or escapes: adds nothing here\n', '')]),
    ('both cosines left unchecked', [('shader.comp', 'if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2;', 'if (visible) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2;')]),
    ("the instance's place in the top level for its custom index", [('shader.comp', 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true) == 1', 'rayQueryGetIntersectionInstanceIdEXT(q, true) == 1')]),
    ("the instance's place for its custom index, the floor stored first", [('shader.comp', 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true) == 1', 'rayQueryGetIntersectionInstanceIdEXT(q, true) == 1'), ('main.cpp', '    for (uint32_t k : {1u, 0u})', '    for (uint32_t k : {0u, 1u})')]),
    ('the lamp point from one random number', [('shader.comp', '      const vec3 onLamp = vec3(-kLampHalf + 2.0 * kLampHalf * NextFloat(state), kLampHeight, -kLampHalf + 2.0 * kLampHalf * NextFloat(state));', '      const float u = NextFloat(state);\n      const vec3 onLamp = vec3(-kLampHalf + 2.0 * kLampHalf * u, kLampHeight, -kLampHalf + 2.0 * kLampHalf * u);')]),
    ('one camera across the whole frame', [('shader.comp', 'const vec2 local = vec2(px.x % (size.x / 2), px.y) + 0.5, half_ = vec2(size.x / 2, size.y);', 'const vec2 local = vec2(px.x, px.y) + 0.5, half_ = vec2(size.x, size.y);')]),
    ('the floor point not offset', [('shader.comp', 'const vec3 p = OffsetRayOrigin(eye + vec3(0, -1, 0) * t, vec3(0, 1, 0));', 'const vec3 p = eye + vec3(0, -1, 0) * t;')]),
    ('the shader at #version 450', [('shader.comp', '#version 460', '#version 450')]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson140' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '140'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
