"""Lesson 107's App B with the buffer's address forced off a multiple of 16, as a GPU may give it. This GPU starts every
such buffer on a multiple of 64, so the rounding of Step 13 always finds 0 bytes to skip; here the app is told its
buffer starts SKEW bytes later than it does (the buffer made SKEW bytes larger, the address asked for plus SKEW, the
write SKEW bytes further on), which puts the first multiple of 16 a few bytes in. The app as it is, SKEW 4 and 8; then,
SKEW 4, the two mistakes the rounding is there for: the fireflies not rounded (variant b28: the shader reads at an
address 4 past a multiple of 16), and written at byte 0 (b29). Each built and run as RunApps runs it.
    python offset.py <your course folder> > offset.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answer, the reference framework through refapp.py), not in your copy, so it does not ship (renders/.noship).
gpuav.py imports skew() from here."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')


def skew(path, by):
    """The skew, edited into the finished app's MakeFireflies, and a log line of what the app was told and where it put
    its data, both as a remainder of 64 (the addresses vary from run to run)."""
    with open(path, encoding='utf-8') as f:
        t = f.read()
    size = '.SetSize(sizeof(all) + 15u)'
    asked = 'fireflies_->DeviceAddress().MoveInto(first); !asked)\n        return asked;\n'
    edits = [(size, size[:-1] + f' + {by}u)'),
             (asked, asked + f'    first += {by}u;   // offset.py: the buffer as if it began {by} bytes later\n'),
             # the write: the offset the app worked out is from the address it was told, and the buffer begins SKEW before
             ('std::span(all)), address_ - first);', f'std::span(all)), address_ - first + {by}u);'),
             ('std::span(all)));', f'std::span(all)), {by}u);')]
    done = 0
    for old, new in edits:
        if t.count(old) == 1:
            t = t.replace(old, new)
            done += 1
    lines = t.split('\n')
    k = [i for i, l in enumerate(lines) if l.startswith('    address_ = ')]
    if len(k) == 1:
        lines.insert(k[0] + 1, '    LogInfo() << LogCategory() << "offset.py: the address told is " << first % 64u << " past a '
                     'multiple of 64, the data at " << address_ % 64u << End();')
        done += 1
    if done != 4:
        raise SystemExit(f'the skew found {done} of its places')
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines))


def strip_dir(text, d):
    """The app's folder taken out, as given and as Windows resolves it (in case a folder on the way is a junction), either slash."""
    for p in (d, os.path.realpath(d).replace('\\', '/')):
        for q in (p, p.replace('/', '\\')):
            text = text.replace(q + '/', '').replace(q + '\\', '')
    return text


def run(course, work, name, by, patch):
    d = f'{work}/{name}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/b', d], stdout=subprocess.DEVNULL)
    shutil.copy(f'{course}/Apps/107b/expected.spec', d)
    print(f'==== {name}')
    if patch:
        with open(patch, encoding='utf-8') as f:
            print(f.readline().rstrip())
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
            print('the patch does not apply')
            return
    skew(f'{d}/Source/Fireflies.cpp', by)
    print(f"forced: the address told {by} bytes past the buffer's")
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], course)
    text = strip_dir(text, d)
    out, skip = [], False
    for line in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', line):
            skip = True
            continue
        if skip and line.startswith('             '):
            continue
        skip = False
        if line.strip() and not re.search('DebugPrintf logs to the Information|validation is adjusting settings', line):
            out.append(re.sub(r'^[0-9:.]+ +', '', line)[:230])   # no time stamp: it differs per run
    print('\n'.join(out))
    print(f'exit: {code}')
    with open(f'{d}/Build/run.log', encoding='utf-8', errors='replace') as f:
        for line in f:
            if 'offset.py:' in line:
                print(re.sub(r' +[A-Za-z]+\.cpp:[0-9]+$', '', re.sub(r'^[0-9:.]+ +INFO +[A-Za-z]+ +', '', line.rstrip())))
    shutil.rmtree(f'{d}/Build', ignore_errors=True)
    shutil.rmtree(f'{d}/Output', ignore_errors=True)


if __name__ == '__main__':
    sys.stdout.reconfigure(line_buffering=True)
    C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
    os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
    W = f'{SCRATCH_DIR}/offset107'
    shutil.rmtree(W, ignore_errors=True)
    os.makedirs(W)
    run(C, W, 'reference-b-skew-4', 4, '')
    run(C, W, 'reference-b-skew-8', 8, '')
    run(C, W, 'b28-not-rounded-skew-4', 4, f'{HERE}/variants/b28-not-rounded.patch')
    run(C, W, 'b29-written-at-0-skew-4', 4, f'{HERE}/variants/b29-written-at-0.patch')
    shutil.rmtree(W, ignore_errors=True)
    print('offset exit 0')
