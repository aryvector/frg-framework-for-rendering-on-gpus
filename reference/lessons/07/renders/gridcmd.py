"""Step 13's page command, exactly as typed, in a scratch copy of the course folder's layout (the answer, ../turn/grid.frag,
saved as grid.frag).   python gridcmd.py > gridcmd.out
Made on Windows 11, Vulkan SDK 1.4.357, lavapipe llvmpipe (LLVM 21.1.7, 256 bits). Maintainer only (.noship): reads
the answer and imports wintools from frgtools."""
import shutil, subprocess, sys, tempfile
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.stdout.reconfigure(newline='\n')
from pathlib import Path
from wintools import bat_env
C = Path(COURSE_DIR); L = Path(f'{REF_DIR}/lessons/07')
M = Path(tempfile.mkdtemp())
(M / 'lessons' / 'renders' / '07').mkdir(parents=True)
shutil.copy(C / 'lessons' / 'renders' / '07' / 'road.vert', M / 'lessons' / 'renders' / '07' / 'road.vert')
shutil.copytree(C / 'shader-specs', M / 'shader-specs')
shutil.copy(L / 'turn' / 'grid.frag', M / 'grid.frag')
cmd = 'shadertool.bat --file grid.frag --vert lessons/renders/07/road.vert --check shader-specs/lesson07-grid.spec --verbose'
r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + cmd.split()[1:], cwd=M, capture_output=True, text=True,
                   encoding='utf-8', errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}))
print('$', cmd); print(r.stdout.replace('\r\n', '\n')); print('exit', r.returncode)
shutil.rmtree(M)
