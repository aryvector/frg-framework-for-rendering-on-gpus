"""App A's boats and their verdicts, worked out apart from the app (no GPU): cover112.cpp, built with the course's
headers (frg/include, frg/third_party), run once.
    python cover112.py <your course folder> > cover112.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools). Ported by hand from the script of the same name."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
C = os.path.abspath(sys.argv[1])   # the course folder
B = tempfile.mkdtemp(prefix='cover-')
flags = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/O2']   # TestEngine.bat's, and /O2
r = subprocess.run(['cl'] + flags + ['/I', os.path.join(C, 'frg', 'include'), '/external:I',
                    os.path.join(C, 'frg', 'third_party'), '/external:W0', os.path.join(HERE, 'cover112.cpp'),
                    '/Fe:' + os.path.join(B, 'cover112.exe'), '/Fo:' + B + os.sep],
                   cwd=B, capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'cover112.exe')], capture_output=True, text=True)
sys.stdout.write(p.stdout)
shutil.rmtree(B, ignore_errors=True)
sys.exit(p.returncode)
