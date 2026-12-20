"""plaincheck.py OLD.md NEW.md: what a prose-only rewrite of a lesson.md must keep (brief D, 20 December 2026).

    python maintainer/tools/plaincheck.py work/backups/x/26.lesson.md reference/lessons/26/lesson.md
    python maintainer/tools/plaincheck.py --selftest

Compares the two files' structure line for line and their prose's tokens as multisets. Prints every difference and
exits 1 if any; prints "plaincheck: same" and exits 0 if none.
  structure  the header, headings, @ directive lines, table rows, code blocks and 4-space indents, in order
  tokens     in the prose: code spans, numbers, links, {{term}} and [[term]] markup, "quoted text", **bold labels**
A list made from a sentence moves tokens around but keeps them, so it passes; a number or a link dropped, or a quote
reworded, fails. Words in prose may change freely: whether the meaning survived is a reader's check, not this one's.
"""
import re
import sys
from collections import Counter
from pathlib import Path

TOKEN = re.compile(r'``.*?``|`[^`]*`|\{\{[^}]*\}\}|\[\[[^\]]*\]\]|\[[^\][]*\]\([^)]*\)|"[^"]*"|\*\*[^*]+\*\*'
                   r'|(?<![\w.])-?\d(?:[\d,]*\d)?(?:\.\d+)?%?')


def split(text):
    """(structure lines, prose token counter)."""
    structure, prose, code, started, rows = [], [], False, False, False
    for line in text.splitlines():
        if line.startswith('#'):
            started = True
        if line.startswith(('@', '#')) and not code:
            rows = line.startswith(('@tests', '@why'))  # "name | what" lines up to the next @ or # line
        if line.lstrip().startswith('```'):
            code = not code
            structure.append(line)
        elif not started or code or rows or line.startswith(('@', '|', '#', '    ')) or line.lstrip().startswith('|'):
            structure.append(line)
        else:
            prose.append(line)
    # prose lines are joined first, so a code span or a quote broken across two lines is one token
    joined = ' '.join(prose)
    tokens = Counter(re.sub(r'\s+', ' ', t) for t in TOKEN.findall(joined))
    return structure, tokens


def compare(old, new):
    so, to = split(old)
    sn, tn = split(new)
    faults = []
    if so != sn:
        for i, (a, b) in enumerate(zip(so, sn)):
            if a != b:
                faults.append('structure differs at structure line %d:\n  old: %s\n  new: %s' % (i + 1, a, b))
                break
        else:
            faults.append('structure: %d lines before, %d after' % (len(so), len(sn)))
    for t in sorted((to - tn).keys()):
        faults.append('lost:  %s  (x%d)' % (t, (to - tn)[t]))
    for t in sorted((tn - to).keys()):
        faults.append('added: %s  (x%d)' % (t, (tn - to)[t]))
    return faults


def selftest():
    old = '# H\nThe `x` is 3.5, see [L](lesson:2) and {{w|k|f|d}}: "a: b". **Bold.** Long text here.\n@seen\n'
    assert compare(old, old) == []
    ok = '# H\n**Bold.** See [L](lesson:2). The `x` is 3.5,\nand {{w|k|f|d}}: "a: b". Text.\n@seen\n'
    assert compare(old, ok) == [], compare(old, ok)
    bad = '# H\nThe `x` is 3.6, see [L](lesson:3) and {{w|k|f|d}}: "a, b". **Bold.**\n@seen x\n'
    f = compare(old, bad)
    assert len([x for x in f if x.startswith('lost')]) == 3 and f[0].startswith('structure'), f
    print('selftest ok')


def main(argv):
    if argv == ['--selftest']:
        return selftest()
    old, new = (Path(a).read_text(encoding='utf-8') for a in argv)
    faults = compare(old, new)
    print('\n'.join(faults) if faults else 'plaincheck: same')
    sys.exit(1 if faults else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
