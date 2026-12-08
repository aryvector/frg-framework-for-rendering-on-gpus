"""Lesson 70, Step 15: builds resetrace.c with cl and runs it without and with the barrier after the reset, under the
validation layer with its synchronization checks.
    python resetrace.py > resetrace.out 2>&1      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's loader for the program built here
sys.stdout.reconfigure(line_buffering=True)

layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
for line in layer.splitlines():
    if 'VK_LAYER_KHRONOS_validation' in line: print('the layer found: ' + re.sub(' +', ' ', line))
out = tempfile.mkdtemp(prefix='resetrace-')
exe = os.path.join(out, 'resetrace.exe')
build = subprocess.run(['cl', '/nologo', '/std:c11', '/W3', '/D_CRT_SECURE_NO_WARNINGS', '/I', SDK + '\\Include',
                        os.path.join(HERE, 'resetrace.c'), '/Fe:' + exe, '/Fo:' + out + '\\', '/link',
                        '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], capture_output=True, text=True, errors='replace')
if build.returncode != 0:
    sys.stdout.write(build.stdout + build.stderr)
    sys.exit(1)
for args in ([], ['barrier']):
    print('> ' + ' '.join(['resetrace.exe'] + args))
    r = subprocess.run([exe] + args, capture_output=True, text=True, errors='replace')
    sys.stdout.write(r.stdout + r.stderr)
shutil.rmtree(out, ignore_errors=True)
