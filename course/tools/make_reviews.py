#!/usr/bin/env python3
"""The review pages: items from earlier lessons, brought back on purpose so they stay remembered.

    python3 tools/make_reviews.py           write reviews/*.html and reviews/placement.json
    python3 tools/make_reviews.py --check   fail if a page or the placement is out of date with the lessons

The items are the ones the lessons themselves give (UPDATE-PLAN.md, sections 2 and 3), copied from the lesson pages, so
every item is one a lesson asked, with its hints, and links back to it:

  * fixits (Debug and Test), as a lesson's warm-up shows them: the title, the bug report, the command to run, and the
    hints. A fixit belongs to the page whose warm-up shows it. The few fixits no warm-up shows (01c, 154a) are rendered
    from the maintainer bundle's fixits/ID/page.md with lessonkit, as a warm-up would render them, and belong to the
    page of their own lesson.
  * the shader lessons' questions answered with a number (div.frg-question), checked on the page by course-ui.js.

Two kinds of page:

  * A chapter review after each complete chapter's lessons, before its maths day: every fixit the chapter's warm-ups
    showed (so a warm-up skipped comes back here) and any fixit of its lessons that no warm-up shows; every numeric
    question of the chapter's shader lessons, in the order the lesson asks them (a question may lean on the one before
    it); and one older fixit, from before the chapter before (from any earlier chapter when there is nothing before
    that), from an earlier part when there is one.
  * Surprise recall twice a part, after a session chosen irregularly (never a chapter's last): a fixit from each of the
    lessons 3, 8, 15, 30 and 60 back (counting the one just finished), the gaps growing, which is what makes remembering
    stick. A distance with no lesson that far back, or whose lesson has no fixit, is skipped; a page left with no fixit
    is not made.

A page with no items is not made, and is not in the placement. Choices are deterministic (a page changes only when the
lessons it draws from do), and a fixit already chosen by an earlier recall or as an older item is avoided where there
is another. On a review page a fixit's hints open by press-and-hold, one after another (course-ui.js, details.frg-staged).

The fixits no warm-up shows need the maintainer bundle (FRG_BUNDLE, default the reference folder beside the course). Without it, --check compares
every page but the ones holding such a fixit, and says which it skipped.
"""
import hashlib, html, json, os, re, sys
from pathlib import Path
from readpage import read_page

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'reviews'
BUNDLE = Path(os.environ.get('FRG_BUNDLE', ROOT.parent / 'reference'))
RECALL_DISTANCES = (3, 8, 15, 30, 60)
REVIEW_KINDS = ('debug', 'test', 'tests')          # fixit.txt kinds that go to reviews: Debug and Test (plan, section 2)
HINTS = ('Hint 1: where to look', 'Hint 2: what it means', 'Answer')
NUMBER_WORDS = ['no', 'one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine', 'ten', 'eleven', 'twelve',
                'thirteen', 'fourteen', 'fifteen', 'sixteen', 'seventeen', 'eighteen', 'nineteen', 'twenty']


class Fail(Exception):
    pass


def seed(*parts):
    return int(hashlib.sha256('|'.join(map(str, parts)).encode()).hexdigest(), 16)


def lesson_files():
    return {int(f.name.split('-')[0]): f for f in (ROOT / 'lessons').glob('*.html')}


def label(f):
    """'12. SIMT execution', as tools/navigation.py labels a lesson."""
    t = re.search(r'<title>([^<]*)</title>', read_page(f, encoding='utf-8')).group(1)
    t = html.unescape(re.sub(r'\s+—\s+(FRG|GPU Depth)\s*$', '', t).strip())
    return t if re.match(r'\d+\.', t) else f"{f.name.split('-')[0]}. {t}"


def element_end(s, start):
    """The index just past the </div> that closes the <div> starting at s[start]."""
    depth, i = 0, start
    for m in re.compile(r'<div\b|</div>').finditer(s, start):
        depth += 1 if m.group(0) == '<div' else -1
        if depth == 0: return m.end()
    raise Fail(f'unclosed <div> at {start}')


