"""Lesson 52: MyTests.cpp files that are not the answer, each judged by JudgeTests.bat 52 against the reference engine,
as the learner's would be. Each one's whole judge output is printed under a "== name" line.
    python judged.py <the course folder> > judged.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
  demo     renders/demo-MyTests.cpp: the shipped file and two demonstration tests (Step 7)
  order    the answer, with the cube array test making its kit with the feature before it asks the GPU (Step 10)
  either   the answer, with the filtering question asking for either bit, not both (Step 9)
  fixed    the answer, with the first test asking for a fixed 20000 x 20000 (Step 8)
  enabled  the answer, with the cube array test asking a plain kit's device, not the GPU, for imageCubeArray (Step 10)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); judged.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
HERE = Path(__file__).resolve().parent
ANSWER = (H / 'lessons' / '52' / 'answer' / 'MyTests.cpp').read_text(encoding='utf-8')


def changed(old, new):
    """The answer with one piece of text changed; the text must be there exactly once."""
    assert ANSWER.count(old) == 1, old
    return ANSWER.replace(old, new)


VERSIONS = [
    ('demo', (HERE / 'demo-MyTests.cpp').read_text(encoding='utf-8')),
    ('order', changed('        FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(*FRG::Test::MakeKit()).imageCubeArray, "this GPU has no imageCubeArray");\n'
                      '        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });\n',
                      '        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });\n'
                      '        FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(*kit).imageCubeArray, "this GPU has no imageCubeArray");\n')),
    ('either', changed('VK_FORMAT_R32G32B32A32_SFLOAT).optimal & filtered) == filtered;',
                       'VK_FORMAT_R32G32B32A32_SFLOAT).optimal & filtered) != 0u;')),
    ('fixed', changed('{std::pair{4u * most.width, 2u * most.height}, std::pair{most.width, 4u * most.height}}',
                      '{std::pair{20000u, 20000u}}')),
    ('enabled', changed('FRG_REQUIRE_GPU_SUPPORT(GpuFeatures(*FRG::Test::MakeKit()).imageCubeArray,',
                        'FRG_REQUIRE_GPU_SUPPORT(FRG::Test::MakeKit()->gpu.device.EnabledFeatures().imageCubeArray,')),
]

W = Path(tempfile.mkdtemp(prefix='judged52-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
D = next((W / 'course' / 'testing').glob('52-*'))
for name, text in VERSIONS:
    (D / 'MyTests.cpp').write_text(text, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '52'], cwd=W / 'course', capture_output=True,
                       text=True, errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
    print(f'== {name}: JudgeTests.bat 52, exit code {r.returncode}')
    # From the judge's [1/4] line on: the lines before it name this machine's compiler folder.
    lines = (r.stdout + r.stderr).splitlines()
    start = next((i for i, l in enumerate(lines) if l.startswith('[1/4]')), 0)
    print('\n'.join(l.rstrip() for l in lines[start:]).rstrip())
    print()
shutil.rmtree(W, ignore_errors=True)
