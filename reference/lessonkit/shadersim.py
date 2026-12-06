#!/usr/bin/env python3
"""What a learner sees after each step of a shader lesson: the spec's checks and the picture, from real runs.

    python3 shadersim.py COURSE LESSON LESSONDIR

LESSONDIR/shaders/ holds the shader as it stands after each step: step-K.frag (and step-K.vert, step-K.comp ... when
the lesson writes those). LESSONDIR/shaders/args.txt, if present, is the shadertool argument template, e.g.
    --file {frag} --vert {vert}
(default "--file {frag}"); a step's missing file falls back to the latest earlier step's.
Each step is checked with the course's shadertool against shader-specs/lessonNN.spec (--verbose, so passing checks are
named too). The image the check rendered is kept as lessons/images/NN-step-K.png in the course. Output, in
LESSONDIR/sim/: step-K.txt, summary.json {K: passing, total, ok, failed, image}, chunks.json {K: {file: text}}.
"""
import json, os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

# Windows (from 3 December 2026): the course's shadertool.bat, run as the learner runs it (wintools.bat_env).
sys.path.insert(0, '/home/you/frgtools')
from wintools import bat_env

def run(course, lesson, ldir):
    course, lesson, ldir = Path(course).resolve(), int(lesson), Path(ldir)
    shaders = ldir / 'shaders'
    out = ldir / 'sim'; out.mkdir(exist_ok=True)
    spec = course / 'shader-specs' / f'lesson{lesson:02d}.spec'
    if not spec.exists(): raise SystemExit(f'no spec {spec}')
    template = (shaders / 'args.txt').read_text().strip() if (shaders / 'args.txt').exists() else '--file {frag}'
    steps = sorted({int(m.group(1)) for p in shaders.glob('step-*.*') if (m := re.match(r'step-(\d+)\.', p.name))})
    summary, chunks, latest = {}, {}, {}
    for k in steps:
        chunks[k] = {}
        for p in sorted(shaders.glob(f'step-{k}.*')):
            latest[p.suffix[1:]] = p
            chunks[k][p.name.replace(f'step-{k}', 'yours')] = p.read_text()
        w = Path(tempfile.mkdtemp(prefix='frgshader-'))
        args = template
        for ext, p in latest.items():
            shutil.copy(p, w / f'yours.{ext}')
            args = args.replace('{' + ext + '}', f'yours.{ext}')
        cmd = ['cmd', '/c', str(course / 'shadertool.bat'), *args.split(), '--check', str(spec), '--verbose']
        r = subprocess.run(cmd, cwd=w, capture_output=True, text=True, encoding='utf-8', errors='replace',
                           env=bat_env({'FRG_NO_RECORD': '1'}))
        text = r.stdout + r.stderr
        shown = text[text.index('Lesson '):] if 'Lesson ' in text else text
        (out / f'step-{k}.txt').write_text(shown)
        ok = re.findall(r'^  ok       (.+?)\s*$', text, re.M)
        failed = re.findall(r'^  FAILED   (.+?)\s*$', text, re.M)
        m = re.search(r'^  (\d+) of (\d+) passing', text, re.M)
        img = None
        if (w / '.frg_check.png').exists():
            img = f'{lesson:02d}-step-{k}.png'
            shutil.copy(w / '.frg_check.png', course / 'lessons' / 'images' / img)
        summary[k] = {'passing': int(m.group(1)) if m else None, 'total': int(m.group(2)) if m else None,
                      'ok': ok, 'failed': failed, 'image': img, 'listed': True}
        print(f'  step {k:2d}: {summary[k]["passing"]} of {summary[k]["total"]}' + ('' if img else '   (no image)'))
        shutil.rmtree(w)
    last = summary[steps[-1]]
    summary['final'] = last
    (out / 'final.txt').write_text((out / f'step-{steps[-1]}.txt').read_text())
    (out / 'summary.json').write_text(json.dumps(summary, indent=1))
    (out / 'chunks.json').write_text(json.dumps(chunks, indent=1))
    if last['passing'] != last['total']: print('  the last step does not pass every check')

if __name__ == '__main__':
    run(*sys.argv[1:4])
