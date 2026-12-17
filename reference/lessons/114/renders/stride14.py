"""Lesson 114's stride measurement: ValidateTriangles, as the lesson's answer writes it (lessons/114/answer, the same code
as refimpl.cpp's), on a stride of 8, 12, 14 and 16 for VK_FORMAT_R32G32B32_SFLOAT.
    python stride14.py <your course folder> > stride14.out      (in a shell where cl runs: a VS Developer prompt)
Needs the lesson's answer (MAINTAINERS: not in your copy); stride14.out is its run.
The page quotes it (Steps 6 and 8): a stride of 14 breaks VUID-...-vertexStride-03735 and is not reported.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), TestEngine.bat's flags."""
import datetime, os, subprocess, sys, tempfile

C = sys.argv[1]
D = os.path.dirname(os.path.abspath(__file__))
A = os.path.join(D, '..', 'answer')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
B = tempfile.mkdtemp(prefix='s14-')
print(f'# Measured {datetime.date.today():%d %b %Y}'.replace(' 0', ' ', 1) +
      ': ValidateTriangles (lessons/114/answer/src/RayTracing/AccelerationInputs.cpp) on stride 8, 12, 14, 16')
print("# cl /std:c++20 stride14.cpp AccelerationInputs.cpp, the answer's header first on the include path, then the program")
r = subprocess.run(['cl', *FLAGS, '/I', os.path.join(A, 'include'), '/I', os.path.join(C, 'frg', 'include'), '/I', os.path.join(C, 'frg', 'src', 'RayTracing'),
                    '/I', os.path.join(os.environ['VULKAN_SDK'], 'Include'),
                    os.path.join(D, 'stride14.cpp'), os.path.join(A, 'src', 'RayTracing', 'AccelerationInputs.cpp'),
                    '/Fe' + os.path.join(B, 's14.exe'), '/Fo' + B + '\\'], capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr); sys.exit(1)
sys.stdout.flush()
r = subprocess.run([os.path.join(B, 's14.exe')], capture_output=True, text=True)
sys.stdout.write(r.stdout)
for f in os.listdir(B): os.remove(os.path.join(B, f))
os.rmdir(B)
sys.exit(r.returncode)
