"""Lesson 129's measurements on the CPU: builds cpu129.cpp with your ShadowRays.cpp (Steps 8 to 10) and runs it.
    python cpu.py <your course folder> > cpu.out      (in a shell where cl runs: a VS Developer prompt)
cpu.out was printed with the course's answer to Steps 8 to 10; yours should print the same.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), with TestEngine.bat's flags and /O2."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FRG = os.path.join(sys.argv[1], 'frg')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/O2']
B = tempfile.mkdtemp(prefix='cpu129-')
r = subprocess.run(['cl', *FLAGS, '/I', os.path.join(FRG, 'include'), '/I', os.path.join(os.environ['VULKAN_SDK'], 'Include'), os.path.join(HERE, 'cpu129.cpp'),
                    os.path.join(FRG, 'src', 'RayTracing', 'ShadowRays.cpp'), '/Fe:' + os.path.join(B, 'cpu129.exe'),
                    '/Fo:' + B + os.sep], capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'cpu129.exe')], capture_output=True)
sys.stdout.buffer.write(p.stdout.replace(b'\r\n', b'\n'))   # \n line ends, as the other outputs
code = p.returncode
shutil.rmtree(B, ignore_errors=True)
sys.exit(code)
