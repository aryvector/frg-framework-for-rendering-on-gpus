"""Lesson 18's measurements: the GPU's features and limits for viewports and layers; the SPIR-V capability each use of
gl_ViewportIndex and gl_Layer needs (and glslang's error, with the extensions it names, when a vertex shader writes
gl_ViewportIndex without the #extension line); three wrong discs against the lesson's checks; a shader that chooses
its colour by gl_FragCoord.x, and one with the viewport's size written in. Writes nothing outside a temporary folder.
The five wrong shaders (naive, ellipse, square, fragcoord, fixedsize .frag) hold the answer's lines, so they are
not in your copy: there they are skipped, and the rest runs. make.out, beside it, is the maintainer's run of all of it.
Measured on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and Mesa's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
Run it in a prompt where cl runs (a Developer Command Prompt for VS) and shadertool.bat works; it reads the files
beside it, and its output is to be compared with make.out, not written over it:
    python make.py <your course folder> > mine.out"""
import os, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's language and warning flags

with tempfile.TemporaryDirectory() as w:
    W = Path(w)
    r = subprocess.run(['cl', *FLAGS, '/I', SDK + '\\Include', str(R / 'features.cpp'), '/Fe:features.exe', '/link',
                        '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True)
    if r.returncode:
        sys.exit('features.cpp did not build:\n' + r.stdout)
    print(subprocess.run([str(W / 'features.exe')], capture_output=True, text=True).stdout, end='')
    # Compiled for Vulkan 1.3, as shadertool compiles.
    for f in ['fragment_reads_viewport.frag', 'fragment_reads_layer.frag', 'vertex_writes_both.vert',
              'vertex_writes_layer.vert', 'geometry_writes_viewport.geom', 'tessellation_writes_viewport.tese',
              'tessellation_writes_layer.tese']:
        subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R / f), '-o', str(W / 's.spv')],
                       capture_output=True, check=True)
        dis = subprocess.run(['spirv-dis', str(W / 's.spv')], capture_output=True, text=True, check=True).stdout
        caps = [l.split()[1] for l in dis.splitlines() if l.strip().startswith('OpCapability ')]
        print(f'{f}: capabilities {" ".join(caps)} ')
    print('vertex_writes_viewport_no_extension.vert:')
    out = subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', 'vertex_writes_viewport_no_extension.vert',
                          '-o', str(W / 's.spv')], cwd=R, capture_output=True, text=True).stdout.splitlines()
    err = next(i for i, l in enumerate(out) if 'ERROR' in l)
    for l in out[err:err + 3]:                                     # glslang's lines, wrapped at 80 columns
        while len(l) > 80:                                         # cut after the last space within 80, as fold -s
            cut = l.rfind(' ', 0, 80) + 1 or 80
            print('    ' + l[:cut])
            l = l[cut:]
        print('    ' + l)
    for f in ['naive.frag', 'ellipse.frag', 'square.frag', 'fragcoord.frag', 'fixedsize.frag']:
        print(f'== {f}')
        if not (R / f).exists():
            print('  not in this folder, skipped')
            continue
        r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(R / f), '--check',
                            str(C / 'shader-specs' / 'lesson18.spec')], cwd=W, capture_output=True, text=True,
                           encoding='utf-8', errors='replace', env={**os.environ, 'FRG_NO_RECORD': '1'})
        for l in (r.stdout + r.stderr).splitlines():
            if 'FAILED' in l or 'passing' in l:
                print(l)
