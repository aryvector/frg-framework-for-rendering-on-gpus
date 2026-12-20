"""longsent.py: plain-language candidates in the lesson pages (brief D, 20 December 2026).

    python maintainer/tools/longsent.py 26 102          counts for those lessons, one line each
    python maintainer/tools/longsent.py all             counts for every lesson, and the totals
    python maintainer/tools/longsent.py --list 26       every candidate sentence: line, why, words, text
    python maintainer/tools/longsent.py --list --file F a lesson.md somewhere else (a scratch copy)
    python maintainer/tools/longsent.py --selftest

A candidate is a prose sentence of reference/lessons/NN/lesson.md that has one of:
  long       over 35 words
  poss       two possessives at most one word apart ("the course's GPU's driver")
  colons     two or more colons outside quotes
Prose is ordinary text, list items, Q:/A: lines and the bodies of @details, @box, @nudge, @hint and the like.
Skipped: the header above the first heading, headings, code blocks, @ directive lines, table rows, 4-space indents.
Code spans count as one word and their colons and full stops are ignored; {{word|key|forms|def}} and [[word]]
count as the word; [text](link) counts as its text. Counts are rough: a sentence split is a guess at ". X".
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from frgpaths import REF_DIR  # noqa: E402

REFERENCE = Path(REF_DIR)

LONG = 35
CONTRACTIONS = {"it's", "that's", "there's", "what's", "let's", "here's", "he's", "she's", "who's", "where's"}


def flatten(text):
    """The sentence as read: markup reduced to its words, code spans to one token."""
    text = re.sub(r'\{\{([^|}]*)\|[^}]*\}\}', r'\1', text)
    text = re.sub(r'\[\[([^\]]*)\]\]', r'\1', text)
    text = re.sub(r'\[([^\][]*)\]\([^)]*\)', r'\1', text)
    text = re.sub(r'``.*?``|`[^`]*`', 'CODE', text)
    return text


def paragraphs(lines):
    """Yield (first line number, [(line number, text), ...]) for each prose paragraph."""
    para, code, started, rows = [], False, False, False
    for no, line in enumerate(lines, 1):
        if line.startswith('#'):
            started = True
        if line.startswith(('@', '#')):
            rows = line.startswith(('@tests', '@why'))  # "name | what" lines up to the next @ or # line
        elif rows:
            continue
        if line.lstrip().startswith('```'):
            code = not code
            if para:
                yield para
            para = []
            continue
        prose = (started and not code and line.strip() and not line.startswith(('@', '|', '#', '    '))
                 and not line.lstrip().startswith('|'))
        new_item = bool(re.match(r'\s*([-*]|\d+\.|Q:|A:)\s', line))
        if not prose or new_item:
            if para:
                yield para
            para = []
        if prose:
            para.append((no, line))
    if para:
        yield para


def sentences(para):
    """Yield (line number, raw sentence) for one paragraph; the raw text keeps all markup."""
    text, starts = '', []
    for no, line in para:
        if text:
            text += ' '
        starts.append((len(text), no))
        text += line.strip()
    text = re.sub(r'^(Q:|A:|[-*]|\d+\.)\s+', lambda m: ' ' * len(m.group(0)), text)
    # split only outside code spans and term markup
    masked = re.sub(r'``.*?``|`[^`]*`|\{\{[^}]*\}\}|\[[^\][]*\]\([^)]*\)', lambda m: m.group(0)[0] + 'x' * (len(m.group(0)) - 1), text)
    cuts = [m.end() for m in re.finditer(r'[.!?]["\')*]*\s+(?=[A-Z`"(\[{0-9*])', masked)]
    pos = 0
    for end in cuts + [len(text)]:
        s = text[pos:end].strip()
        if s:
            first = pos + (len(text[pos:end]) - len(text[pos:end].lstrip()))
            no = max(n for off, n in starts if off <= first)
            yield no, s
        pos = end


def reasons(raw):
    flat = flatten(raw)
    words = len(flat.split())
    why = []
    if words > LONG:
        why.append('long')
    poss = [m for m in re.finditer(r"\b(\w+)['\u2019]s\b", flat) if m.group(0).lower() not in CONTRACTIONS]
    if any(len(flat[a.end():b.start()].split()) <= 1 for a, b in zip(poss, poss[1:])):
        why.append('poss')
    unquoted = re.sub(r'"[^"]*"', 'QUOTE', flat)  # quoted output and specification text is never changed
    if len(re.findall(r'(?<!\d):(?!\d)', unquoted)) >= 2:
        why.append('colons')
    return words, why


def scan(md):
    """[(line, words, [reasons], sentence)] for every prose sentence of one lesson.md."""
    out = []
    for para in paragraphs(md.read_text(encoding='utf-8').splitlines()):
        for no, s in sentences(para):
            words, why = reasons(s)
            if words >= 3:
                out.append((no, words, why, s))
    return out


def counts(rows):
    c = {'sentences': len(rows), '>30': 0, '>35': 0, '>40': 0, '>60': 0, 'poss': 0, 'colons': 0, 'candidates': 0}
    for _, n, why, _ in rows:
        for k in (30, 35, 40, 60):
            c['>%d' % k] += n > k
        c['poss'] += 'poss' in why
        c['colons'] += 'colons' in why
        c['candidates'] += bool(why)
    return c


def selftest():
    import tempfile
    page = '\n'.join([
        'lesson: 1', 'time: ' + 'word ' * 50, '# Title', '',
        'Short one here. ' + 'a ' * 40 + 'end.',
        'The course\'s GPU\'s driver is here. It\'s fine and that\'s fine.',
        'One: two: three `a:b.c` here.', 'Says "a: b: c" here.', '```', 'x ' * 50 + '.', '```',
        '@details Deeper: one: two: three', 'Body is prose: yes: really.', '@end',
        '| a | ' + 'b ' * 50 + '|', 'Q: Is 12:30 a colon? No: once.',
        'A: {{term|k|f|a: b: c: d}} and [[w]] stay one word.', '    indented: code: here',
    ])
    with tempfile.TemporaryDirectory() as d:
        md = Path(d) / 'lesson.md'
        md.write_text(page, encoding='utf-8')
        rows = scan(md)
    got = [(no, why) for no, _, why, _ in rows if why]
    want = [(5, ['long']), (6, ['poss']), (7, ['colons']), (13, ['colons'])]
    assert got == want, got
    assert all(no != 2 for no, *_ in rows), 'header skipped'
    print('selftest ok')


def main(argv):
    if '--selftest' in argv:
        return selftest()
    listing = '--list' in argv
    args = [a for a in argv if not a.startswith('--')]
    if '--file' in argv:
        files = [(Path(a).parent.name, Path(a)) for a in args]
    elif args == ['all']:
        files = [(p.parent.name, p) for p in sorted(REFERENCE.glob('lessons/[0-9]*/lesson.md'))]
    else:
        files = [(a.zfill(2), REFERENCE / 'lessons' / a.zfill(2) / 'lesson.md') for a in args]
    total = None
    for name, md in files:
        rows = scan(md)
        c = counts(rows)
        if listing:
            from plaincheck import trace_literals, flat   # a trace that quotes the sentence: keep it word for word
            quoted = [flat(q) for q in trace_literals()]
            print('== %s  %s' % (name, ' '.join('%s %d' % kv for kv in c.items())))
            for no, n, why, s in rows:
                if why:
                    fs = flat(s)
                    traced = any(q in fs or fs in q for q in quoted)
                    print('%d\t%s\t%d\t%s' % (no, ','.join(why + ['traced'] * traced), n, s))
        else:
            print(name, ' '.join('%s %d' % kv for kv in c.items()))
        total = c if total is None else {k: total[k] + c[k] for k in c}
    if len(files) > 1 and total:
        print('total', ' '.join('%s %d' % kv for kv in total.items()))


if __name__ == '__main__':
    main(sys.argv[1:])
