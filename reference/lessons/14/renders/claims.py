"""Lesson 14's page commands, run as the page prints them (shadertool.bat, through cmd as the learner runs it), from a
folder laid out as the course's, with the answer ../shaders/step-10.frag as yours.frag. The times they print vary from
run to run; the page quotes none of them (its times are make.out's and recheck.out's), so this shows only that each
command runs and what it reports. Last, the vdivps line of div3.frag's machine code, which make.py only counts.
Windows 11, the Vulkan SDK 1.4.357, Mesa's lavapipe. Maintainers only (it reads the answer and imports frgtools):
    python3 claims.py COURSE > claims.out"""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
ENV = {k: v for k, v in ENV.items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}   # a normal prompt finds
                                                       # shadertool.bat in the folder it is in
D = Path(tempfile.mkdtemp())
W = D / 'course'
(W / 'lessons' / 'renders' / '14').mkdir(parents=True)
shutil.copy(C / 'shadertool.bat', W)
for d in ('shadertool', 'shader-specs'):          # a junction, as the course's own folders, unchanged
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(W / d), str(C / d)], check=True, capture_output=True)
shutil.copy(C / 'lessons' / 'renders' / '14' / 'slow.frag', W / 'lessons' / 'renders' / '14' / 'slow.frag')
shutil.copy(R.parent / 'shaders' / 'step-10.frag', W / 'yours.frag')
same = (C / 'lessons' / 'renders' / '14' / 'slow.frag').read_bytes() == (R / 'slow.frag').read_bytes()
print("the course's lessons/renders/14/slow.frag is renders/slow.frag" if same else 'slow.frag DIFFERS')


def run(cmd):
    print('> ' + cmd)
    r = subprocess.run(['cmd', '/c', cmd], cwd=W, capture_output=True, text=True, env=ENV)
    for l in (r.stdout + r.stderr).splitlines():
        if any(w in l for w in ('passing', 'FAIL', 'bench', 'frame')):
            print(l)
    print(f'exit code {r.returncode}')


run('shadertool.bat --file lessons/renders/14/slow.frag --check shader-specs/lesson14.spec --verbose')
run('shadertool.bat --file yours.frag --check shader-specs/lesson14.spec --verbose')
run('shadertool.bat --file lessons/renders/14/slow.frag --headless --size 1024 1024 --frames 20 --bench')
run('shadertool.bat --file yours.frag --headless --size 1024 1024 --frames 20 --bench')
print("== the division make.py counts in div3.frag's machine code (fs_variant_whole), with its operands")
si = subprocess.STARTUPINFO()                      # a hidden console window: Mesa prints the code only to a console
si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
si.wShowWindow = 0
with open(D / 'div3.asm', 'w') as f:
    subprocess.run([str(C / 'shadertool' / 'build' / 'Release' / 'shadertool.exe'), '--file', str(R / 'div3.frag'),
                    '--headless', '--size', '64', '64', '--out', str(D / 'x.png')], cwd=D, stdout=f, stderr=subprocess.STDOUT,
                   startupinfo=si, creationflags=subprocess.CREATE_NEW_CONSOLE,
                   env={**ENV, 'GALLIVM_DEBUG': 'asm'})
t = (D / 'div3.asm').read_text()
a = t.index('fs_variant_whole:\n')
for l in t[a:t.index('setup_variant_0:', a)].splitlines():
    if '\tvdivps\t' in l:
        print('  ' + l.split('\t', 1)[1])
for d in ('shadertool', 'shader-specs'):           # remove the junctions only, never what they point at
    os.rmdir(W / d)
shutil.rmtree(D)
