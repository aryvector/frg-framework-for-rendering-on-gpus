import sys
from pathlib import Path
from html.parser import HTMLParser
VOID = {'br','img','meta','link','input','hr','source','wbr','area','base','col','embed','param','track'}
class P(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True); self.stack=[]; self.bad=[]
    def handle_starttag(self, tag, attrs):
        if tag not in VOID: self.stack.append((tag, self.getpos()[0]))
    def handle_endtag(self, tag):
        if tag in VOID: return
        if self.stack and self.stack[-1][0] == tag: self.stack.pop(); return
        self.bad.append((self.getpos()[0], tag, [t for t,_ in self.stack[-3:]]))
        for i in range(len(self.stack)-1, -1, -1):
            if self.stack[i][0] == tag: del self.stack[i:]; break
res = {}
for f in sorted(Path('.').rglob('*.html')):
    p = P(); p.feed(f.read_text())
    left = [(t,l) for t,l in p.stack if t not in ('html','body')]
    if p.bad or left: res[str(f)] = (p.bad, left)
print(f"  pages checked: {len(list(Path('.').rglob('*.html')))}, structural problems: {len(res)}")
for f,(bad,left) in res.items(): print("   ", f, bad[:2], left[:2])
sys.exit(1 if res else 0)
