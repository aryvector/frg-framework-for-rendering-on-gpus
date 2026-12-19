"""Lesson 11's layout numbers, which do not vary from run to run (make.py's times do): the GPU, its limits and memory
types, and the memory requirements alloc_best.cpp prints, then layout.cpp built against the reference engine.
    python3 layout.py course > layout.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (headers, loader, validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and TestEngine.bat's
flags. It reads the maintainer's reference engine (reference/engine_reference), so it does not ship
(renders/.noship); layout.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='layout11-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib']
def run(cmd):
    return subprocess.run(cmd, cwd=W, capture_output=True, text=True, errors='replace')
def built(r, what):
    if r.returncode:
        print(f'{what} did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)

built(run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / 'alloc_best.cpp'), '/Fe:best.exe'] + LINK), 'alloc_best.cpp')
best = run([str(W / 'best.exe')]).stdout.splitlines()
print("== alloc_best.cpp, its lines that do not depend on time:")
print('\n'.join(l for l in best if re.match(r'(devices|maxMemoryAllocationCount|bufferImageGranularity|type |heap )', l)))
print('\n'.join(l for l in best if l.startswith('buffer 1000 usage 0x20:')))
aligns = sorted({int(l.rsplit('alignment ', 1)[1]) for l in best if l.startswith('image ')})
print('image alignments, over every image it made: ' + ' '.join(map(str, aligns)))

print('== layout.cpp, against the reference engine:')
shutil.copytree(C / 'frg' / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)      # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')                      # beside its headers: one copy of each
INC = ['/I', str(W / 'include'), '/I', SDK + '\\Include']
built(run(['cl'] + FLAGS + INC + ['/I', str(C / 'frg' / 'third_party'), '/c', 'refimpl.cpp', '/Fo:refimpl.obj']), 'refimpl.cpp')
built(run(['cl'] + FLAGS + INC + ['/c', str(R / 'layout.cpp'), '/Fo:layout.obj']), 'layout.cpp')
built(run(['cl', '/nologo', 'layout.obj', 'refimpl.obj', '/Fe:layout.exe'] + LINK), 'layout.exe')
print(run([str(W / 'layout.exe')]).stdout.rstrip())
print('== built with: ' + run(['cl']).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
