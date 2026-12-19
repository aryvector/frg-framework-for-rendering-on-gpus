"""Lesson 21's measurements: measure21.cpp built against the reference engine with cl, TestEngine.bat's flags and the
Vulkan SDK's shaderc, as TestEngine.bat builds the tests; then the validation layer and the GPU the run used.
    python make.py <course folder> > make.out
Needs the reference engine (MAINTAINERS/engine_reference): not in your copy, so it does not ship.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, Vulkan 1.4.318."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference'); SDK = os.environ['VULKAN_SDK']
T = (C / 'frg' / 'tests' / 'Test21Pipeline.cpp').read_text(encoding='utf-8').split('\n')
a = T.index('namespace {'); b = next(i for i, l in enumerate(T) if l.startswith('Buffer VertexBuffer'))
if '\n'.join(T[a:b + 8]) not in (HERE / 'measure21.cpp').read_text(encoding='utf-8'):
    sys.exit("measure21.cpp's helpers no longer match Test21Pipeline.cpp: copy them again")
W = Path(tempfile.mkdtemp(prefix='make21-'))
shutil.copytree(C / 'frg' / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')
F = C / 'frg'
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                    '/external:I', str(F / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1',
                    '/I', str(W / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', SDK + '\\Include',
                    str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(HERE / 'measure21.cpp'),
                    str(W / 'refimpl.cpp'), '/Fe:' + str(W / 'm.exe'), '/Fo:' + str(W) + '\\',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('\n'.join([l for l in r.stdout.splitlines() if 'error' in l][:8])); sys.exit(1)
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin' + os.pathsep + os.environ['PATH']}
m = subprocess.run([str(W / 'm.exe'), '-r=plain'], cwd=W, capture_output=True, text=True, errors='replace', env=env)
for l in (m.stdout + m.stderr).splitlines():
    if re.match(r'^(==|  )', l) and not re.match(r'^  (ok|[0-9]+ of)', l): print(l)
shutil.rmtree(W, ignore_errors=True)
print('== the validation layer and the GPU this run used (vulkaninfo --summary)')
v = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace')
for l in v.stdout.splitlines():
    if re.search('VK_LAYER_KHRONOS_validation|apiVersion|driverInfo', l): print('  ' + ' '.join(l.split()))