def relink(fragment, lesson):
    """Links and images inside a lesson's item, made to work from reviews/."""
    def fix(m):
        attr, h = m.group(1), m.group(2)
        if h.startswith(('http:', 'https:', 'mailto:', 'data:', '../')): return m.group(0)
        if h.startswith('#'): return f'{attr}="../lessons/{lesson.name}{h}"'
        return f'{attr}="../lessons/{h}"'
    return re.sub(r'\b(href|src)="([^"]+)"', fix, fragment)


def fixit_kinds():
    """{fixit id: kind, from its fixit.txt} and {fixit id: folder} for every fixit in the course."""
    kinds, folders = {}, {}
    for d in sorted((ROOT / 'originals' / 'fixit').iterdir()):
        if not (d / 'fixit.txt').exists(): continue
        ident = d.name.split('-')[0]
        m = re.search(r'^kind:\s*(\S+)', (d / 'fixit.txt').read_text(encoding='utf-8'), re.M)
        kinds[ident], folders[ident] = (m.group(1).lower() if m else ''), d
    return kinds, folders


def page_fixits(f):
    """[(id, block html)] for every fixit a lesson page shows, in page order."""
    s = read_page(f, encoding='utf-8'); out = []
    for m in re.finditer(r'<div id="fixit-([^"]+)"></div>(?=<div class="fixit">)', s):
        out.append((m.group(1), s[m.end():element_end(s, m.end())]))
    return out


def page_questions(f):
    """[block html] for every question answered with a number on a lesson page, in page order."""
    s = read_page(f, encoding='utf-8')
    return [s[m.start():element_end(s, m.start())] for m in re.finditer(r'<div class="practice frg-question"', s)]


def lesson_number(ident):
    return int(re.match(r'\d+', ident).group(0))


def syllabus():
    """[(part, part title, [(chapter, chapter title, [lesson numbers])])]"""
    text = (ROOT / 'docs' / 'SYLLABUS.md').read_text(encoding='utf-8'); parts = []
    for p in re.split(r'\n## Part ', text)[1:]:
        pn = int(p[0]); ptitle = p.split('\n', 1)[0].split('·', 1)[-1].strip()
        chapters = []
        for c in re.split(r'\n### Chapter ', p)[1:]:
            head = c.split('\n', 1)[0]
            chapters.append((int(c[0]), head.split('—', 1)[-1].strip(), [int(x) for x in re.findall(r'^\| (\d+) \|', c, re.M)]))
        parts.append((pn, ptitle, chapters))
    return parts


class Picker:
    """One fixit from a pool, avoiding fixits already chosen where the pool has others."""
    def __init__(self): self.used = set()
    def pick(self, pool, key):
        fresh = [x for x in pool if x not in self.used] or list(pool)
        x = fresh[seed(key) % len(fresh)]; self.used.add(x); return x


