"""Lesson 148: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files: every app file, main.cpp and shader.comp, comes from the reference app
    (reference/reference_apps/lesson148); only README.md and expected.spec come from the course."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson148')
APP = W / 'apps' / 'lesson148'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('the combined count not summed', [('shader.comp', "  into.count = before + other.count;\n", "")]),
    ("the other reservoir's weight without p_hat here", [('shader.comp', "targetHere * other.W * float(other.count)", "other.W * float(other.count)")]),
    ('no shadow ray', [('shader.comp', "  return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT ? 1.0 : 0.0;", "  return 1.0;")]),
    ('neighbours on another surface not rejected', [('shader.comp', "      if (abs(ShadingPoint(q).y - p.y) > 0.05) continue;             // another surface: reject\n", "")]),
    ('the reservoirs not written into the set', [('main.cpp', "        .WriteBuffer(2, reservoirs.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n", "")]),
    ('one frame, not 8', [('main.cpp', "        for (uint32_t frame = 0; frame < 8; ++frame)", "        for (uint32_t frame = 0; frame < 1; ++frame)")]),
    ('one result part, read and written every frame', [('shader.comp', "const uint previous = kPixels * (1u + (pc.frameIndex + 1u) % 2u), current = kPixels * (1u + pc.frameIndex % 2u);", "const uint previous = kPixels, current = kPixels;")]),
    ("last frame's results read from the part this frame writes", [('shader.comp', "const uint previous = kPixels * (1u + (pc.frameIndex + 1u) % 2u), current = kPixels * (1u + pc.frameIndex % 2u);", "const uint previous = kPixels * (1u + pc.frameIndex % 2u), current = kPixels * (1u + pc.frameIndex % 2u);")]),
    ("the history's count not capped", [('shader.comp', "      old.count = min(old.count, kHistoryCap);\n", "")]),
    ('no barrier after any dispatch', [('main.cpp', "                vkCmdPipelineBarrier2(cb, &dependency);\n", "")]),
    # Added 11 November (job D: the learner writes the shader).
    ('the seed without the pass', [('shader.comp', "pc.frameIndex * 2u + pc.pass_", "pc.frameIndex")]),
    ('the seed without the frame', [('shader.comp', "pc.frameIndex * 2u + pc.pass_", "pc.pass_")]),
    ('the temporal combine in frame 0 too', [('shader.comp', "    if (temporal && pc.frameIndex > 0u) {", "    if (temporal) {")]),
    ("neighbours from any band, not the pixel's own", [('shader.comp', "if (q.x < int(band * 64u) || q.x >= int(band * 64u + 64u) || q.y < 0 || q.y >= 128 || q == px) continue;",
                                                       "if (q.x < 0 || q.x >= 256 || q.y < 0 || q.y >= 128 || q == px) continue;")]),
    ('the pixel itself not left out of its neighbours', [('shader.comp', " || q.y >= 128 || q == px) continue;", " || q.y >= 128) continue;")]),
    ('the reservoir buffer one part, not three', [('main.cpp', "SetSize(3 * W * H * 16)", "SetSize(W * H * 16)")]),
    # Added in the fix round (REVIEW_D): band D's reuse each way, and the fill.
    ('band D without its neighbours', [('shader.comp', "spatial = band == 1u || band == 3u;", "spatial = band == 1u;")]),
    ('band D without its last frame', [('shader.comp', "const bool temporal = band == 2u || band == 3u,", "const bool temporal = band == 2u,")]),
    ('the fill left out', [('main.cpp', "        vkCmdFillBuffer(cb, reservoirs.Handle(), 0, VK_WHOLE_SIZE, 31u);\n", "")]),
    ("the fill's barrier from the clear stage", [('main.cpp', "filled.srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;", "filled.srcStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson148' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '148'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
