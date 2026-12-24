"""Lesson 12's measurements: what a branch costs on the course's software GPU (Step 3), and what each way of choosing
compiles to (Step 5). Measured on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator, spirv-dis) and Mesa's
lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
Run it from a prompt where shadertool.bat works; it reads the .frag files beside it:
    python make.py <your course folder> > make.out
The times are shadertool.exe's own: the clock from start to exit, and the CPU time Windows counts for it (user plus
kernel, added up over all its threads; GetProcessTimes). shadertool.bat is run once first, with --info, to build it."""
import ctypes, os, re, subprocess, sys, tempfile, time
if os.name == 'nt': from ctypes import wintypes
else: import resource
from pathlib import Path

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent


def cpu_seconds(p, before):
    if os.name != 'nt': return children() - before
    handle = p._handle
    t = [wintypes.FILETIME() for _ in range(4)]   # creation, exit, kernel, user
    assert ctypes.windll.kernel32.GetProcessTimes(wintypes.HANDLE(handle), *map(ctypes.byref, t))
    ticks = lambda f: (f.dwHighDateTime << 32) | f.dwLowDateTime   # 100 ns each
    return (ticks(t[2]) + ticks(t[3])) / 1e7


def children():
    """Linux: the CPU time of every program started here that has ended. Windows: not needed."""
    if os.name == 'nt': return 0.0
    u = resource.getrusage(resource.RUSAGE_CHILDREN)
    return u.ru_utime + u.ru_stime


info = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--info'], capture_output=True, text=True).stdout
exe = next(p for p in (C / 'shadertool/build/Release/shadertool.exe', C / 'shadertool/build/shadertool.exe', C / 'shadertool/build/shadertool') if p.exists())
with tempfile.TemporaryDirectory() as w:
    print(f'shadertool, 1024 x 1024, 10 frames, headless (startup included), on {os.cpu_count()} logical processors:')
    print('wall is the time by the clock; cpu is user plus kernel time, added up over shadertool\'s threads')
    for run in (1, 2, 3):
        for s in ('none', 'coherent', 'checker', 'both'):
            before = children(); t0 = time.perf_counter()
            p = subprocess.Popen([str(exe), '--file', str(R / f'{s}.frag'), '--headless', '--size', '1024', '1024',
                                  '--frames', '10', '--out', str(Path(w) / f'{s}.png')],
                                 cwd=w, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            assert p.wait() == 0, s
            wall = time.perf_counter() - t0
            print(f'  {s:9s} run {run}: wall {wall:.2f} s, cpu {cpu_seconds(p, before):.2f} s')

    def dis(frag):
        spv = str(Path(w) / 'a.spv')
        subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', '-S', 'frag', str(R / frag), '-o', spv],
                       check=True, capture_output=True)
        return subprocess.run(['spirv-dis', spv], check=True, capture_output=True, text=True).stdout

    def count(d, op):
        return len(re.findall(rf'\b{op}\b', d))

    print('what each way of choosing compiles to (glslangValidator -V --target-env vulkan1.3, as shadertool runs it):')
    print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    for v in ('if', 'ternary', 'switch', 'mixstep'):
        d = dis(f'{v}.frag')
        print(f'  {v:8s} ' + ', '.join(f'{op} {count(d, op)}' for op in
                                       ('OpBranchConditional', 'OpSelectionMerge', 'OpSelect', 'OpSwitch')))
    print('a loop and no if (both.frag):')
    d = dis('both.frag')
    print('  ' + ', '.join(f'{op} {count(d, op)}' for op in ('OpLoopMerge', 'OpBranchConditional', 'OpSelectionMerge')))
for line in info.splitlines():
    if line.startswith(('device  ', 'subgroup size')):
        print(line)
