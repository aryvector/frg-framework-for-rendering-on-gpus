"""Lesson 12, Step 2: does lavapipe turn an if into a jump? It compiles each fragment shader to x86 machine code, and
GALLIVM_DEBUG=asm prints it. fs_variant_whole is the fragment shader for blocks a triangle covers entirely. This counts its instructions and its jumps (every instruction
whose name starts with j), for none.frag (no choice: the jumps are lavapipe's own), the short if (if.frag) and the
same choice with no if (ternary.frag, mixstep.frag), and Step 3's long if (coherent.frag) against both.frag, which
has the same two loops and no if. Drawn 64 x 64.
Measured on Windows 11 with the Vulkan SDK 1.4.357 and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
Needs lavapipe (on another GPU nothing is printed and it stops). Run it from a prompt where shadertool.bat works;
it reads the .frag files beside it:
    python asm.py <your course folder> > asm.out"""
import os, re, subprocess, sys, tempfile
from collections import Counter
from pathlib import Path

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
ENV = {**os.environ, 'GALLIVM_DEBUG': 'asm', 'FRG_NO_RECORD': '1'}

with tempfile.TemporaryDirectory() as w:
    for s in ('none', 'if', 'ternary', 'mixstep', 'coherent', 'both'):
        # A console window of its own: run with no console and its output redirected, lavapipe prints no machine code.
        r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(R / f'{s}.frag'), '--headless',
                            '--size', '64', '64', '--out', str(Path(w) / 'out.png')], cwd=w, capture_output=True,
                           text=True, env=ENV, creationflags=subprocess.CREATE_NEW_CONSOLE)
        lines = r.stderr.splitlines()
        if 'fs_variant_whole:' not in lines:      # only lavapipe prints its machine code; a hardware GPU's driver does not
            sys.exit(f'{s}.frag: no machine code printed. This needs lavapipe (llvmpipe), the course\'s GPU; '
                     f'shadertool.bat exited {r.returncode}.')
        a = lines.index('fs_variant_whole:')
        body = [l.split('\t', 1)[1] for l in lines[a + 1:lines.index('setup_variant_0:', a)] if '\t' in l]
        jumps = sorted((k, v) for k, v in Counter(t.split()[0] for t in body).items() if re.fullmatch(r'j[a-z]+', k))
        print(f'{s + ".frag":14s} {len(body)} instructions; jumps: {sum(v for _, v in jumps)} ('
              + ', '.join(f'{k} {v}' for k, v in jumps) + ')')
