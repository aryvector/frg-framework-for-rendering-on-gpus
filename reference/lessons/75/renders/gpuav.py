"""Lesson 75: the addresses not rounded up, seen by the layer's GPU-assisted validation. Each app as offset.py makes it
(the buffer's address forced SKEW bytes past a multiple of 16, offset.py's own edit), built with the reference
framework and run by hand as RunApps runs it, but with GPU-assisted validation switched on from outside
(VK_LAYER_GPUAV_ENABLE=1) and 2 frames. The GPU-assisted checks see each shader's loads and stores through an address,
and compare the address with the instruction's Aligned operand (VUID-RuntimeSpirv-PhysicalStorageBuffer64-06315). For
each run: the exit code, where offset.py says the data went, the layer's errors (each different one once, with how many
times it came; an address printed as 0x... and its last hex digit: the rest varies from run to run), the VUID, where
in the shaders, and what the framework said at the end.
    python gpuav.py <your course folder> > gpuav.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answer, the reference framework), not in your copy, so it does not ship (renders/.noship); gpuav.out ships."""
import collections, os, re, shutil, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from wintools import Lock
from refapp import refapp
from offset import HERE, Prepare, Unpath, OffsetLines
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

STRIP = lambda l: re.sub(r' +[A-Za-z]+\.cpp:[0-9]+$', '', l)


def Report(log, d):
    log = Unpath(log, d)
    sys.stdout.write(OffsetLines(log))
    errors = [STRIP(re.sub(r'^[0-9:.]+ +ERROR +Validation +', '', l)) for l in log.splitlines()
              if re.match(r'^[0-9:.]+ +ERROR +Validation', l)]
    print(f"the layer's errors: {len(errors)}")
    for text, n in sorted(collections.Counter(re.sub(r'0x[0-9a-f]*([0-9a-f])\b', r'0x...\1', e) for e in errors).items()):
        print(f'{n:7d} {text}')
    for text, n in sorted(collections.Counter(re.findall(r'VUID-[A-Za-z0-9_-]*', log)).items()):
        print(f'{n:7d} {text}')
    at = [re.sub(r'.*Source[/\\]', '    at Source/', l).replace('\\', '/') for l in log.splitlines()
          if 'Shader validation error occurred at' in l]
    for text, n in sorted(collections.Counter(at).items()):
        print(f'{n:7d} {text}')
    for l in log.splitlines():
        if re.search(r'Finished:|The validation layer reported', l):
            print(STRIP(re.sub(r'^[0-9:.]+ +[A-Z]+ +[A-Za-z]+ +', '', l)))


if __name__ == '__main__':
    sys.stdout.reconfigure(line_buffering=True)
    course = sys.argv[1]
    work = Path(f'{SCRATCH_DIR}/gpuav75')
    shutil.rmtree(work, ignore_errors=True)
    sdk = os.environ['VULKAN_SDK']
    env = {**os.environ, 'VK_LAYER_GPUAV_ENABLE': '1', 'PATH': sdk + '\\Bin;' + os.environ['PATH']}
    for name, app, skew, patch in [('reference-a-skew-4', 'a', 4, ''),
                                   ('a23-pool-not-rounded-skew-4', 'a', 4, 'a23-pool-not-rounded'),
                                   ('reference-b-skew-4', 'b', 4, ''),
                                   ('b16-soup-not-rounded-skew-4', 'b', 4, 'b16-soup-not-rounded'),
                                   ('b16-soup-not-rounded-skew-8', 'b', 8, 'b16-soup-not-rounded')]:
        print(f'==== {name}, VK_LAYER_GPUAV_ENABLE=1: --frames 2')
        d = Prepare(work, name, app, skew, HERE / 'variants' / (patch + '.patch') if patch else '', course)
        if d is None: continue
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, text = refapp(d, ['--build-only'], course)
            if code: print('did not build'); continue
            out = d / 'Output' / 'gpuav'
            out.mkdir(parents=True)
            r = subprocess.run([str(d / 'Build' / 'app.exe'), '--output_folder', str(out), '--output_image',
                                str(out / 'capture.png'), '--frames', '2'], cwd=d / 'Build', env=env,
                               capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=600)
        print(f'exit code {r.returncode if r.returncode < 2 ** 31 else r.returncode - 2 ** 32}')
        Report(r.stdout + r.stderr, d)
    shutil.rmtree(work, ignore_errors=True)
    print('gpuav exit 0')
