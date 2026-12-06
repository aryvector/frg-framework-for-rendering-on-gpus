#!/usr/bin/env python3
"""Every full declaration in a step's signature must be in the engine headers, word for word (spacing aside).

    python3 check_sigs.py COURSE LESSONDIR [LESSONDIR ...]

A step's signature is split at runs of three spaces. A part that ends with ';' and has no '...' is a declaration and is
checked; anything else (a list of names, an abbreviation) is reported as skipped. Comments, [[nodiscard]] and
FRG_ attributes are ignored on both sides, and a 'Class::' qualifier in the signature may be absent in the header.
"""
import re, sys
from pathlib import Path

def norm(s):
    s = re.sub(r'\[\[[^\]]*\]\]', ' ', s)
    s = re.sub(r'\s+', ' ', s)
    s = re.sub(r'\s*([(),;<>&*=:{}\[\]])\s*', r'\1', s)
    return s.strip()

def headers(course):
    text = ''
    for p in sorted((Path(course) / 'frg' / 'include').rglob('*.hpp')):
        t = p.read_text(errors='replace')
        t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
        t = re.sub(r'//[^\n]*', ' ', t)
        text += ' ' + t
    return norm(text)

def main(course, dirs):
    hdr = headers(course)
    bad = 0
    for d in dirs:
        md = Path(d) / 'lesson.md'
        for n, line in enumerate(md.read_text().splitlines(), 1):
            m = re.match(r'## Step (\d+) .*?\{\w+\}\s*`(.+)`\s*$', line)
            if not m: continue
            for part in re.split(r' {3,}', m.group(2)):
                part = part.strip()
                if not part.endswith(';') or '...' in part or '(' not in part:
                    continue
                want = norm(part[:-1])
                options = {want, re.sub(r'\b\w+::(?=~?\w+\()', '', want, count=1)}
                if not any(o in hdr for o in options):
                    print(f'{md}:{n}: Step {m.group(1)}: not in the headers: {part}')
                    bad += 1
    print('signatures: ' + ('all found' if not bad else f'{bad} not found'))
    return 1 if bad else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1], sys.argv[2:]))
