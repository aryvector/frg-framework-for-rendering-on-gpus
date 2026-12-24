"""Lesson 11's measurements: what vkAllocateMemory costs, and the free list as a std::vector and as a std::list. Times
vary from run to run: the page quotes ranges. (The handle values a new allocation gets are layer.py's.)
    python make.py > make.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device; no implicit layer was loaded. Each program is built with cl,
TestEngine.bat's flags and /O2 (optimised, as a timing needs). The machine's own lines (processor, cl) come first.
Close other programs before a run: they slow it. Two lines say which compilers or test programs were running as the
timings began and as they ended; the kept make.out was run alone, with none of them running."""
import datetime, os, platform, subprocess, sys, tempfile, winreg
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make11-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/O2']
for p in ('alloc_once', 'alloc_best', 'freelist_bench'):
    r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / f'{p}.cpp'), f'/Fe:{p}.exe',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True,
                       errors='replace')
    if r.returncode: print(f'{p}.cpp did not build:\n{r.stdout}'); sys.exit(1)
def run(p):
    return subprocess.run([str(W / f'{p}.exe')], capture_output=True, text=True, errors='replace').stdout.splitlines()
def others():
    """Other compilers and test programs running now (they would slow the timings): their names, or 'none'."""
    rows = subprocess.run(['tasklist', '/fo', 'csv', '/nh'], capture_output=True, text=True, errors='replace').stdout
    names = sorted({l.split('","')[0].strip('"') for l in rows.splitlines() if l.startswith('"')} &
                   {'cl.exe', 'link.exe', 'FrgTests.exe', 'MSBuild.exe', 'glslangValidator.exe', 'shadertool.exe'})
    return ', '.join(names) or 'none'

key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DESCRIPTION\System\CentralProcessor\0')
print(f'== the machine, read on {datetime.date.today():%d %B %Y}:')
print('processor: ' + winreg.QueryValueEx(key, 'ProcessorNameString')[0].strip())
print(f'logical processors: {os.cpu_count()}')
print(f'{platform.system()} {platform.release()}, build {platform.version()}')
print('compiler: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
print('other compilers or test programs running as the timings begin: ' + others())
print('== one cold run of 1000 allocations, three times:')
for i in range(3): print('\n'.join(l for l in run('alloc_once') if l.startswith('vkAllocateMemory')))
print('== best of 7 runs, with 100, 1000 and 5000 allocations alive:')
print('\n'.join(l for l in run('alloc_best') if l.startswith(('vkAllocateMemory', 'maxMemoryAllocationCount'))))
print(f"== the free list, a std::vector against a std::list ({'cl /O2' if os.name == 'nt' else 'g++ -O2'}, best of 5):")
for i in range(3): print(f'  run {i + 1}'); print('\n'.join(run('freelist_bench')))
print('other compilers or test programs running as the timings end: ' + others())
for f in W.iterdir(): f.unlink()
W.rmdir()
