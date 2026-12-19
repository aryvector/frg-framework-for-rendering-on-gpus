"""Lesson 10's real output, measured on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK
1.4.357 (headers, loader, validation layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python3 make.py course > make.out      (in a shell where cl runs: a VS Developer prompt)
The programs behind Step 4's error chain, Step 6's FRG_TRY and Core::Call examples and Step 8's command line, built
with cl and TestEngine.bat's flags against the reference engine (reference/engine_reference); nolayer.cpp (plain
Vulkan) for Step 25's messenger without the layer; and counts.cpp, every number the page quotes about this machine (the
loader, the GPU, the structures' sizes). The log's time of day is cut from each line (it differs every run), and so is
the place it was logged from. Some log lines are longer than 86 characters: they are quoted whole on the page, so they
are kept whole here. The compiler's own line comes last, so that the line numbers the page quotes stay put.
It reads the maintainer's reference engine, so it does not ship (renders/.noship); make.out ships."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='make10-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib']
def run(cmd, cwd=W):
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace')
def built(r, what):
    if r.returncode:
        print(f'{what} did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)

shutil.copytree(C / 'frg' / 'include', W / 'include')
shutil.copytree(H / 'include', W / 'include', dirs_exist_ok=True)       # the reference's headers, its templates written in
shutil.copy(H / 'refimpl.cpp', W / 'refimpl.cpp')                       # beside its headers: one copy of each
INC = ['/I', str(W / 'include'), '/I', SDK + '\\Include']
built(run(['cl'] + FLAGS + INC + ['/I', str(C / 'frg' / 'third_party'), '/c', 'refimpl.cpp', '/Fo:refimpl.obj']), 'refimpl.cpp')
warnings = []
for p in ('Renderer', 'shadows', 'step6', 'call'):
    # compiled from renders/ by its bare name, so each source_location names the file alone. /I frg/src: Renderer.cpp
    # and step6.cpp are engine code, so they read the engine's macros (frg/src/Core/Macros.hpp)
    r = run(['cl'] + FLAGS + INC + ['/I', str(C / 'frg' / 'src'), '/c', f'{p}.cpp', f'/Fo:{W / p}.obj'], cwd=R)
    built(r, p + '.cpp')
    warnings += [l.strip() for l in r.stdout.splitlines() if re.search(r'warning C\d', l)]
    built(run(['cl', '/nologo', f'{p}.obj', 'refimpl.obj', f'/Fe:{p}.exe'] + LINK), p + '.exe')
if warnings: print('== warnings:'); print('\n'.join(warnings))

def untime(text):
    """A log line starts with its time of day (14 columns; continuation lines with 14 spaces) and ends with the place it
    was logged from; both are cut. So is the frame refimpl.cpp's Parse adds, "(refimpl.cpp:N)": the page trims places."""
    out, inlog = [], False
    for line in text.splitlines():
        if re.match(r'^\d\d:\d\d:\d\d\.\d\d\d  ', line): line, inlog = line[14:], True
        elif inlog and line.startswith(' ' * 14): line = line[14:]
        else: inlog = False
        line = re.sub(r'  +[A-Za-z0-9_]+\.cpp:\d+$', '', line)
        out.append(re.sub(r'  \(refimpl\.cpp:\d+\)$', '', line))
    return '\n'.join(out)
def exe(name, *args, cwd=W):   # Steps 4 and 6 run in renders/, as compiled: step6 counts the lines of step6.cpp
    r = run([str(W / f'{name}.exe'), *args], cwd=cwd); return r.returncode, r.stdout + r.stderr

code, text = exe('Renderer', cwd=R)
print(f'== Step 4: Renderer.cpp (exit {code})'); print(untime(text))
print('== Step 6: step6.cpp'); print(exe('step6', cwd=R)[1].rstrip())
print('== Step 6: call.cpp'); print(exe('call', cwd=R)[1].rstrip())
print('== Step 8: shadows.cpp')
for args in ('--help', '--frames 3 --own', '--outt x.png', '--frames 5000000000', '--frames 3x', '--mistake stages',
             '--outt -h', '--frames 0'):
    code, text = exe('shadows', *args.split())
    print(f'$ shadows {args}   (exit {code})'); print(untime(text.rstrip('\n')))
print('== Step 25: nolayer.cpp, the validation layer hidden from the loader')
built(run(['cl'] + FLAGS + INC + [str(R / 'nolayer.cpp'), '/Fe:nolayer.exe'] + LINK), 'nolayer.cpp')
print(exe('nolayer')[1].rstrip())
print('== Steps 9, 23, 24, 27 to 33, 36 to 38: counts.cpp, this machine\'s numbers')
built(run(['cl'] + FLAGS + INC + [str(R / 'counts.cpp'), '/Fe:counts.exe'] + LINK), 'counts.cpp')
print(exe('counts')[1].rstrip())
print('== built with: ' + run(['cl']).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
