"""Writes the README's pictures, each in a light and a dark version (the README picks one by the reader's theme):
banner-light.svg, banner-dark.svg, progress-light.svg, progress-dark.svg.

    python .github/readme/make_readme_art.py DONE      DONE = the last lesson redone on Windows (for example 70)

Run it from the repo root after each batch's tag, then commit the four SVGs with the README. The lessons and their
parts come from course/assets/site-nav.js (written by course/tools/make_site_index.py). The look is the one FRG Hub
and the course pages use (hub/ui/tokens.css, direction 4): JetBrains Mono, sharp corners, no shadows, 1px lines,
one accent. The Hub's two font files are embedded, so GitHub shows the same letters everywhere."""
import base64, json, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
PARTS = ['Vertex to pixel', 'Materials and the frame', 'Compute, async, memory', 'GPU-driven rendering',
         'Ray tracing', 'Path tracing and beyond']
# hub/ui/tokens.css. lit and shade are the two faces of the app icon's triangle (E1); on the light paper they move one
# step darker, as the tokens do (#c6ff00 cannot be seen on #f6f4ee).
THEMES = {
    'light': dict(bg='#f6f4ee', ink='#1a1a1a', muted='#6b6b6b', line='#c9c5ba', lit='#7a9900', shade='#5a7300',
                  acc='#5a7300'),
    'dark': dict(bg='#0e0e0e', ink='#e8e6df', muted='#8a8a8a', line='#2a2a2a', lit='#c6ff00', shade='#7a9900',
                 acc='#c6ff00'),
}
FAMILY = "font-family=\"'JetBrains Mono', Consolas, ui-monospace, monospace\""
EM = 0.6  # JetBrains Mono: every letter is 600/1000 of the font size wide


def font_css():
    css = []
    for weight in (400, 700):
        data = base64.b64encode((ROOT / f'hub/ui/fonts/jetbrains-mono-latin-{weight}-normal.woff2').read_bytes())
        css.append(f"@font-face{{font-family:'JetBrains Mono';font-weight:{weight};"
                   f"src:url(data:font/woff2;base64,{data.decode('ascii')}) format('woff2')}}")
    return '<style>' + ''.join(css) + '</style>'


def text(x, y, size, fill, s, bold=False, anchor=None):
    assert s.isascii(), s  # the Hub's font files hold Latin only; ASCII keeps the widths below exact
    s = s.replace('&', '&amp;').replace('<', '&lt;')
    extra = (' font-weight="700"' if bold else '') + (f' text-anchor="{anchor}"' if anchor else '')
    return f'<text x="{x}" y="{y}" {FAMILY} font-size="{size}"{extra} fill="{fill}">{s}</text>'


def frame(w, h, t, label, style):
    return [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img" '
            f'aria-label="{label}">', style,
            f'<rect x="0.5" y="0.5" width="{w - 1}" height="{h - 1}" fill="{t["bg"]}" stroke="{t["line"]}"/>']


def lessons():
    src = (ROOT / 'course/assets/site-nav.js').read_text(encoding='utf-8')
    site = json.loads(src[src.index('{'):src.rindex('}') + 1])
    return sorted((i['num'], i['part']) for i in site['items'] if i['kind'] == 'lesson')


def progress(done, t, style):
    ls = lessons()
    assert len(ls) == 154 and 1 <= done <= 154, (len(ls), done)
    rows = [[n for n, p in ls if p == k] for k in range(1, 7)]
    assert [len(r) for r in rows] == [25, 29, 27, 32, 20, 21], [len(r) for r in rows]
    cell, gap, top, row, fs = 14, 4, 76, 38, 12
    left = 24 + round(max(len(f'Part {k + 1} {p}') for k, p in enumerate(PARTS)) * fs * EM) + 20
    width = left + max(map(len, rows)) * (cell + gap) + round(len('32/32') * fs * EM) + 30
    height = top + 6 * row + 44
    out = frame(width, height, t, f'{done} of 154 lessons redone on Windows', style)
    title = f'{done}/154'
    out += [text(24, 40, 18, t['acc'], title, bold=True),
            text(24 + round((len(title) + 1) * 18 * EM), 40, 18, t['ink'], 'lessons redone on Windows', bold=True),
            text(width - 24, 40, fs, t['muted'], 'one square per lesson', anchor='end'),
            f'<line x1="24" y1="56.5" x2="{width - 24}" y2="56.5" stroke="{t["line"]}"/>']
    for k, nums in enumerate(rows):
        y = top + k * row
        got = sum(n <= done for n in nums)
        out.append(f'<text x="24" y="{y + 11}" {FAMILY} font-size="{fs}" font-weight="700" fill="{t["ink"]}">'
                   f'Part {k + 1} <tspan fill="{t["muted"]}" font-weight="400">{PARTS[k]}</tspan></text>')
        colour = t['acc'] if got == len(nums) else t['ink'] if got else t['muted']
        out.append(text(left + len(nums) * (cell + gap) + 8, y + 11, fs, colour, f'{got}/{len(nums)}'))
        for i, n in enumerate(nums):
            x = left + i * (cell + gap)
            if n <= done:
                out.append(f'<rect x="{x}" y="{y}" width="{cell}" height="{cell}" fill="{t["lit"]}">'
                           f'<title>Lesson {n:02d}</title></rect>')
            else:
                out.append(f'<rect x="{x + 0.5}" y="{y + 0.5}" width="{cell - 1}" height="{cell - 1}" fill="none" '
                           f'stroke="{t["muted"]}" stroke-opacity="0.45"><title>Lesson {n:02d}</title></rect>')
        out.append(text(left, y + cell + 12, 10, t['muted'], f'{nums[0]:02d}'))
        out.append(text(left + (len(nums) - 1) * (cell + gap) + cell, y + cell + 12, 10, t['muted'], f'{nums[-1]:02d}',
                        anchor='end'))
    ly = height - 24
    a = 'redone on Windows, in the current page shape'
    b = 'still the older page, outputs from before the move to Windows'
    bx = 24 + 18 + round(len(a) * fs * EM) + 28
    out += [f'<rect x="24" y="{ly - 10}" width="12" height="12" fill="{t["lit"]}"/>',
            text(42, ly, fs, t['muted'], a),
            f'<rect x="{bx + 0.5}" y="{ly - 9.5}" width="11" height="11" fill="none" stroke="{t["muted"]}" '
            f'stroke-opacity="0.45"/>',
            text(bx + 18, ly, fs, t['muted'], b), '</svg>']
    assert bx + 18 + len(b) * fs * EM < width - 16, 'legend too wide'
    return '\n'.join(out) + '\n'


