"""Lesson 26's measurements: measure26.cpp (its header says what it measures) built against the reference engine, with
the tests' own TestMain.cpp and TestCraft.cpp, as TestEngine.bat builds the tests, then run. It also writes every
validation message whole to make.messages.txt, beside make.out.
    python make.py COURSE > make.out      (maintainer's: reads the bundle's engine_reference and shaders; does not ship)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and
TestEngine.bat's flags, shaderc linked as TestEngine.bat links it; the course's headers with the reference's over them."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR, cxx_define   # the repo's folders (maintainer/tools/frgpaths.py)
R = Path(__file__).resolve().parent; C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']; F = C / 'frg'
W = Path(tempfile.mkdtemp(prefix='make26-'))
shutil.copytree(F / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                    '/external:I', str(F / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1', cxx_define(),
                    '/I', str(W / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', SDK + '\\Include',
                    str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(R / 'measure26.cpp'),
                    str(W / 'refimpl.cpp'), '/Fe:m.exe', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib',
                    'shaderc_shared.lib'], cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.exit('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:4000])
run = subprocess.run([str(W / 'm.exe'), '-r=plain'], cwd=W, capture_output=True, text=True, errors='replace',
                     env={**os.environ, 'FRG_NO_RECORD': '1'})
for line in (run.stdout + run.stderr).splitlines():   # as make.sh's grep: the measurement's lines, not the test summary
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
        print(line)
shutil.rmtree(W, ignore_errors=True)
