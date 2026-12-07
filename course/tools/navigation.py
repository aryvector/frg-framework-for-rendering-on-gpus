#!/usr/bin/env python3
"""The reading order, and every page's previous and next links, from the syllabus.

Order: each part's lessons in sequence, with maths day k of a part closing chapter k
(chapters 1 to 4), then the part's catalogue; pages not yet written are skipped. Navigation was once stitched by
hand across many sessions, and an audit found lessons 28, 31, 34, 36 and 44
unreachable by "next" and two dead ends. This makes that impossible to recreate.

    python3 tools/navigation.py           check only; exit status 1 on any fault
    python3 tools/navigation.py --write   rebuild every page's links, then check
"""
import re, sys
from pathlib import Path
from readpage import read_page

def review_placement():
    """Where tools/make_reviews.py placed its pages: {('after', lesson): [file], ('chapter', part, chapter): file}."""
    import json
    place = {}
    manifest = Path('reviews/placement.json')
    for r in (json.loads(manifest.read_text()) if manifest.exists() else []):
        f = Path(r['file'])
        if not f.exists(): continue
        if r['kind'] == 'recall': place.setdefault(('after', r['after']), []).append(f)
        else: place[('chapter', r['part'], r['chapter'])] = f
    return place

def practice_pages(part):
    """The practice pages practice/placement.json puts at the end of this part."""
    import json
    manifest = Path('practice/placement.json')
    return [Path(r['file']) for r in (json.loads(manifest.read_text()) if manifest.exists() else [])
            if r['part'] == part and Path(r['file']).exists()]

def reading_order():
    syl = Path('docs/SYLLABUS.md').read_text()
    place = review_placement()
    lessons = {int(f.name.split('-')[0]): f for f in Path('lessons').glob('*.html')}
    maths = {int(re.match(r'M(\d+)-', f.name).group(1)): f for f in Path('math-weekends').glob('M*.html')}
    order = []
    for p in re.split(r'\n## Part ', syl)[1:]:
        pn = int(p[0])
        for w in re.split(r'\n### Chapter ', p)[1:]:
            wk = int(w[0])
            for n in (int(x) for x in re.findall(r'^\| (\d+) \|', w, re.M)):
                if n in lessons: order.append(lessons[n]); order += place.get(('after', n), [])
            if ('chapter', pn, wk) in place: order.append(place[('chapter', pn, wk)])   # the review, before the maths day
            if wk <= 4 and (pn - 1) * 4 + wk in maths: order.append(maths[(pn - 1) * 4 + wk])
        for page in practice_pages(pn): order.append(page)    # practice, once the part's chapters are done
        catalogue = Path('catalogues') / f'part-{pn}.html'
        if catalogue.exists(): order.append(catalogue)       # what the part built, after its last chapter
    return order

def label(f):
    t = re.sub(r'\s+—\s+(FRG|GPU Depth)\s*$', '', re.search(r'<title>([^<]*)</title>', read_page(f)).group(1)).strip()
    if f.parent.name == 'math-weekends' and not re.match(r'M\d+\.', t): return f"{f.name.split('-')[0]}. {t}"
    if f.parent.name == 'lessons' and not re.match(r'\d+\.', t): return f"{f.name.split('-')[0]}. {t}"   # a few titles lack their number
    return t

def href(src, dst): return dst.name if src.parent == dst.parent else f'../{dst.parent.name}/{dst.name}'

def links(f):
    s = read_page(f); a = s.find('<div class="bottom-nav">'); nav = s[a:s.find('</div>', a)]
    ls = re.findall(r'<a href="([^"]+)"( class="next")?', nav)
    return ([h for h, c in ls if not c] or [None])[0], ([h for h, c in ls if c] or [None])[0]

def write(order):
    n = 0
    for i, f in enumerate(order):
        s = read_page(f); a = s.find('<div class="bottom-nav">'); b = s.find('</div>', a) + 6
        prev = (f'<a href="{href(f, order[i-1])}"><span class="arrow">←</span> {label(order[i-1])}</a>' if i
                else '<a href="../START-HERE.html"><span class="arrow">←</span> Map</a>')
        nxt = (f'<a href="{href(f, order[i+1])}" class="next">{label(order[i+1])} <span class="arrow">→</span></a>' if i + 1 < len(order)
               else '<a href="../START-HERE.html" class="next">Map <span class="arrow">→</span></a>')
        new = f'<div class="bottom-nav">\n{prev}\n{nxt}\n</div>'
        if s[a:b] != new: f.write_text(s[:a] + new + s[b:]); n += 1
    return n

def check(order):
    faults = []
    for i, f in enumerate(order):
        p, n = links(f)
        want_n = href(f, order[i+1]) if i + 1 < len(order) else '../START-HERE.html'
        want_p = href(f, order[i-1]) if i else '../START-HERE.html'
        if n != want_n: faults.append(f"{f}: next is {n}, should be {want_n}")
        if p != want_p: faults.append(f"{f}: previous is {p}, should be {want_p}")
    return faults

if __name__ == '__main__':
    order = reading_order()
    if '--write' in sys.argv: print(f"  navigation rewritten on {write(order)} pages")
    faults = check(order)
    pages = sum(len(list(Path(d).glob('*.html'))) for d in ('lessons', 'math-weekends', 'catalogues', 'reviews', 'practice'))
    if len(order) != pages:          # an empty or partial order would check nothing and pass
        faults.append(f"the syllabus gives a reading order of {len(order)} pages, but there are {pages}: is it still parseable?")
    print(f"  reading order of {len(order)} pages: {len(faults)} navigation faults")
    for x in faults: print("    " + x)
    sys.exit(1 if faults else 0)
