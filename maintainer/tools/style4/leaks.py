#!/usr/bin/env python3
"""leaks.py NN: no line of the answer's code on the built page outside the held (press-and-hold) parts (TEACHING-STYLE-BRIEF.md,
"Each lesson" 5). Reads the code of every step from reference/lessons/NN/sim/chunks.json, drops from the built page
every held part (<details> opened by press-and-hold: When you are stuck, By-hand answers, hints; a Deeper, "Need a
reminder?" or "Why" box is not held and is read), and looks for each code
line of 16 characters or more (comments, braces and blank lines left out) in what is left. Prints each one found.
Exit 1 when any is found."""
import html, json, re, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
n = sys.argv[1]
L = Path(f'{REF_DIR}/lessons') / n
page = next(Path(f'{COURSE_DIR}/lessons').glob(f'{n}-*.html'))
text = page.read_text(encoding='utf-8')
# drop the held parts (press-and-hold: When you are stuck, By-hand answers, hints, "Compare with mine"), innermost first;
# a closed box that is not held (a Deeper box, a "Need a reminder?" box, a "Why ..." box) is open reading: keep its text
HELD = re.compile(r'\s*(The answer|Answer|Hint \d|A hint|Compare with mine|Questions, then my code)')
def one(m):
    tag, inner = m.group(1), m.group(2)
    s = re.match(r'\s*<summary[^>]*>(.*?)</summary>', inner, re.S)
    if 'frg-staged' in tag or (s and HELD.match(html.unescape(re.sub(r'<[^>]+>', '', s.group(1))))): return ''
    return inner[s.end():] if s else inner
while True:
    new = re.sub(r'(<details\b[^>]*>)((?:(?!<details\b).)*?)</details>', one, text, flags=re.S)
    if new == text: break
    text = new
text = html.unescape(re.sub(r'<[^>]+>', '', text))
flat = re.sub(r'\s+', ' ', text)
chunks = json.loads((L / 'sim' / 'chunks.json').read_text()) if (L / 'sim' / 'chunks.json').exists() else {}
# What the learner is given is not an answer: a line found in the shipped headers (a declaration, the template line),
# once qualifiers such as Class:: are dropped and a trailing { or ; is ignored, is left out.
unq = lambda s: re.sub(r'\b[A-Za-z_]\w*::', '', re.sub(r'\s+', ' ', s)).rstrip(' {;')
given = set()
for h in Path(f'{COURSE_DIR}/frg/include').rglob('*.hpp'):
    for l in h.read_text(encoding='utf-8', errors='replace').splitlines(): given.add(unq(l.strip()))
# The test frame (frg/tests/GpuSupport.hpp, GpuKit.hpp; taught in Lesson 52 Step 7) opens and closes every GPU test the
# same way: given, not an answer (coordinator, 8 December 2026).
given |= {unq(l) for l in ('FRG_REQUIRE_GPU();', 'const FRG::Test::ValidationWatch watch;',
                           'auto kit = FRG::Test::MakeKit();', 'FRG_CHECK_NO_VALIDATION_ERRORS(watch);')}
found = []
for step, files in chunks.items():
    for f, code in files.items():
        for line in code.splitlines():
            s = line.strip()
            if len(s) < 16 or s.startswith(('//', '/*', '*', '#include')) or re.fullmatch(r'[{}();,\s]*', s): continue
            s_flat = re.sub(r'\s+', ' ', s)
            if unq(s) in given: continue
            # a line of the body: a statement, or a condition. A function's head (its signature, wrapped or not) and a
            # bare name in a list are what the step's heading and the headers already show.
            if ';' not in s and not re.match(r'(if|for|while|return|switch|case|else)\b', s): continue
            if s_flat in flat: found.append((step, f, s))
for step, f, s in found:
    print(f'  step {step} {f}: on the page outside a held part: {s}')
print(f'Lesson {n}: {len(found)} answer lines outside the held parts')
sys.exit(1 if found else 0)
