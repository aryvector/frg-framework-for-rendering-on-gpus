#!/usr/bin/env python3
"""The site's index, for the toolbar's tree and search and for the Hub.

  assets/site-nav.js     every lesson and maths day in reading order — title, part, chapter,
                         and the checks it requires — plus the docs. Small; every page loads it.
  assets/site-search.js  the text of every page, section by section. Loaded only when you search.

    python3 tools/make_site_index.py           write both
    python3 tools/make_site_index.py --check   exit 1 if either is out of date
"""
import html, json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from navigation import reading_order, label
from readpage import read_page

def chapter_of():
    syl = Path('docs/SYLLABUS.md').read_text(); out = {}
    for p in re.split(r'\n## Part ', syl)[1:]:
        pn = int(p[0])
        for w in re.split(r'\n### Chapter ', p)[1:]:
            for n in re.findall(r'^\| (\d+) \|', w, re.M): out[int(n)] = (pn, int(w[0]))
    return out

def requires(n):
    reqs = []
    # Test13Foo.cpp is Lesson 13's; Test133Foo.cpp is not (a bare glob on Test13* matched it, 3 November)
    if any(re.fullmatch(rf'Test{n:02d}[A-Za-z_].*\.cpp', f.name) for f in Path('frg/tests').iterdir()): reqs.append('engine')
    if Path(f'Apps/{n:02d}a/README.md').exists(): reqs.append('app')   # both apps, a and b: status.js
    elif Path(f'shader-specs/lesson{n:02d}.spec').exists(): reqs.append('shader')
    return reqs

def text_of(fragment):
    fragment = re.sub(r'<(svg|script|style|pre)\b.*?</\1>', ' ', fragment, flags=re.S)
    return ' '.join(html.unescape(re.sub(r'<[^>]+>', ' ', fragment)).split())

def sections(path):
    s = read_page(path)
    body = s[s.find('<main'):] if '<main' in s else s
    body = re.sub(r'<nav class="toc">.*?</nav>', ' ', body, flags=re.S)
    parts = re.split(r'(<h[23][^>]*>.*?</h[23]>)', body, flags=re.S)
    out = [{'id': '', 'h': '', 't': text_of(parts[0])[:2000]}]
    for i in range(1, len(parts) - 1, 2):
        h = parts[i]; m = re.search(r'id="([^"]+)"', h)
        out.append({'id': m.group(1) if m else '', 'h': text_of(h), 't': text_of(parts[i + 1])[:2000]})
    return [x for x in out if x['h'] or x['t']]

def build():
    chapters = chapter_of(); items = []; catalogues = []
    review_manifest = json.loads(Path('reviews/placement.json').read_text()) if Path('reviews/placement.json').exists() else []
    practice_manifest = json.loads(Path('practice/placement.json').read_text()) if Path('practice/placement.json').exists() else []
    if not chapters: raise SystemExit('  site index: the syllabus gave no chapters — refusing to write an empty index')
    for f in reading_order():
        url = f.as_posix(); t = label(f)
        if f.parent.name == 'lessons':
            n = int(f.name.split('-')[0]); pn, wk = chapters.get(n, (0, 0))
            eb = re.search(r'<div class="eyebrow">([^<]*)</div>', read_page(f))
            last = eb.group(1).split('·')[-1].strip() if eb else ''
            typ = {'Engine': 'engine', 'Shader': 'shader', 'Engine and shader': 'both', 'Testing': 'testing'}.get(last, 'shader')
            items.append({'key': f'L{n:02d}', 'num': n, 'kind': 'lesson', 'type': typ, 'url': url, 'title': t, 'part': pn, 'chapter': wk, 'requires': requires(n)})
        elif f.parent.name == 'practice':
            r = next(x for x in practice_manifest if x['file'] == url)
            items.append({'key': r['key'], 'num': 0, 'kind': 'practice', 'type': 'practice', 'url': url, 'title': r['title'],
                          'part': r['part'], 'chapter': r['chapter'], 'requires': []})
        elif f.parent.name == 'reviews':
            r = next(x for x in review_manifest if x['file'] == url)
            items.append({'key': r['key'], 'num': 0, 'kind': 'review', 'type': 'review', 'url': url, 'title': r['title'],
                          'part': r['part'], 'chapter': r['chapter'], 'requires': []})
        elif f.parent.name == 'catalogues':
            catalogues.append({'part': int(re.search(r'part-(\d+)', f.name).group(1)), 'url': url, 'title': t})
        else:
            m = int(re.match(r'M(\d+)', f.name).group(1))
            items.append({'key': f'M{m}', 'num': m, 'kind': 'maths', 'type': 'maths', 'url': url, 'title': t, 'part': (m - 1) // 4 + 1, 'chapter': (m - 1) % 4 + 1, 'requires': []})
    docs = []
    for d in sorted(Path('docs').glob('*.html')):
        tt = re.search(r'<title>([^<]*)</title>', read_page(d))
        docs.append({'url': d.as_posix(), 'title': re.sub(r'\s+—\s+(FRG|GPU Depth)\s*$', '', tt.group(1)) if tt else d.stem})
    parts = {}
    for p in re.split(r'\n## Part ', Path('docs/SYLLABUS.md').read_text())[1:]:
        parts[int(p[0])] = p.split('\n')[0].lstrip('0123456789 ·—:-').strip()
    nav = {'items': items, 'docs': docs, 'parts': parts, 'catalogues': catalogues}
    pages = [{'url': it['url'], 'title': it['title'], 'sections': sections(Path(it['url']))} for it in items]
    pages += [{'url': c['url'], 'title': c['title'], 'sections': sections(Path(c['url']))} for c in catalogues]
    # STATUS is the course's history: what was true on each date, old paths and numbers included. It stays in the
    # docs list but out of the search, which should find only what is true now (12 November).
    pages += [{'url': d['url'], 'title': d['title'], 'sections': sections(Path(d['url']))} for d in docs
              if not d['url'].endswith('STATUS.html')]
    pages.append({'url': 'START-HERE.html', 'title': 'Start here — the map', 'sections': sections(Path('START-HERE.html'))})
    head = '/* Generated by tools/make_site_index.py — do not edit by hand. */\n'
    return (head + 'window.FRG_SITE = ' + json.dumps(nav, ensure_ascii=False, separators=(',', ':')) + ';\n',
            head + 'window.FRG_SEARCH = ' + json.dumps(pages, ensure_ascii=False, separators=(',', ':')) + ';\n')

if __name__ == '__main__':
    nav, search = build()
    targets = {Path('assets/site-nav.js'): nav, Path('assets/site-search.js'): search}
    if '--check' in sys.argv:
        stale = [str(p) for p, v in targets.items() if not p.exists() or p.read_text() != v]
        print(f"  site index: {'up to date' if not stale else 'OUT OF DATE: ' + ', '.join(stale)}")
        sys.exit(1 if stale else 0)
    for p, v in targets.items(): p.write_text(v)
    d = json.loads(nav[nav.index('=') + 1:].rstrip(';\n'))
    print(f"  site index: {len(d['items'])} pages that count towards progress, {len(d['docs'])} docs; "
          f"nav {len(nav) // 1024} KB, search {len(search) // 1024} KB")
