"""The value each check of Apps/135a and 135b reads in the reference captures (reference-a.png and reference-b.png, kept
by appvariants.py's reference runs), as the course's checker measures it. The checker prints a value only for a check
that fails, so each check is run with its expected value made one no picture has (a region's range 2 to 3, a pixel's
colour (0, 0, 1) within 0): every check then fails and prints what it read.
    python refvalues.py <your course folder> > refvalues.out
Run on Windows 11 with the course's shadertool (shadertool.bat --check-image). It reads the answer's two captures, not in
your copy, so it does not ship (renders/.noship). Lesson 131's refvalues.py, for 135."""
import os, re, subprocess, sys, tempfile
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: refapp's shadertool (through bat_env)
from refapp import shadertool

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
sys.stdout.reconfigure(line_buffering=True)

with tempfile.TemporaryDirectory() as t:
    for x in 'ab':
        spec = []
        for line in open(f'{COURSE}/Apps/135{x}/expected.spec', encoding='utf-8').read().splitlines():
            line = re.sub(r'^(region .*) (mean|spread) [0-9.]+ [0-9.]+$', r'\1 \2 2 3', line)
            line = re.sub(r'^(pixel [0-9]+ [0-9]+) rgb [0-9]+ [0-9]+ [0-9]+ tol [0-9]+$', r'\1 rgb 0 0 1 tol 0', line)
            spec.append(line)
        with open(f'{t}/135{x}.spec', 'w', encoding='utf-8', newline='\n') as f:
            f.write('\n'.join(spec) + '\n')
        print(f"==== reference-{x}.png, Apps/135{x}/expected.spec's picture checks")
        # run from the temporary folder: --check-image writes nothing into the course
        code, text = shadertool(COURSE, ['--check-image', f'{HERE}/reference-{x}.png', '--spec', f'{t}/135{x}.spec'], t)
        skip = False
        for l in text.splitlines():
            if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
            if skip and l.startswith('             '): continue
            skip = False
            if l.strip() and 'passing.' not in l: print(l)
