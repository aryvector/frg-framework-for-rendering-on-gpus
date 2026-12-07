#!/usr/bin/env python3
"""Prose rules every lesson must keep. Exit status 1 if any page breaks one.

"In one line" summaries were the house style once and were removed from all 71 lessons
that had them (131 in all), replaced by explanations that build understanding. This
keeps them from creeping back in.
"""
import re

def session_positions():
    """Each lesson's (part, chapter, session) from the syllabus — the single source of truth."""
    from pathlib import Path as _P
    syl = _P('docs/SYLLABUS.md').read_text(); pos = {}
    for p in re.split(r'\n## Part ', syl)[1:]:
        pn = int(p[0])
        for c in re.split(r'\n### Chapter ', p)[1:]:
            for i, n in enumerate((int(x) for x in re.findall(r'^\| (\d+) \|', c, re.M)), 1): pos[n] = (pn, int(c[0]), i)
    return pos

import sys, time
from pathlib import Path

def read_page(f):
    """f's text. While lesson.py replaces a page, Windows refuses to open it for a moment (PermissionError): try again,
    for up to 10 s."""
    for i in range(50):
        try: return f.read_text()
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)

RULES = [("an 'In one line' summary", re.compile(r'In one line'))]

def page_rules(f, s):
    """The conventions every lesson and maths day keeps, so the tree, the Hub's filter and
    the tabs stay consistent as lessons are added."""
    out = []
    if f.parent.name == 'lessons':
        n = f.name.split('-')[0]          # every digit: lessons reach 100
        eb = re.search(r'<div class="eyebrow">([^<]*)</div>', s)
        kind = eb.group(1).split('·')[-1].strip() if eb else ''
        if kind not in ('Engine', 'Shader', 'Engine and shader', 'Testing'):
            out.append(f"{f}: its eyebrow does not say Engine, Shader, Engine and shader, or Testing")
        pn, ch, se = session_positions()[int(n)]
        if f'<span>Lesson {n} · Part {pn} · Chapter {ch} · Session {se}</span>' not in s:
            out.append(f"{f}: its top line should read 'Lesson {n} · Part {pn} · Chapter {ch} · Session {se}', as the syllabus places it")
        eb = re.search(r'class="eyebrow">([^<]*)', s)
        if eb and not eb.group(1).startswith(f'Part {pn} · Chapter {ch} · '):
            out.append(f"{f}: its label should begin 'Part {pn} · Chapter {ch} · '")
        if not re.search(rf'<span>Lesson {n} · Part \d · Chapter \d · ', s): out.append(f"{f}: its top line does not begin 'Lesson {n} · Part N · Chapter N'")
        h1 = re.sub(r'<[^>]+>', '', (re.search(r'<h1>(.*?)</h1>', s, re.S) or [None, ''])[1])
        title = (re.search(r'<title>([^<]*)</title>', s) or [None, ''])[1]
        if kind.startswith('Engine'):
            if 'Engine: ' not in h1: out.append(f"{f}: an engine lesson whose heading lacks 'Engine: '")
            if not re.match(rf'{n}\. Engine: ', title): out.append(f"{f}: an engine lesson whose tab does not begin '{n}. Engine: '")
        elif 'Engine: ' in h1 or 'Engine: ' in title: out.append(f"{f}: a shader lesson titled 'Engine: '")
    elif f.parent.name == 'math-weekends':
        k = re.match(r'M(\d+)', f.name).group(1)
        if not re.search(rf'<span>M{k} · Part \d · Chapter \d · Maths day</span>', s): out.append(f"{f}: its top line does not begin 'M{k} · Part N · Chapter N'")
    return out

if __name__ == '__main__':
    faults = []
    for f in sorted(list(Path('lessons').glob('*.html')) + list(Path('math-weekends').glob('*.html'))):
        s = read_page(f)
        for name, rx in RULES:
            n = len(rx.findall(s))
            if n: faults.append(f"{f}: {n} x {name}")
        faults += page_rules(f, s)
    # How far the harder-problem rewrite has got: answers with a hint, then the full answer.
    staged = total = 0
    for f in sorted(Path('lessons').glob('*.html')):
        s = read_page(f); i = s.find('Harder problems</span>')
        if i < 0: continue
        seg = s[i:]; total += seg.count('<div class="practice-q">H'); staged += seg.count('<div class="frg-hint">')
    print(f"  harder problems with a hint and a full answer: {staged} of {total}")
    if staged != total:     # every harder problem opens in two holds: a hint, then the full answer
        for f in sorted(Path('lessons').glob('*.html')):
            s = read_page(f); i = s.find('Harder problems</span>')
            if i < 0: continue
            seg = s[i:]; n, h = seg.count('<div class="practice-q">H'), seg.count('<div class="frg-hint">')
            if n != h: faults.append(f"{f}: {n - h} harder problem(s) without a hint and full answer")
    print(f"  prose rules on {len(list(Path('lessons').glob('*.html'))) + len(list(Path('math-weekends').glob('*.html')))} pages: {len(faults)} faults")
    for x in faults: print("    " + x)
    sys.exit(1 if faults else 0)
