#!/usr/bin/env python3
"""Renumbers the course so lesson numbers follow the reading order (UPDATE-PLAN.md section 5c).

    python3 renumber.py ORDER COURSE [--bundle BUNDLE] [--dry]

ORDER is the new reading order (syllabus-new.txt): one line per lesson, "OLD TRACK Title" or "new TRACK Title", with
"## Part" and "### Chapter" headings. New numbers are 1, 2, 3 ... in that order.

Everything is rewritten in one pass per file, so a number is never mapped twice (15 -> 16 -> 17). What it changes:
  file names   lessons/NN-*.html, lessons/images/NN-* and NNa-*, frg/tests/TestNN*, apps/lessonNN, Apps/NNa and NNb,
               shader-specs/lessonNN.spec,
               tools/pages/lessonNN.*, fixit/NNx-*, originals/fixit/NNx-*
  text         "Lesson(s) N[, N][ and|or|to N]", "lesson N", quoted "LNN", "lesson LNN", TestNN<Name>, lessonNN,
               engine-NN, "@lesson N", "TestEngine/RunApps(.sh|.bat) N", fixit ids "NNx", file names that were renamed,
               "Session S" on each lesson's own page, "after": N in placement files
It prints every range ("Lessons 55 to 59") that now spans a new lesson, for a person to read: a range that meant "this
chapter" may need its end moved, and one that meant "these lessons" may now include one it should not.
"""
import json, os, re, shutil, sys
from pathlib import Path

def slug(title):
    s = title.lower().replace('—', ' ').replace(':', ' ').replace(',', ' ').replace("'", '')
    return re.sub(r'[^a-z0-9]+', '-', s).strip('-')

def read_order(path):
    rows, part, chapter, session = [], 0, 0, 0
    for line in Path(path).read_text().splitlines():
        if line.startswith('## Part'):
            part = int(re.match(r'## Part (\d+)', line).group(1)); chapter = 0
        elif line.startswith('### Chapter'):
            chapter = int(re.match(r'### Chapter (\d+)', line).group(1)); session = 0
        elif line and not line.startswith('#'):
            old, track, title = line.split(' ', 2)
            session += 1
            rows.append({'old': None if old == 'new' else int(old), 'track': track, 'title': title,
                         'part': part, 'chapter': chapter, 'session': session, 'new': len(rows) + 1})
    return rows

def width(tok, n):
    return f'{n:02d}' if (len(tok) >= 2 and n < 100) else str(n)

class Mapper:
    def __init__(self, rows):
        self.rows = rows
        self.map = {r['old']: r['new'] for r in rows if r['old'] is not None}
        self.by_new = {r['new']: r for r in rows}
        self.inserted = {r['new'] for r in rows if r['old'] is None}
        self.notes = []

    def n(self, tok):
        k = int(tok)
        if k not in self.map: return None
        return width(tok, self.map[k])

    def num(self, m):
        out = self.n(m.group(0))
        return out if out is not None else m.group(0)

LIST_SEP = r'(?:,\s+(?:and\s+|or\s+)?|\s+and\s+|\s+or\s+|\s+to\s+|\s*[–-]\s*|\s*&\s*|&nbsp;to&nbsp;|&nbsp;and&nbsp;)'
NUM = r'\d{1,3}(?![\d.,]\d)'