class Bank:
    """Every item, read from the lesson pages: where each fixit is shown, and each shader lesson's questions."""
    def __init__(self):
        self.files = lesson_files()
        self.kinds, self.folders = fixit_kinds()
        self.shown_on, self.block, self.questions, shown = {}, {}, {}, {}
        for n, f in sorted(self.files.items()):
            self.questions[n] = page_questions(f)
            shown[n] = []
            for ident, block in page_fixits(f):
                if ident in self.shown_on: raise Fail(f'fixit {ident} is shown on two pages: {self.files[self.shown_on[ident]].name}, {f.name}')
                if ident not in self.kinds: raise Fail(f'{f.name} shows fixit {ident}, which has no folder in originals/fixit/')
                self.shown_on[ident], self.block[ident] = n, block
                shown[n].append(ident)
        # a fixit no warm-up shows belongs to its own lesson's page, after the ones its warm-up shows
        self.unshown = sorted((i for i in self.kinds if i not in self.shown_on and lesson_number(i) in self.files),
                              key=lambda i: (lesson_number(i), i))
        self.page_of = dict(self.shown_on, **{i: lesson_number(i) for i in self.unshown})
        self.fixits = {n: [i for i in shown[n] + [u for u in self.unshown if lesson_number(u) == n] if self.kinds[i] in REVIEW_KINDS]
                       for n in self.files}

    def render_unshown(self, ident):
        """A fixit no warm-up shows, rendered as lesson.py's render_fixit renders a warm-up's (needs the bundle)."""
        kit_dir = BUNDLE / 'lessonkit'
        if not (kit_dir / 'lesson.py').exists() or not (BUNDLE / 'fixits' / ident / 'page.md').exists():
            return None
        if str(kit_dir) not in sys.path: sys.path.insert(0, str(kit_dir))
        import lesson as lessonkit                                   # noqa: E402  (the maintainer bundle's)
        def resolve(kind, target):
            if kind == 'lesson':
                num, _, frag = target.partition('#')
                return f'../lessons/{self.files[int(num)].name}' + (f'#{frag}' if frag else '')
            if kind == 'maths':
                found = sorted((ROOT / 'math-weekends').glob(f'M{int(target)}-*.html'))
                if not found: raise Fail(f'fixit {ident}: link to maths day {target}: no page')
                return f'../math-weekends/{found[0].name}'
            if kind == 'review': return f'chapter-{target}.html'
            if kind == 'fixit': return f'../lessons/{self.files[self.page_of[target]].name}#fixit-{target}'
            raise Fail(f'fixit {ident}: unknown link kind {kind}')
        ctx = {'course': ROOT, 'terms': [], 'resolve': resolve, 'folder': f'{lesson_number(ident):02d}'}
        block = lessonkit.render_fixit(ident, ctx)
        prefix = f'<div id="fixit-{ident}"></div>'
        if not block.startswith(prefix): raise Fail(f'fixit {ident}: lessonkit rendered an unexpected shape')
        return block[len(prefix):].rstrip('\n')                       # as page_fixits cuts a warm-up's block


def staged(block, ident):
    """The warm-up's three hints, each opened by press-and-hold in turn (course-ui.js makeStagedReveal)."""
    pat = ''.join(rf'<details><summary>{re.escape(h)}</summary>(.*?)</details>' for h in HINTS)
    found = list(re.finditer(pat, block, re.S))
    if len(found) != 1: raise Fail(f'fixit {ident}: expected its three hints ({", ".join(HINTS)}) once, found {len(found)} times')
    m = found[0]
    holds = ('Hold for hint 1: where to look', 'Hold for hint 2: what it means', 'Hold for the answer')
    stages = ''.join(f'<div class="frg-reveal-stage" data-hold="{hold}"><p class="part-of-step">{h}</p>{m.group(k + 1)}</div>'
                     for k, (h, hold) in enumerate(zip(HINTS, holds)))
    return block[:m.start()] + f'<details class="frg-staged"><summary>Hint 1, hint 2, then the answer</summary>{stages}</details>' + block[m.end():]


