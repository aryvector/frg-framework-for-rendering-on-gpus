"""Lesson 90's two apps, each mistake of variants/*.patch (written by make_variants.py) made in the finished reference
app, built and run as RunApps does (refapp.py: the reference framework, the five stages, the spec of Apps/90a or
Apps/90b). For each app: the app as it is, then every variant of it. A variant whose name is in RACES is run four more
times: what it draws depends on the order in which a workgroup's invocations run, or on when the GPU runs a frame.
    python appvariants.py <your course folder> a b > appvariants.out 2>&1
    python appvariants.py <your course folder> a10-zero-by-the-last-invocation ...     (only those variants)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from appvariants.sh (15 December 2026)."""
import os, re, shutil, subprocess, sys
from pathlib import Path
from wintools import Lock
from refapp import refapp, shadertool, spec_value
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
COURSE = Path(sys.argv[1]).resolve()
WORK = Path(f'{SCRATCH_DIR}/appvariants90')
SDK = os.environ['VULKAN_SDK']
# CELLS: variants whose map is printed cell by cell, with each row's colours.
CELLS = {'reference-a', 'a05-culled-in-the-mesh-shader', 'a14-no-guard-past-the-end'}
RACES = {'a06-no-barrier-before-the-launch', 'a07-no-barrier-after-the-zero', 'a09-zero-by-every-invocation',
         'a10-zero-by-the-last-invocation', 'b17-written-after-the-submit'}
sys.stdout.reconfigure(line_buffering=True)


def code_text(rc):
    """An exit code as RunApps shows it: signed, as Windows' NTSTATUS codes are."""
    return str(rc if rc < 2 ** 31 else rc - 2 ** 32)


def seen(app, png, cells):
    """What a capture shows that the checks' lines do not say."""
    if not png.exists(): return ''
    if app == 'a':
        args = [str(HERE / 'map_a.py'), str(png)] + (['--cells'] if cells else [])
        return subprocess.run([sys.executable] + args, capture_output=True, text=True).stdout
    out = subprocess.run([sys.executable, str(HERE / 'regions.py'), str(png), '0,416,512,512', '0,464,512,512',
                          '64,272,256,320'], capture_output=True, text=True).stdout
    return '; '.join(out.splitlines()) + '\n'


def strip_hints(text):
    """refapp's lines without the paragraphs under a failed check (Why this matters, Hint), and no empty line."""
    out, skip = [], False
    for l in text.splitlines():
        if re.match(r'^ +(Why this matters|Hint)$', l): skip = True; continue
        if skip and l.startswith('             '): continue
        skip = False
        if l.strip(): out.append(l)
    return ''.join(l + '\n' for l in out)


def run(name, app, patch):
    d = WORK / name
    shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(ANSWER / app), str(d)],
                   capture_output=True)
    shutil.copy(COURSE / 'Apps' / f'90{app}' / 'expected.spec', d)
    print(f'==== {name}')
    if patch:
        sys.stdout.write(''.join(patch.read_text(encoding='utf-8').splitlines(True)[:2]))
        if subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', str(patch)], cwd=d).returncode:
            print('the patch does not apply'); return
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        rc, text = refapp(d, [], str(COURSE))
    for q in {str(d), os.path.realpath(d)}:   # the run's folder in every spelling
        for s in (q.replace('\\', '/') + '/', q.replace('/', '\\') + '\\'):
            text = text.replace(s, '')
    sys.stdout.write(strip_hints(text))
    print(f'exit: {rc}')
    log = (d / 'Build' / 'run.log').read_text(encoding='utf-8', errors='replace') if (d / 'Build' / 'run.log').exists() else ''
    for l in log.splitlines():   # what the app logged of its launch
        if re.search(r'Bunny .* maintenance4|Bunny .* a launch of|Meadow .* a launch of', l):
            print(re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *INFO *', '', l)))
    sys.stdout.write(seen(app, d / 'Output' / 'RunApps' / 'capture.png', name in CELLS))
    ids = sorted(set(re.findall(r'VUID-[A-Za-z0-9_-]*', log)))
    if ids: print('VUIDs: ' + ' '.join(ids) + ' ')
    exe, spec = d / 'Build' / 'app.exe', d / 'expected.spec'
    if name in RACES and exe.exists():
        env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
        for again in range(2, 6):
            out = d / 'again'
            shutil.rmtree(out, ignore_errors=True); out.mkdir()
            with Lock(f'{SCRATCH_DIR}/app.lock'):
                try:
                    r = subprocess.run([str(exe), '--output_folder', str(out), '--output_image', str(out / 'capture.png')]
                                       + spec_value(spec, 'args').split(), cwd=d / 'Build', capture_output=True,
                                       text=True, encoding='utf-8', errors='replace', env=env, timeout=300)
                    rc2, alog = r.returncode, r.stdout + r.stderr
                except subprocess.TimeoutExpired:
                    rc2, alog = 124, ''
            checks = 'no capture, no check'
            png = out / 'capture.png'
            if png.exists():   # the same checks of the picture as run 1's stage 5, on this run's capture
                _, t = shadertool(str(COURSE), ['--check-image', str(png), '--spec', str(spec)], d / 'Build')
                m = re.search(r'[0-9]+ of [0-9]+ passing', t)
                checks = m.group(0) if m else 'no verdict'
            v = re.search(r'validation (on|off)', alog)
            print((f'run {again}: exit code {code_text(rc2)}; validation {v.group(1) if v else "?"}; {checks}; '
                   + seen(app, png, False).strip()).rstrip('; '))
    if name in ('reference-a', 'reference-b'):   # the captures the page's figures read (diagrams.py)
        shutil.copy(d / 'Output' / 'RunApps' / 'capture.png', HERE / f'{name}.png')
    shutil.rmtree(d, ignore_errors=True)


WORK.mkdir(parents=True, exist_ok=True)
for arg in sys.argv[2:]:
    if arg in ('a', 'b'):
        run(f'reference-{arg}', arg, None)
        for p in sorted((HERE / 'variants').glob(f'{arg}*.patch')):
            run(p.stem, arg, p)
    else:
        run(arg, arg[0], HERE / 'variants' / f'{arg}.patch')
