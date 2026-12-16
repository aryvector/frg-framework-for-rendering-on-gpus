"""Lesson 92's measurements, in plain Vulkan with VK_EXT_mesh_shader (measure92.cpp, childprobe.hpp beside it): the
64 x 64 grid cut into meshlets in row order and in tiles of 7 x 7 quads, drawn by the classic pipeline and by a mesh
pipeline, the pictures compared byte for byte and the pipeline statistics read; the grid against a coarser one; cubes;
last, the device and the validation layer's version, as Vulkan names them.
In a shell where cl runs (a VS Developer prompt), with the Vulkan SDK installed:
    python make.py > make.out 2> words.out
words.out would hold the specification's words the layer quoted for each VUID it reported: the run here left it empty,
and it is not kept.
vuid07076.out is the same program with the mesh draws' statistics query asking for the clipping count, which
VUID 07076 of vkCmdDrawMeshTasksEXT forbids during a mesh draw (cmd):
    set CLIP07076=1
    python make.py > vuid07076.out
It keeps only the case titles, the layer's lines and the machine's (the counts are then read from the wrong slots),
then the words.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile

D = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
CLIP = bool(os.environ.get('CLIP07076'))
B = tempfile.mkdtemp(prefix='make92-')
exe = os.path.join(B, 'm92.exe')
r = subprocess.run(['cl', '/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',   # TestEngine.bat's
                    '/std:c++20', '/O2', '/I', SDK + '\\Include', os.path.join(D, 'measure92.cpp'), '/Fe:' + exe,
                    '/Fo:' + B + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
out = [l for l in p.stdout.splitlines() if 'Loader Message' not in l]
words = [l for l in p.stderr.splitlines() if 'Loader Message' not in l]
if CLIP:
    out = [l for l in out if re.match(r'^\d\. ', l) or 'the layer' in l
           or l.startswith(('    the device:', '    the validation layer:'))]
    out += ["the layer's words for each VUID it reported:"] + ['  ' + l for l in words]
else:
    sys.stderr.write(''.join(l + '\n' for l in words))
sys.stdout.write(''.join(l + '\n' for l in out))
shutil.rmtree(B, ignore_errors=True)
if p.returncode:   # measure92 returns 1 when a case's process did not end with exit 0 (no validation layer found, for one)
    sys.stderr.write(f'make.py: measure92 failed (exit {p.returncode}): a case measured nothing\n')
    sys.exit(p.returncode)