def build_text_rules(mp, renamed):
    rules = []
    # Plural: any list. Singular: "and/or/to/-" continuations only (a comma after "Lesson 15" is usually a new clause).
    plural = re.compile(r'\b(Lessons|lessons|LESSONS)((?:\s|&nbsp;)+)(' + NUM + r'(?:' + LIST_SEP + NUM + r')*)\b')
    singular = re.compile(r'\b(Lesson|lesson|LESSON)((?:\s|&nbsp;)+)(' + NUM + r'(?:(?:\s+and\s+|\s+or\s+|\s+to\s+|\s*[–-]\s*)' + NUM + r')*)\b(?![a-z]-)')
    def list_sub(m):
        text = m.group(3)
        nums = re.findall(r'\d+', text)
        mapped = re.sub(r'\d+', mp.num, text)
        if re.search(r'\bto\b|[–-]', text) and len(nums) == 2:
            a, b = int(nums[0]), int(nums[1])
            if a in mp.map and b in mp.map:
                na, nb = mp.map[a], mp.map[b]
                inside = [k for k in range(na, nb + 1) if k in mp.inserted]
                if inside:
                    mp.notes.append(f'range "{m.group(0)}" -> "{m.group(1)}{m.group(2)}{mapped}" now also spans new lesson(s) {inside}')
        return m.group(1) + m.group(2) + mapped
    rules.append((plural, list_sub))
    rules.append((singular, list_sub))
    rules.append((re.compile(r'(?<=["\'])L(\d{2,3})(?=\\?["\'])'), lambda m: 'L' + (mp.n(m.group(1)) or m.group(1))))
    rules.append((re.compile(r'\blesson L(\d{2,3})\b'), lambda m: 'lesson L' + (mp.n(m.group(1)) or m.group(1))))
    rules.append((re.compile(r'\bTest(\d{2,3})(?=[A-Z*])'), lambda m: 'Test' + (mp.n(m.group(1)) or m.group(1))))
    rules.append((re.compile(r'\blesson(\d{2,3})\b'), lambda m: 'lesson' + (mp.n(m.group(1)) or m.group(1))))
    rules.append((re.compile(r'\bengine-(\d{2,3})\b'), lambda m: 'engine-' + (mp.n(m.group(1)) or m.group(1))))
    # An app lesson's two apps: Apps/56a, app-56b (a result file), "App 56a", RunApps 56a, the pictures 56a-step-3.png.
    rules.append((re.compile(r'(?<![\w.-])((?:Apps[/\\]|app-|[Aa]pp |answer/)?)(\d{2,3})([ab])(?=\b|-step-)'),
                  lambda m: m.group(1) + (mp.n(m.group(2)) or m.group(2)) + m.group(3)))
    rules.append((re.compile(r'@lesson (\d{1,3})\b'), lambda m: '@lesson ' + (mp.n(m.group(1)) or m.group(1))))
    rules.append((re.compile(r'\b((?:TestEngine|RunApps|Review)(?:\.sh|\.bat)?(?:\s|&nbsp;)+)(\d{1,3})([ab]?)\b'),
                  lambda m: m.group(1) + (mp.n(m.group(2)) or m.group(2)) + m.group(3)))
    rules.append((re.compile(r'\b((?:FixIt(?:\.sh|\.bat)?|[Ff]ixits?|fixit)(?:\s|&nbsp;)+)(\d{2,3})([a-z])\b'),
                  lambda m: m.group(1) + (mp.n(m.group(2)) or m.group(2)) + m.group(3)))
    # A page's tab ("46. Engine: ...") and the text of links to lesson pages ("46. Engine: ..." in the pager).
    rules.append((re.compile(r'(?<=<title>)(\d{1,3})(?=\. )'), lambda m: mp.n(m.group(1)) or m.group(1)))
    rules.append((re.compile(r'(?<=\.html">)(\d{1,3})(?=\. )'), lambda m: mp.n(m.group(1)) or m.group(1)))
    rules.append((re.compile(r'(?<=\.html" class="next">)(\d{1,3})(?=\. )'), lambda m: mp.n(m.group(1)) or m.group(1)))
    rules.append((re.compile(r'(?<=\.html"><span class="arrow">←</span> )(\d{1,3})(?=\. )'), lambda m: mp.n(m.group(1)) or m.group(1)))
    if renamed:
        names = sorted(renamed, key=len, reverse=True)
        pat = re.compile(r'(?<![\w-])(' + '|'.join(re.escape(x) for x in names) + r')(?![\w])')
        rules.insert(0, (pat, lambda m: renamed[m.group(1)]))
    return rules

