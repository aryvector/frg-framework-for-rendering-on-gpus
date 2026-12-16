"""Lesson 91, Step 9: a cone of cutoff 1 that ConeCulled culls, because a dot of unit vectors rounds past 1 (cone_round.cpp).
    python cone_round.py <your course folder> [Meshlets.cpp] > cone_round.out      (in a shell where cl runs)
Builds cone_round.cpp with the Meshlets.cpp given, by default your own frg/src/MeshShading/Meshlets.cpp once you have
written Step 9, with cl and TestEngine.bat's flags (/std:c++20 /EHsc /W3, no optimisation: /Od), and runs it.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), x64; another compiler, target or option may round
these dots differently."""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
course = sys.argv[1]
meshlets = sys.argv[2] if len(sys.argv) > 2 else os.path.join(course, 'frg', 'src', 'MeshShading', 'Meshlets.cpp')
out = tempfile.mkdtemp(prefix='cone-')
flags = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
b = subprocess.run(['cl', *flags, '/I', os.path.join(course, 'frg', 'include'),
                    '/I', os.path.join(course, 'frg', 'src', 'MeshShading'), '/I', os.path.join(os.environ['VULKAN_SDK'], 'Include'),
                    os.path.join(HERE, 'cone_round.cpp'), meshlets,
                    '/Fe:' + os.path.join(out, 'cone_round.exe'), '/Fo:' + out + os.sep],
                   capture_output=True, text=True, errors='replace')
if b.returncode != 0:
    sys.stderr.write(b.stdout + b.stderr)
    sys.exit(1)
r = subprocess.run([os.path.join(out, 'cone_round.exe')], capture_output=True, text=True)
sys.stdout.write(r.stdout)
sys.exit(r.returncode)