def plan(bank):
    files = bank.files; parts = syllabus(); picker = Picker()
    order = [n for _, _, cs in parts for _, _, ls in cs for n in ls if n in files]          # every written lesson, in order
    chapter_of = {n: (p, c) for p, _, cs in parts for c, _, ls in cs for n in ls}
    pages, placement = [], []
    for pn, ptitle, chapters in parts:
        complete = [(c, t, ls) for c, t, ls in chapters if ls and all(n in files for n in ls)]
        # surprise recall: an early and a late point in the part, never a chapter's last session
        candidates = [(c, ls[i]) for c, _, ls in complete if c >= 2 for i in range(1, len(ls) - 1)]
        early = [x for x in candidates if x[0] <= 2 + (len(complete) > 4)] or candidates
        late = [x for x in candidates if x not in early]
        for tag, pool in (('a', early), ('b', late)):
            if not pool: continue
            c, after = pool[seed('recall', pn, tag) % len(pool)]
            at = order.index(after); items = []
            for d in RECALL_DISTANCES:
                if at - d + 1 < 0: continue
                n = order[at - d + 1]
                if n in (x[1] for x in items) or not bank.fixits[n]: continue      # no fixit at this distance: skip it
                items.append((picker.pick(bank.fixits[n], f'recall-{pn}{tag}-{d}'), n, d))
            if not items: continue
            name = f'recall-{pn}{tag}.html'
            pages.append({'file': name, 'kind': 'recall', 'part': pn, 'chapter': c, 'after': after, 'items': items})
            placement.append({'file': f'reviews/{name}', 'kind': 'recall', 'key': f'S{pn}{tag}', 'part': pn, 'chapter': c,
                              'after': after, 'title': f'Surprise recall · Part {pn}'})
        # a chapter review after each complete chapter
        for c, ctitle, ls in complete:
            key = f'review-{pn}-{c}'
            here = [i for n in ls for i in bank.fixits[n] if i in bank.shown_on] + [i for n in ls for i in bank.fixits[n] if i not in bank.shown_on]
            questions = [n for n in ls if bank.questions[n]]
            before = order[:order.index(ls[0])]
            prev_ch = [n for n in before if chapter_of[n] == chapter_of[before[-1]]] if before else []
            pool = [i for n in before if n not in prev_ch for i in bank.fixits[n]] or [i for n in before for i in bank.fixits[n]]
            earlier_part = [i for i in pool if chapter_of[bank.page_of[i]][0] < pn]
            older = picker.pick(earlier_part or pool, f'{key}-older') if pool else None
            if not here and not questions and not older: continue                  # nothing to bring back: no page
            name = f'chapter-{pn}-{c}.html'
            pages.append({'file': name, 'kind': 'chapter', 'part': pn, 'chapter': c, 'chapterTitle': ctitle,
                          'fixits': here, 'questions': questions, 'older': older})
            placement.append({'file': f'reviews/{name}', 'kind': 'chapter', 'key': f'R{pn}.{c}', 'part': pn, 'chapter': c,
                              'after': ls[-1], 'title': f'Chapter {c} review · Part {pn}'})
    return pages, placement, order


def where_reviewed(bank, pages, ident):
    """The chapter review a fixit no warm-up shows is in, for the recall's note."""
    for p in pages:
        if p['kind'] == 'chapter' and ident in p['fixits']: return p
    return None


def fixit_html(bank, pages, page, ident, lead, rendered):
    """One fixit: where it comes from (lead: what goes before that, or ''), then the block as its warm-up shows it."""
    n = bank.page_of[ident]; about = lesson_number(ident)
    page_f, about_f = bank.files[n], bank.files.get(about)
    who = f'<a href="../lessons/{about_f.name}">{html.escape(label(about_f))}</a>' if about_f else f'Lesson {about:02d}'
    if ident in bank.shown_on:
        # Only where it was shown: the fixit's number is the lesson of its idea, but a warm-up may say otherwise (Lesson
        # 16's says 01d is "from Lesson 15", the lesson whose code it is set in), so the page names no other lesson.
        where = f'From the warm-up of <a href="../lessons/{page_f.name}#fixit-{ident}">{html.escape(label(page_f))}</a>.'
        block = relink(bank.block[ident], page_f)
    else:
        r = where_reviewed(bank, pages, ident)
        where = f'No lesson\'s warm-up shows this fixit, which is about {who}: it is met only on review pages'
        if r is page: where += ', and this is the first.'
        elif r: where += f', first in the <a href="{r["file"]}">Chapter {r["chapter"]} review of Part {r["part"]}</a>.'
        else: where += '.'
        block = rendered[ident]
        if block is None: return None
    return (f'<p class="review-from">{lead}{where}</p>\n'
            f'<div id="fixit-{ident}"></div>{staged(block, ident)}\n')


def questions_html(bank, n):
    f = bank.files[n]; k = len(bank.questions[n])
    return (f'<h3>From <a href="../lessons/{f.name}">{html.escape(label(f))}</a></h3>\n'
            f'<p class="review-from">The lesson\'s {count_words(k, "question", "questions")}, in the order it asks them.</p>\n'
            + '\n'.join(relink(q, f) for q in bank.questions[n]) + '\n')