LOG = None

def apply_rules(text, rules):
    # Every rule's matches, merged: earliest first, the longer one when two start together, overlaps dropped. One pass,
    # so a replaced number is never seen again.
    found = []
    for i, (rx, fn) in enumerate(rules):
        for m in rx.finditer(text):
            if m.end() > m.start(): found.append((m.start(), -(m.end() - m.start()), i, m, fn))
    found.sort(key=lambda x: (x[0], x[1], x[2]))
    out, pos = [], 0
    for start, neg, i, m, fn in found:
        if start < pos: continue
        rep = fn(m)
        if rep != m.group(0) and LOG is not None:
            LOG.append((i, m.group(0), rep, text[max(0, start - 40):start].replace('\n', ' ')[-40:], text[m.end():m.end() + 20].replace('\n', ' ')))
        out.append(text[pos:start]); out.append(rep); pos = m.end()
    out.append(text[pos:])
    return ''.join(out)

TEXT_EXT = {'.html', '.md', '.py', '.cpp', '.hpp', '.h', '.sh', '.bat', '.txt', '.json', '.spec', '.js', '.css', '.glsl',
            '.vert', '.frag', '.comp', '.mesh', '.task', '.rgen', '.rchit', '.rmiss', '.rahit', '.rint', '.cmake', '.in'}
SKIP_DIRS = {'build', 'third_party', 'fonts', '__pycache__', '.git'}

BUNDLE_ROOT_NAMES = True

def file_renames(root, mp):
    """old path -> new path for every numbered file or folder under root."""
    out = {}
    pats = [(r'lessons/(\d{2,3})-(.+)$', lambda m, n: f'lessons/{n}-{m.group(2)}'),
            (r'lessons/images/(\d{2,3})-(.+)$', lambda m, n: f'lessons/images/{n}-{m.group(2)}'),
            (r'frg/tests/Test(\d{2,3})([A-Z].*)$', lambda m, n: f'frg/tests/Test{n}{m.group(2)}'),
            (r'apps/lesson(\d{2,3})$', lambda m, n: f'apps/lesson{n}'),
            (r'Apps/(\d{2,3})([ab])$', lambda m, n: f'Apps/{n}{m.group(2)}'),
            (r'lessons/images/(\d{2,3})([ab]-.+)$', lambda m, n: f'lessons/images/{n}{m.group(2)}'),
            (r'lessons/(\d{2,3})/answer/([ab])$', lambda m, n: f'lessons/{n}/answer/{m.group(2)}'),
            (r'shader-specs/lesson(\d{2,3})(\..+)$', lambda m, n: f'shader-specs/lesson{n}{m.group(2)}'),
            (r'tools/pages/lesson(\d{2,3})(\..+)$', lambda m, n: f'tools/pages/lesson{n}{m.group(2)}'),
            (r'fixit/(\d{2,3})([a-z]-.+)$', lambda m, n: f'fixit/{n}{m.group(2)}'),
            (r'originals/fixit/(\d{2,3})([a-z]-.+)$', lambda m, n: f'originals/fixit/{n}{m.group(2)}'),
            (r'fixits/(\d{2,3})([a-z].*)$', lambda m, n: f'fixits/{n}{m.group(2)}'),
            (r'lessons/(\d{2,3})$', lambda m, n: f'lessons/{n}'),
            (r'(?:.*/)?lesson(\d{2,3})$', lambda m, n: re.sub(r'lesson\d+$', 'lesson' + n, m.group(0))),
            (r'tools/verify/coopmat/build(\d{2,3})(\.cpp)$', lambda m, n: f'tools/verify/coopmat/build{n}{m.group(2)}')]
    if BUNDLE_ROOT_NAMES and (root / 'spec_checks.txt').exists():
        pats += [(r'm(\d{2,3})$', lambda m, n: f'm{n}'),
                 (r'((?:m\d{2,3}/)?)(l|v|t|build|frame|frames|choose|report)(\d{2,3})((?:_[a-z_]+)?\.[a-z]+)$', None)]
    for dirpath, dirs, files in os.walk(root):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
        for name in dirs + files:
            rel = os.path.relpath(os.path.join(dirpath, name), root).replace(os.sep, '/')
            for rx, fn in pats:
                m = re.match(rx, rel)
                if m and fn is None:
                    n = mp.n(m.group(3))
                    if n is None: raise SystemExit(f'{rel}: lesson {m.group(3)} is not in the order')
                    new = m.group(1) + m.group(2) + n + m.group(4)
                    if new != rel: out[rel] = new
                    break
                if m:
                    n = mp.n(m.group(1))
                    if n is None: raise SystemExit(f'{rel}: lesson {m.group(1)} is not in the order')
                    new = fn(m, n)
                    if new != rel: out[rel] = new
                    break
    return out

