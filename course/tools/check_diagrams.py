#!/usr/bin/env python3
"""Checks every diagram on every page: text outside its frame, and text colliding with text.

Sizes and alignment are resolved as the browser resolves them — inline style, then the
page's class rules (a class rule beats a font-size attribute in SVG), then the attribute,
then enclosing groups, then the page's 17px — and text is measured with the renderer's own
font, with 10% to spare, because platforms' fonts differ. Every rule here was learned by a
rendered picture contradicting an earlier version of this script.

    python3 tools/check_diagrams.py        exit status 1 if anything is found
"""
# Every diagram on every page: each text measured in full with the renderer's font
# (DejaVu Sans), its size and anchor resolved as the browser resolves them —
# attribute, inline style, class rule from the page's <style> blocks, enclosing
# group, then the page's 17px — and each rectangle by its edges.
import re, html, subprocess, time
from pathlib import Path
from PIL import ImageFont
def read_page(p):
    """p's text. While lesson.py replaces a page, Windows refuses to open it for a moment (PermissionError): try again,
    for up to 10 s."""
    for i in range(50):
        try: return p.read_text()
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)
FONT = subprocess.run(['fc-match', '-f', '%{file}', 'sans-serif'], capture_output=True, text=True).stdout.strip()
BODY_PX = 17.0
# Renderers and platform fonts differ: measured here, the renderer drew text about 5% wider
# than the font's metrics, and learners' fonts differ again. Text must fit with 10% to spare.
MARGIN = 1.10
class _Scaled:
    """A font measured at 100px and scaled, so fractional sizes such as 10.6px are
    measured as themselves, not rounded to a whole pixel."""
    _base = None
    def __init__(self, size): self.size = size
    def getlength(self, t):
        if _Scaled._base is None: _Scaled._base = ImageFont.truetype(FONT, 100)
        return _Scaled._base.getlength(t) * self.size / 100.0
def font(sz): return _Scaled(max(1.0, float(sz)))
MONO = subprocess.run(['fc-match', '-f', '%{file}', 'monospace'], capture_output=True, text=True).stdout.strip()
class _ScaledMono(_Scaled):
    _base = None
    def getlength(self, t):
        if _ScaledMono._base is None: _ScaledMono._base = ImageFont.truetype(MONO, 100)
        return _ScaledMono._base.getlength(t) * self.size / 100.0
def font_for(a, sz):
    """Code in a figure is set in the monospace font (font-family="...monospace"), and measured with one."""
    return _ScaledMono(max(1.0, float(sz))) if re.search(r'font-family="[^"]*mono', a, re.I) else font(sz)

def attr(a, k, d=0.0):
    m = re.search(rf'(?<![\w-]){k}="([^"]*)"', a)
    if not m: return d
    n = re.match(r'-?[0-9.]+', m.group(1).strip()); return float(n.group(0)) if n else d
def class_rules(page_text):
    rules = {}
    for st in re.findall(r'<style[^>]*>(.*?)</style>', page_text, re.S):
        for m in re.finditer(r'\.([\w-]+)\s*\{([^}]*)\}', st):
            rules[m.group(1)] = m.group(2)
    return rules
def own(a, rules, prop):
    """The browser's order: inline style, then class rules, then the presentation attribute.
    (A CSS class rule overrides a font-size attribute in SVG — measured, the hard way.)"""
    if prop == 'font-size':
        m = re.search(r'font-size:\s*([0-9.]+)px', a)
        if m: return float(m.group(1))
    else:
        m = re.search(r'text-anchor:\s*([\w-]+)', a)
        if m: return m.group(1)
    for c in (re.search(r'class="([^"]+)"', a).group(1).split() if 'class="' in a else []):
        r = rules.get(c, '')
        m = re.search(r'font-size:\s*([0-9.]+)px', r) if prop == 'font-size' else re.search(r'text-anchor:\s*([\w-]+)', r)
        if m: return float(m.group(1)) if prop == 'font-size' else m.group(1)
    if prop == 'font-size':
        if re.search(r'(?<![\w-])font-size="', a): return attr(a, 'font-size')
    else:
        m = re.search(r'text-anchor="([^"]+)"', a)
        if m: return m.group(1)
    return None

