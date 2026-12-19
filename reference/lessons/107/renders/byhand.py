"""Lesson 107's two reference apps run by hand, as their READMEs say, each way RunApps does not run them: App A with
each --mistake; App A without its barrier to the check (variant a13) with the layer's debug printf switched on from
outside, to show that the synchronization checks still run beside it; App B as RunApps runs it and
with --guard, each with its three hot pixels' colours, then with --validation off. For each run: the exit code, what
the app logged about its findings, the layer's warnings (the
first line of each) and errors, and what shadertool says of the picture against the app's expected.spec (which expects
App A's run with --mistake count, and App B's without --guard).
    python byhand.py <your course folder> > byhand.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answers, the reference framework through refapp.py), not in your copy, so it does not ship (renders/.noship)."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp, shadertool
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
SRC = re.compile(r' +[A-Za-z]+\.cpp:[0-9]+$')
PRINTF = {'VK_KHRONOS_VALIDATION_ENABLES': 'VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT'}


def build(course, d, app, patch=''):
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d],
                   stdout=subprocess.DEVNULL)
    shutil.copy(f'{course}/Apps/107{app}/expected.spec', d)
    if patch and subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
        raise SystemExit('the patch does not apply')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], course)
    if code:
        raise SystemExit(f'{d} did not build:\n{text}')


def run(course, d, title, args, env=None):
    print(f'==== {title}: {" ".join(args)}')
    out = f'{d}/Output/byhand'
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', out, '--output_image', f'{out}/capture.png', *args],
                           cwd=f'{d}/Build', stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                           encoding='utf-8', errors='replace', env={**os.environ, **(env or {})})
    print(f'exit code {r.returncode}')
    log = r.stdout.splitlines()
    for l in log:
        if re.search(r'the draws read back|^[0-9:.]+ +INFO +Inspector +  |the shader printed', l):
            print(SRC.sub('', re.sub(r'^[0-9:.]+ +INFO +[A-Za-z]+ +', '', l)))
        elif re.match(r'^[0-9:.]+ +WARNING +Fireflies', l):
            print('the app warns: ' + SRC.sub('', re.sub(r'^[0-9:.]+ +WARNING +[A-Za-z]+ +', '', l)))
    warnings = [SRC.sub('', re.sub(r'^[0-9:.]+ +WARNING +Validation +', '', l)) for l in log
                if re.match(r'^[0-9:.]+ +WARNING +Validation', l)]
    print(f"the layer's warnings: {len(warnings)}")
    for w in warnings:
        print('  ' + w)
    errors = [l for l in log if re.match(r'^[0-9:.]+ +ERROR +Validation', l)]
    print(f"the layer's errors: {len(errors)}")
    for h in sorted(set(x for l in errors for x in re.findall(r'[A-Z_]+ hazard detected', l))):
        print('  ' + h)
    for l in log:
        if re.search(r'Instance created', l):
            print('the framework: ' + SRC.sub('', re.sub(r'^[0-9:.]+ +INFO +[A-Za-z]+ +', '', l)).strip())
    rc, text = shadertool(course, ['--check-image', f'{out}/capture.png', '--spec', f'{d}/expected.spec'], d)
    for l in text.splitlines():
        if re.search('FAILED|passing', l):
            print(re.sub(r'   Add --verbose.*', '', l.strip()))
    return f'{out}/capture.png'


if __name__ == '__main__':
    sys.stdout.reconfigure(line_buffering=True)
    C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
    os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
    for name in PRINTF:
        os.environ.pop(name, None)
    W = f'{SCRATCH_DIR}/byhand107'
    shutil.rmtree(W, ignore_errors=True)
    os.makedirs(W)

    a = f'{W}/a'
    build(C, a, 'a')
    run(C, a, 'App A', ['--frames', '2', '--mistake', 'count'])
    shutil.copy(run(C, a, 'App A', ['--frames', '2']), f'{W}/none.png')
    late = run(C, a, 'App A', ['--frames', '2', '--mistake', 'late'])
    # the field, 384 x 384 from (64, 0): how many of its pixels differ between no mistake and late
    one, two = (Image.open(p).convert('RGB').crop((64, 0, 448, 384)).tobytes() for p in (f'{W}/none.png', late))
    n = sum(1 for i in range(0, len(one), 3) if one[i:i + 3] != two[i:i + 3])
    print(f'the field with --mistake late against the field with none: {n} of {384 * 384} pixels differ')

    a13 = f'{W}/a13'
    build(C, a13, 'a', f'{HERE}/variants/a13-no-barrier-to-check.patch')
    run(C, a13, 'App A without its barrier to the check (variant a13), the layer\'s debug printf switched on from '
        'outside: VK_KHRONOS_VALIDATION_ENABLES=VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT',
        ['--frames', '2', '--mistake', 'count'], PRINTF)

    b = f'{W}/b'
    build(C, b, 'b')
    for args, said in ((['--frames', '2'], 'without --guard'), (['--frames', '2', '--guard'], 'with --guard')):
        im = Image.open(run(C, b, 'App B', args)).convert('RGB')
        for x, y in ((155, 232), (331, 320), (231, 476)):   # the three hot pixels of seed 110
            print(f'{said}, pixel ({x}, {y}) is rgb{im.getpixel((x, y))}, and the pixel to its left '
                  f'rgb{im.getpixel((x - 1, y))}')
    run(C, b, 'App B', ['--frames', '2', '--validation', 'off'])
    shutil.rmtree(W, ignore_errors=True)
