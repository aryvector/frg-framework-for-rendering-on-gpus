#!/usr/bin/env python3
"""Lists every word course.js will turn into a term link on a page, with its sentence, so a wrong sense can be caught.

    python3 tools/term_links.py lessons/08-builtins-you-use-daily.html [more pages]

It does what assets/course.js does: for each step (div.bite) the first mention of each term's word or forms, outside
code, links, headings, figures and anything inside class "no-term", becomes a link, except in the step that teaches
it. Read the list: "instances" meaning copies in a draw is not the Vulkan instance, and "layer" of an image is not a
validation layer. Wrap such a word as [[word]] in lesson.md (a span with class no-term) to keep it plain.
"""
import html, json, re, sys
from html.parser import HTMLParser
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKIP = {'pre', 'code', 'a', 'dfn', 'h1', 'h2', 'h3', 'h4', 'summary', 'svg', 'script', 'style', 'button'}

def terms():
    text = (ROOT / 'assets' / 'terms.js').read_text()
    return json.loads(text[text.index('{'):text.rindex('}') + 1])

class Steps(HTMLParser):
    """Collects the text of each div.bite, leaving out skipped elements."""
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.stack, self.steps, self.cur, self.depth = [], [], None, 0
    def handle_starttag(self, tag, attrs):
        a = dict(attrs)
        skip = tag in SKIP or 'no-term' in (a.get('class') or '').split()
        bite = tag == 'div' and 'bite' in (a.get('class') or '').split()
        if bite and self.cur is None:
            self.cur = {'id': a.get('id', ''), 'text': []}; self.depth = 0
        if self.cur is not None and tag not in ('br', 'img', 'hr', 'input', 'meta', 'link', 'wbr', 'col', 'source'):
            self.stack.append(skip); self.depth += 1
    def handle_endtag(self, tag):
        if self.cur is not None and tag not in ('br', 'img', 'hr', 'input', 'meta', 'link', 'wbr', 'col', 'source'):
            if self.stack: self.stack.pop()
            self.depth -= 1
            if self.depth == 0:
                self.steps.append(self.cur); self.cur = None
    def handle_data(self, data):
        if self.cur is not None and not any(self.stack):
            self.cur['text'].append(data)

def main(pages):
    t = terms()
    forms = sorted(((f, k) for k, v in t.items() for f in v['forms']), key=lambda x: -len(x[0]))
    pat = re.compile(r'\b(' + '|'.join(re.escape(f) for f, _ in forms) + r')\b', re.I)
    key_of = {f.lower(): k for f, k in forms}
    for page in pages:
        p = Path(page).resolve(); rel = p.relative_to(ROOT).as_posix()
        parser = Steps(); parser.feed(p.read_text())
        print(f'== {rel}')
        for step in parser.steps:
            text = ' '.join(step['text']); text = re.sub(r'\s+', ' ', text)
            seen = set()
            for m in pat.finditer(text):
                k = key_of[m.group(1).lower()]
                url = t[k].get('url', '')
                if k in seen or (url.split('#')[0] == rel and url.endswith('#' + step['id'])): continue
                if url.split('#')[0] == rel:
                    pass
                seen.add(k)
                s = text.rfind('. ', 0, m.start()) + 2; e = text.find('. ', m.end())
                ctx = text[max(s, m.start() - 70):(e if e > 0 else m.end() + 70)][:160]
                print(f'  {step["id"]:9} {m.group(1):22} [{k}]  ...{ctx}...')

if __name__ == '__main__':
    main(sys.argv[1:])
