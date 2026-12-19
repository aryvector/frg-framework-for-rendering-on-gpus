"""Lesson 37's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure37.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: the model of a
render-finished semaphore kept per slot, per-frame data shared or one per slot, a render target shared or one per slot,
and how long the CPU waits for its slot. Then the per-frame data again with synchronization validation on, and last
the validation layer the loader finds and the instance extensions that make a surface (vulkaninfo --summary), and the
compiler's own line, so that the line numbers the page quotes stay put.
Only the measurements' own lines are kept (those starting "==" or two spaces), without doctest's
"ok" lines and its summary. The timings vary from run to run.
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make37-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
shutil.copy(R / 'measure37.cpp', W / 'frg' / 'measure37.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure37.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure37 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)


def run(**extra):
    env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH'], **extra}
    out = subprocess.run([str(F / 'm.exe'), '-r=plain'], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                         errors='replace', env=env).stdout
    for line in out.splitlines():
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
            print(line, flush=True)


run()
run(FRG_M37_PART='data', FRG_M37_DATA_SYNC='1')                             # the data again, under the layer
print('== the validation layer the loader finds in this environment (vulkaninfo --summary)')
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
print('  ' + next((l.strip() for l in info.splitlines() if l.startswith('VK_LAYER_KHRONOS_validation')), 'none'))
surfaces = [l.split()[0] for l in info.splitlines() if re.match(r'^VK_\w*surface\s', l)]
print('== the instance extensions that make a surface, as vulkaninfo --summary lists them: ' + ', '.join(surfaces))
print('  VK_EXT_headless_surface: ' + ('offered' if 'VK_EXT_headless_surface' in surfaces else 'not offered'))
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
