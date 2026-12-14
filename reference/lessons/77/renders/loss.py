"""Lesson 77: what the two loss panels of the finished App A measure, in shadertool's own words. The picture is the
finished app's capture (the page's picture of Step 12, lessons/images/77a-step-12.png); the two checks are App A's
regions, with ranges no picture can meet, so that shadertool prints what it measured.
    python loss.py <your course folder> > loss.out
Run on Windows 11 with the course's shadertool.bat."""
import os, re, subprocess, sys, tempfile

C = os.path.abspath(sys.argv[1])
spec = open(os.path.join(C, 'Apps', '77a', 'expected.spec'), encoding='utf-8').read()
head = ''.join(l + '\n' for l in spec.splitlines() if re.match(r'(lesson|render) ', l))
work = tempfile.mkdtemp(prefix='loss77-')   # shadertool writes a picture where it runs: not in the course folder
path = os.path.join(work, 'loss.spec')
with open(path, 'w', encoding='utf-8') as f:
    f.write(head + '''
region 288 184 496 312 mean 2 3
title the mean of the packed row's loss panel (asked for 2 to 3, so that it is printed)

region 288 352 496 480 spread 2 3
title the spread of the BC1 row's loss panel (asked for 2 to 3, so that it is printed)
''')
env = dict(os.environ, PATH=os.pathsep.join(p for p in os.environ['PATH'].split(os.pathsep) if 'git' not in p.lower()))
r = subprocess.run(['cmd', '/c', os.path.join(C, 'shadertool.bat'), '--check-image',
                    os.path.join(C, 'lessons', 'images', '77a-step-12.png'), '--spec', path],
                   cwd=work, capture_output=True, text=True, errors='replace', env=env)
sys.stdout.write(''.join(l + '\n' for l in (r.stdout + r.stderr).splitlines() if not re.match(r' *hint', l)))
