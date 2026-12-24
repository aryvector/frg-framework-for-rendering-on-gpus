"""Lesson 54's measurements (Steps 3, 9 and 11): measure54.cpp, built with cl /O1 against the correct PlanUpload and the
reference engine: the CPU sweep's size and its CPU time, which of Step 11's eleven formats this GPU can make, and one
D16_UNORM image's levels in the buffer. Then the lesson's four tests (its answer/MyTests.cpp), built by
JudgeTests.bat 54 (cl, /Zi and no /O: no optimisation) and run on their own, five runs each, timed in CPU time.
    python make.py <the course folder> > make.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
    (here through frgtools/heavy.py --alone, so that no other run shares the machine while it times)
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); make.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import ctypes, os, shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

sys.stdout.reconfigure(line_buffering=True)
C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
HERE = Path(__file__).resolve().parent
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make54-'))
# A copy of the course whose engine is the reference: its headers over the course's, refimpl.cpp for frg/src.
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg', 'lessons'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
D = next((W / 'course' / 'testing').glob('54-*'))
S = D / 'subject'

# 1. measure54.cpp, with the flags JudgeTests.bat gives the judge's own tools (/O1).
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/O1', '/DFRG_HAS_SHADERC=1', '/I', str(W / 'course' / 'frg' / 'include'),
                    '/I', str(W / 'course' / 'frg' / 'third_party'), '/I', str(S), '/I', SDK + '\\Include', str(HERE / 'measure54.cpp'),
                    str(S / 'PlanUpload.cpp'), str(W / 'course' / 'frg' / 'src' / 'Reference.cpp'), '/Fe:' + str(W / 'm54.exe'),
                    '/Fo:' + str(W) + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode: sys.exit('measure54.cpp did not build:\n' + r.stdout + r.stderr)
env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
r = subprocess.run([str(W / 'm54.exe')], env=env, capture_output=True, text=True, errors='replace')
sys.stdout.write(''.join(l + '\n' for l in (r.stdout + r.stderr).splitlines() if 'Loader Message' not in l))
if r.returncode: sys.exit(f'measure54 exited {r.returncode}')

# 2. The answer's tests, built by JudgeTests.bat itself (its progress check passed by a progress folder of its own).
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
shutil.copy(H / 'lessons' / '54' / 'answer' / 'MyTests.cpp', D / 'MyTests.cpp')
r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '54'], cwd=W / 'course', capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
if r.returncode: sys.exit('the judge did not pass:\n' + r.stdout + r.stderr)
good = D / 'build' / 'bin' / ('good.exe' if os.name == 'nt' else 'good')

WINDOWS = os.name == 'nt'
if WINDOWS:
    from ctypes import wintypes
    k32 = ctypes.WinDLL('kernel32', use_last_error=True)
    k32.GetProcessTimes.argtypes = [wintypes.HANDLE] + [ctypes.POINTER(wintypes.FILETIME)] * 4


def cpu_seconds(handle):
    """A finished process's CPU time, user and kernel (GetProcessTimes counts in 100 ns units)."""
    t = [wintypes.FILETIME() for _ in range(4)]
    if not k32.GetProcessTimes(int(handle), *[ctypes.byref(x) for x in t]): raise OSError(ctypes.get_last_error())
    return sum((x.dwHighDateTime << 32 | x.dwLowDateTime) for x in t[2:]) / 1e7


tests = [('the rules', "PlanUpload keeps every region to the copy rules*"),      # doctest filters split at commas,
         ('the levels', "PlanUpload's levels follow one another*"),             # so each is the title up to its first
         ('the extents', "PlanUpload's extents are each level's*"),              # comma, then *
         ('the GPU test', 'A sample of formats goes to the GPU and back unchanged*')]   # 10 images made and copied
print('the four tests, built as ' + ('JudgeTests.bat builds them (cl, /Zi, no /O)' if WINDOWS else 'JudgeTests.sh builds them (g++ -g, no -O)') + ', 5 runs each:')
for name, title in tests:
    worst = 0.0
    for _ in range(5):
        p = subprocess.Popen([str(good), '-r=plain', '-ts=L54', '-tc=' + title], cwd=W / 'course' / 'frg', stdout=subprocess.PIPE,
                             stderr=subprocess.STDOUT, text=True, errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}))
        if WINDOWS: out, _ = p.communicate()
        else:
            out = p.stdout.read()
            _, status, used = os.wait4(p.pid, 0); p.returncode = os.waitstatus_to_exitcode(status)
        # the plain reporter ends "1 of 1 passing." when the one test the filter picks passes
        if p.returncode != 0 or '1 of 1 passing.' not in out: sys.exit(f'{title}: did not pass\n{out}')
        worst = max(worst, cpu_seconds(p._handle) if WINDOWS else used.ru_utime + used.ru_stime)
    print(f'  {name + ":":14s}{worst:.2f} s of CPU time, the slowest run')
shutil.rmtree(W, ignore_errors=True)
