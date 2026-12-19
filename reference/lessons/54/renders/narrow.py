"""Lesson 54, Step 5: the lesson's tests (answer/MyTests.cpp) narrowed to one format, one size and one layer, judged.
The narrowing is made here, by four text changes to the answer: the sweep takes only R8G8B8A8_UNORM at 256 x 256 with
one layer (one level and the whole chain, as before), and the GPU test that one format at 256 x 256, one layer, and
needs 1 made, not 4. JudgeTests.bat 54 then judges it on a copy of the course whose engine is the reference.
    python narrow.py <the course folder> > narrow.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); narrow.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
W = Path(tempfile.mkdtemp(prefix='narrow54-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg', 'lessons'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
D = next((W / 'course' / 'testing').glob('54-*'))

text = (H / 'lessons' / '54' / 'answer' / 'MyTests.cpp').read_text(encoding='utf-8')
NARROW = [
    ('static const VkExtent2D sizes[] = {{1u, 1u}, {3u, 5u}, {4u, 4u}, {13u, 7u}, {64u, 1u}, {1u, 64u}, {256u, 4u}, {256u, 256u}};',
     'static const VkExtent2D sizes[] = {{256u, 256u}};   // NARROW: one size'),
    ('        if (depth && stencil) continue;   // refused, and tested on its own\n',
     '        if (depth && stencil) continue;   // refused, and tested on its own\n'
     '        if (f.format != VK_FORMAT_R8G8B8A8_UNORM) continue;   // NARROW: one format\n'),
    ('for (uint32_t layers : {1u, 6u})', 'for (uint32_t layers : {1u})   // NARROW: one layer'),
    ('{VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8_UNORM, VK_FORMAT_R8G8B8A8_UNORM,\n'
     '                                VK_FORMAT_R16G16B16A16_UNORM, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_UINT,\n'
     '                                VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_BC7_UNORM_BLOCK, VK_FORMAT_D16_UNORM, VK_FORMAT_S8_UINT})',
     '{VK_FORMAT_R8G8B8A8_UNORM})   // NARROW: one format'),
    ('Shape(format, 13u, 7u, 2u, true);', 'Shape(format, 256u, 256u, 1u, true);   // NARROW'),
    ('CHECK(made >= 4u);', 'CHECK(made >= 1u);   // NARROW: one format'),
]
for old, new in NARROW:
    if text.count(old) != 1: sys.exit(f'narrow.py: not exactly once in answer/MyTests.cpp: {old[:60]}')
    text = text.replace(old, new)
(D / 'MyTests.cpp').write_text(text, encoding='utf-8')
r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '54'], cwd=W / 'course', capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
sys.stdout.write(r.stdout + r.stderr)
print(f'(JudgeTests.bat exit code {r.returncode})')
shutil.rmtree(W, ignore_errors=True)
