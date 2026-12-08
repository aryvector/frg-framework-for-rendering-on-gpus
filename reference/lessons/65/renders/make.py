"""Lesson 65's measurements. Lines 1 to 19 of make.out: measure65.cpp, in plain Vulkan, two images bound to one block
of memory. The rest: graph65.cpp, one frame's graph through the lesson's answer, RenderGraph.cpp (not in your copy).
    python make.py <your course folder> > make.out 2> words.out      (in a prompt where cl runs)
words.out holds what the layer said for each message it reported, once each.
cl with TestEngine.bat's flags, in a temporary folder. Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build
Tools), the Vulkan SDK 1.4.357 (its loader and validation layer 1.4.357) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Written 8 December 2026."""
import os, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); HERE = Path(__file__).resolve().parent
SDK = os.environ['VULKAN_SDK']
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/O1']


def build(args, exe, w):
    r = subprocess.run(CL + ['/Fe:' + exe] + args, cwd=w, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr); sys.exit(1)


def drop_loader(text):
    return ''.join(l + '\n' for l in text.splitlines() if 'Loader Message' not in l)


with tempfile.TemporaryDirectory() as w:
    build(['/I', SDK + '\\Include', str(HERE / 'measure65.cpp'), '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'],
          'm65.exe', w)
    build(['/I', str(C / 'frg' / 'include'), '/I', str(C / 'frg' / 'src' / 'FrameGraph'),   # its Pch.hpp
           '/I', SDK + '\\Include', str(HERE / 'graph65.cpp'),
           str(HERE.parent / 'answer' / 'src' / 'FrameGraph' / 'RenderGraph.cpp')], 'g65.exe', w)
    m = subprocess.run([str(Path(w) / 'm65.exe')], cwd=w, capture_output=True, text=True, errors='replace')
    sys.stdout.write(drop_loader(m.stdout)); sys.stdout.flush()
    g = subprocess.run([str(Path(w) / 'g65.exe')], cwd=w, capture_output=True, text=True, errors='replace', check=True)
    sys.stdout.write(g.stdout)
    sys.stderr.write(drop_loader(m.stderr))
    if m.returncode:
        sys.exit(m.returncode)
