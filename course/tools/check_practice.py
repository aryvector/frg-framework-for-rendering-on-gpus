#!/usr/bin/env python3
"""Checks the frame-debugger practice program, and makes the pictures its exercise page shows.

    python tools/check_practice.py                  build, render every mistake, check the claims the page makes
    python tools/check_practice.py --write-images   the same, then save the page's pictures (compressed PNGs)

The page promises three things, and this checks each one on the course's software device:
  * every mistake changes the picture - at least 1% of pixels differ from the correct frame, so it can be seen;
  * none of them is reported by the validation layer - --validate prints "validation: 0 messages";
  * that zero means something: the same run with a planted misuse (dynamic rendering left disabled) reports errors.
A layer without a messenger of its own printed nothing even for the misuse; that is why the last check exists.
"""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import msvc

ROOT = Path(__file__).resolve().parent.parent
HERE = ROOT / 'practice' / 'frame-debugger'
BUGS = range(1, 9)


def build(source, out):
    """cl, as build.bat builds it, found as FindCompiler.bat finds it (tools/msvc.py); out without .exe."""
    env = msvc.env()
    if env is None: return False, 'no Visual Studio compiler found'
    sdk = os.environ['VULKAN_SDK']
    r = subprocess.run([msvc.tool('cl'), '/nologo', '/std:c++20', '/EHsc', '/O1', '/w', '/I', str(HERE), '/I', os.path.join(sdk, 'Include'),
                        str(source), f'/Fe:{out}.exe', f'/Fo:{out}.obj', '/link', os.path.join(sdk, 'Lib', 'vulkan-1.lib')],
                       capture_output=True, text=True, errors='replace', cwd=out.parent, env=env)
    return r.returncode == 0, r.stdout + r.stderr


def main():
    from PIL import Image
    import numpy as np
    work = Path(tempfile.mkdtemp(prefix='frg-practice-'))
    env = dict(os.environ)          # the device the environment names (VK_DRIVER_FILES): lavapipe, for repeatable pictures
    faults = []
    ok, err = build(HERE / 'Practice.cpp', work / 'practice')
    if not ok: print("  practice: does not build:\n    " + err[:500]); return 1

    def run(exe, *args):
        return subprocess.run([f'{exe}.exe', *args], capture_output=True, text=True, env=env, timeout=120)

    frames = {}
    for bug in [0, *BUGS]:
        r = run(work / 'practice', '--bug', str(bug), '--out', str(work / f'bug{bug}.png'), '--validate')
        if r.returncode: faults.append(f"  --bug {bug} failed: {r.stderr.strip()[:200]}"); continue
        m = re.search(r'validation: (\d+) messages', r.stdout)
        if not m or m.group(1) != '0': faults.append(f"  --bug {bug}: the validation layer reported something:\n    " + r.stdout[:300])
        frames[bug] = np.asarray(Image.open(work / f'bug{bug}.png').convert('RGB')).astype(int)
    differ = {}
    if 0 in frames:
        for bug in BUGS:
            if bug in frames:
                differ[bug] = (np.abs(frames[bug] - frames[0]).sum(axis=2) > 24).mean() * 100
                if differ[bug] < 1.0: faults.append(f"  --bug {bug} changes only {differ[bug]:.1f}% of the picture: too little to see")

    planted = (HERE / 'Practice.cpp').read_text(encoding='utf-8').replace('v13.dynamicRendering = VK_TRUE; ', '')
    (work / 'Planted.cpp').write_text(planted, encoding='utf-8')
    ok, err = build(work / 'Planted.cpp', work / 'planted')
    if not ok: faults.append("  the planted misuse does not build: " + err[:200])
    else:
        r = run(work / 'planted', '--out', str(work / 'planted.png'), '--validate')
        # The misuse may stop the program before its count line; the messages printed on the way are the evidence.
        # Every message is printed as "validation: <the layer's words>"; the closing count line is not one of them.
        reported = len([l for l in r.stdout.splitlines() if l.startswith('validation: ') and not re.fullmatch(r'validation: \d+ messages', l)])
        if reported == 0: faults.append("  --validate stayed silent about a planted misuse: its zeros prove nothing")

    if '--write-images' in sys.argv and not faults:
        images = HERE / 'images'; images.mkdir(exist_ok=True)
        for bug in [0, *BUGS]:
            Image.open(work / f'bug{bug}.png').convert('RGB').save(images / ('correct.png' if bug == 0 else f'bug{bug}.png'), optimize=True)
    print(f"  practice: {len(frames)} frames rendered; every mistake visible ("
          + ', '.join(f'{b}: {d:.1f}%' for b, d in differ.items()) + f"); validation silent on all; planted misuse reported; {len(faults)} faults")
    for f in faults: print(f)
    shutil.rmtree(work, ignore_errors=True)
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())
