"""Lesson 111's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/111a or
Apps/111b). First each app as it is, then every variant, each capture also compared whole with its app's reference.
    python appvariants.py <your course folder> > appvariants.out 2>&1
With names given, only those (reference-a or reference-b first, to compare with): ... NAME... >> appvariants.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers and frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from appvariants.sh, in the shape of Lesson 97's appvariants.py."""
import glob, os, re, shutil, subprocess, sys
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: wintools, refapp, piccmp
from wintools import Lock
from refapp import refapp

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
COURSE = os.path.abspath(sys.argv[1]).replace('\\', '/')
NAMES = sys.argv[2:]
ANSWER = HERE + '/../answer'
WORK = 'C:/tmp/work-0/appvariants111'
sys.stdout.reconfigure(line_buffering=True)


def skip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty line."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l: out.append(l)
    return ''.join(l + '\n' for l in out)


def logline(line):
    return re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *(INFO|ERROR) *', '', line))


def one(name, app, patch):
    d = f'{WORK}/{name}'
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    subprocess.run([sys.executable, 'C:/home/you/frgtools/unmark.py', f'{ANSWER}/{app}', d], capture_output=True)
    shutil.copy(f'{COURSE}/Apps/111{app}/expected.spec', d)
    print(f'==== {name}')
    if patch:
        with open(patch, encoding='utf-8') as f: head = f.read().splitlines()[:2]
        print('\n'.join(head))
        r = subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d, capture_output=True, text=True)
        if r.returncode:
            print('the patch does not apply'); return
    with Lock('C:/tmp/work-0/app.lock'):
        code, out = refapp(d, [], COURSE)
    for p in (d, os.path.realpath(d).replace('\\', '/')):   # the app's folder as given and as Windows resolves it
        out = out.replace(p + '/', '').replace(p + '\\', '')
    sys.stdout.write(skip_hints(out))
    print(f'exit: {code}')
    log = ''
    if os.path.isfile(f'{d}/Build/run.log'):
        with open(f'{d}/Build/run.log', encoding='utf-8', errors='replace') as f: log = f.read()
    lines = log.splitlines()
    # What the app logged of its counts, the first errors it logged, and every VUID the layer named, once each.
    for rx in (r'Embers .* subgroups of [0-9]*', r'Toybox .* kept [0-9]*'):
        hits = [l for l in lines if re.search(rx, l)]
        if hits: print(logline(hits[-1]))
    for l in [l for l in lines if ' ERROR ' in l][:2]: print(logline(l)[:300])
    ids = sorted(set(re.findall(r'VUID-[A-Za-z0-9_-]*', log)))
    if ids: print('VUIDs: ' + ' '.join(ids) + ' ')
    hz = re.findall(r'READ_AFTER_WRITE|WRITE_AFTER_READ|WRITE_AFTER_WRITE|SYNC-HAZARD-[A-Z_-]*', log)
    for h in sorted(set(hz)): print(f'hazards: {hz.count(h)} {h}')
    cap = f'{d}/Output/RunApps/capture.png'
    if os.path.isfile(cap):
        shutil.copy(cap, f'{WORK}/{name}.png')
        if name.startswith('reference-'): shutil.copy(cap, f'{HERE}/{name}.png')
    ref = f'{WORK}/reference-{app}.png'
    if patch and os.path.isfile(f'{WORK}/{name}.png') and os.path.isfile(ref):
        r = subprocess.run([sys.executable, 'C:/home/you/frgtools/piccmp.py', f'{WORK}/{name}.png', ref],
                           capture_output=True, text=True)
        said = r.stdout.splitlines()[0].replace(f'{WORK}/{name}.png', '').replace(ref, '').strip(' :')
        print(f"against the reference's capture (piccmp, every channel): {said}")
    shutil.rmtree(f'{d}/Build/app', ignore_errors=True)
    for o in glob.glob(f'{d}/Build/*.obj') + glob.glob(f'{d}/Build/*.o'): os.remove(o)


if NAMES:
    for n in NAMES:
        if n.startswith('reference-'): one(n, n[-1], '')
        else: one(n, n[0], sorted(glob.glob(f'{HERE}/variants/{n}*.patch'))[0].replace('\\', '/'))
    sys.exit(0)
shutil.rmtree(WORK, ignore_errors=True)
os.makedirs(WORK)
one('reference-a', 'a', '')
one('reference-b', 'b', '')
for p in sorted(glob.glob(f'{HERE}/variants/*.patch')):
    p = p.replace('\\', '/')
    n = os.path.basename(p)[:-len('.patch')]
    one(n, n[0], p)