def count_words(n, one, many):
    return f'{NUMBER_WORDS[n] if n < len(NUMBER_WORDS) else n} {one if n == 1 else many}'


def render(page, bank, pages, rendered):
    """The page's HTML, or None when it holds a fixit that needs the bundle and the bundle is not here."""
    pn, c = page['part'], page['chapter']
    sections = []
    if page['kind'] == 'chapter':
        title = f'Chapter {c} review — {page["chapterTitle"]}'
        head_title = f'Part {pn} · Chapter {c} review'
        shown = [i for i in page['fixits'] if i in bank.shown_on]; unshown = len(page['fixits']) - len(shown)
        listed = []                                   # what each section holds, for the box at the top
        if page['fixits']:
            body = [fixit_html(bank, pages, page, i, '', rendered) for i in page['fixits']]
            if None in body: return None
            what = (('the ' + count_words(len(shown), 'fixit', 'fixits') + ' this chapter\'s warm-ups gave you' if shown else '')
                    + (', and ' if shown and unshown else '')
                    + (count_words(unshown, 'fixit', 'fixits') + ' of its lessons that no warm-up shows' if unshown else ''))
            listed.append(what[0].upper() + what[1:] + '. One you skipped in a warm-up, or found hard, is the one to do now; '
                          'one you solved easily you can pass over.')
            sections.append(('Debug and Test: this chapter\'s fixits', ''.join(body)))
        if page['questions']:
            listed.append('The questions answered with a number from its shader lessons. Type your answer and press Check '
                          'before you hold for a hint.')
            note = ('<p>Every question of each of these lessons is here, in the order the lesson asks them, so a question or '
                    'hint that refers to another ("the last question", "the first question", "the same pixel") means the same '
                    'one here, in its lesson\'s group. A step a question names is a step of its lesson, linked in the group\'s '
                    'heading.</p>\n')
            sections.append(('Questions answered with a number', note + ''.join(questions_html(bank, n) for n in page['questions'])))
        if page['older']:
            body = fixit_html(bank, pages, page, page['older'], '', rendered)
            if body is None: return None
            listed.append('One fixit from further back.')
            sections.append(('From further back', body))
        intro = ('<div class="box teal"><span class="box-title">How to use this page</span>\n<p>This page brings back what the '
                 'chapter asked of you:</p>\n<ul>' + ''.join(f'<li><a href="#sec{j}">{html.escape(h, quote=False)}</a>: {x}</li>'
                                                     for j, ((h, _), x) in enumerate(zip(sections, listed))) + '</ul>\n'
                 '<p>Each fixit says how to run it. Work out what is wrong before you look: here a fixit\'s hints open with '
                 'press-and-hold, one after the other, hint 1, then hint 2, then the answer. Every item links to the lesson it '
                 'comes from. When you have been through them, mark the page complete with the button under its title.</p></div>\n')
        emoji, eyebrow = '🔁', f'Part {pn} · Chapter {c} · Review'
    else:
        title = 'Surprise recall'
        head_title = f'Part {pn} · Surprise recall'
        k = len(page['items'])
        intro = ('<div class="box purple"><span class="box-title">No warning, on purpose</span>\n<p>'
                 + count_words(k, 'fixit', 'fixits').capitalize() + ' from lessons further and further back. Recalling '
                 'something after a gap, rather than rereading it, is what keeps it; the harder it feels, the more it helps. '
                 'Read each bug report and say what you think is wrong before you run it or hold for a hint, then carry on '
                 'where you were.</p></div>\n')
        body = []
        for ident, n, d in page['items']:
            x = fixit_html(bank, pages, page, ident, f'{d} lessons back, counting the one you have just finished. ', rendered)
            if x is None: return None
            body.append(x)
        sections.append(('From memory', ''.join(body)))
        emoji, eyebrow = '🎲', f'Part {pn} · Chapter {c} · Surprise recall'
    toc = ''.join(f'<a href="#sec{j}">{html.escape(h, quote=False)}</a>\n' for j, (h, _) in enumerate(sections))
    main = '\n'.join(f'<h2 id="sec{j}">{html.escape(h, quote=False)}</h2>\n{b}' for j, (h, b) in enumerate(sections))
    ids = re.findall(r'\bid="([^"]+)"', main)
    if len(ids) != len(set(ids)): raise Fail(f'reviews/{page["file"]}: an id is used twice')
    return (f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(head_title)} — FRG</title>
