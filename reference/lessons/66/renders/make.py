"""Lesson 66's measurements, in two parts.
First measure66.cpp (its header says what it measures): plain Vulkan with the validation layer's synchronization
checks on, barriers between two uses of one image, each case in a process of its own (childprobe.hpp). Its first line
names the layer the loader offers and the GPU. Then Lesson 36's measure36.cpp, built against the reference engine as
Lesson 36's make.py builds it, with the barrier into PRESENT_SRC_KHR given the destination stage BOTTOM_OF_PIPE, the
stage the specification's note on presenting recommends (spec357.txt), and then NONE: 8 frames presented with each, in
a 320 x 240 window, under the same layer with synchronization validation on, as Lesson 36 measured.
    python make.py COURSE > make.out 2> words.out      (maintainer's: reads the bundle's engine_reference; does not ship)
words.out gets the layer's message for each kind of error measure66.cpp met, once each.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and
TestEngine.bat's flags; measure36.cpp with the tests' TestMain.cpp and TestCraft.cpp and shaderc, as Lesson 36's
make.py builds it, the course's headers with the reference's over them."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
R = Path(__file__).resolve().parent; C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference')
M36 = R.parent.parent / '36' / 'renders'
SDK = os.environ['VULKAN_SDK']; F = C / 'frg'
B = Path(tempfile.mkdtemp(prefix='make66-'))
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
      '/external:I', str(F / 'third_party'), '/external:W0', '/I', SDK + '\\Include']
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib']


def cl(args, cwd):
    r = subprocess.run(CL + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:4000])


# ---- part 1: measure66.cpp
m = B / 'm66'; m.mkdir()
cl(['/I', str(R), str(R / 'measure66.cpp'), '/Fe:m66.exe', *LINK], m)
p = subprocess.run([str(m / 'm66.exe')], cwd=m, capture_output=True, text=True, errors='replace',
                   env={**os.environ, 'FRG_NO_RECORD': '1'})
for line in p.stdout.splitlines():
    if 'Loader Message' not in line: print(line, flush=True)
for line in p.stderr.splitlines():
    if 'Loader Message' not in line: print(line, file=sys.stderr, flush=True)

# ---- part 2: Lesson 36's frames, the present barrier's destination stage changed
shutil.copytree(F / 'include', B / 'include')
shutil.copytree(H / 'include', B / 'include', dirs_exist_ok=True)
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
FRG = ['/DFRG_HAS_SHADERC=1', '/I', str(B / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', str(M36)]
cl([*FRG, '/c', str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(M36 / 'measure36.cpp')], B)
OLD = 'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;'
assert REF.count(OLD) == 1, OLD


def frames(stage):
    w = B / stage; w.mkdir()
    (w / 'refimpl.cpp').write_text(REF.replace(OLD, f'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_{stage};'),
                                   encoding='utf-8')
    cl([*FRG, str(w / 'refimpl.cpp'), str(B / 'TestMain.obj'), str(B / 'TestCraft.obj'), str(B / 'measure36.obj'), '/Fe:m.exe',
        *LINK, 'shaderc_shared.lib'], w)
    env = {**os.environ, 'FRG_NO_RECORD': '1', 'FRG_M36_LABEL': f'present stage {stage.removesuffix("_BIT")}'}
    r = subprocess.run([str(w / 'm.exe'), '-r=plain'], cwd=w, capture_output=True, text=True, errors='replace', env=env,
                       timeout=300)
    for line in (r.stdout + r.stderr).splitlines():   # the measurement's lines, not the test summary
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line): print(line, flush=True)


frames('BOTTOM_OF_PIPE_BIT')
frames('NONE')
shutil.rmtree(B, ignore_errors=True)
