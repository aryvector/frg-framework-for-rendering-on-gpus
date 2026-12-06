"""Small SVG builder for lesson diagrams. Every text is measured with the font the diagram checker uses
(fc-match sans-serif, 10% margin), and a box refuses to be built if its lines do not fit."""
import subprocess, html, shutil
from PIL import ImageFont

def _font(family, fallbacks):
    # shortcut: with no fc-match (Windows) the widths come from a similar font, so the fit check is approximate
    # there; build on Linux, where tools/check_diagrams.py also runs, before a page ships.
    if shutil.which('fc-match'):
        return subprocess.run(['fc-match', '-f', '%{file}', family], capture_output=True, text=True).stdout.strip()
    for name in fallbacks:
        try: ImageFont.truetype(name, 100); return name
        except OSError: pass
    raise OSError(f'no fc-match and none of {fallbacks}: cannot measure figure text')

_FONT = _font('sans-serif', ('DejaVuSans.ttf', 'arial.ttf'))   # Verdana is wider than DejaVu and fails figures that fit
_BASE = ImageFont.truetype(_FONT, 100)

_MONOFONT = _font('monospace', ('DejaVuSansMono.ttf', 'consola.ttf', 'cour.ttf'))
_MONO = ImageFont.truetype(_MONOFONT, 100)
MONO_FAMILY = "JetBrains Mono, DejaVu Sans Mono, monospace"

def width(text, size, mono=False):
    return (_MONO if mono else _BASE).getlength(text) * size / 100.0 * 1.10

def _code(t):
    """A line written `like this` is code: set in the monospace font, without the backticks. A line is all code or
    all plain: a backtick anywhere else would be drawn as itself."""
    if len(t) > 1 and t.startswith('`') and t.endswith('`') and '`' not in t[1:-1]:
        return t[1:-1], True
    assert '`' not in t, f"a figure line mixes code and words, so its backticks would show: {t!r}"
    return t, False

# Colour pairs: fill, stroke, text. Pastels with dark text: they read the same in light and dark mode,
# because every figure sits on its own light card.
COL = {
    'blue':   ('#BEE3F8', '#2B6CB0', '#1A365D'),
    'green':  ('#C6F6D5', '#2F855A', '#1C4532'),
    'red':    ('#FED7D7', '#C53030', '#742A2A'),
    'grey':   ('#EDF2F7', '#718096', '#2D3748'),
    'amber':  ('#FEEBC8', '#C05621', '#652B19'),
    'purple': ('#E9D8FD', '#6B46C1', '#44337A'),
}

class Svg:
    def __init__(self, w, h, name):
        self.w, self.h, self.name, self.parts = w, h, name, []
        self.parts.append(f'<defs><marker id="ah-{name}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" '
                          f'orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="#4A5568"/></marker></defs>')

    def box(self, x, y, w, h, lines, col='grey', size=12, bold_first=False, dashed=False, rx=6):
        fill, stroke, ink = COL[col]
        dash = ' stroke-dasharray="4 3"' if dashed else ''
        self.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"{dash}/>')
        n = len(lines); lh = size + 4
        top = y + h / 2 - (n - 1) * lh / 2 + size * 0.36
        for i, t in enumerate(lines):
            t, mono = _code(t)
            assert width(t, size, mono) + 12 <= w, f"{self.name}: '{t}' ({width(t, size, mono):.0f}px) does not fit a {w}px box"
            weight = ' font-weight="600"' if (bold_first and i == 0 and not mono) else ''
            family = f' font-family="{MONO_FAMILY}"' if mono else ''
            self.parts.append(f'<text x="{x + w / 2:.1f}" y="{top + i * lh:.1f}" text-anchor="middle" font-size="{size}"{weight}{family} fill="{ink}">{html.escape(t)}</text>')
        return self

    def text(self, x, y, t, size=12, col='#2D3748', anchor='start', bold=False):
        wd = width(t, size)
        left = x if anchor == 'start' else x - wd / 2 if anchor == 'middle' else x - wd
        assert left >= 0 and left + wd <= self.w, f"{self.name}: '{t}' runs outside the figure"
        weight = ' font-weight="600"' if bold else ''
        self.parts.append(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}"{weight} fill="{col}">{html.escape(t)}</text>')
        return self

    def arrow(self, x1, y1, x2, y2, dashed=False):
        dash = ' stroke-dasharray="4 3"' if dashed else ''
        self.parts.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#4A5568" stroke-width="1.5"{dash} marker-end="url(#ah-{self.name})"/>')
        return self

    def path(self, d, dashed=False, arrow=True):
        dash = ' stroke-dasharray="4 3"' if dashed else ''
        end = f' marker-end="url(#ah-{self.name})"' if arrow else ''
        self.parts.append(f'<path d="{d}" fill="none" stroke="#4A5568" stroke-width="1.5"{dash}{end}/>')
        return self

    def rect(self, x, y, w, h, col='grey', rx=4, dashed=False):
        """A plain filled rectangle with no text: a bar, a mark, a range."""
        fill, stroke, _ = COL[col]
        dash = ' stroke-dasharray="4 3"' if dashed else ''
        self.parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"{dash}/>')
        return self

    def line(self, x1, y1, x2, y2, dashed=False, col='#718096'):
        dash = ' stroke-dasharray="4 3"' if dashed else ''
        self.parts.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{col}" stroke-width="1.5"{dash}/>')
        return self

    def html(self):
        body = '\n  '.join(self.parts)
        return (f'<div class="fig"><!-- diagram:{self.name} -->\n<svg viewBox="0 0 {self.w} {self.h}" xmlns="http://www.w3.org/2000/svg" '
                f'style="max-width:100%;height:auto;margin:0">\n  {body}\n</svg></div>')

