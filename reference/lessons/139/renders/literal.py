"""Lesson 139, Step 8: what cl makes of 2891336453 written without its u, in an `auto` state (literal.cpp, beside it).
    python literal.py > literal.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), with TestEngine.bat's flags. The compiler's
messages for literal.cpp come first, then what the program printed."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
B = tempfile.mkdtemp(prefix='literal-')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
shutil.copy(os.path.join(HERE, 'literal.cpp'), B)
r = subprocess.run(['cl', *FLAGS, 'literal.cpp', '/Fe:literal.exe'], cwd=B, capture_output=True, text=True, errors='replace')
said = [l for l in r.stdout.splitlines() if l.strip() and l.strip() != 'literal.cpp']
print(('cl' if sys.platform == 'win32' else 'the compiler') + ' says:' + (' nothing' if not said else ''))
for l in said: print('    ' + l)
if r.returncode:
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'literal.exe')], capture_output=True, text=True)
sys.stdout.write(p.stdout)
shutil.rmtree(B, ignore_errors=True)
sys.exit(p.returncode)
