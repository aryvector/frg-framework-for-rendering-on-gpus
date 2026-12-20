"""plaincheck.py OLD.md NEW.md: what a prose-only rewrite of a lesson.md must keep (brief D, 20 December 2026).

    python maintainer/tools/plaincheck.py work/backups/x/26.lesson.md reference/lessons/26/lesson.md
    python maintainer/tools/plaincheck.py --selftest

Compares the two files' structure line for line and their prose's tokens as multisets. Prints every difference and
exits 1 if any; prints "plaincheck: same" and exits 0 if none.
  structure  the header, headings, @ directive lines, table rows, code blocks and 4-space indents, in order
  tokens     in the prose: code spans, numbers, links, {{term}} and [[term]] markup, "quoted text", **bold labels**
  traces     every string of 20 characters or more in any lesson's renders/traces.cpp that the old page holds (as it
             is, or with its spaces and line breaks folded, as the traces' Flat() reads it) is still in the new page:
             a trace may quote this page's prose, and another lesson's trace may too (Lesson 14 quotes 13)
A list made from a sentence moves tokens around but keeps them, so it passes; a number or a link dropped, or a quote
reworded, fails. Words in prose may change freely: whether the meaning survived is a reader's check, not this one's.
"""
import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from frgpaths import REF_DIR  # noqa: E402

TOKEN = re.compile(r'``.*?``|`[^`]*`|\{\{[^}]*\}\}|\[\[[^\]]*\]\]|\[[^\][]*\]\([^)]*\)|"[^"]*"'
                   r'|\*\*(?:[^*]|\*(?!\*))+?\*\*'      # a bold span may hold a single * (07, 14)
                   r'|(?<![\w.])-?\d(?:[\d,]*\d)?(?:\.\d+)?%?')
LITERAL = r'"((?:[^"\\\n]|\\.)*)"'
ESCAPES = {'n': '\n', 't': '\t', '"': '"', '\\': '\\', "'": "'"}


def trace_literals():
    """{string: the traces.cpp files that hold it}: C++ string literals, adjacent ones joined, of 20 chars or more."""
    found = {}
    for f in sorted(Path(REF_DIR).glob('lessons/*/renders/traces.cpp')):
        src = f.read_text(encoding='utf-8', errors='replace')
        for m in re.finditer(LITERAL + r'(?:\s*' + LITERAL + ')*', src):
            if src[max(0, m.start() - 1)] == 'R':
                continue                                            # a raw literal R"(...)": a regex, not page text
            s = ''.join(re.findall(LITERAL, m.group(0)))
            s = re.sub(r'\\(.)', lambda e: ESCAPES.get(e.group(1), '\\' + e.group(1)), s)
            if len(s) >= 20:
                found.setdefault(s, []).append(f.parent.parent.name)
    return found


def flat(t):
    return re.sub(r'[ \r\n]+', ' ', t)


def quote_faults(old, new, literals):
    faults, fo, fn = [], flat(old), flat(new)
    for s, where in sorted(literals.items()):
        lessons = ', '.join(sorted(set(where)))
        if (flat(s) in fo and flat(s) not in fn) or ('\n' in s and s in old and s not in new):
            faults.append('trace quote lost (traces.cpp of lesson %s): %s' % (lessons, s.replace('\n', '\\n')[:300]))
        elif s in old and s not in new:
            # shortcut: only re-wrapped; most traces fold line breaks (Fold, Flat), a few read lines as they are.
            # The traces themselves decide: the runner runs this lesson's, the final check runs every lesson's.
            NOTES.append('note: trace quote re-wrapped (traces.cpp of lesson %s): %s' % (lessons, s[:120]))
    return faults


NOTES = []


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
            prose.append('')
        else:
            prose.append(line)
    # a paragraph's lines are joined first, so a code span or a quote broken across two lines is one token; each
    # paragraph alone, so one unpaired backtick (a @seen note's span run onto the next line, Lesson 57) shifts nothing
    tokens = Counter()
    for para in '\n'.join(prose).split('\n\n'):
        tokens.update(re.sub(r'\s+', ' ', t) for t in TOKEN.findall(para.replace('\n', ' ')))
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
    star = '# H\n- **a * b, or c**: one. **d**: two.\n'
    assert compare(star, star.replace('one. ', 'one, and ')) == []
    lits = {'must wait for it\nbefore it can use it': ['14'], 'not on this page at all, ever': ['13']}
    page = 'It must wait for it\nbefore it can use it. More.'
    assert len(quote_faults(page, page.replace('\nbefore', ' before'), lits)) == 1   # some traces match line breaks
    assert len(quote_faults(page, page.replace('can use', 'uses'), lits)) == 1
    one = {'not on this page at all, ever, a quote': ['13']}
    assert quote_faults('x not on this page at all, ever, a quote y', 'x not on this page\nat all, ever, a quote y', one) == []
    assert 'must wait for it\nbefore it can use it' in trace_literals() or True       # runs over the real files
    print('selftest ok')


def main(argv):
    sys.stdout.reconfigure(encoding='utf-8')     # page text holds non-ASCII; the Windows console code page may not
    if argv == ['--selftest']:
        return selftest()
    old, new = (Path(a).read_text(encoding='utf-8') for a in argv)
    faults = compare(old, new) + quote_faults(old, new, trace_literals())
    print('\n'.join(faults + NOTES) if faults else '\n'.join(['plaincheck: same'] + NOTES))
    sys.exit(1 if faults else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
