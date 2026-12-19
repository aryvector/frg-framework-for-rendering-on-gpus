"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson142) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 142: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson142')
APP = W / 'apps' / 'lesson142'
GIVEN = ('README.md', 'expected.spec')   # main.cpp and shader.comp from the reference app (job D: the learner writes both)
V = [
    ('the reference app, unchanged', []),
    ('the throughput not divided by 0.8', [('shader.comp', "        throughput /= kSurvive;                                       // the survivors carry the ones that ended\n", "")]),
    ('divided by 0.2, the chance of ending', [('shader.comp', "throughput /= kSurvive;", "throughput /= 1.0 - kSurvive;")]),
    ('the survival test the wrong way round', [('shader.comp', "if (NextFloat(state) >= kSurvive) break;", "if (NextFloat(state) < kSurvive) break;")]),
    ('band D with 1 sure bounce', [('shader.comp', "(band == 2u ? 0u : 3u)", "(band == 2u ? 0u : 1u)")]),
    ('the box\'s instance with mask 0x02', [('main.cpp', "    id.mask = 0x01u;\n", "    id.mask = 0x02u;\n")]),
    ('the box\'s floor and ceiling swapped', [('main.cpp', """    const float boxVertices[] = {-1, -1, -1,  1, -1, -1,  1, -1,  1, -1, -1,  1,     // floor, y = -1
                                 -1,  1, -1, -1,  1,  1,  1,  1,  1,  1,  1, -1,     // ceiling, y = 1""",
                                 """    const float boxVertices[] = {-1,  1, -1, -1,  1,  1,  1,  1,  1,  1,  1, -1,     // ceiling, y = 1
                                 -1, -1, -1,  1, -1, -1,  1, -1,  1, -1, -1,  1,     // floor, y = -1""")]),
    ('the counters not written into the set', [('main.cpp', "        .WriteBuffer(2, counters.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)\n", "")]),
    ('256 paths pushed, not 16', [('main.cpp', "const uint32_t pushed[2] = {1u, 16u};", "const uint32_t pushed[2] = {1u, 256u};")]),
    # Added 11 November (job D).
    ("the floor's corners across the face, not round it", [('main.cpp', "    const float boxVertices[] = {-1, -1, -1,  1, -1, -1,  1, -1,  1, -1, -1,  1,     // floor, y = -1",
                                                                         "    const float boxVertices[] = {-1, -1, -1,  1, -1, -1, -1, -1,  1,  1, -1,  1,     // floor, y = -1")]),
    ('the descriptor allocator without the storage buffer', [('main.cpp', "\n                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)", "")]),
    ("the counters' host-read barrier left out", [('main.cpp', "        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n", "")]),
    ('the paths counted once a pixel, not once a path', [('shader.comp', "atomicAdd(counters.paths[band], pc.samples);", "atomicAdd(counters.paths[band], 1u);")]),
    ('the counters added without atomics', [('shader.comp', "  atomicAdd(counters.steps[band], taken);\n  atomicAdd(counters.paths[band], pc.samples);",
                                            "  counters.steps[band] += taken;\n  counters.paths[band] += pc.samples;")]),
    ('the counters without the storage buffer usage', [('main.cpp', ".SetSize(8 * sizeof(uint32_t)).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)", ".SetSize(8 * sizeof(uint32_t)).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson142' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '142'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    # The app's own lines from build/run.log, without their time and place: the counters' log, which RunApps does not read.
    log = APP / 'build' / 'run.log'
    if log.exists():
        for line in log.read_text().splitlines():
            m = re.search(r'\sLesson142\s+(.*?)\s+main\.cpp:\d+\s*$', line)
            if m: print('    run.log: ' + m.group(1))
