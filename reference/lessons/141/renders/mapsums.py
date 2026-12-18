"""Lesson 141, App B's map on the CPU (mapsums.cpp, built with cl and glm, then run); no GPU.
    python mapsums.py <your course folder> > mapsums.out      (in a shell where cl runs: a VS Developer prompt; glm from
    the course's frg/third_party)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the course's glm."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))

B = tempfile.mkdtemp(prefix='mapsums-')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/O2', '/I', os.path.join(sys.argv[1], 'frg', 'third_party'),
                    os.path.join(HERE, 'mapsums.cpp'), '/Fe:' + os.path.join(B, 'mapsums.exe'), '/Fo:' + B + '\\'],
                   capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'mapsums.exe')], capture_output=True, text=True)
sys.stdout.write(p.stdout)
sys.stderr.write(p.stderr)
shutil.rmtree(B, ignore_errors=True)
sys.exit(p.returncode)
