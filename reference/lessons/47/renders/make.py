"""Lesson 47's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer 1.4.357, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure47.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: the GPU's
pipelineCacheUUID; twenty pipelines built with no cache, into an empty cache, through the same cache again and through a
cache made from the saved bytes, timed (wall-clock milliseconds, three rounds); the saved bytes read as the header; what
InspectCache says of altered copies; what vkCreatePipelineCache does with another driver's bytes and with 100 x's; the
EXTERNALLY_SYNCHRONIZED flag with and without its feature; and what SaveToFile and FromFile log.
Then the same rounds once more with MESA_SHADER_CACHE_DIR set to a new, empty folder, and what that folder holds after.
Only the measurements' own lines are kept (those starting "==" or two spaces), without doctest's "ok" lines and its
summary. The timings vary from run to run.
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make47-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
shutil.copy(R / 'measure47.cpp', W / 'frg' / 'measure47.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure47.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure47 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)


def run(only_rounds=False, **extra):
    env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH'], **extra}
    out = subprocess.run([str(F / 'm.exe'), '-r=plain'], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                         errors='replace', env=env).stdout
    for line in out.splitlines():
        if only_rounds and not line.startswith('  round'): continue
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
            print(line, flush=True)


run()
print('== the same rounds, with Mesa\'s shader cache folder set to a new, empty folder (MESA_SHADER_CACHE_DIR)')
D = Path(tempfile.mkdtemp(prefix='mesa47-'))
run(only_rounds=True, MESA_SHADER_CACHE_DIR=str(D))
files = [f for f in D.rglob('*') if f.is_file()]
print(f'  afterwards the folder holds {len(files)} files, {sum(f.stat().st_size for f in files)} bytes')
shutil.rmtree(D, ignore_errors=True)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
