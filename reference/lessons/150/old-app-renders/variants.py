"""Lesson 150: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files (the reference app, reference/reference_apps/lesson150); a learner's course does not
    have them. ONLY='name|name' runs only the variants named."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson150')
APP = W / 'apps' / 'lesson150'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('band C without the Jacobian', [('shader.comp', "jacobian = band == 2u", "jacobian = false")]),
    ('the Jacobian upside down', [('shader.comp', "return ((s.y - here.y) / dh) / ((s.y - there.y) / dt) * (dt * dt) / (dh * dh);",
                                   "return ((s.y - there.y) / dt) / ((s.y - here.y) / dh) * (dh * dh) / (dt * dt);")]),
    ('band D with the Jacobian too', [('shader.comp', "jacobian = band == 2u", "jacobian = band >= 2u")]),
    ('the combined count not summed', [('shader.comp', "        m.count += o.count;\n      }", "      }"),
                                       ('shader.comp', " m.count += r.count; }", " }"),
                                       ('shader.comp', "      m.count += o.count;\n    }", "    }")]),
    ('a bounce that misses the panel not counted', [('shader.comp', "Res r = Res(vec4(0), 0.0, 1u, 0.0, 0.0);", "Res r = Res(vec4(0), 0.0, 0u, 0.0, 0.0);"),
                                                   ('shader.comp', "    if (what == 2u) {\n", "    if (what == 2u) {\n      r.count = 1u;\n")]),
    ('the reservoirs 16 bytes each, not 32', [('main.cpp', "SetSize(3 * W * H * 32)", "SetSize(3 * W * H * 16)")]),
    ('the panel left out of the scene', [('main.cpp', "    for (uint32_t k = 0; k < 2u; ++k)\n    {\n        FRG::RayTracing::AsInstanceDesc id;", "    for (uint32_t k = 0; k < 1u; ++k)\n    {\n        FRG::RayTracing::AsInstanceDesc id;")]),
    ('one frame, not 8', [('main.cpp', "        for (uint32_t frame = 0; frame < 8; ++frame)", "        for (uint32_t frame = 0; frame < 1; ++frame)")]),
    ('Offer adding 1 to the count, as Lesson 148\'s does', [('shader.comp', "  r.weightSum += weight;\n", "  r.weightSum += weight; r.count += 1u;\n")]),
    ('the history\'s count not capped', [('shader.comp', " old.count = min(old.count, kHistoryCap);", "")]),
    ('the temporal combine at frame 0 too', [('shader.comp', "if (temporal && pc.frameIndex > 0u) {", "if (temporal) {")]),
    ('the buffer not filled', [('main.cpp', "        vkCmdFillBuffer(cb, reservoirs.Handle(), 0, VK_WHOLE_SIZE, 31u);\n", "")]),
    ('the buffer not filled, and the temporal combine at frame 0 too', [('main.cpp', "        vkCmdFillBuffer(cb, reservoirs.Handle(), 0, VK_WHOLE_SIZE, 31u);\n", ""),
                                                                       ('shader.comp', "if (temporal && pc.frameIndex > 0u) {", "if (temporal) {")]),
    ('the visibility ray to the point\'s full distance', [('shader.comp', "Trace(p, d / dist, dist * (1.0 - 1e-4), what);", "Trace(p, d / dist, dist, what);")]),
    ('the floor point not offset', [('shader.comp', "  return OffsetRayOrigin(eye + vec3(0, -1, 0) * t, vec3(0, 1, 0));", "  return eye + vec3(0, -1, 0) * t;")]),
    ('the Jacobian from this pixel\'s point for the neighbour\'s', [('shader.comp', "J = Jacobian(p, FloorPoint(q), o.pointL.xyz);", "J = Jacobian(p, p, o.pointL.xyz);")]),
    ('neighbours from any band', [('shader.comp', "if (q.x < int(band * 64u) || q.x >= int(band * 64u + 64u) || q.y < 0 || q.y >= 128 || q == px) continue;",
                                   "if (q.x < 0 || q.x >= 256 || q.y < 0 || q.y >= 128 || q == px) continue;")]),
    ('the pixel itself allowed as a neighbour', [('shader.comp', " || q == px) continue;", ") continue;")]),
    ('the seed without the pass', [('shader.comp', "pc.frameIndex * 2u + pc.pass_", "pc.frameIndex")]),
    ('the seed without the frame', [('shader.comp', "pc.frameIndex * 2u + pc.pass_", "pc.pass_")]),
    ('a candidate weighed by its target, not target / pdf', [('shader.comp', "Offer(r, kt, s, kAlbedo * s.w, target, 0.0);", "Offer(r, kt, s, target, target, 0.0);")]),
    ('the panel\'s halves swapped', [('shader.comp', "return x.x < 0.0 ? 0.16 : 0.48;", "return x.x < 0.0 ? 0.48 : 0.16;")]),
    ('the panel not moved up: at y = 0', [('main.cpp', "0.f, 0.3f, 0.f, 1.f};   // column-major", "0.f, 0.f, 0.f, 1.f};   // column-major")]),
    ('the shader at #version 450', [('shader.comp', "#version 460", "#version 450")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson150' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '150'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
