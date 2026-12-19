"""Lesson 25, Step 11: the lesson's answer with the depthBiasClamp row left out of kFeatures10 (Device.cpp), and every
step run as the simulation runs them (TestEngine.bat 25 after each step). Kept: the runs after Steps 11 and 12, and
after Step 18 with its log. Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357
(validation layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python rowleftout.py <your course folder>
It reads the maintainer's answer and its simulation tool, not in your copy, so it does not ship (renders/.noship);
its outputs, rowleftout-step-11.txt, rowleftout-step-12.txt and rowleftout-step-18.txt, ship."""
import shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = sys.argv[1]; R = Path(__file__).resolve().parent
A = Path(tempfile.mkdtemp(prefix='rowleftout-a-')); O = Path(tempfile.mkdtemp(prefix='rowleftout-o-'))
shutil.copytree(f'{REF_DIR}/lessons/25/answer', A, dirs_exist_ok=True)
dev = A / 'src' / 'Devices' / 'Device.cpp'
text = dev.read_text(encoding='utf-8')
row = [l for l in text.splitlines(keepends=True)
       if '&DeviceFeatures::depthBiasClamp, &VkPhysicalDeviceFeatures::depthBiasClamp, "depthBiasClamp"},' in l]
assert len(row) == 1, row                                     # exactly one row to leave out
dev.write_text(text.replace(row[0], ''), encoding='utf-8')
assert '"depthBiasClamp"}' not in dev.read_text(encoding='utf-8')
log = subprocess.run([sys.executable, f'{REF_DIR}/lessonkit/simulate.py', 'run', C, '25', str(A), str(O / 'sim')],
                     cwd=f'{REF_DIR}/lessonkit', stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace').stdout
print('\n'.join(l for l in log.splitlines() if 'step' in l or 'final' in l))
for k in (11, 12, 18):
    shutil.copy(O / 'sim' / f'step-{k}.txt', R / f'rowleftout-step-{k}.txt')
shutil.rmtree(A, ignore_errors=True); shutil.rmtree(O, ignore_errors=True)
