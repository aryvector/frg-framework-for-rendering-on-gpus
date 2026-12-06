"""Step 8, By hand 3: what cl says about a switch over ShaderStage that leaves Compute out, at TestEngine.bat's /W3, with
cl's warning C4062 turned on (/w34062), and with C4062 on and a default added. Writes what cl prints to the screen.
    python switch.py <your course folder> > switch.out      (from a Developer Command Prompt, or Git Bash with cl on PATH)
Needs only frg/include and the Vulkan SDK (VULKAN_SDK). Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build
Tools) and the Vulkan SDK 1.4.357, with TestEngine.bat's flags."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); SDK = os.environ['VULKAN_SDK']
CASES = ''.join(f'    case ShaderStage::{s}: return {i};\n' for i, s in enumerate(
    ['Vertex', 'Fragment', None, 'Geometry', 'TessControl', 'TessEval', 'Task', 'Mesh', 'RayGeneration', 'AnyHit',
     'ClosestHit', 'Miss', 'Intersection', 'Callable']) if s)          # every stage but Compute
CODE = '#include <Shaders/ShaderModule.hpp>\nusing namespace FRG::Shaders;\nint f(ShaderStage s) {\n    switch (s) {\n' + \
       CASES + '%s    }\n    return -1;\n}\n'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', str(C / 'frg' / 'third_party'), '/external:W0', '/I', str(C / 'frg' / 'include'), '/I', SDK + '\\Include']
W = Path(tempfile.mkdtemp(prefix='switch21-'))
for title, extra, default in (('at /W3, as TestEngine.bat builds', [], ''),
                              ('with C4062 turned on: /W3 /w34062', ['/w34062'], ''),
                              ('with C4062 turned on and a default added', ['/w34062'], '    default: return -2;\n')):
    (W / 'c.cpp').write_text(CODE % default)
    r = subprocess.run(['cl'] + FLAGS + extra + ['/Zs', 'c.cpp'], cwd=W, capture_output=True, text=True)
    said = [l.strip() for l in (r.stdout + r.stderr).splitlines() if ': warning C' in l or ': error C' in l]
    print(f'== {title}: exit code {r.returncode}')
    print('\n'.join('  ' + l for l in said) if said else '  (cl printed no warning)')
shutil.rmtree(W, ignore_errors=True)
