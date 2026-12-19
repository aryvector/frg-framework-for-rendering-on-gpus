#!/usr/bin/env python3
"""shipscan.py [NN ...]: answer lines in what ships to the learner, lessons/renders/NN/ in the course. The answer is
every statement line of 16 characters or more in sim/chunks.json and in the lesson's shaders/ (lines also found in the
shipped headers, or in a starting file the page hands out, the given_*), as leaks.py reads them; each line without a
trailing // comment, and a packed line also statement by statement. mutations.py is left out (C12: it ships, with the
README's warning). Prints each file with its lines; exit 1 if any."""
import json, re, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
B = Path(f'{REF_DIR}/lessons'); OUT = Path(f'{COURSE_DIR}/lessons/renders')
unq = lambda s: re.sub(r'\b[A-Za-z_]\w*::', '', re.sub(r'\s+', ' ', s)).rstrip(' {;')
# a trailing // comment is not part of the line (measure23.cpp's xMajor line was missed for its comment); "://" stays
cut = lambda s: re.sub(r'(?<=[;{})\s])\s*//.*$', '', s).strip()
# a packed line (several statements on one) is compared whole and statement by statement
def parts(s):
    s = cut(s)   # a for header's pieces ("for (int i = 0;") are not statements
    return [s] + ([p.strip() + ';' for p in s.split(';') if p.strip() and not re.match(r'for\s*\(', p.strip())]
                  if s.count(';') > 1 else [])
given = set()
for h in Path(f'{COURSE_DIR}/frg/include').rglob('*.hpp'):
    for l in h.read_text(encoding='utf-8', errors='replace').splitlines(): given.add(unq(l.strip()))
def stmt(s):
    return (len(s) >= 16 and not s.startswith(('//', '/*', '*', '#')) and not re.fullmatch(r'[{}();,\s]*', s)
            and (';' in s or re.match(r'(if|for|while|return|switch|case|else)\b', s)) and unq(s) not in given
            # a declaration the learner is handed (an in/out, a push-constant member, a uniform) is not an answer
            and not re.match(r'(layout\s*\(|(uniform|in|out|flat)\s)', s) and not re.fullmatch(r'(\w+\s+)+\w+(\[\d*\])?;', s))
names = sys.argv[1:] or sorted(p.name for p in OUT.iterdir() if p.is_dir())
bad = 0
for n in names:
    L, R = B / n, OUT / n
    if not R.is_dir(): continue
    ans = set()
    ch = L / 'sim' / 'chunks.json'
    if ch.exists():
        for files in json.loads(ch.read_text()).values():
            for code in files.values(): ans |= {p for l in code.splitlines() for p in parts(l) if stmt(p)}
    for f in (L / 'shaders').glob('*') if (L / 'shaders').is_dir() else []:
        ans |= {p for l in f.read_text(errors='replace').splitlines() for p in parts(l) if stmt(p)}
    # lines of a file the learner starts from (a colleague's shader, Step N's given lines) are not answers
    for f in sorted(R.rglob('*')):
        if not f.is_file() or f.name == 'mutations.py' or f.suffix in ('.png', '.bin', '.spv'): continue
        try: txt = f.read_text()
        except Exception: continue
        lines = {p for l in txt.splitlines() for p in parts(l)}
        hit = sorted(a for a in ans if a in lines)
        if hit:
            bad += 1; print(f'{n}/{f.relative_to(R)}: {len(hit)}'); [print('    ', h) for h in hit[:4]]
sys.exit(1 if bad else 0)