def banner(t, style):
    w, h = 880, 220
    out = frame(w, h, t, 'FRG: Framework for Rendering on GPUs', style)
    # The app icon (E1, hub/src-tauri/icons): a dark square, a thin cream F, a lit triangle. Scaled from 64 to 72 px.
    out += ['<g transform="translate(40 40) scale(1.125)">',
            f'<rect x="0.5" y="0.5" width="63" height="63" fill="#0e0e0e" stroke="{t["line"]}" stroke-width="0.9"/>',
            '<path d="M14 8h31v3H17v17h19v3H17v25h-3z" fill="#e8e6df"/>',
            '<path d="M45 34L31 56h14z" fill="#c6ff00"/>', '<path d="M45 34L59 56H45z" fill="#7a9900"/>', '</g>',
            text(132, 80, 40, t['ink'], 'FRG', bold=True),
            text(133, 106, 16, t['muted'], 'Framework for Rendering on GPUs'),
            text(40, 162, 14, t['ink'], 'A self-study course: build a Vulkan library in C++,'),
            text(40, 184, 14, t['ink'], 'test first, in 154 lessons on Windows.'),
            f'<line x1="540.5" y1="20" x2="540.5" y2="{h - 20}" stroke="{t["line"]}"/>']
    # The course's first idea, vertex to pixel: the icon's triangle rasterised on a pixel grid. A square is filled when
    # its centre is inside the triangle, lit left of the apex and in shade right of it, as on the icon.
    s, gx0, gy0, cols, nrows = 12, 562, 20, 24, 15
    a, b, c = (574, 188), (850, 188), (712, 32)
    gx1, gy1 = gx0 + cols * s, gy0 + nrows * s
    grid = ''.join(f'M{gx0 + i * s + 0.5} {gy0}V{gy1}' for i in range(cols + 1))
    grid += ''.join(f'M{gx0} {gy0 + j * s + 0.5}H{gx1 + 1}' for j in range(nrows + 1))
    out.append(f'<path d="{grid}" stroke="{t["line"]}" fill="none"/>')

    def inside(px, py):
        def side(p, q):
            return (q[0] - p[0]) * (py - p[1]) - (q[1] - p[1]) * (px - p[0])
        d = side(a, b), side(b, c), side(c, a)
        return all(v >= 0 for v in d) or all(v <= 0 for v in d)
    for j in range(nrows):
        for i in range(cols):
            x, y = gx0 + i * s, gy0 + j * s
            if inside(x + s / 2, y + s / 2):
                out.append(f'<rect x="{x + 2}" y="{y + 2}" width="{s - 3}" height="{s - 3}" '
                           f'fill="{t["lit"] if x + s / 2 < c[0] else t["shade"]}"/>')
    out.append(f'<polygon points="{a[0]},{a[1]} {b[0]},{b[1]} {c[0]},{c[1]}" fill="none" stroke="{t["ink"]}"/>')
    out += [f'<rect x="{p[0] - 3}" y="{p[1] - 3}" width="6" height="6" fill="{t["ink"]}"/>' for p in (a, b, c)]
    out.append('</svg>')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    if len(sys.argv) != 2: raise SystemExit(__doc__)
    style = font_css()
    for name, t in THEMES.items():
        (OUT / f'progress-{name}.svg').write_text(progress(int(sys.argv[1]), t, style), encoding='utf-8', newline='\n')
        (OUT / f'banner-{name}.svg').write_text(banner(t, style), encoding='utf-8', newline='\n')
    print('wrote banner-light.svg, banner-dark.svg, progress-light.svg, progress-dark.svg')
