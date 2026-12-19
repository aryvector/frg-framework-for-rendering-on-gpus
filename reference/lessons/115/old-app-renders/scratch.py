"""Lesson 115: the device addresses the reference app's buffers get: each scratch address before rounding, with its
remainder by the scratch alignment; and every buffer's address, with its remainders by 16 and by 64.
The usage printed is the one the app asked for, before SHADER_DEVICE_ADDRESS: 32, storage buffer (a scratch); 524288,
build input read-only (vertices, indices, and the 256 bytes of four instance records); 1048576, acceleration structure
storage. It needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson115) and a scratch
course with the reference engine, as run_reference_apps.sh assembles it.
    python3 scratch.py SCRATCH_COURSE COURSE > scratch.out"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson115')
APP = W / 'apps' / 'lesson115'
if APP.exists(): shutil.rmtree(APP)
APP.mkdir()
for g in ('README.md', 'expected.spec'): shutil.copy(C / 'apps' / 'lesson115' / g, APP / g)
shutil.copy(REF / 'shader.comp', APP / 'shader.comp')
t = (REF / 'main.cpp').read_text()
a = '        info.scratchData.deviceAddress = FRG::RayTracing::AlignUp(Take(scratch.DeviceAddress(), "Reading the scratch\'s address"), align);\n'
b = a + ('        { const VkDeviceAddress raw = Take(scratch.DeviceAddress(), "Reading the scratch\'s address");\n'
         '          FRG::Core::LogInfo() << LogCategory() << "PROBE scratch address " << raw << ", remainder by " << align << ": " << raw % align << FRG::Core::End(); }\n')
assert t.count(a) == 1
t = t.replace(a, b)
a2 = '        return *keep.back();\n'
b2 = ('        { const VkDeviceAddress at = Take(keep.back()->DeviceAddress(), "Reading an address");\n'
      '          FRG::Core::LogInfo() << LogCategory() << "PROBE buffer of " << size << " bytes, usage " << usage << ": address remainder by 16: "\n'
      '                         << at % 16u << ", by 64: " << at % 64u << FRG::Core::End(); }\n' + a2)
assert t.count(a2) == 1
(APP / 'main.cpp').write_text(t.replace(a2, b2))
r = subprocess.run(['./RunApps.sh', '115'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
print('RunApps:', [l.strip() for l in r.stdout.splitlines() if 'passing' in l or 'All five' in l])
for line in (APP / 'build' / 'run.log').read_text().splitlines():
    if 'PROBE' in line: print(line[line.index('PROBE') + 6:].rstrip())
