"""Lesson 77: the loop lavapipe kept in each of the two intensity kernels at 256 FMAs, from its own print of each compute
shader's final NIR (GALLIVM_DEBUG=ir), as compiled.py reads it. The first is the kernel with the count in the code,
the second the one with the count pushed. @load_ubo is how this print names a read of the push constants.
    python loops.py > loops.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
B = tempfile.mkdtemp(prefix='loops-')
exe = os.path.join(B, 'm77.exe')
r = subprocess.run(['cl', '/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/std:c++20',
                    '/O2', '/I', SDK + '\\Include', os.path.join(HERE, 'measure77.cpp'), '/Fe:' + exe, '/Fo:' + B + '\\',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.exit(r.stdout + r.stderr)
for mode in ('0', '1'):
    p = subprocess.run([exe, 'ir', mode, '256'], capture_output=True, text=True, errors='replace',
                       env=dict(os.environ, GALLIVM_DEBUG='ir'))
    if p.returncode:
        sys.exit(f'measure77 ir {mode} 256: exit code {p.returncode}')
    text = p.stderr
    nir = text[text.index('shader: MESA_SHADER_COMPUTE'):]
    nir = nir[:nir.index('; ModuleID')] if '; ModuleID' in nir else nir
    loop = re.search(r'\n(    loop \{.*?\n    \})', nir, re.S)
    if loop is None:
        sys.exit('loops.py: no loop in the print')
    print('== 256 FMAs, the count ' + ('in the code' if mode == '0' else 'pushed') + ': the loop')
    for line in loop.group(1).split('\n'):
        print(line.rstrip())
shutil.rmtree(B, ignore_errors=True)
