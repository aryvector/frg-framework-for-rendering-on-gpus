"""Lesson 24's measurements (make.out), made on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
Not in your copy: it needs the course maintainers' reference engine and shaders, so only make.out ships.
measure24.cpp is built with cl and TestEngine.bat's flags (shaderc linked, as TestEngine.bat links it) together with the
tests' TestMain.cpp and TestCraft.cpp and the reference engine, then run with the tests' plain reporter; its "==" lines
and the indented lines under them are kept, the reporter's own "ok" and count lines dropped."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR, cxx_define   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make24-'))
shutil.copytree(C / 'frg' / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)       # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')
F = C / 'frg'      # read only: cl and the program run in the scratch folder W, so nothing is written into the course
cmd = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
       '/external:I', str(F / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1', cxx_define(),
       '/I', str(W / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', SDK + '\\Include',
       str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(R / 'measure24.cpp'),
       str(W / 'refimpl.cpp'),
       f'/Fe:{W / "m.exe"}', f'/Fo:{W}\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
b = subprocess.run(cmd, cwd=W, capture_output=True, text=True, errors='replace')
if b.returncode:
    print('measure24.cpp did not build:'); print('\n'.join(l for l in b.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
r = subprocess.run([str(W / 'm.exe'), '-r=plain'], cwd=W, capture_output=True, text=True, errors='replace',
                   env={**os.environ, 'FRG_NO_RECORD': '1'})
for line in (r.stdout + r.stderr).splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
        print(line)
shutil.rmtree(W, ignore_errors=True)
