"""Lessons 115 to 117: the instance records at a non-zero offset into their buffer. Here every buffer's address is a
multiple of 16, so the finished apps always put their records at offset 0. This run forces another offset: each of the
six finished reference apps (115a, 115b, 116a, 116b, 117a, 117b) is copied as after its last step, its records' buffer
made 31 bytes larger than the records instead of 15, and the records' address taken 16 bytes past the first multiple
of 16; then built and run as RunApps does (refapp.py: the five stages and the app's spec).
The negative control: in the copies of 116a and 117b, the records written every frame at offset 0 instead of their
offset, while the build still reads them 16 bytes in: the run must fail, or this run could not have seen a wrong offset.
    python offset16.py <your course folder> > offset16.out 2>&1
Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`. It
reads the maintainer's files (the answers, frgtools), not in your copy, so it does not ship (renders/.noship). Ported
by hand from offset16.sh."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import REF_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

B = f'{REF_DIR}/lessons'
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
W = f'{SCRATCH_DIR}/offset16'
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(W, ignore_errors=True); os.makedirs(W)


def edit(path, old, new, want=1):
    text = open(path, encoding='utf-8').read()
    if text.count(old) != want:
        print(f'{os.path.basename(path)}: {old!r} is there {text.count(old)} times, not {want}'); return False
    open(path, 'w', encoding='utf-8', newline='').write(text.replace(old, new)); return True


def offset16(d, file, buffers):
    f = f'{d}/Source/{file}'
    ok = edit(f, 'RayTracing::AlignUp(*start, 16u);', 'RayTracing::AlignUp(*start, 16u) + 16u;') and \
        edit(f, '.SetSize(all.size_bytes() + 15u)', '.SetSize(all.size_bytes() + 31u)')
    if ok and buffers == 2:
        ok = edit(f, '.SetSize(drones_ * sizeof(VkAccelerationStructureInstanceKHR) + 15u)',
                  '.SetSize(drones_ * sizeof(VkAccelerationStructureInstanceKHR) + 31u)')
    return ok


def run(title, d, spec):
    print(f'==== {title}')
    shutil.copy(spec, f'{d}/expected.spec')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], COURSE)
    for l in text.splitlines():
        if (l.startswith('[') or 'passing' in l or 'exit code' in l) and not l.startswith('[0/5]'): print(l)
    print(f'exit: {code}')
    shutil.rmtree(f'{d}/Build', ignore_errors=True); shutil.rmtree(f'{d}/Output', ignore_errors=True)


def copy(name, d):
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{B}/{name[:3]}/answer/{name[3]}', d],
                   capture_output=True, check=True)


APPS = [('115a', 'Chain.cpp', 1), ('115b', 'Planet.cpp', 1), ('116a', 'Meadow.cpp', 1), ('116b', 'Asteroids.cpp', 1),
        ('117a', 'Sunflower.cpp', 1), ('117b', 'Skyline.cpp', 2)]
for name, file, buffers in APPS:
    d = f'{W}/{name}'; copy(name, d)
    if not offset16(d, file, buffers): print(f'{name}: the edit does not apply'); continue
    run(f'{name}, records 16 bytes into a buffer 31 bytes larger', d, f'{COURSE}/Apps/{name}/expected.spec')

print('==== negative control: the records written every frame at offset 0, read 16 bytes in')
WRONG = {'116a': ('instances_->Write(std::as_bytes(std::span(records_)), recordsAt_)',
                  'instances_->Write(std::as_bytes(std::span(records_)), 0u)'),
         '117b': ('slot.records->Write(std::as_bytes(std::span(records)), slot.recordsAt)',
                  'slot.records->Write(std::as_bytes(std::span(records)), 0u)')}
for name, file, buffers in [a for a in APPS if a[0] in WRONG]:
    d = f'{W}/{name}-wrong'; copy(name, d)
    if not offset16(d, file, buffers): print(f'{name}: the edit does not apply'); continue
    if not edit(f'{d}/Source/{file}', *WRONG[name]): continue
    run(f'{name}, as above, and the per-frame records at offset 0', d, f'{COURSE}/Apps/{name}/expected.spec')
shutil.rmtree(W, ignore_errors=True)
