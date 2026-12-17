"""Lesson 114's Step 9 By hand says whether cl warns when a uint32_t is stored in the instance record's bitfields; this
compiles warnings.cpp to an object file to show it, with cl at TestEngine.bat's warning level, /W3, then at /W4. (Named clwarnings.py, not warnings.py: a script of that
name beside another would be imported in place of Python's own warnings module.)
    python clwarnings.py > clwarnings.out      (in a shell where cl runs: a VS Developer prompt; the Vulkan SDK installed)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the Vulkan SDK 1.4.357's headers."""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
INC = os.path.join(os.environ['VULKAN_SDK'], 'Include')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's, less /W3
B = tempfile.mkdtemp(prefix='warn114-')
for level in ('/W3', '/W4'):
    shown = ['cl', *FLAGS, level, '/I', '%VULKAN_SDK%\\Include', '/c', 'warnings.cpp', '/Fo<a temporary folder>\\']
    print('$ ' + ' '.join(shown))
    r = subprocess.run(['cl', *FLAGS, level, '/I', INC, '/c', 'warnings.cpp', '/Fo' + B + '\\'], cwd=HERE,
                       capture_output=True, text=True, errors='replace')
    lines = [l for l in (r.stdout + r.stderr).splitlines() if l.strip() and l.strip() != 'warnings.cpp']
    print('\n'.join(lines) if lines else '(cl printed nothing)')
    print(f'exit code {r.returncode}\n')
for f in os.listdir(B): os.remove(os.path.join(B, f))
os.rmdir(B)
