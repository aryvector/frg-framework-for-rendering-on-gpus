"""Step 8's Deeper box: what cl says about switch.cpp, a switch over every Vulkan topology with no default, at
TestEngine.bat's /W3, at /W4, and with warning C4062 switched on (/w14062).
    python switch.py > switch.out      (in a prompt where cl runs: a Developer Command Prompt for VS; VULKAN_SDK set)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the Vulkan SDK 1.4.357's headers."""
import os, re, subprocess
from pathlib import Path
R = Path(__file__).resolve().parent
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/Zs',   # TestEngine.bat's; /Zs: check only
         '/I', os.environ['VULKAN_SDK'] + '\\Include']
for level in (['/W3'], ['/W4'], ['/W3', '/w14062']):
    r = subprocess.run(['cl'] + FLAGS + level + ['switch.cpp'], cwd=R, capture_output=True, text=True, errors='replace')
    said = [re.sub(r'^.*?switch\.cpp', 'switch.cpp', l) for l in r.stdout.splitlines() if re.search(r'(error|warning) C\d', l)]
    print(f'== cl {" ".join(level)}' + ('' if said else ': nothing'))
    for l in said: print('  ' + l)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
