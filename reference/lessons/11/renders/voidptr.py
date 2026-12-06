"""Lesson 11, Step 14's nudge: what MSVC says to arithmetic on a void* (standard C++ has none).
    python voidptr.py > voidptr.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), with TestEngine.bat's flags."""
import subprocess, tempfile
from pathlib import Path
W = Path(tempfile.mkdtemp(prefix='voidptr11-'))
(W / 'voidptr.cpp').write_text('void* f(void* p) { return p + 64; }\n')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                    '/c', 'voidptr.cpp'], cwd=W, capture_output=True, text=True, errors='replace')
print('$ cl (TestEngine.bat\'s flags) /c voidptr.cpp, which holds: void* f(void* p) { return p + 64; }')
print(r.stdout.rstrip())
print(f'exit code {r.returncode}')
print('built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
for f in W.iterdir(): f.unlink()
W.rmdir()
