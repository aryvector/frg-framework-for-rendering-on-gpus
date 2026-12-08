"""Lesson 67's measurements, in plain Vulkan (measure67.cpp, with childprobe.hpp beside it): a render pass of two
subpasses, the second reading the first's colour as an input attachment, with its dependencies, without them, and with
each likely mistake, under the validation layer's synchronization checks; then vulkaninfo's word on the device
extension the At work box names. Needs only Vulkan and shaderc.
    python make.py > make.out 2> words.out      (in a shell where cl runs: a VS Developer prompt)
make.out is what the page shows; words.out holds the layer's message for each error (for a VUID, once, the
specification's words it quotes).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
CL_FLAGS = ['/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's

def keep(text):
    return ''.join(l + '\n' for l in text.splitlines() if 'Loader Message' not in l)   # the loader's notes dropped

B = tempfile.mkdtemp(prefix='make-')
exe = os.path.join(B, 'm67.exe')
r = subprocess.run(['cl'] + CL_FLAGS + ['/std:c++20', '/O1', '/I', SDK + '\\Include',
                                        os.path.join(HERE, 'measure67.cpp'), '/Fe:' + exe, '/Fo:' + B + '\\',
                                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    sys.stderr.write(r.stdout + r.stderr)   # cl's messages
    sys.exit(1)
r = subprocess.run([exe], capture_output=True, text=True, encoding='utf-8', errors='replace')
out = keep(r.stdout)
sys.stdout.write(out)
sys.stderr.write(keep(r.stderr))

# The At work box: the device extension that lets dynamic rendering read the pixel's own value, as vulkaninfo lists it.
print("19. vulkaninfo: the GPU, and its device extension for dynamic rendering's local read:")
info = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
seen = []
for line in info.splitlines():
    if re.match(r'^\s*deviceName', line) or 'VK_KHR_dynamic_rendering_local_read' in line:
        line = '    ' + re.sub(r'\s+', ' ', line).strip()
        if line not in seen:
            seen.append(line)
            print(line)
shutil.rmtree(B, ignore_errors=True)
sys.exit(0 if out and r.returncode == 0 else 1)
