"""Lesson 37, Step 7: the small app in renders/app/Source (three files, laid out as the course's Apps/NNx), built against
the reference framework (refimpl.cpp, whose Framework code is this lesson's answer) and run the ways the page shows.
    python app.py <your course folder> > app.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (loader, validation layer
1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`. The app is built as RunApps.bat builds an app: cl with
its flags, FRG_APP_FOLDER set to the app's folder, and no GLFW (RunApps.bat's default). Each run is made from the app's
folder; the output shows the command, what the app printed, and its exit code. The app's folder is a scratch folder,
written <app folder> in the output, so that the output does not depend on where it ran. Then the same app built once
more against a framework without the check that refuses --width 0 (Step 17's By hand), run with --width 0. Last, the
validation layer the loader finds, and the compiler's own line.
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); app.out ships."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]); R = Path(__file__).resolve().parent; H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='app37-'))
APP = W / 'Apps' / 'Clear'
inc = W / 'include'
shutil.copytree(C / 'frg' / 'include', inc)
shutil.copytree(H / 'include', inc, dirs_exist_ok=True)                    # the reference's headers over the course's
shutil.copytree(C / 'frg' / 'src', W / 'src')   # refimpl.cpp includes ../src/Core/Macros.hpp, found from include/
shutil.copytree(R / 'app' / 'Source', APP / 'Source')
(APP / 'Build').mkdir()
folder = APP.as_posix()
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/DFRG_HAS_SHADERC=1',
         '/external:I', str(C / 'frg' / 'third_party'), '/external:W0']   # RunApps.bat's (the framework's /bigobj too)


def build(refimpl, exe):
    out = exe.parent / exe.stem
    out.mkdir(exist_ok=True)
    r = subprocess.run(['cl'] + FLAGS + ['/I', str(inc), '/I', str(C / 'frg' / 'third_party'), '/I', SDK + '\\Include',
                        f'/DFRG_APP_FOLDER="{folder}"', str(APP / 'Source' / 'main.cpp'), str(APP / 'Source' / 'Clear.cpp'),
                        str(refimpl), '/Fe:' + str(exe), '/Fo:' + str(out) + '\\',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                       cwd=APP / 'Build', capture_output=True, text=True, errors='replace')
    if r.returncode:
        print('the app did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:3000]); sys.exit(1)


build(H / 'refimpl.cpp', APP / 'Build' / 'app.exe')
ENV = bat_env() | {'PATH': SDK + '\\Bin;' + bat_env()['PATH']}   # as from a Windows prompt, with the SDK's DLLs


def show(text):
    for form in (folder, str(APP), folder.replace('/', '\\\\')):
        text = text.replace(form, '<app folder>')
    print(text.rstrip('\n'), flush=True)


def app(*args, exe='app.exe'):
    print(f'\n> Build\\{exe} {" ".join(args)}' if sys.platform == 'win32' else f'\n> Build/{exe[:-4]} {" ".join(args)}')
    p = subprocess.run([f'Build\\{exe}', *args], executable=str(APP / 'Build' / exe), cwd=APP, env=ENV,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
    show(p.stdout)
    print(f'(exit code {p.returncode})')


LINUX = {'dir /b Output': 'ls Output', 'type Output\\Clear.run.txt': 'cat Output/Clear.run.txt',
         'findstr Finished Output\\Clear.log': 'grep Finished Output/Clear.log', 'rmdir /s /q Output': 'rm -r Output'}


def shell(command):
    windows = sys.platform == 'win32'
    if not windows: command = LINUX[command]
    print(f'\n> {command}')
    show(subprocess.run(['cmd', '/c', command] if windows else ['bash', '-c', command], cwd=APP, env=ENV, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                        text=True, errors='replace').stdout)


app('--frames', '3')
shell('dir /b Output')
shell('type Output\\Clear.run.txt')
app('--frames', '1', '--colour', 'green')
shell('findstr Finished Output\\Clear.log')
app('--help')
app('--colour', 'purple')
app('--width', '0')
app('--fail_at', '2')
shell('type Output\\Clear.run.txt')
shell('rmdir /s /q Output')                     # so that the listing below shows only what the next run left
app('--wrong_layout')
shell('dir /b Output')
app('--headless_surface', '--frames', '3')
app('--window')
app('--list_gpus')
app('--gpu', 'nvidia')

# The same app against a framework without the width check: what --width 0 meets then (Step 17's By hand).
CHECK = ('    if (o.width == 0u || o.height == 0u)\n    {\n        LogError() << kCategory << "--width and --height must be at '
         'least 1" << End();\n        return 2;\n    }\n')
text = (H / 'refimpl.cpp').read_text()
assert text.count(CHECK) == 1
(W / 'nocheck.cpp').write_text(text.replace(CHECK, ''))
build(W / 'nocheck.cpp', APP / 'Build' / 'nocheck.exe')
print('\n== the same app, its framework without the check that refuses --width 0')
app('--width', '0', exe='nocheck.exe')

print('\n== the validation layer the loader finds in this environment (vulkaninfo --summary)')
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
print('  ' + next((l.strip() for l in info.splitlines() if l.startswith('VK_LAYER_KHRONOS_validation')), 'none'))
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
