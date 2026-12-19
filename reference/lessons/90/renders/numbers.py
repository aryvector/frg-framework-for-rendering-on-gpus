"""Lesson 90: numbers the page and the READMEs quote of the two finished reference apps, beyond what RunApps prints.
    python numbers.py <your course folder> > numbers.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It builds the
answer's apps against the reference framework (the maintainer's files and frgtools' refapp.py), not in your copy, so
it does not ship (renders/.noship). Ported by hand from numbers.sh (15 December 2026)."""
import os, re, shutil, subprocess, sys
from pathlib import Path
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
COURSE = str(Path(sys.argv[1]).resolve())
W = Path(f'{SCRATCH_DIR}/numbers90')
SDK = os.environ['VULKAN_SDK']
ENV = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
B = ['0,416,512,512', '0,464,512,512', '64,272,256,320']
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(W, ignore_errors=True)
for x in 'ab':
    d = W / x; d.mkdir(parents=True)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / x), str(d)],
                   capture_output=True)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        rc, _ = refapp(d, ['--build-only'], COURSE)
    if rc: sys.exit(f'90{x} did not build')


def run(app, *opts):
    """Runs the app with these options and prints its exit code."""
    d = W / app; out = d / 'out'
    shutil.rmtree(out, ignore_errors=True)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        r = subprocess.run([str(d / 'Build' / 'app.exe'), '--output_folder', str(out), '--output_image',
                            str(out / 'capture.png'), *opts], cwd=d / 'Build', capture_output=True, text=True,
                           encoding='utf-8', errors='replace', env=ENV, timeout=600)
    log = r.stdout + r.stderr
    (d / 'run.log').write_text(log, encoding='utf-8')
    v = re.search(r'validation o[nf]*', log)
    bad = sum(1 for l in log.splitlines() if re.search(r' ERROR |SYNC-HAZARD|hazard detected', l))
    print(f'  exit code {r.returncode}; {v.group(0) if v else ""}; lines of ERROR or hazard in the log: {bad}')
    return out / 'capture.png'


def show(script, *args):
    sys.stdout.write(subprocess.run([sys.executable, str(HERE / script), *map(str, args)], capture_output=True,
                                    text=True).stdout)


summary = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
layer = [' '.join(l.split()) for l in summary.splitlines() if 'VK_LAYER_KHRONOS_validation' in l]
print('the validation layer of these runs: ' + (layer[0] if layer else 'none'))
print('App A, the map with the defaults, cell by cell:')
show('map_a.py', run('a'), '--cells')
for pan in ('0.6', '-0.8'):
    print(f'App A, --pan {pan}:'); show('map_a.py', run('a', '--pan', pan))
print('App A, --turn 60:'); show('map_a.py', run('a', '--turn', '60'))
print('App B, frame 0 (--frames 1):'); show('regions.py', run('b', '--frames', '1'), *B)
print('App B, frame 10 (--frames 11):'); show('regions.py', run('b', '--frames', '11'), *B)
for l in (W / 'b' / 'run.log').read_text(encoding='utf-8').splitlines():
    if re.search(r'Meadow .* a launch of', l):
        print('  ' + re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *INFO *', '', l)))
print('App B, still air, frame 10 (--frames 11 --strength 0):')
show('regions.py', run('b', '--frames', '11', '--strength', '0'), *B)
print('App B, --strength 2 --direction 100 (--frames 11):')
show('regions.py', run('b', '--frames', '11', '--strength', '2', '--direction', '100'), B[0])
print('App B, --frames 40 --capture_frame 25:')
show('regions.py', run('b', '--frames', '40', '--capture_frame', '25'), B[0])
print("What one mesh workgroup may write, and how many task workgroups an axis of a launch holds, on the course's GPU "
      '(vulkaninfo):')
info = subprocess.run(['vulkaninfo'], capture_output=True, text=True, errors='replace').stdout.splitlines()
for l in info:
    if re.search(r'maxMeshOutputVertices|maxMeshOutputPrimitives', l): print('  ' + l.strip())
for i, l in enumerate(info):
    if 'maxTaskWorkGroupCount' in l:
        print('  ' + ' '.join(' '.join(info[i:i + 4]).split())); break
shutil.rmtree(W, ignore_errors=True)
