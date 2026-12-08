#!/usr/bin/env python3
"""What a learner sees after each step of an app lesson: RunApps' five stages and the picture, from real runs.

    python3 appsim.py COURSE LESSON ANSWER OUT

ANSWER holds a/ and b/: each app's files as they sit in Apps/NNx (Source/main.cpp, Source/<Name>.hpp, Source/<Name>.cpp,
Source/Shaders/...), as the learner writes them, split into steps by marker lines, as simulate.py's are:
    //@@ step 9          the lines that follow are written in step 9
    //@@ step 9 until 11 written in step 9, and replaced in step 11 (a stand-in, until the real code)
    //@@ end             back to lines that are always there (includes)
A file with no line yet at a step is absent at that step, as it is for a learner who has not made it. Marker lines never
reach the build.

The runs happen on one scratch copy of the course with the reference framework as "your" framework (refimpl.cpp, as
src/Reference/Reference.cpp), through the course's real RunApps.bat. Outputs in OUT: step-K.txt (RunApps' output), final.txt
(the last step's), final_a.txt and final_b.txt, chunks.json {K: {Apps/NNx/path: text}}, summary.json {K: {app: true,
app_id, stage, stages, passing, total, ok, failed, image}, final, final_a, final_b}; the pictures go to the course's
lessons/images/NNx-step-K.png.
"""
import json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

# Windows (from 3 December 2026): the course's RunApps.bat, run as the learner runs it (wintools.bat_env).
sys.path.insert(0, '/home/you/frgtools')
from wintools import bat_env

BUNDLE = Path(__file__).resolve().parent.parent


def split(text):
    """[(first step or None, last step + 1 or None, line)], in order, from a marked file."""
    out, cur = [], (None, None)
    for line in text.splitlines(keepends=True):
        m = re.match(r'\s*//@@ step (\d+)(?: until (\d+))?\s*$', line)
        if m: cur = (int(m.group(1)), int(m.group(2)) if m.group(2) else None); continue
        if re.match(r'\s*//@@ end\s*$', line): cur = (None, None); continue
        out.append((cur[0], cur[1], line))
    return out


def present(s, u, k):
    return (s is None or s <= k) and (u is None or k < u)


def at_step(parts, k):
    """The file as it stands after step k; None while no step's line is in it yet."""
    if not any(s is not None and present(s, u, k) for s, u, _ in parts): return None
    return ''.join(line for s, u, line in parts if present(s, u, k))


