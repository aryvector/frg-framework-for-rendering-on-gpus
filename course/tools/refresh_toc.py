#!/usr/bin/env python3
"""
Rebuilds the sidebar of lesson and maths pages from the headings they actually
contain.

    python tools/refresh_toc.py [path ...]      (default: every lesson and maths page)

A page's sidebar is written when the page is generated. Rewriting a lesson's
prose changes its headings, and the sidebar then points at sections that no
longer exist. Run this after editing any heading.
"""
import html
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def refresh(path):
    s = path.read_text()
    if '<nav class="toc">' not in s:
        return False
    body = s[s.index('<main>'):]
    heads = re.findall(r'<(h2|h3) id="([^"]+)">(.*?)</\1>', body, re.S)
    seen, items = set(), []
    for lvl, hid, inner in heads:
        if hid in seen:
            continue
        seen.add(hid)
        text = html.unescape(re.sub(r'<[^>]+>', '', inner)).strip()
        items.append((lvl, hid, text))
    toc = '<h4>On this page</h4>\n' + ''.join(
        '<a href="#%s"%s>%s</a>\n' % (hid, ' class="sub"' if lvl == 'h3' else '', html.escape(t))
        for lvl, hid, t in items)
    old = s[s.index('<nav class="toc">'):s.index('</nav>') + len('</nav>')]
    new = '<nav class="toc">\n' + toc + '</nav>'
    if old == new:
        return False
    path.write_text(s.replace(old, new, 1))
    return True

if __name__ == '__main__':
    targets = [Path(a) for a in sys.argv[1:]] or \
              sorted(list((ROOT / 'lessons').glob('*.html')) + list((ROOT / 'math-weekends').glob('*.html')))
    changed = [str(t) for t in targets if refresh(t)]
    print(f"  sidebars rebuilt: {len(changed)}")
    for c in changed[:10]:
        print("   ", c)
