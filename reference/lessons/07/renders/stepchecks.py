"""Steps 8 and 12's command, as typed (shadertool.bat --file yours.frag --check shader-specs/lesson07.spec --verbose), on
Steps 9 to 11's answers (../shaders) saved as yours.frag, each in a scratch folder: its text against sim/step-N.txt and
the .frg_check.png it writes against lessons/images/07-step-N.png.   python stepchecks.py > stepchecks.out
Made on Windows 11, Vulkan SDK 1.4.357, lavapipe llvmpipe (LLVM 21.1.7, 256 bits). Maintainer only (.noship): reads
../shaders and ../sim, imports wintools from frgtools."""
import subprocess, sys, tempfile, shutil
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')
C = Path('C:/home/you/gpud-course'); L = Path('C:/tmp/bundle/lessons/07')
for n in (9, 10, 11):
    d = Path(tempfile.mkdtemp())
    shutil.copy(L / 'shaders' / f'step-{n}.frag', d / 'yours.frag')
    shutil.copytree(C / 'shader-specs', d / 'shader-specs')
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', 'yours.frag', '--check',
                        'shader-specs/lesson07.spec', '--verbose'], cwd=d, capture_output=True, text=True,
                       encoding='utf-8', errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}))
    out = [l for l in r.stdout.replace('\r\n', '\n').split('\n') if not l.startswith('[shadertool] wrote')]
    sim = (L / 'sim' / f'step-{n}.txt').read_text().split('\n')
    strip = lambda ls: [l.rstrip() for l in ls if l.strip()]
    print(f'step {n}: exit {r.returncode}; text same as sim (blank lines aside): {strip(out) == strip(sim)}')
    if strip(out) != strip(sim):
        import difflib; print('\n'.join(difflib.unified_diff(strip(sim), strip(out), lineterm='')))
    page = Image.open(C / 'lessons' / 'images' / f'07-step-{n}.png').convert('RGB')
    pic = Image.open(d / '.frg_check.png').convert('RGB')
    print(f'  07-step-{n}.png: sizes {page.size} {pic.size}; pixels identical: {page.tobytes() == pic.tobytes()}')
    shutil.rmtree(d)