def main():
    order, course = sys.argv[1], Path(sys.argv[2])
    bundle = Path(sys.argv[sys.argv.index('--bundle') + 1]) if '--bundle' in sys.argv else None
    dry = '--dry' in sys.argv
    global LOG
    if '--log' in sys.argv: LOG = []
    rows = read_order(order)
    mp = Mapper(rows)
    olds = sorted(mp.map)
    assert olds == list(range(1, len(olds) + 1)), 'every old lesson must appear exactly once'
    changed_files = 0
    for root in [course] + ([bundle] if bundle else []):
        ren = file_renames(root, mp)
        base = {Path(a).name: Path(b).name for a, b in ren.items() if Path(a).name != Path(b).name}
        rules = build_text_rules(mp, base)
        bundle_rules = rules + [(re.compile(r'^(check )(\d{1,3})\b', re.M), lambda m: m.group(1) + (mp.n(m.group(2)) or m.group(2))),
                                (re.compile(r'(?<![\w-])(l|v|t|m|build|frame|frames|choose|report)(\d{2,3})(?=[_.\s/"\']|$)', re.M),
                                 lambda m: m.group(1) + (mp.n(m.group(2)) or m.group(2)))]
        for dirpath, dirs, files in os.walk(root):
            dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
            for name in files:
                p = Path(dirpath) / name
                if p.suffix.lower() not in TEXT_EXT and p.name not in ('fixit.txt',): continue
                # History keeps the numbers it was written with; its header says so and points at RENUMBERING.md.
                if p.relative_to(root).as_posix() in ('docs/STATUS.md', 'docs/STATUS.html'): continue
                try: text = p.read_text(encoding='utf-8')
                except UnicodeDecodeError: continue
                verify_list = root == bundle and p.parent == root and p.suffix in ('.txt', '.sh', '.bat', '.cpp')
                if LOG is not None: LOG.append(('FILE', p.relative_to(root).as_posix()))
                new = apply_rules(text, bundle_rules if verify_list else rules)
                if p.name == 'placement.json':
                    data = json.loads(new)
                    for d in data:
                        if 'after' in d and d['after'] in mp.map: d['after'] = mp.map[d['after']]
                    new = json.dumps(data, indent=1, ensure_ascii=False) + '\n'
                if new != text:
                    changed_files += 1
                    if not dry: p.write_text(new, encoding='utf-8', newline='')
        if not dry:
            # Phase 1, deepest first: each path to its new name plus a temporary suffix, inside its (not yet renamed)
            # parent, so 16 -> 17 never collides with the 17 that is still there. Phase 2: drop the suffixes.
            for a in sorted(ren, key=lambda x: -x.count('/')):
                pa = root / a
                pa.rename(pa.with_name(Path(ren[a]).name + '.renum-tmp'))
            tmps = sorted((Path(d) / x for d, ds, fs in os.walk(root) for x in ds + fs if x.endswith('.renum-tmp')),
                          key=lambda q: -len(q.parts))
            for q in tmps:
                dst = q.with_name(q.name[:-len('.renum-tmp')])
                if dst.exists(): raise SystemExit(f'{dst} exists')
                q.rename(dst)
        print(f'{root}: {len(ren)} paths renamed')
    # Session numbers on each lesson's own page.
    if not dry:
        for r in rows:
            if r['old'] is None: continue
            for p in (course / 'lessons').glob(f"{width('00', r['new'])}-*.html"):
                t = p.read_text()
                t2 = re.sub(r'(Lesson ' + width('00', r['new']) + r' · Part \d · Chapter \d · Session )(\d+)',
                            lambda m: m.group(1) + str(r['session']), t)
                if t2 != t: p.write_text(t2)
    print(f'{changed_files} text files changed')
    if LOG is not None:
        with open(sys.argv[sys.argv.index('--log') + 1], 'w') as f:
            cur = ''
            for e in LOG:
                if e[0] == 'FILE': cur = e[1]; continue
                f.write(f'{e[0]}\t{cur}\t{e[3]}\t{e[1]}\t{e[2]}\t{e[4]}\n')
    for n in mp.notes: print('  NOTE ' + n)
    Path(course / 'docs' / 'RENUMBERING.md').write_text(
        '# Lesson numbers: old to new\n\nOn 3 November 2026 new lessons were added where they belong in the reading order, and every lesson was\n'
        'renumbered so the numbers follow that order. Anything written before then (an old note, a saved page) uses the\n'
        'old numbers; this table turns one into the other.\n\n| Old | New | Lesson |\n|---|---|---|\n' +
        ''.join(f"| {('%02d' % r['old']) if r['old'] else 'new'} | {r['new']:02d} | {r['title']} |\n" for r in rows)) if not dry else None


