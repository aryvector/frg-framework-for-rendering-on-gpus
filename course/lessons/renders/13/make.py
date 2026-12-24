"""Lesson 13's measurements, on the course's software GPU: lavapipe compiles each fragment shader to x86 machine code,
and GALLIVM_DEBUG=asm prints it, on every run of the shader. "fs_variant_whole" is
the fragment shader for blocks a triangle covers entirely; count.py reads it. ctl32nopair is ctl32 with 0.3 for 0.25,
so that no factor 5.0 - 0.3 * k is minus another (ctl32 has 2.0 and -2.0).
Measured on Windows 11 with the Vulkan SDK 1.4.357 and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
Run it from a prompt where shadertool.bat works; it reads the .frag files beside it:
    python make.py <your course folder> > make.out
array.frag and accumulate.frag hold Step 9's answer, so they are not in your copy: those two are skipped there.
Everything is run twice, and the second run's counts are compared with the first's. Each shader runs with a console
window of its own, hidden; the last line shows why: live4 run once more with a console that has no window, and once
with a hidden window, and the lines lavapipe printed to stderr each time."""
import datetime, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
ENV = {**os.environ, 'GALLIVM_DEBUG': 'asm', 'MESA_SHADER_CACHE_DISABLE': 'true', 'FRG_NO_RECORD': '1'}


def stderr_lines(frag, w, window):
    # window: a console window of its own, hidden; else a console with no window (CREATE_NO_WINDOW)
    hidden = subprocess.STARTUPINFO()
    hidden.dwFlags |= subprocess.STARTF_USESHOWWINDOW   # wShowWindow stays 0, SW_HIDE
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(frag), '--headless', '--size', '64', '64',
                        '--out', str(Path(w) / 'out.png')], cwd=w, capture_output=True, text=True, env=ENV,
                       creationflags=subprocess.CREATE_NEW_CONSOLE if window else subprocess.CREATE_NO_WINDOW,
                       startupinfo=hidden)
    return r.stderr.splitlines()


def machine_code(frag, w):
    lines = stderr_lines(frag, w, True)
    a = lines.index('fs_variant_whole:')
    b = lines.index('setup_variant_0:', a)
    return '\n'.join(lines[a + 1:b]) + '\n'


def counts(w):
    out, code = [], {}
    for s in ('live4', 'ctl32', 'ctl32nopair', 'live32', 'array', 'accumulate'):
        if not (R / f'{s}.frag').exists():
            out.append(f'  {s}.frag: not in this folder, skipped\n')
            continue
        code[s] = machine_code(R / f'{s}.frag', w)
        (Path(w) / f'{s}.s').write_text(code[s])
        out.append(subprocess.run([sys.executable, str(R / 'count.py'), s, str(Path(w) / f'{s}.s')],
                                  capture_output=True, text=True, check=True).stdout)
    if 'array' in code and 'accumulate' in code:
        bare = lambda s: [re.sub(r'\$[0-9]{9,}', '$ADDR', l.split('\t', 1)[1]) for l in code[s].splitlines() if '\t' in l]
        out.append('  array and accumulate, compared without addresses (which differ from run to run):\n'
                   + ('    the same machine code\n' if bare('array') == bare('accumulate') else '    different machine code\n'))
    return ''.join(out)


print('run on', datetime.date.today().strftime('%d %B %Y').lstrip('0'))
caption = subprocess.run(['powershell', '-NoProfile', '-Command', '(Get-CimInstance Win32_OperatingSystem).Caption'],
                         capture_output=True, text=True).stdout.strip()
version = subprocess.run(['cmd', '/c', 'ver'], capture_output=True, text=True).stdout.strip()
print(f'the system: {caption}, {version}')
info = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--info'], capture_output=True, text=True).stdout
print('the device (shadertool.bat --info, its first four lines):')
for line in info.splitlines()[:4]:
    print('  ' + line)
summary = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True).stdout if shutil.which('vulkaninfo') else ''
print('the driver (vulkaninfo --summary):' + ('' if summary else ' vulkaninfo is not on PATH'))
for line in summary.splitlines():
    if line.strip().startswith(('driverName', 'driverInfo')):
        print('  ' + line.strip())
with tempfile.TemporaryDirectory() as w:
    first = counts(w)
    print(first, end='')
    print('a second run: ' + ('the same counts' if counts(w) == first else 'different counts'))
    print('live4 again, with a console that has no window: '
          f'{len(stderr_lines(R / "live4.frag", w, False))} lines on stderr, with a hidden window: '
          f'{len(stderr_lines(R / "live4.frag", w, True))}')
