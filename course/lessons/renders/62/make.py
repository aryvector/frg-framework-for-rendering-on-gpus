"""Lesson 62's measurement, in plain Vulkan (measure62.cpp): the course's GPU's subgroups, which invocations each holds,
and a group's sum and running totals done a subgroup at a time, each checked against the CPU. Needs only Vulkan and
shaderc.
    python make.py > make.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's

B = tempfile.mkdtemp(prefix='make-')
exe = os.path.join(B, 'm62.exe')
r = subprocess.run(['cl'] + CL_FLAGS + ['/std:c++20', '/O2', '/I', SDK + '\\Include',
                                        os.path.join(HERE, 'measure62.cpp'), '/Fe:' + exe, '/Fo:' + B + '\\',
                                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    sys.stdout.write(r.stdout + r.stderr)   # cl's messages
    sys.exit(1)
r = subprocess.run([exe], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding='utf-8',
                   errors='replace')
out = ''.join(l + '\n' for l in r.stdout.splitlines() if 'Loader Message' not in l)   # the loader's notes dropped
sys.stdout.write(out)
shutil.rmtree(B, ignore_errors=True)
sys.exit(0 if out else 1)
