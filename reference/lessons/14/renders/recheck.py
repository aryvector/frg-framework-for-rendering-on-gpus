"""Lesson 14, checked again straight after make.py, in the same session: what ran, what glslang and lavapipe made of
the two ifs of "Going deeper", how much the lights Step 4 leaves out can add, three more --bench runs of the
colleague's shader and of the answer (taken in turn), and the answer with the picture's size written in, drawn at 1024
by 1024. Windows 11, the Vulkan SDK 1.4.357 (vulkaninfo, glslangValidator, spirv-dis), Mesa's lavapipe.
Maintainers only: it reads ../shaders/step-10.frag, Step 10's answer, which is not in the learner's copy.
    python3 recheck.py COURSE > recheck.out      (after make.py, which builds shadertool)"""
import os, re, subprocess, sys, tempfile, winreg
from pathlib import Path
import numpy as np
from PIL import Image

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
EXE = str(C / 'shadertool' / 'build' / ('Release/shadertool.exe' if os.name == 'nt' else 'shadertool'))
ENV = {k: v for k, v in os.environ.items() if k != 'GALLIVM_DEBUG'}
W = Path(tempfile.mkdtemp())
NEAR4 = W / 'near4.frag'
NEAR4.write_text((R.parent / 'shaders' / 'step-10.frag').read_text())


def tool(*args, asm=False):
    if not asm:
        return subprocess.run([EXE, *args], cwd=W, capture_output=True, text=True, env=ENV).stdout
    si = subprocess.STARTUPINFO()                      # a hidden console window: Mesa prints the code only to a console
    si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow = 0
    out = W / 'asm.txt'
    with open(out, 'w') as f:
        subprocess.run([EXE, *args], cwd=W, stdout=f, stderr=subprocess.STDOUT, startupinfo=si,
                       creationflags=subprocess.CREATE_NEW_CONSOLE,
                       env={**ENV, 'GALLIVM_DEBUG': 'asm', 'MESA_SHADER_CACHE_DISABLE': 'true'})   # a cached shader is not compiled, so not printed
    return out.read_text()


print('what ran:')
key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DESCRIPTION\System\CentralProcessor\0')
print(f'  CPU: {winreg.QueryValueEx(key, "ProcessorNameString")[0].strip()}, {os.cpu_count()} logical processors')
vi = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True).stdout
for l in vi.splitlines():
    if re.search(r'Khronos Validation|apiVersion|deviceName|driverInfo', l):
        print('  ' + re.sub(r'\s+', ' ', l.strip()))
print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0].strip())
print('compiled SPIR-V (glslangValidator -V --target-env vulkan1.3, as shadertool runs it):')
for s in ('slow', 'skip_exp', 'skip_all'):
    spv = str(W / f'{s}.spv')
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', '-S', 'frag', str(R / f'{s}.frag'), '-o', spv],
                   check=True, capture_output=True)
    d = subprocess.run(['spirv-dis', spv], check=True, capture_output=True, text=True).stdout
    print(f'  {s:9s} ' + ', '.join(f'{op} {len(re.findall(rf"\b{op}\b", d))}'
                                   for op in ('OpLoopMerge', 'OpSelectionMerge', 'OpBranchConditional')))
print('machine code (instructions, jumps), counted as make.py counts it:')
for s in ('slow', 'skip_exp', 'skip_all', 'near4'):
    f = NEAR4 if s == 'near4' else R / f'{s}.frag'
    text = tool('--file', str(f), '--headless', '--size', '64', '64', '--out', str(W / 'x.png'), asm=True)
    a = text.index('fs_variant_whole:\n') + len('fs_variant_whole:\n')
    lines = text[a:text.index('setup_variant_0:', a)].splitlines()
    n = sum(bool(re.match(r'^\s*[0-9a-f]+:\t', l)) for l in lines)
    j = sum(bool(re.search(r'\tj[a-z]+\t', l)) for l in lines)
    print(f'  {s:9s} {n:4d} instructions, {j:2d} jumps')


def pic(f, w, h):
    tool('--file', str(f), '--headless', '--size', str(w), str(h), '--out', str(W / 'p.png'))
    return np.asarray(Image.open(W / 'p.png').convert('RGB')).astype(int)


print('pictures, 320 x 200:')
a, b = pic(R / 'skip_exp.frag', 320, 200), pic(R / 'skip_all.frag', 320, 200)
print(f'  skip_exp against skip_all: {int((np.abs(a - b).max(axis=2) > 0).sum())} of {a.shape[0] * a.shape[1]} pixels differ')
print('worked out, not rendered: the lights Step 4 leaves out (dot(d, d) at 0.008 or more), at every pixel centre of 320 x 200:')
U, V = np.meshgrid((np.arange(320) + 0.5) / 320, (np.arange(200) + 0.5) / 200)
total, one = np.zeros((200, 320, 3)), 0.0
for i in range(64):
    d2 = (U - (i % 8 + 0.5) / 8) ** 2 + (V - (i // 8 + 0.5) / 8) ** 2
    e = np.where(d2 >= 0.008, np.exp(-d2 * 800.0), 0.0)
    one = max(one, float(e.max()) * 255)
    total += e[..., None] * (0.5 + 0.5 * np.cos(6.2831853 * (i / 64 + np.array([0.0, 0.33, 0.67])))) * 255
print(f'  the most one such light adds, at full brightness: {one:.2f} of a level of 255')
print(f'  the most all of them add together, in one channel of one pixel: {total.max():.2f} of a level')


def bench(f):
    out = tool('--file', str(f), '--headless', '--size', '1024', '1024', '--frames', '20', '--bench', '--out', str(W / 'x.png'))
    return re.search(r'median ([0-9.]+) ms', out).group(1)


print('median ms per frame, 1024 x 1024, 20 frames (three runs, taken in turn: slow, near4, slow, near4, slow, near4):')
sl, ne = [], []
for _ in range(3):
    sl.append(bench(R / 'slow.frag'))
    ne.append(bench(NEAR4))
print(f'  {"slow":9s}' + ''.join(f'  {m}' for m in sl))
print(f'  {"near4":9s}' + ''.join(f'  {m}' for m in ne))
print('the answer with the size written in, gl_FragCoord.xy / vec2(320.0, 200.0), drawn at 1024 x 1024:')
src, x = NEAR4.read_text(), 'gl_FragCoord.xy / pc.u_resolution'
assert src.count(x) == 1
SIZE = W / 'size320.frag'
SIZE.write_text(src.replace(x, 'gl_FragCoord.xy / vec2(320.0, 200.0)'))
n, s = pic(NEAR4, 1024, 1024), pic(SIZE, 1024, 1024)
d = np.abs(n - s).max(axis=2)
print(f'  against the answer: {int((d > 0).sum())} of {d.size} pixels differ; {int((s.max(axis=2) == 0).sum())} of its pixels are black')
print(f'  median ms per frame, one run each: size written in {bench(SIZE)}, the answer {bench(NEAR4)}')