<link rel="stylesheet" href="../assets/course.css"></head><body>
<div id="progress"></div>
<div id="find"><input type="search" placeholder="find on page — press / "></div>
<div class="shell">
<nav class="toc">
<h4>On this page</h4>
{toc}</nav>
<main>
<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>{html.escape(head_title)}</span></div>
<div class="eyebrow">{html.escape(eyebrow)}</div>
<h1><span class="emoji">{emoji}</span>{html.escape(title)}</h1>
{intro}
{main}
<div class="bottom-nav">
</div>

</main>
</div>
<script src="../assets/course.js"></script>
</body></html>
''')


def main():
    check = '--check' in sys.argv
    try:
        bank = Bank()
        pages, placement, _ = plan(bank)
        rendered = {i: bank.render_unshown(i) for i in bank.unshown}
        expected = {p['file']: render(p, bank, pages, rendered) for p in pages}
    except Fail as e:
        print(f'  reviews: {e}'); sys.exit(1)
    missing = [i for i, b in rendered.items() if b is None]
    manifest = json.dumps(placement, indent=1, ensure_ascii=False) + '\n'
    strip = lambda s: re.sub(r'<div class="bottom-nav">.*?</div>', '', s, flags=re.S)
    counts = (f"{sum(p['kind'] == 'chapter' for p in pages)} chapter reviews, {sum(p['kind'] == 'recall' for p in pages)} "
              f"surprise recall pages, {len({i for p in pages for i in p.get('fixits', []) + [p.get('older')] + [x[0] for x in p.get('items', [])] if i})} "
              f"fixits and {sum(len(bank.questions[n]) for p in pages for n in p.get('questions', []))} questions")
    faults = []
    if check:
        if not (OUT / 'placement.json').exists() or (OUT / 'placement.json').read_text(encoding='utf-8') != manifest:
            faults.append('  reviews/placement.json: out of date (run tools/make_reviews.py)')
        skipped = []
        for name, text in expected.items():
            t = OUT / name
            if text is None: skipped.append(name); continue
            if not t.exists() or strip(t.read_text(encoding='utf-8')) != strip(text): faults.append(f'  reviews/{name}: out of date')
        stale = sorted(f.name for f in OUT.glob('*.html') if f.name not in expected)
        if stale: faults.append(f'  reviews/: pages no longer planned: {stale}')
        if skipped:
            print(f'  reviews: not compared, as fixits {", ".join(missing)} need the maintainer bundle ({BUNDLE}): {", ".join(skipped)}')
        print(f"  reviews: {len(expected) - len(skipped)} of {len(expected)} pages checked ({counts}), {len(faults)} faults")
        for f in faults: print(f)
        sys.exit(1 if faults else 0)
    if missing:
        print(f'  reviews: fixits {", ".join(missing)} are shown by no warm-up, and rendering them needs the maintainer bundle '
              f'({BUNDLE}, or set FRG_BUNDLE): nothing written'); sys.exit(1)
    OUT.mkdir(exist_ok=True)
    for name, text in expected.items():
        t = OUT / name
        if t.exists():
            nav = re.search(r'<div class="bottom-nav">.*?</div>', t.read_text(encoding='utf-8'), re.S)
            if nav: text = re.sub(r'<div class="bottom-nav">.*?</div>', lambda _: nav.group(0), text, count=1, flags=re.S)
        t.write_text(text, encoding='utf-8')
    for f in OUT.glob('*.html'):
        if f.name not in expected: f.unlink()
    (OUT / 'placement.json').write_text(manifest, encoding='utf-8')
    print(f"  reviews: {len(expected)} written ({counts})")


if __name__ == '__main__':
    main()
