"""Lesson 130's Part 1 measurements, in plain Vulkan: one ray-query compute shader (part1/shader.comp, beside this
file, or the folder given) traced as written and changed one way at a time (measure130.cpp, each case in a child
process of its own: childprobe.hpp). The pictures shown on the page go to 130-*.png here.
    python make.py [FOLDER] > make.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
FOLDER = sys.argv[1] if len(sys.argv) > 1 else f'{HERE}/part1'
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
sys.stdout.reconfigure(line_buffering=True)

B = tempfile.mkdtemp(prefix='make-').replace('\\', '/')
r = subprocess.run(['cl'] + CL_FLAGS + ['/std:c++20', '/O2', '/I', SDK + '\\Include', f'{HERE}/measure130.cpp',
                    f'/Fe:{B}/m130.exe', f'/Fo:{B}/', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib',
                    'shaderc_shared.lib'], capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([f'{B}/m130.exe', FOLDER, B], capture_output=True, text=True, errors='replace')
sys.stdout.write(''.join(l + '\n' for l in p.stdout.splitlines() if 'Loader Message' not in l))
sys.stderr.write(''.join(l + '\n' for l in p.stderr.splitlines() if 'Loader Message' not in l))
# The pictures, twice as large, nearest, for the page.
from PIL import Image
for n in ('right', 'wrong', 'surface', 'flat'):
    im = Image.frombytes('RGBA', (128, 128), open(f'{B}/{n}.rgba', 'rb').read()).convert('RGB')
    im.resize((256, 256), Image.NEAREST).save(f'{HERE}/130-{n}.png')
shutil.rmtree(B, ignore_errors=True)
