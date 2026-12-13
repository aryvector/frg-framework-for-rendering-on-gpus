"""Lesson 74's measurements: measure74.cpp, in plain Vulkan with the validation layer, and a model on the CPU.
    python make.py > make.out      (in a prompt where cl runs)
What the layer said for each error it reported goes to standard error (it reported none in the kept runs).
make.out, make.run2.out and make.run3.out are three runs, with no other build running on the machine.
cl with TestEngine.bat's flags, in a temporary folder; childprobe.hpp (beside this file) gives the machine's memory.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Written 13 December
2026."""
import os, subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
SDK = os.environ['VULKAN_SDK']
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/O1']


def drop_loader(text):
    return ''.join(l + '\n' for l in text.splitlines() if 'Loader Message' not in l)


with tempfile.TemporaryDirectory() as w:
    r = subprocess.run(CL + ['/Fe:m74.exe', '/I', SDK + '\\Include', str(HERE / 'measure74.cpp'), '/link',
                             '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=w, capture_output=True, text=True,
                       errors='replace')
    if r.returncode:
        sys.stderr.write(r.stdout + r.stderr); sys.exit(1)
    m = subprocess.run([str(Path(w) / 'm74.exe')], cwd=w, capture_output=True, text=True, errors='replace')
    sys.stdout.write(drop_loader(m.stdout))
    sys.stderr.write(drop_loader(m.stderr))
    sys.exit(m.returncode)