def texts(svg_open, body, rules):
    """(attrs, text, x, y, size, anchor) for each text, with group inheritance."""
    stack = [svg_open]; out = []
    # Two alternatives, so a group tag never swallows the text after it — it did,
    # and the first text in every group went unchecked.
    for m in re.finditer(r'<(/?)g\b([^>]*)>|<text\b([^>]*)>(.*?)</text>', body, re.S):
        if m.group(3) is None and m.group(4) is None: close, tag, a, inner = m.group(1), 'g', m.group(2), None
        else: close, tag, a, inner = '', 'text', m.group(3), m.group(4)
        if tag == 'g':
            if close: stack.pop() if len(stack) > 1 else None
            elif not a.rstrip().endswith('/'): stack.append(a)
            continue
        if any('transform=' in s for s in stack[1:]) or 'transform=' in a: continue
        txt = html.unescape(re.sub(r'<[^>]+>', '', inner or '')).strip()
        if not txt: continue
        fs = own(a, rules, 'font-size'); anc = own(a, rules, 'anchor')
        for anc_attrs in reversed(stack):
            if fs is None: fs = own(anc_attrs, rules, 'font-size')
            if anc is None: anc = own(anc_attrs, rules, 'anchor')
        out.append((a, inner, txt, attr(a, 'x'), attr(a, 'y'), fs or BODY_PX, anc or 'start'))
    return out
def scan(pages):
    out = []
    for p in pages:
        s = read_page(p); rules = class_rules(s)
        for m in re.finditer(r'<svg([^>]*viewBox="([-0-9. ]+)"[^>]*)>(.*?)</svg>', s, re.S):
            vx, vy, vw, vh = [float(x) for x in m.group(2).split()]
            for a, inner, txt, x, y, fs, anc in texts(m.group(1), m.group(3), rules):
                bold = 'font-weight="700"' in a or 'font-weight="bold"' in a or 'font-weight:700' in a
                w = font_for(a, fs).getlength(txt) * (1.06 if bold else 1.0) * MARGIN
                l, r = (x, x + w) if anc == 'start' else ((x - w / 2, x + w / 2) if anc == 'middle' else (x - w, x))
                if r > vx + vw + 1 or l < vx - 1 or y > vy + vh + 1 or y - 0.75 * fs < vy - 1:
                    out.append((p.as_posix(), 'text', round(max(r - vx - vw, vx - l, y - vy - vh, vy - (y - 0.75 * fs), 0)), txt[:60]))
            body = re.sub(r'<g[^>]*transform=[^>]*>.*?</g>', '', m.group(3), flags=re.S)
            for rr in re.finditer(r'<rect([^>]*)/?>', body):
                a = rr.group(1)
                if 'transform' in a: continue
                if attr(a, 'x') + attr(a, 'width') > vx + vw + 1 or attr(a, 'y') + attr(a, 'height') > vy + vh + 1:
                    out.append((p.as_posix(), 'rect', round(attr(a, 'x') + attr(a, 'width') - vw), ''))
    return out
def collisions(pages, pad=1.0):
    """Pairs of texts in the same diagram whose boxes overlap."""
    out = []
    for p in pages:
        s = read_page(p); rules = class_rules(s)
        for m in re.finditer(r'<svg([^>]*viewBox="([-0-9. ]+)"[^>]*)>(.*?)</svg>', s, re.S):
            boxes = []
            for a, inner, txt, x, y, fs, anc in texts(m.group(1), m.group(3), rules):
                w = font_for(a, fs).getlength(txt)
                l, r = (x, x + w) if anc == 'start' else ((x - w / 2, x + w / 2) if anc == 'middle' else (x - w, x))
                boxes.append((l, y - 0.78 * fs, r, y + 0.22 * fs, txt))
            for i in range(len(boxes)):
                for j in range(i + 1, len(boxes)):
                    a1, b1 = boxes[i], boxes[j]
                    ox = min(a1[2], b1[2]) - max(a1[0], b1[0]); oy = min(a1[3], b1[3]) - max(a1[1], b1[1])
                    if ox > pad and oy > pad:
                        out.append((p.as_posix(), round(ox), round(oy), a1[4][:34], b1[4][:34]))
    return out


if __name__ == '__main__':
    import sys
    pages = sorted(list(Path('lessons').glob('*.html')) + list(Path('math-weekends').glob('*.html')) + [Path('START-HERE.html')])
    over = scan(pages); coll = collisions(pages)
    print(f"  diagrams on {len(pages)} pages: {len(over)} texts outside their frame, {len(coll)} text collisions")
    for r in over: print(f"    outside  {r[0]}: over by {r[2]}  {r[3]}")
    for r in coll: print(f"    collide  {r[0]}: '{r[3]}' / '{r[4]}'")
    sys.exit(1 if over or coll else 0)