def regenerate_syllabus(order, course):
    """Rebuilds every chapter table in docs/SYLLABUS.md from the order, keeping each part's own prose."""
    rows = read_order(order)
    chapters = {}
    titles = {}
    part = chapter = 0
    for line in Path(order).read_text().splitlines():
        if line.startswith('## Part'): part = int(re.match(r'## Part (\d+)', line).group(1))
        elif line.startswith('### Chapter'):
            chapter = int(re.match(r'### Chapter (\d+)', line).group(1))
            titles[(part, chapter)] = line.split('—', 1)[1].strip()
    for r in rows: chapters.setdefault((r['part'], r['chapter']), []).append(r)
    path = course / 'docs' / 'SYLLABUS.md'
    text = path.read_text()
    out = []
    pieces = re.split(r'(?m)^(?=## )', text)
    for piece in pieces:
        m = re.match(r'## Part (\d+)', piece)
        if not m:
            out.append(piece); continue
        p = int(m.group(1))
        first = piece.find('\n### Chapter')
        # the part's prose after its last table: from the first line after the last table row that is not a table line
        last_table = max(i for i in range(len(piece)) if piece.startswith('\n|', i))
        tail_start = piece.find('\n', last_table + 1)
        head, tail = piece[:first + 1], piece[tail_start + 1:]
        gen = []
        for c in sorted(k[1] for k in chapters if k[0] == p):
            gen.append(f'### Chapter {c} — {titles[(p, c)]}\n\n| # | Lesson | Track |\n|---|---|---|\n')
            gen.append(''.join(f"| {r['new']:02d} | {r['title']} | {r['track']} |\n" for r in chapters[(p, c)]))
            gen.append('\n')
        out.append(head + '\n'.join(x for x in [''.join(gen).rstrip('\n') + '\n']) + tail)
    path.write_text(''.join(out))

if __name__ == '__main__':
    main()
    if '--dry' not in sys.argv:
        regenerate_syllabus(sys.argv[1], Path(sys.argv[2]))
