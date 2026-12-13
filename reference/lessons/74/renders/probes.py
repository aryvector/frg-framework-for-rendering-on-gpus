"""Lesson 74's two compiler probes (no GPU): writes ne.out and order.out beside itself.
    python probes.py      (in a prompt where cl runs)
ne.cpp (Step 7): a definition without the noexcept its declaration has; cl must refuse it.
order.cpp (Step 9): DesiredMip's loop with its two questions in either order, compared on many inputs.
cl with TestEngine.bat's flags, in a temporary folder. Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build
Tools). Written 13 December 2026."""
import subprocess, sys, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
banner = subprocess.run(['cl'], capture_output=True, text=True, errors='replace').stderr.splitlines()[0] + '\n'


def cl(args, cwd):   # its messages, the folder of the source cut off
    r = subprocess.run(CL + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    text = ''.join(l.replace(str(HERE) + '\\', '') + '\n' for l in (r.stdout + r.stderr).splitlines()
                   if l.strip() not in ('ne.cpp', 'order.cpp'))
    return r.returncode, text


with tempfile.TemporaryDirectory() as w:
    code, text = cl(['/Zs', str(HERE / 'ne.cpp')], w)
    (HERE / 'ne.out').write_text(banner + text + f'exit {code}\n', encoding='utf-8', newline='\n')
    code, text = cl(['/O1', '/Fe:order.exe', str(HERE / 'order.cpp')], w)
    if code == 0:
        r = subprocess.run([str(Path(w) / 'order.exe')], capture_output=True, text=True)
        text += r.stdout + r.stderr
        code = r.returncode
    (HERE / 'order.out').write_text(banner + text + f'exit {code}\n', encoding='utf-8', newline='\n')
sys.stdout.write((HERE / 'ne.out').read_text() + (HERE / 'order.out').read_text())
