#!/usr/bin/env python3
"""words.py PAGE.html [PAGE.html ...]: the required reading of a built lesson page, in words.
Required reading is the text of <main> outside closed boxes (<details>: "Need a reminder?", "Deeper", the held
answers, "When you are stuck"), code blocks, figures, scripts and the page's navigation. Also printed: the words in
closed boxes, so a rewrite that only folds text away shows it."""
import sys
from html.parser import HTMLParser
VOID = {'br', 'img', 'hr', 'meta', 'link', 'input', 'source', 'wbr', 'col', 'area', 'base', 'embed', 'param', 'track'}
class Count(HTMLParser):
    def __init__(self):
        super().__init__(); self.stack = []; self.n = {'required': 0, 'closed boxes': 0, 'code': 0}
    def handle_starttag(self, tag, a):
        if tag not in VOID: self.stack.append((tag, dict(a).get('class') or ''))
    def handle_endtag(self, tag):
        while self.stack:
            if self.stack.pop()[0] == tag: break
    def handle_data(self, d):
        tags = [t for t, _ in self.stack]; cls = ' '.join(c for _, c in self.stack).split()
        if 'main' not in tags or {'script', 'style', 'svg', 'nav', 'figure'} & set(tags): return
        if {'rail', 'bottom-nav', 'top-nav', 'step-map'} & set(cls): return
        key = 'closed boxes' if 'details' in tags else 'code' if 'pre' in tags else 'required'
        self.n[key] += len(d.split())
for f in sys.argv[1:]:
    c = Count(); c.feed(open(f, encoding='utf-8').read())
    print(f'{f.rsplit("/", 1)[-1]}: required {c.n["required"]}, in closed boxes {c.n["closed boxes"]}, code {c.n["code"]}')
