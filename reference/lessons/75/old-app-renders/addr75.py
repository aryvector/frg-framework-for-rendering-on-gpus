"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson75) and a scratch course with the
    reference engine, as variants.py does. A learner's course has neither; this script is here so that what the page
    cites can be read.
Lesson 75: where the app's two addresses fall on the course's GPU. The reference app logs both addresses modulo 256 and
modulo 16, and is run once through RunApps; vulkaninfo gives the device's minStorageBufferOffsetAlignment.
    python3 addr75.py SCRATCH_COURSE > addr.out"""
import re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson75'); APP = W / 'apps' / 'lesson75'
t = (REF / 'main.cpp').read_text()
a = '    if (first % 16u != 0u || tableAddress % 16u != 0u) Fail("An address is not 16-byte aligned");\n'
assert t.count(a) == 1
t = t.replace(a, a + '    FRG::Core::LogInfo() << LogCategory() << "ADDR materials % 256 = " << first % 256u << ", % 16 = " << first % 16u\n'
                     '                   << "; objects % 256 = " << tableAddress % 256u << ", % 16 = " << tableAddress % 16u << FRG::Core::End();\n')
if APP.exists(): shutil.rmtree(APP)
APP.mkdir()
for g in ('README.md', 'expected.spec'): shutil.copy(W / '..' / 'keep75' / g, APP / g)
(APP / 'main.cpp').write_text(t); shutil.copy(REF / 'shader.comp', APP / 'shader.comp')
r = subprocess.run(['./RunApps.sh', '75'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
print('RunApps: ' + '; '.join(l.strip() for l in r.stdout.splitlines() if 'passing' in l or 'All five' in l or 'exited' in l))
for l in (APP / 'build' / 'run.log').read_text().splitlines():
    if 'ADDR' in l: print('the app: ' + l.split('ADDR', 1)[1].rsplit('main.cpp', 1)[0].strip())
v = subprocess.run(['vulkaninfo'], capture_output=True, text=True).stdout
print('vulkaninfo: ' + ' '.join(sorted(set(re.findall(r'minStorageBufferOffsetAlignment\s*=\s*\S+', v)))))
