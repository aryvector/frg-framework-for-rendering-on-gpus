"""Lesson 75's two apps with the buffer's address forced off a multiple of 16, as another GPU may give it. Here every
such buffer starts on a multiple of 16 (minStorageBufferOffsetAlignment is 16), so the rounding of Steps 9 and 15 always
finds 0 bytes to skip. So the app is told its buffer starts SKEW bytes later than it does (the buffer made SKEW bytes
larger, the address asked for plus SKEW, every write SKEW bytes further on), which puts the first multiple of 16 a few
bytes in. Each app as it is, SKEW 4 and 8; then, SKEW 4, the two mistakes the rounding is there for: the nodes (the
soup) not rounded (variants a23, b16: the shaders read at an address 4 past a multiple of 16), and written at byte 0
(a24, b17). Each run as RunApps runs it, with the reference framework.
    python offset.py <your course folder> > offset.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answer, the reference framework), not in your copy, so it does not ship (renders/.noship); offset.out ships.
gpuav.py imports Skew from here."""
import os, re, shutil, subprocess, sys
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: wintools, refapp, unmark
from wintools import Lock
from refapp import refapp

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'


def Skew(f, app, skew):
    """The skew, edited into the finished app's MakeChain (a) or MakeSoup (b), and one log line saying where the
    buffer, the address told and the data are, each as a remainder of 16."""
    f = Path(f)
    t = f.read_text(encoding='utf-8')
    size = {'a': '.SetSize(kSlots * sizeof(Node) + 15u)', 'b': '.SetSize(kSoupBytes + 15u)'}[app]
    asked = {'a': 'pool_', 'b': 'soup_'}[app] + '->DeviceAddress().MoveInto(first); !asked)\n        return asked;\n'
    edits = [(size, size[:-1] + ' + ' + skew + 'u)'),
             (asked, asked + '    first += ' + skew + 'u;   // offset.py: the buffer as if it began ' + skew
              + ' bytes later\n')]
    # The writes: the offsets the app computed are from the address it was told; the buffer begins SKEW bytes before.
    edits += {'a': [('std::span(nodes)), pool - first);', 'std::span(nodes)), pool - first + ' + skew + 'u);'),
                    ('std::span(nodes)));', 'std::span(nodes)), ' + skew + 'u);')],
              'b': [('std::span(start)), at);', 'std::span(start)), at + ' + skew + 'u);'),
                    ('std::span(colours)), at + kColourOffset);',
                     'std::span(colours)), at + ' + skew + 'u + kColourOffset);'),
                    ('std::span(start)), 0u);', 'std::span(start)), ' + skew + 'u);'),
                    ('std::span(colours)), kColourOffset);', 'std::span(colours)), ' + skew + 'u + kColourOffset);')]}[app]
    done = 0
    for old, new in edits:
        if t.count(old) == 1:
            t = t.replace(old, new); done += 1
    lines = t.split('\n')
    start = {'a': '    const VkDeviceAddress pool = ', 'b': '    const VkDeviceAddress base = '}[app]
    k = [i for i, l in enumerate(lines) if l.startswith(start)]
    name = {'a': 'pool', 'b': 'base'}[app]
    if len(k) == 1:
        lines.insert(k[0] + 1, '    LogInfo() << LogCategory() << "offset.py: the buffer\'s own address is " << (first - '
                     + skew + 'u) % 16u << " past a multiple of 16, the address told " << first % 16u << ", the data\'s "'
                     ' << ' + name + ' % 16u << ", " << (' + name + ' - (first - ' + skew
                     + 'u)) << " bytes into the buffer" << End();')
        done += 1
    if done != {'a': 4, 'b': 5}[app]:
        raise SystemExit(f'the skew found {done} of its places')
    f.write_text('\n'.join(lines), encoding='utf-8')


def Prepare(work, name, app, skew, patch, course):
    """The answer's app in work/name, its spec, the patch applied (its first line printed) and the skew edited in.
    False when the patch does not apply."""
    d = work / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    subprocess.run([sys.executable, 'C:/home/you/frgtools/unmark.py', str(ANSWER / app), str(d)],
                   stdout=subprocess.DEVNULL, check=True)
    shutil.copy(Path(course) / 'Apps' / ('75' + app) / 'expected.spec', d)
    if patch:
        print(Path(patch).read_text(encoding='utf-8').splitlines()[0])
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', str(patch)], cwd=d).returncode:
            print('the patch does not apply'); return None
    Skew(d / 'Source' / ('Orrery.cpp' if app == 'a' else 'Soup.cpp'), app, str(skew))
    return d


def Unpath(text, d):
    """The run's folder out of its lines, in every spelling (the junction resolved, either slash)."""
    for p in {str(d), os.path.realpath(d)}:
        for q in (p.replace('\\', '/'), p.replace('/', '\\')):
            text = text.replace(q + '/', '').replace(q + '\\', '')
    return text


def SkipHints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty lines."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l.strip(): out.append(l)
    return ''.join(l + '\n' for l in out)


def OffsetLines(log):
    return ''.join(re.sub(r'^[0-9:.]+ +INFO +[A-Za-z]+ +', '', re.sub(r' +[A-Za-z]+\.cpp:[0-9]+$', '', l)) + '\n'
                   for l in log.splitlines() if 'offset.py:' in l)


if __name__ == '__main__':
    sys.stdout.reconfigure(line_buffering=True)
    course = sys.argv[1]
    work = Path('C:/tmp/work-0/offset75')
    shutil.rmtree(work, ignore_errors=True)
    runs = [('reference-a-skew-4', 'a', 4, ''), ('reference-a-skew-8', 'a', 8, ''),
            ('reference-b-skew-4', 'b', 4, ''), ('reference-b-skew-8', 'b', 8, ''),
            ('a23-pool-not-rounded-skew-4', 'a', 4, 'a23-pool-not-rounded'),
            ('a24-nodes-written-at-0-skew-4', 'a', 4, 'a24-nodes-written-at-0'),
            ('b16-soup-not-rounded-skew-4', 'b', 4, 'b16-soup-not-rounded'),
            ('b17-soup-written-at-0-skew-4', 'b', 4, 'b17-soup-written-at-0')]
    for name, app, skew, patch in runs:
        print('==== ' + name)
        d = Prepare(work, name, app, skew, HERE / 'variants' / (patch + '.patch') if patch else '', course)
        if d is None: continue
        print(f'forced: the address told {skew} bytes past the buffer\'s')
        with Lock('C:/tmp/work-0/app.lock'):
            code, text = refapp(d, [], course)
        sys.stdout.write(SkipHints(Unpath(text, d)))
        print(f'exit: {code}')
        log = d / 'Build' / 'run.log'
        if log.exists(): sys.stdout.write(OffsetLines(log.read_text(encoding='utf-8', errors='replace')))
        shutil.rmtree(d / 'Build', ignore_errors=True); shutil.rmtree(d / 'Output', ignore_errors=True)
    shutil.rmtree(work, ignore_errors=True)
    print('offset exit 0')