def run(course, lesson, answer, out):
    """ANSWER holds a/ and b/, each the app's files as they sit in Apps/NNx (Source/main.cpp, Source/Name.hpp,
    Source/Name.cpp, Source/Shaders/...), marked by step. Part 3's steps are numbered on through both apps: every step
    belongs to the one app whose files it marks, and RunApps runs that app after it."""
    course, lesson, answer, out = Path(course).resolve(), int(lesson), Path(answer), Path(out)
    out.mkdir(parents=True, exist_ok=True)
    n2 = f'{lesson:02d}'
    w = Path(tempfile.mkdtemp(prefix='frgapp-')) / 'course'
    w.mkdir()
    def skip(d, names):   # no build or output folders, no lesson pages
        d = Path(d)
        if d == course: return [x for x in names if x == 'lessons']
        if d == course / 'frg': return [x for x in names if x == 'build']
        if d == course / 'Apps': return [x for x in names if x == '.frg']
        if d.parent == course / 'Apps': return [x for x in names if x in ('Build', 'Output')]
        return []
    shutil.copytree(course, w, ignore=skip, dirs_exist_ok=True)
    for h in (BUNDLE / 'engine_reference' / 'include').rglob('*.hpp'): shutil.copy(h, w / 'frg' / 'include' / h.relative_to(BUNDLE / 'engine_reference' / 'include'))
    for c in (w / 'frg' / 'src').rglob('*.cpp'): c.unlink()
    # The whole reference as one file: RunApps.bat compiles the framework whole on every run, so fastref's pieces
    # (cut with g++) would save nothing.
    (w / "frg" / "src" / "Reference").mkdir(exist_ok=True)   # RunApps.bat compiles the module folders, src/*/*.cpp
    shutil.copy(BUNDLE / 'engine_reference' / 'refimpl.cpp', w / 'frg' / 'src' / 'Reference' / 'Reference.cpp')
    files = {}                                       # (app, relative path) -> marked parts
    for x in ('a', 'b'):
        if not (answer / x).is_dir(): continue
        for p in sorted((answer / x).rglob('*')):
            if p.is_file(): files[(x, p.relative_to(answer / x).as_posix())] = split(p.read_text())
        if not (w / 'Apps' / f'{n2}{x}').is_dir(): raise SystemExit(f'Apps/{n2}{x} is not in the course (README.md, expected.spec)')
        for p in (w / 'Apps' / f'{n2}{x}' / 'Source').rglob('*') if (w / 'Apps' / f'{n2}{x}' / 'Source').exists() else []:
            if p.is_file(): p.unlink()                # the learner starts with no Source files
    steps = sorted({v for parts in files.values() for s, u, _ in parts for v in (s, u) if v is not None})
    owner = {}
    for (x, _), parts in files.items():
        for s, u, _ in parts:
            for v in (s, u):
                if v is None: continue
                if owner.setdefault(v, x) != x: raise SystemExit(f'step {v} marks lines of both apps')
    # RunApps.bat calls shadertool.bat by its bare name, from the course folder: a learner's prompt finds it there; a
    # shell with NoDefaultCurrentDirectoryInExePath set (this one) does not.
    env = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
    summary, chunks = {}, {}
    for k in [0] + steps:
        x = owner.get(k, 'a')
        chunks[k] = {}
        for (xa, rel), parts in files.items():
            now = at_step(parts, k)
            target = w / 'Apps' / f'{n2}{xa}' / rel
            if now is None:
                target.unlink(missing_ok=True)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                if not target.exists() or target.read_text() != now: target.write_text(now)
                if any(s == k or u == k for s, u, _ in parts): chunks[k][f'Apps/{n2}{xa}/{rel}'] = now   # the whole file, as it now stands
        r = subprocess.run(['cmd', '/c', str(w / 'RunApps.bat'), f'{n2}{x}'], cwd=w, capture_output=True, text=True,
                           encoding='utf-8', errors='replace', env=env)
        # the scratch folder holds the account name: cut it in both spellings the tools print (C:\... and C:/...)
        text = (r.stdout + r.stderr).replace(str(w) + '\\', '').replace(w.as_posix() + '/', '')
        (out / f'step-{k}.txt').write_text(text)
        stages = re.findall(r'^\[(\d)/5\]', text, re.M)
        reached = int(stages[-1]) if stages else 0
        done = 'All five stages passed' in text
        m = re.search(r'^\s*(\d+) of (\d+) passing', text, re.M)
        ok = re.findall(r'^\s+ok\s{2,}(.+?)\s*$', text, re.M)
        failed = re.findall(r'^\s+FAILED\s{2,}(.+?)\s*$', text, re.M)
        img = None
        png = w / 'Apps' / f'{n2}{x}' / 'Output' / 'RunApps' / 'capture.png'
        if reached >= 5 and png.exists():
            img = f'{n2}{x}-step-{k}.png'
            shutil.copy(png, course / 'lessons' / 'images' / img)
        summary[k] = {'app': True, 'app_id': x, 'stage': reached, 'stages': 5 if done else reached - 1,
                      'passing': int(m.group(1)) if m else 0, 'total': int(m.group(2)) if m else None, 'ok': ok,
                      'failed': failed, 'image': img, 'done': done, 'listed': True}
        print(f'  step {k:2d} ({n2}{x}): ' + ('all five stages' if done else f'stopped at stage {reached}') +
              (f', {summary[k]["passing"]} of {summary[k]["total"]} image checks' if m else ''), flush=True)
    for x in ('a', 'b'):
        mine = [k for k in steps if owner[k] == x]
        if not mine: continue
        summary[f'final_{x}'] = summary[mine[-1]]
        (out / f'final_{x}.txt').write_text((out / f'step-{mine[-1]}.txt').read_text())
        if not summary[mine[-1]]['done']: print(f'  app {n2}{x}: its last step does not pass all five stages')
    last = summary[steps[-1]]
    summary['final'] = last
    (out / 'final.txt').write_text((out / f'step-{steps[-1]}.txt').read_text())
    (out / 'summary.json').write_text(json.dumps(summary, indent=1))
    (out / 'chunks.json').write_text(json.dumps(chunks, indent=1))
    shutil.rmtree(w.parent, ignore_errors=True)


if __name__ == '__main__':
    run(*sys.argv[1:5])
