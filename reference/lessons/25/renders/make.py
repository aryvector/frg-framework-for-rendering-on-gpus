"""Lesson 25's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure25.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: which pixel
centres and samples a triangle covers, and what depth bias adds. Only the measurements' own lines are kept (those
starting "==" or two spaces), without doctest's "ok" lines and its summary. The compiler's own line comes last, so that
the line numbers the page quotes stay put.
It reads the maintainer's reference engine and test shaders, not in your copy, so it does not ship (renders/.noship);
make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR, cxx_define   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make25-'))
FLAGS = [cxx_define(), '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
shutil.copy(R / 'measure25.cpp', W / 'frg' / 'measure25.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure25.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure25 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
run = subprocess.run([str(F / 'm.exe'), '-r=plain'], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                     errors='replace', env={**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']})
for line in run.stdout.splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
        print(line)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
