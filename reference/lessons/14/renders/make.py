"""Lesson 14's measurements on the course's software GPU, Mesa's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits), Vulkan
1.4.318), on Windows 11 with the Vulkan SDK 1.4.357. Maintainers only: it reads near4.frag, Step 10's answer, which is
not in the learner's copy.
  - shadertool --bench: each frame timed from submit to finished, 1024 x 1024, 20 frames, frame 1 left out (it can
    include compiling the shader); the median of the other 19. Three runs of each shader, one after another.
  - the machine code lavapipe made (GALLIVM_DEBUG=asm; the fs_variant_whole function), counted as
    in Lesson 13: instructions and jumps. Mesa prints it only when the program has a console window, so each of these
    runs gets a hidden one.
  - the pictures at 320 x 200 against slow.frag's.
    python3 make.py COURSE > make.out      (COURSE: the course folder; shadertool.bat is run once with --info, to build it)"""
import os, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--info'], capture_output=True, text=True, check=True)
EXE = str(C / 'shadertool' / 'build' / ('Release/shadertool.exe' if os.name == 'nt' else 'shadertool'))
ENV = {k: v for k, v in os.environ.items() if k != 'GALLIVM_DEBUG'}
W = Path(tempfile.mkdtemp())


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


def bench(frag):
    return tool('--file', str(R / frag), '--headless', '--size', '1024', '1024', '--frames', '20', '--bench', '--out',
                str(W / 'x.png'))


print('the bench output of slow.frag and near4.frag, as shadertool prints it:')
for s in ('slow', 'near4'):
    print('\n'.join(l for l in bench(f'{s}.frag').splitlines() if 'frame' in l))
print('median ms per frame, 1024 x 1024 (three runs):')
for s in ('slow', 'half', 'nocos', 'noexp', 'dots', 'skip_all', 'near4', 'mul'):
    ms = [re.search(r'median ([0-9.]+) ms', bench(f'{s}.frag')).group(1) for _ in range(3)]
    print(f'  {s:9s}' + ''.join(f'  {m}' for m in ms))


def fs(frag):
    """The fs_variant_whole function's lines, from its label to setup_variant_0's."""
    text = tool('--file', str(R / frag), '--headless', '--size', '64', '64', '--out', str(W / 'x.png'), asm=True)
    a = text.index('fs_variant_whole:\n') + len('fs_variant_whole:\n')
    return text[a:text.index('setup_variant_0:', a)].splitlines()


print('machine code (instructions, jumps):')
code = {}
for s in ('slow', 'skip_exp', 'skip_all', 'near4', 'mul'):
    code[s] = fs(f'{s}.frag')
    n = sum(bool(re.match(r'^\s*[0-9a-f]+:\t', l)) for l in code[s])
    j = sum(bool(re.search(r'\tj[a-z]+\t', l)) for l in code[s])
    print(f'  {s:9s} {n:4d} instructions, {j:2d} jumps')
norm = lambda lines: [re.sub(r'\$[0-9]{9,}', '$ADDR', l.split('\t', 1)[-1]) for l in lines]   # no offsets, no addresses
print('  slow and mul: ' + ('the same' if norm(code['slow']) == norm(code['mul']) else 'different') + ' machine code')
for s in ('div3', 'div8'):
    t = '\n'.join(fs(f'{s}.frag'))
    print(f'  {s:9s} vdivps {t.count("vdivps")}, vmulps {t.count("vmulps")}')
print('pictures, 320 x 200, against slow.frag:')
pic = lambda frag: (tool('--file', str(R / frag), '--headless', '--size', '320', '200', '--out', str(W / 'p.png')),
                    np.asarray(Image.open(W / 'p.png').convert('RGB')).astype(int))[1]
a = pic('slow.frag')
for s in ('skip_exp', 'skip_all', 'near4', 'mul'):
    d = np.abs(a - pic(f'{s}.frag'))
    print(f'  {s:9s} largest difference {d.max()} of 255, in {int((d.max(axis=2) > 0).sum())} of {a.shape[0] * a.shape[1]} pixels')
