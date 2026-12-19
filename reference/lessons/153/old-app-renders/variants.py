"""Lesson 153: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out
    Needs the maintainer's files (the reference app, reference/reference_apps/lesson153); a learner's course does not
    have them. ONLY='name|name' runs only the variants named."""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson153')
APP = W / 'apps' / 'lesson153'
GIVEN = ('README.md', 'expected.spec')
V = [
    ('the reference app, unchanged', []),
    ('B read transposed', [('portable.comp', "b.v[k * 16u + col]", "b.v[col * 16u + k]")]),
    ("A's rows 15 apart, not 16", [('portable.comp', "a.v[row * 16u + k]", "a.v[row * 15u + k]")]),
    ('the sum kept in fp16', [('portable.comp', "  float sum = 0.0;\n  for (uint k = 0u; k < 16u; ++k) sum += float(a.v[row * 16u + k]) * float(b.v[k * 16u + col]);\n  c.v[row * 16u + col] = sum;",
                                "  float16_t sum = float16_t(0.0);\n  for (uint k = 0u; k < 16u; ++k) sum += a.v[row * 16u + k] * b.v[k * 16u + col];\n  c.v[row * 16u + col] = float(sum);")]),
    ('16-bit storage not enabled', [('main.cpp', "SetComputeRequired(true).AddExtensionStruct(&e11);", "SetComputeRequired(true);")]),
    ('the gradient bands without their 0.5', [('main.cpp', "const float v = C[row * 16 + band] + (band == 1 || band == 2 ? 0.5f : 0.0f);", "const float v = C[row * 16 + band];")]),
    ('the bands in the other order', [('main.cpp', "const float v = C[row * 16 + band] +", "const float v = C[row * 16 + (3 - band)] +")]),
    ('the picture from the layout columns', [('main.cpp', "const float v = C[row * 16 + band] +", "const float v = C[row * 16 + 4 + band] +")]),
    ('portable.comp in groups of 8 x 8, not 16 x 4', [('portable.comp', "layout(local_size_x = 16, local_size_y = 4) in;", "layout(local_size_x = 8, local_size_y = 8) in;")]),
    ('portable.comp at #version 450', [('portable.comp', "#version 460", "#version 450")]),
    ('coopmat.comp loading B column-major', [('coopmat.comp', "coopMatLoad(mb, b.v, 0u, 16u, gl_CooperativeMatrixLayoutRowMajor);", "coopMatLoad(mb, b.v, 0u, 16u, gl_CooperativeMatrixLayoutColumnMajor);")]),
    ('coopmat.comp without its store', [('coopmat.comp', "  coopMatStore(mc, c.v, tile * 256u, 16u, gl_CooperativeMatrixLayoutRowMajor);\n", "")]),
    ('coopmat.comp without GL_KHR_memory_scope_semantics', [('coopmat.comp', "#extension GL_KHR_memory_scope_semantics : require\n", "")]),
    ('the cooperative path never asked for: coop always false', [('main.cpp', "const bool coop = cmExt && shape", "const bool coop = false && cmExt && shape")]),
    ('ToHalf truncating, not rounding', [('main.cpp', "    if (rem > 0x1000u || (rem == 0x1000u && (h & 1u))) ++h;       // may carry into the exponent: still correct\n", "")]),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson153' / g, APP / g)
    for g in ('main.cpp', 'portable.comp', 'coopmat.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '153'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
