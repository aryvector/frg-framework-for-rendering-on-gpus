"""Lesson 90: four things the compiler says of App A's shaders (the Vulkan SDK's glslangValidator, compiling for
Vulkan 1.3).
    python glsl.py > glsl.out 2>&1
Run on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator 16.4.0). It reads the answer's shaders (the maintainer's
files), not in your copy, so it does not ship (renders/.noship). Ported by hand from glsl.sh (15 December 2026)."""
import os, re, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
GLSLANG = Path(os.environ['VULKAN_SDK']) / 'Bin' / 'glslangValidator.exe'
sys.stdout.reconfigure(line_buffering=True)


def compile_(name):
    """glslang's words, indented, without the file-name line; then the SPIR-V's size if it made one."""
    r = subprocess.run([str(GLSLANG), '-V', '--target-env', 'vulkan1.3', name, '-o', name + '.spv'],
                       capture_output=True, text=True)
    for l in (r.stdout + r.stderr).splitlines():
        if l.strip() and l.strip() != name: print('    ' + l)
    if os.path.exists(name + '.spv'): print(f'    compiled, {os.path.getsize(name + ".spv")} bytes of SPIR-V')


def write(name, text):
    Path(name).write_text(text, encoding='utf-8', newline='\n')


with tempfile.TemporaryDirectory() as t:
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / 'a'), t + '/a'],
                   capture_output=True)
    S = Path(t) / 'a' / 'Source' / 'Shaders'
    os.chdir(t)
    src = {k: (S / f'bunny.{k}').read_text(encoding='utf-8') for k in ('task', 'mesh', 'frag')}
    drop = lambda text, word: ''.join(l for l in text.splitlines(True) if word not in l)
    print('1. bunny.frag without its #extension GL_EXT_mesh_shader line:')
    write('noext.frag', drop(src['frag'], 'GL_EXT_mesh_shader')); compile_('noext.frag')
    print('2. bunny.mesh declaring max_vertices = 25, max_primitives = 32, and writing the map\'s cell at vertices 25 to 28:')
    small = src['mesh'].replace('max_vertices = 29, max_primitives = 34', 'max_vertices = 25, max_primitives = 32')
    assert small != src['mesh']
    write('small.mesh', small); compile_('small.mesh')
    print('3. the three shaders as they are, #version 460, then with #version 450:')
    for k in ('task', 'mesh', 'frag'):
        write(f'v460.{k}', src[k]); write(f'v450.{k}', re.sub(r'(?m)^#version 460$', '#version 450', src[k]))
        for v in ('v460', 'v450'):
            print(f'  bunny.{k}, {Path(f"{v}.{k}").read_text(encoding="utf-8").splitlines()[0]}:')
            compile_(f'{v}.{k}')
    print('4. bunny.task without its EmitMeshTasksEXT line:')
    write('nolaunch.task', drop(src['task'], 'EmitMeshTasksEXT')); compile_('nolaunch.task')
    print(subprocess.run([str(GLSLANG), '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    os.chdir(HERE)
