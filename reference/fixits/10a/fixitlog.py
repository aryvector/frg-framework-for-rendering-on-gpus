"""Fixit 10a, hint 2's evidence: run FixIt.bat 10a on a copy of the course, as the learner does, and print FixIt's output
and the build logs it keeps in the fixit's build folder. Measured on Windows 11 with MSVC 19.51 (cl, /W3, as FixIt.bat
builds).
    python fixitlog.py <course folder> > fixitlog.out      (needs the maintainers' wintools, for bat_env)"""
import shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1])
W = Path(tempfile.mkdtemp(prefix='fx10a-'))
course = W / 'course'
shutil.copytree(C, course, ignore=lambda d, names: ['lessons', 'fixit'] if Path(d) == C else [])   # fixit/: copies FixIt.bat makes
r = subprocess.run(['cmd', '/c', str(course / 'FixIt.bat'), '10a'], cwd=course, capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}))
print(r.stdout[-1500:])
d = next((course / 'fixit').glob('10a-*'))
for log in sorted((d / 'build').glob('*.log')):
    print(f'== {log.name}:'); print(log.read_text(errors='replace'))
shutil.rmtree(W, ignore_errors=True)