def flow(name, items, main_w=390, side_w=290, size=14, total_w=760, note=None):
    """A flowchart of the usual shape: a column of steps, where a check can leave to the right.

    items, top to bottom:
      ('start', [lines])                 the call being made (grey, first line bold)
      ('do', [lines]) / ('do', [lines], col)
      ('if', [code, words], [side lines], side_col, 'exit' or 'join')
           a check: the condition as the code writes it, then in plain words. "yes" goes right to the side box;
           'join' brings the side box back into the next step, 'exit' leaves (a return).
      ('end', [lines]) / ('end', [lines], col)   where it finishes (green; col 'red' when the last way out is an error)
    note: a line of text under the chart."""
    lh = size + 4
    def bh(lines): return 16 + lh * len(lines)
    x0, gap = 20, 34
    x1 = total_w - side_w - 10
    y = 14
    placed = []
    for it in items:
        lines = it[1]
        placed.append((it, y, bh(lines)))
        y += bh(lines) + gap
    height = y - gap + 14 + (24 if note else 0)
    s = Svg(total_w, int(height), name)
    for i, (it, y, h) in enumerate(placed):
        kind = it[0]
        col = {'start': 'grey', 'do': it[2] if len(it) > 2 else 'blue', 'if': 'amber',
               'end': it[2] if kind == 'end' and len(it) > 2 else 'green'}[kind]
        s.box(x0, y, main_w, h, it[1], col, size, bold_first=(kind in ('start', 'if')))
        if i + 1 < len(placed):
            ny = placed[i + 1][1]
            s.arrow(x0 + main_w / 2, y + h, x0 + main_w / 2, ny - 2)
            if kind == 'if': s.text(x0 + main_w / 2 + 8, y + h + gap / 2 + 4, 'no', 12, '#2D3748')
        if kind == 'if':
            side, side_col, how = it[2], it[3], it[4]
            sh_ = bh(side)
            sy = y + h / 2 - sh_ / 2
            s.box(x1, sy, side_w, sh_, side, side_col, size)
            s.arrow(x0 + main_w, y + h / 2, x1 - 2, y + h / 2)
            hgap = x1 - (x0 + main_w)
            assert hgap >= 40, f"{name}: {hgap}px between a check and its side box: 'yes' would sit on the arrow head (40 needed)"
            s.text(x0 + main_w + hgap / 2 - 4, y + h / 2 - 6, 'yes', 12, '#2D3748', 'middle')
            if how == 'join' and i + 1 < len(placed):
                ny, nh = placed[i + 1][1], placed[i + 1][2]
                if placed[i + 1][0][0] == 'if':   # the next check has its own "yes" on its right: come in from above
                    jx = x0 + main_w - 30
                    s.path(f'M{x1 + side_w / 2},{sy + sh_} L{x1 + side_w / 2},{ny - gap / 2} L{jx},{ny - gap / 2} L{jx},{ny - 2}')
                else:
                    s.path(f'M{x1 + side_w / 2},{sy + sh_} L{x1 + side_w / 2},{ny + nh / 2} L{x0 + main_w + 2},{ny + nh / 2}')
    if note: s.text(total_w / 2, height - 12, note, 12, '#2D3748', 'middle')
    return s
