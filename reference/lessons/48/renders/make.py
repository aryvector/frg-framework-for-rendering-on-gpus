"""Lesson 48's measurements on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan
SDK 1.4.357 (headers, loader, validation layer, shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
measure48.cpp, built with cl and TestEngine.bat's flags together with the tests' TestMain.cpp and TestCraft.cpp against
the reference engine, as TestEngine.bat builds the tests, and run in a copy of the course's frg folder: the image limits;
the mip chains of a 3D image and of an array of the same size, and their memory; each view rule broken through plain
vkCreateImageView, with what the validation layer says beside ImageViewProblems; each image type sampled. Then the view
of no mip levels, in a process of its own, so that a crash in that call could not stop the rest; and last the
compiler's own line.
Only the measurements' own lines are kept (those starting "==" or two spaces), without doctest's "ok" lines and its
summary.
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make48-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1']             # TestEngine.bat's, with shaderc
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']

shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))    # src/Core/Macros.hpp is read too
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)   # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'frg' / 'refimpl.cpp')                   # beside its headers: one copy of each
shutil.copy(R / 'measure48.cpp', W / 'frg' / 'measure48.cpp')
F = W / 'frg'
r = subprocess.run(['cl'] + FLAGS + ['/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include',
                    'tests\\TestMain.cpp', 'tests\\TestCraft.cpp', 'measure48.cpp', 'refimpl.cpp', '/Fe:m.exe'] + LINK,
                   cwd=F, capture_output=True, text=True, errors='replace')
if r.returncode:
    print('measure48 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}


def run(*args):
    p = subprocess.run([str(F / 'm.exe'), '-r=plain', *args], cwd=F, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       text=True, errors='replace', env=env)
    return p.returncode, p.stdout


_, out = run('-tce=*no mip levels')
for line in out.splitlines():
    if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line):
        print(line, flush=True)
# The view of no mip levels in a process of its own.
code, out = run('-tc=*no mip levels')
for line in out.splitlines():
    if re.match(r'^(==|  ours)', line):
        print(line)
vuids = sorted(set(re.findall(r'VUID-[A-Za-z0-9]+-[A-Za-z0-9]+-[0-9]+', out)))
print('  the validation layer: ' + (' '.join(vuids) or 'nothing'))
for m in re.findall(r'vkCreateImageView returned.*', out):
    print('  then: ' + m.strip())
print(f'  the process ended with exit code {code}' + (f' (0x{code & 0xFFFFFFFF:08X})' if code < 0 or code > 255 else ''))
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
