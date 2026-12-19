"""Lesson 107, Steps 7 and 13: the layer's GPU-assisted validation switched on from outside (VK_LAYER_GPUAV_ENABLE=1).
App A made without drawIndirectFirstInstance (variants/a37-no-first-instance-feature.patch), and App A as it is, each
run by hand as RunApps runs App A otherwise: --frames 2 --mistake count. For each run: the exit code, the layer's
errors (each different one once, with how many times it came), and what the framework said at the end. Then App B with
the fireflies' buffer address forced 4 bytes past a multiple of 64 (offset.py's edit), as it is and with the fireflies
not rounded up (variant b28), each run the same way with --frames 2: the GPU-assisted checks compare each load's
address with its Aligned operand (VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315). An address in an error is printed
as 0x... and its last hex digit: the rest varies from run to run.
    python gpuav.py <your course folder> > gpuav.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answers, the reference framework through refapp.py), not in your copy, so it does not ship (renders/.noship)."""
import collections, glob, os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp, shadertool
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
sys.path.insert(0, HERE)
from offset import skew

STAMP = re.compile(r'^[0-9:.]+ +')
SRC = re.compile(r' +[A-Za-z]+\.cpp:[0-9]+$')


def build(course, d, app, patch):
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d],
                   stdout=subprocess.DEVNULL)
    shutil.copy(f'{course}/Apps/107{app}/expected.spec', d)
    if patch and subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d).returncode:
        print('the patch does not apply')
        return False
    return True


def run_app(course, d, args):
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], course)
    if code:
        print('did not build')
        return None, []
    out = f'{d}/Output/gpuav'
    os.makedirs(out)
    env = {**os.environ, 'VK_LAYER_GPUAV_ENABLE': '1'}
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', out, '--output_image', f'{out}/capture.png', *args],
                           cwd=f'{d}/Build', stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                           encoding='utf-8', errors='replace', env=env)
    print(f'exit code {r.returncode}')
    return r.returncode, r.stdout.splitlines()


def errors(log):
    """Each ERROR Validation line with the line after it."""
    return [(i, SRC.sub('', re.sub(r'^[0-9:.]+ +ERROR +Validation +', '', l))) for i, l in enumerate(log)
            if re.match(r'^[0-9:.]+ +ERROR +Validation', l)]


def finish(log, words):
    for l in log:
        if re.search(words, l):
            print(SRC.sub('', re.sub(r'^[0-9:.]+ +[A-Z]+ +[A-Za-z]+ +', '', l)))


def run_a(course, work, name, patch):
    d = f'{work}/{name}'
    print(f'==== {name}, VK_LAYER_GPUAV_ENABLE=1: --frames 2 --mistake count')
    if not build(course, d, 'a', patch):
        return
    code, log = run_app(course, d, ['--frames', '2', '--mistake', 'count'])
    if code is None:
        return
    errs = errors(log)
    print(f"the layer's errors: {len(errs)}")
    counted = collections.Counter((m, log[i + 1].strip() if i + 1 < len(log) else '') for i, m in errs)
    for (m, nxt), n in sorted(counted.items()):
        print(f'{n:7d} {m}\n           {nxt}')
    for l in log:
        if re.match(r'^[0-9:.]+ +WARNING +Validation +vkCreateInstance', l):
            print('a warning: ' + SRC.sub('', re.sub(r'^[0-9:.]+ +WARNING +Validation +', '', l)))
    finish(log, 'the draws read back|Finished:|The validation layer reported')
    for p in sorted(glob.glob(f'{d}/Output/gpuav/*.txt')):
        with open(p, encoding='utf-8', errors='replace') as f:
            for l in f:
                if 'validation errors' in l:
                    print("the run's summary: " + l.strip())
    rc, text = shadertool(course, ['--check-image', f'{d}/Output/gpuav/capture.png', '--spec', f'{d}/expected.spec'], d)
    for l in text.splitlines():
        if re.search('FAILED|passing', l):
            print(re.sub(r'   Add --verbose.*', '', l.strip()))


def run_b(course, work, name, by, patch):
    d = f'{work}/{name}'
    print(f'==== {name}, VK_LAYER_GPUAV_ENABLE=1: --frames 2')
    if patch:
        with open(patch, encoding='utf-8') as f:
            print(f.readline().rstrip())
    if not build(course, d, 'b', patch):
        return
    skew(f'{d}/Source/Fireflies.cpp', by)
    code, log = run_app(course, d, ['--frames', '2'])
    if code is None:
        return
    finish(log, 'offset.py:')
    errs = errors(log)
    print(f"the layer's errors: {len(errs)}")
    masked = collections.Counter(re.sub(r'0x[0-9a-f]*([0-9a-f])\b', r'0x...\1', m) for _, m in errs)
    for m, n in sorted(masked.items()):
        print(f'{n:7d} {m}')
    for v, n in sorted(collections.Counter(x for l in log for x in re.findall(r'VUID-[A-Za-z0-9_-]*', l)).items()):
        print(f'{n:7d} {v}')
    at = collections.Counter(re.sub(r'.*[/\\]Source[/\\]', '    at Source/', l).replace('\\', '/').rstrip()
                             for l in log if 'Shader validation error occurred at' in l)
    for a, n in sorted(at.items()):
        print(f'{n:7d} {a}')
    finish(log, 'Finished:|The validation layer reported')


if __name__ == '__main__':
    sys.stdout.reconfigure(line_buffering=True)
    C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
    os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
    W = f'{SCRATCH_DIR}/gpuav107'
    shutil.rmtree(W, ignore_errors=True)
    os.makedirs(W)
    run_a(C, W, 'a37-no-first-instance-feature', f'{HERE}/variants/a37-no-first-instance-feature.patch')
    run_a(C, W, 'reference-a', '')
    run_b(C, W, 'reference-b-skew-4', 4, '')
    run_b(C, W, 'b28-not-rounded-skew-4', 4, f'{HERE}/variants/b28-not-rounded.patch')
    shutil.rmtree(W, ignore_errors=True)
