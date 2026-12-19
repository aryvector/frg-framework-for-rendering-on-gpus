"""Lesson 30's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer 1.4.357, shaderc, glslangValidator) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure30.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: the GPU's
descriptor limits, a set used by fill.comp, what the validation layer says of a set layout that disagrees with the
shader and of a set never written, and what the driver does when a pool runs out. Only the measurements' own lines are
kept (those starting "==" or two spaces), without doctest's "ok" lines and its summary. Then compare_fill.py: fill.comp
compiled, against the words the tests embed. The compiler's own line comes last, so the line numbers the page quotes
stay put. make30b.py runs measure30b.cpp the same way (measure() below).
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc


def measure(C, cpp):
    """Builds renders/<cpp> as TestEngine.bat builds the tests, runs it, prints its own lines."""
    SDK = os.environ['VULKAN_SDK']
    W = Path(tempfile.mkdtemp(prefix='make30-'))
    shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
    shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
    shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
    shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
    shutil.copy(R / cpp, W / 'frg' / cpp)
    F = W / 'frg'
    r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                        'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', cpp, 'refimpl.cpp', '/Fe:m.exe',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                       cwd=F, capture_output=True, text=True, errors='replace')
    if r.returncode:
        print(cpp + ' did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
    run = subprocess.run([str(F / 'm.exe'), '-r=plain'], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                         errors='replace', env={**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']})
    for line in run.stdout.splitlines():
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
            print(line, flush=True)
    shutil.rmtree(W, ignore_errors=True)


def compiler():
    print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])


if __name__ == '__main__':
    C = Path(sys.argv[1])
    measure(C, 'measure30.cpp')
    print(subprocess.run([sys.executable, str(R / 'compare_fill.py'), str(C)], capture_output=True, text=True).stdout, end='')
    compiler()
