"""Lesson 90, App B: the learner's capture of App B WITHOUT the x-axis cap, on an AMD Radeon RX 9070 XT under Windows
(run of 24 November 2026, "AMD proprietary driver, 26.10.1 (LLPC)"), checked against App B's spec with the course's
shadertool --check-image. No GPU runs here: it reads the picture amd-90b-24nov.png, which stays in the maintainers'
folder beside this script (not in your copy), so it does not ship (renders/.noship).
    python amd90.py <your course folder> > amd90.out 2>&1
Run on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357. Ported by hand from amd90.sh (15 December 2026)."""
import os, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: wintools
from wintools import bat_env

HERE = Path(__file__).resolve().parent
COURSE = Path(sys.argv[1]).resolve()
sys.stdout.reconfigure(line_buffering=True)
r = subprocess.run(['cmd', '/c', str(COURSE / 'shadertool.bat'), '--check-image', str(HERE / 'amd-90b-24nov.png'),
                    '--spec', str(COURSE / 'Apps' / '90b' / 'expected.spec')], cwd=tempfile.mkdtemp(),
                   capture_output=True, text=True, encoding='utf-8', errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}))
sys.stdout.write(r.stdout + r.stderr)
print(f'exit: {r.returncode}')
