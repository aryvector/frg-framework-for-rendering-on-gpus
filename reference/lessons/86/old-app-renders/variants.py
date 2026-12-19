"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson86) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 86: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    A change is (old, new) in shader.comp, or (file, old, new); a variant's fourth item, if any, is environment variables
    for its runs (LP_NATIVE_VECTOR_WIDTH=128: llvmpipe's subgroups of 4). Every run has MESA_SHADER_CACHE_DISABLE=true: Mesa's shader cache ignores the vector
    width, so a cached shader of the other width would come back (measured 11 November).
    11 November (job D): object C moved to texels 12 to 15 across, 14 to 17 down, partly over the hole, so that one texel
    read is seen; the whole file was run again on that scene.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up;
    COURSE: where the README and expected.spec are taken from)"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson86')
APP = W / 'apps' / 'lesson86'
MAX = 'pyramid[kBase[l] + i] = max(max(pyramid[p], pyramid[p + 1u]), max(pyramid[p + below], pyramid[p + below + 1u]));'
LOOP_BARRIER = '''            pyramid[kBase[l] + i] = max(max(pyramid[p], pyramid[p + 1u]), max(pyramid[p + below], pyramid[p + below + 1u]));
        }
        barrier();'''
READS = '''        for (uint y = r.y >> l; y <= (r.w >> l); ++y)
            for (uint x = r.x >> l; x <= (r.z >> l); ++x) farthest = max(farthest, pyramid[kBase[l] + y * s + x]);'''
OLD_C_FROM, OLD_C_TO = 'uvec4(12, 14, 15, 17)', 'uvec4(14, 14, 17, 17)'
TEST_END = '''        kept[t] = kDepth[t] > farthest ? 0u : 1u;
    }
    barrier();'''
LAST_TESTERS = [('if (t < 6u)', 'if (t >= 58u)'), ('const uvec4 r = kRect[t];', 'const uvec4 r = kRect[t - 58u];'),
                ('kept[t] = kDepth[t] > farthest ? 0u : 1u;', 'kept[t - 58u] = kDepth[t - 58u] > farthest ? 0u : 1u;')]
LEVELS = '''    for (uint l = 1u; l <= 5u; ++l)
    {
        const uint s = 32u >> l, below = 2u * s;
        for (uint i = t; i < s * s; i += 64u)
        {
            const uint x = i % s, y = i / s;
            const uint p = kBase[l - 1u] + 2u * y * below + 2u * x;
            pyramid[kBase[l] + i] = max(max(pyramid[p], pyramid[p + 1u]), max(pyramid[p + below], pyramid[p + below + 1u]));
        }
        barrier();
    }
'''
W4 = {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}
CHOOSE = 'while (((r.z >> l) - (r.x >> l)) > 1u || ((r.w >> l) - (r.y >> l)) > 1u) ++l;'
V = [
    ('the reference app, unchanged', [], 1),
    ('each texel the nearest of four', [(MAX, MAX.replace('max', 'min'))], 1),
    ('every object at the top level', [(CHOOSE, 'l = 5u;')], 1),
    ('every object at level 0, every texel it covers', [(CHOOSE, 'l = 0u;')], 1),
    ('the level where the object spans one texel, not two', [(CHOOSE, CHOOSE.replace('> 1u', '> 0u'))], 1),
    ('the comparison turned round', [('kept[t] = kDepth[t] > farthest ? 0u : 1u;', 'kept[t] = kDepth[t] < farthest ? 0u : 1u;')], 1),
    ('no barrier between the levels', [(LOOP_BARRIER, LOOP_BARRIER.replace('\n        barrier();', ''))], 5),
    ('no barrier at all', [('    barrier();\n', '')], 1),
    ('one texel read, the rectangle\'s first', [(READS, '        farthest = pyramid[kBase[l] + (r.y >> l) * s + (r.x >> l)];')], 1),
    # Added 11 November (job D).
    ('C at its old place, texels 14 to 17 on both axes', [(OLD_C_FROM, OLD_C_TO)], 1),
    ('C at its old place, and one texel read', [(OLD_C_FROM, OLD_C_TO),
     (READS, '        farthest = pyramid[kBase[l] + (r.y >> l) * s + (r.x >> l)];')], 1),
    ('the pipeline without the set layout', [('main.cpp', '.SetShader(code).AddDescriptorSetLayout(layout).Build(device)',
                                              '.SetShader(code).Build(device)')], 1),
    ('the reference app, subgroups of 4', [], 1, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('no barrier between the levels, subgroups of 4', [(LOOP_BARRIER, LOOP_BARRIER.replace('\n        barrier();', ''))], 5,
     {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('the barrier after the tests inside the if', [(TEST_END, TEST_END.replace('    }\n    barrier();', '        barrier();\n    }'))], 1),
    ('probe: every pixel gl_SubgroupSize over 255, default vectors', [('#version 450\n', '#version 450\n#extension GL_KHR_shader_subgroup_basic : require\n'),
                ('vec3 colour = vec3(pyramid[ty * 32u + tx]);', 'vec3 colour = vec3(float(gl_SubgroupSize) / 255.0);')], 1),
    ('probe: every pixel gl_SubgroupSize over 255, subgroups of 4', [('#version 450\n', '#version 450\n#extension GL_KHR_shader_subgroup_basic : require\n'),
                ('vec3 colour = vec3(pyramid[ty * 32u + tx]);', 'vec3 colour = vec3(float(gl_SubgroupSize) / 255.0);')], 1, {'LP_NATIVE_VECTOR_WIDTH': '128', 'MESA_SHADER_CACHE_DISABLE': 'true'}),
    ('the tests by invocations 58 to 63, the barrier outside the if', LAST_TESTERS, 1),
    ('the tests by invocations 58 to 63, the barrier inside the if', LAST_TESTERS + [(TEST_END.replace('t]', 't - 58u]'),
     TEST_END.replace('t]', 't - 58u]').replace('    }\n    barrier();', '        barrier();\n    }'))], 1),
    # Added in the fix round (11 November): object F, the pyramid left out, and the barrier inside the if at subgroups of 4.
    ('no pyramid at all: levels 1 to 5 never built, every object at level 0', [(LEVELS, ''), (CHOOSE, 'l = 0u;')], 1),
    ('the barrier after the tests inside the if, subgroups of 4', [(TEST_END, TEST_END.replace('    }\n    barrier();', '        barrier();\n    }'))], 1, W4),
    ('the tests by invocations 58 to 63, the barrier outside the if, subgroups of 4', LAST_TESTERS, 1, W4),
    ('the tests by invocations 58 to 63, the barrier inside the if, subgroups of 4', LAST_TESTERS + [(TEST_END.replace('t]', 't - 58u]'),
     TEST_END.replace('t]', 't - 58u]').replace('    }\n    barrier();', '        barrier();\n    }'))], 1, W4),
]
V = [(v[0], v[1], v[2], v[3] if len(v) > 3 else {}) for v in V]
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, pairs, runs, env in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        if (C / 'apps' / 'lesson86' / g).exists(): shutil.copy(C / 'apps' / 'lesson86' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for pr in pairs or []:
            f1, a1, b1 = pr if len(pr) == 3 else ('shader.comp',) + tuple(pr)
            if f1 == g:
                n = t.count(a1)
                assert n >= 1 and (n == 1 or a1 == '    barrier();\n'), (name, a1, n)
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '86'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin', 'MESA_SHADER_CACHE_DISABLE': 'true', **env})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
