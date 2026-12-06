#!/usr/bin/env python3
"""
Regenerates the "checks you are aiming at" table on each shader lesson page
from that lesson's spec file.

    python tools/sync_check_tables.py        (from the course root)

The tables used to be written by hand, copied from the spec. When Lesson 35's
spec was rebuilt, its table still quoted colours the spec no longer expected and
a check it no longer had. Now the spec is the only place a check is written, and
the page shows what the spec actually contains. Run it after editing any spec.
"""
import html
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def checks(spec_text):
    out, cur = [], None
    for line in spec_text.splitlines():
        head = line.split(' ', 1)[0]
        if head in ('pixel', 'mean', 'monotonic', 'symmetric', 'requires', 'forbids'):
            cur = {'kind': head, 'arg': line[len(head):].strip(), 'title': '', 'why': ''}
            out.append(cur)
        elif cur is not None and head in ('title', 'why'):
            cur[head] = line[len(head):].strip()
    return out

def first_sentence(text, limit=170):
    m = re.match(r'(.+?[.!?])(\s|$)', text)
    s = m.group(1) if m else text
    return s if len(s) <= limit else s[:limit].rsplit(' ', 1)[0] + '…'

def what_is_checked(c):
    k, a = c['kind'], c['arg']
    if k == 'pixel':
        m = re.match(r'(\d+) (\d+) rgb (\d+) (\d+) (\d+)(?: tol (\d+))?', a)
        if not m: return 'a pixel'
        # a tolerance above rounding's is part of what is checked: a loose check must say so
        within = f', within {m.group(6)}' if m.group(6) and int(m.group(6)) > 5 else ''
        return f'pixel ({m.group(1)}, {m.group(2)}) is rgb({m.group(3)}, {m.group(4)}, {m.group(5)}){within}'
    if k == 'mean':      return 'average brightness between ' + a.replace(' ', ' and ', 1)
    if k == 'monotonic': return 'brightness changes one way across a row'
    if k == 'symmetric': return 'the image mirrors about an axis'
    name = a.split()[0]
    if k == 'requires':  return f'the compiled shader uses <code>{html.escape(name)}</code>'
    return f'the compiled shader does not use <code>{html.escape(name)}</code>'

def table(spec_text):
    rows = ''.join(
        '<tr><td style="padding:5px 8px"><strong>%s</strong><br><span style="color:var(--muted);font-size:13px">%s</span></td>'
        '<td style="padding:5px 8px">%s</td></tr>' % (html.escape(c['title']), what_is_checked(c), html.escape(first_sentence(c['why'])))
        for c in checks(spec_text))
    return ('<table style="width:100%;border-collapse:collapse;font-size:15px">\n'
            '<tr style="text-align:left;border-bottom:1px solid var(--line)"><th style="padding:6px 8px">Check</th>'
            '<th style="padding:6px 8px">Why it is there</th></tr>' + rows + '</table>')

if __name__ == '__main__':
    changed = 0
    for page in sorted((ROOT / 'lessons').glob('*.html')):
        s = page.read_text()
        marker = 'The checks you are aiming at</h3>'
        if marker not in s:
            continue
        spec = ROOT / 'shader-specs' / f"lesson{page.name.split('-')[0]}.spec"
        if not spec.exists():
            continue
        i = s.index(marker) + len(marker)
        a = s.index('<table', i); b = s.index('</table>', a) + len('</table>')
        new = s[:a] + table(spec.read_text()) + s[b:]
        if new != s:
            page.write_text(new); changed += 1
    print(f'  checks tables regenerated from their specs: {changed}')
