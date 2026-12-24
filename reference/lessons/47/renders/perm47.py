"""Lesson 47, Step 12: perm47.cpp, built with cl (MSVC 19.51), run on three files in a new folder: `open`, an ordinary
file; `locked`, the same with reading denied to everyone (icacls /deny *S-1-1-0:(R), the well-known SID of
Everyone); and `none`, which is not there.
    python perm47.py > perm47.out      (in a shell where cl runs: a VS Developer prompt)
The deny is taken off again before the folder is removed."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
W = tempfile.mkdtemp(prefix='perm47-')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
r = subprocess.run(['cl'] + FLAGS + [os.path.join(HERE, 'perm47.cpp'), '/Fe:' + W + '\\perm.exe', '/Fo:' + W + '\\'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    print('perm47 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)); sys.exit(1)


def icacls(*args):
    if os.name != 'nt': return os.chmod(args[0], 0 if args[1] == '/deny' else 0o644) or 0   # Linux: chmod 000, and back
    return subprocess.run(['icacls', *args], capture_output=True, text=True, errors='replace').returncode


for right, words in (('(R)', 'reading denied'),):
    for name in ('open', 'locked'):
        with open(os.path.join(W, name), 'w') as f: f.write('x\n')
    locked = os.path.join(W, 'locked')
    code = icacls(locked, '/deny', '*S-1-1-0:' + right)
    print(f'== locked: {words} to everyone (' + (f'icacls /deny *S-1-1-0:{right}, exit code {code})' if os.name == 'nt' else 'chmod 000)'))
    sys.stdout.write(subprocess.run([W + '\\perm.exe', os.path.join(W, 'open'), locked, os.path.join(W, 'none')],
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace').stdout)
    sys.stdout.flush()
    icacls(locked, '/remove:d', '*S-1-1-0')
    os.remove(locked)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
