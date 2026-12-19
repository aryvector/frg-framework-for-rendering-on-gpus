"""childprobe.hpp's self-check: builds selftest.cpp with cl /W4 and TestEngine.bat's flags (/std:c++20, then
/std:c++17), runs it with its output to pipes and to files, and compares both with what it must print.
    python3 selftest.py [--header PATH]      (PATH: another childprobe.hpp to check, e.g. one with a planted fault)
Prints "selftest ok" and exits 0, or names the first difference and exits 1. Needs cl on PATH (maintainer/env.sh)."""
import os, shutil, subprocess, sys, tempfile
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__))
FLAGS = ['/nologo', '/EHsc', '/W4', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's, /W4

FAST_FAIL = 'crashed with exception 0xC0000409 (a fast fail: how abort(), and a C++ exception nobody catches, end a program)'
MISSED = 'never ran the probe: run again, the program did not reach it (childprobe.hpp)'
EXPECTED_OUT = f'''start, argument arg1
1. plain:
    body ran, argument arg1, CHILDPROBE not set
2. the parent's state reaches the child; the child's does not come back:
    the child sees 7
    the parent sees 7
3. a hang, 1 s allowed:
    before the hang
    the process still had not finished after the time it was given: it hung
4. a null pointer written:
    the process crashed with exception 0xC0000005 (an access violation)
5. an integer divided by zero:
    the process crashed with exception 0xC0000094 (an integer divided by zero)
6. abort():
    the process {FAST_FAIL}
7. a C++ exception nobody catches:
    the process {FAST_FAIL}
8. OnCrash, then a null pointer written:
    report: exception 0xC0000005 in selftest.exe
    the process crashed with exception 0xC0000005 (an access violation)
9. exit(3): the process exited with code 3
10. nothing: the process exited with code 0
11. a quick body, 1 s allowed, after 1.5 s of main:
    done
14. Meminfo: total > available > 0: yes; other keys 0: yes
15. setenv before a probe; the child sees it:
    parent 1, child 1
16. unsetenv: gone
17. a loop's turn 0 (the child skips turn 0):
    the process {MISSED}
17. a loop's turn 1 (the child skips turn 0):
    the process {MISSED}
17. a loop's turn 2 (the child skips turn 0):
    the process {MISSED}
12. a probe only the parent meets:
    the process {MISSED}
13. after it, every probe is off by one, and each is reported:
    the process {MISSED}
18. the program's file renamed, then a probe:
    the process was never started: CreateProcessA failed with error 2 (childprobe.hpp)
end
'''
EXPECTED_ERR = 'error line from probe 1\nchildprobe: CreateProcessA failed, error 2\n'


def main(argv):
    header = os.path.join(HERE, 'childprobe.hpp')
    if '--header' in argv: header = argv[argv.index('--header') + 1]
    work = tempfile.mkdtemp(prefix='childprobe-', dir=f'{SCRATCH_DIR}/prep/G' if os.path.isdir(f'{SCRATCH_DIR}/prep/G') else None)
    try:
        shutil.copy(header, os.path.join(work, 'childprobe.hpp'))
        shutil.copy(os.path.join(HERE, 'selftest.cpp'), work)
        for std in ('/std:c++20', '/std:c++17'):
            r = subprocess.run(['cl'] + FLAGS + [std, 'selftest.cpp', '/Fe:selftest.exe'], cwd=work, capture_output=True, text=True)
            msgs = [l for l in (r.stdout + r.stderr).splitlines() if l.strip() and l.strip() != 'selftest.cpp']
            assert r.returncode == 0 and not msgs, f'{std}: build failed or warned:\n' + '\n'.join(msgs)
            exe = os.path.join(work, 'selftest.exe')
            p = subprocess.run([exe, 'arg1'], capture_output=True, text=True, timeout=600)   # to pipes, as make.py runs it
            check(std + ', pipes', p.returncode, p.stdout, p.stderr)
            with open(os.path.join(work, 'o.txt'), 'w') as o, open(os.path.join(work, 'e.txt'), 'w') as e:
                code = subprocess.run([exe, 'arg1'], stdout=o, stderr=e, timeout=600).returncode   # to files: > x.out 2> y
            check(std + ', files', code, open(os.path.join(work, 'o.txt')).read(), open(os.path.join(work, 'e.txt')).read())
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('selftest ok')


def check(what, code, out, err):
    assert code == 0, f'{what}: exit code {code}'
    if out != EXPECTED_OUT:
        a, b = EXPECTED_OUT.splitlines(), out.splitlines()
        i = next((k for k in range(max(len(a), len(b))) if k >= len(a) or k >= len(b) or a[k] != b[k]), None)
        raise AssertionError(f'{what}: output line {i + 1}: expected {a[i] if i < len(a) else "(end)"!r}, '
                             f'got {b[i] if i < len(b) else "(end)"!r}')
    assert err == EXPECTED_ERR, f'{what}: errors {err!r}'


if __name__ == '__main__':
    try: main(sys.argv[1:])
    except AssertionError as e: print('FAILED:', e); sys.exit(1)
