import re, html, sys
from pathlib import Path
from urllib.parse import unquote
from frgpaths import COURSE_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
# linkcheck.py [COURSE]: every href/src in the course's pages resolves (file and #anchor); default the live course
C = Path(sys.argv[1] if len(sys.argv) > 1 else COURSE_DIR); bad = 0; n = 0
ids = {}
def anchors(p):
    if p not in ids: ids[p] = set(re.findall(r'\bid="([^"]+)"', p.read_text(encoding='utf-8', errors='replace')))
    return ids[p]
for page in sorted(C.rglob('*.html')):
    if any(x in page.parts for x in ('build', 'Build', 'Output', '.git', 'node_modules')): continue
    t = page.read_text(encoding='utf-8', errors='replace')
    for m in re.finditer(r'\b(?:href|src)="([^"#?]*)(#[^"]*)?"', t):
        u, frag = html.unescape(m.group(1)), m.group(2)
        if re.match(r'[a-z]+:', u) or u.startswith('//'): continue
        tgt = (page.parent / unquote(u)).resolve() if u else page
        n += 1
        if not tgt.exists():
            bad += 1; print(f'{page.relative_to(C)}: missing {u}'); continue
        if frag and frag != '#' and tgt.suffix == '.html' and frag[1:] not in anchors(tgt) and not frag.startswith('#:~:'):
            bad += 1; print(f'{page.relative_to(C)}: no anchor {u}{frag}')
print(f'{n} links, {bad} broken'); sys.exit(1 if bad else 0)
