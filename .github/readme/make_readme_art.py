"""Writes the README's pictures, each in a light and a dark version (the README picks one by the reader's theme):
banner, progress, route (the six parts), takeaway (what you keep) and loop (a lesson), each
-light.svg and -dark.svg. route and takeaway embed course pictures (course/lessons/images), so they need Pillow.

    python .github/readme/make_readme_art.py DONE [--narrow DIR]   DONE = the last lesson redone on Windows (for example 70)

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
            text(40, 184, 14, t['ink'], 'test first, in 154 lessons, on Windows and Linux.'),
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


def picture(name, w, h, crop=None):
    """A course picture (course/lessons/images/NAME), cropped to w:h (or to the box CROP first), as an <image> source."""
    import io
    from PIL import Image
    im = Image.open(ROOT / 'course/lessons/images' / name).convert('RGB')
    if crop:
        im = im.crop(crop)
    sw, sh = im.size
    if sw * h > sh * w:   # too wide: keep the middle
        cw = sh * w // h
        im = im.crop(((sw - cw) // 2, 0, (sw - cw) // 2 + cw, sh))
    else:
        ch = sw * h // w
        im = im.crop((0, (sh - ch) // 2, sw, (sh - ch) // 2 + ch))
    im = im.resize((round(w * 1.5), round(h * 1.5)), Image.LANCZOS)   # 1.5x: sharp on most screens, still small
    buf = io.BytesIO()
    im.save(buf, 'JPEG', quality=84, optimize=True)
    return 'data:image/jpeg;base64,' + base64.b64encode(buf.getvalue()).decode('ascii')


def arrow(x1, y1, x2, y2, colour):
    """A 1.5px line with a small filled head at (x2, y2); horizontal or vertical."""
    dx, dy = (x2 > x1) - (x2 < x1), (y2 > y1) - (y2 < y1)
    hx, hy = x2 - 7 * dx, y2 - 7 * dy
    head = (f'{x2},{y2} {hx - 4 * dy},{hy - 4 * dx} {hx + 4 * dy},{hy + 4 * dx}')
    return (f'<line x1="{x1}" y1="{y1}" x2="{hx}" y2="{hy}" stroke="{colour}" stroke-width="1.5"/>'
            f'<polygon points="{head}" fill="{colour}"/>')


# What each part leaves you able to do, and the picture that shows it (a lesson of that part, as the learner draws it).
ROUTE = [
    ('09-step-9.png', None, ['Shaders, and the base of your', 'library: devices, memory, buffers']),
    ('29-step-12.png', None, ['Textures, lit materials, and', 'your own swapchain, every frame']),
    ('64a-step-14.png', None, ['Compute shaders and sync. Your', 'first apps run on your library']),
    ('85a-step-14.png', None, ['The GPU decides what to draw:', 'culling, indirect draws, meshlets']),
    ('130a-step-13.png', None, ['Acceleration structures and', 'every ray tracing shader stage']),
    ('140a-step-14.png', (256, 0, 512, 256), ['A path tracer that converges,', 'and a denoiser for the rest']),
]



LAYERS = ['RayTracing  PathTracing', 'GpuDriven  MeshShading  FrameGraph', 'Framework  Presentation  Rasterizer',
          'Pipelines  Descriptors  Shaders  Sync', 'Resources  Commands  GpuMemory  Formats',
          'Core  Common  Devices  Debug  Profiling']
APPS = ['56a-step-13.png', '75a-step-13.png', '90a-step-12.png', '116b-step-19.png', '120a-step-13.png',
        '125a-step-12.png', '102a-step-13.png', '111a-step-10.png', '152a-step-13.png', '57b-step-24.png',
        '63b-step-20.png', '70b-step-17.png']
# The export's folder (hub/src-tauri/src/export.rs): (depth, name, what is in it)
EXPORT = [(0, 'FRG/', ''), (1, 'frg/', 'include src cmake'), (1, 'third_party/', 'glm glfw stb_image.h'), (1, 'apps/', ''),
          (2, 'yours/', 'Source CMakeLists.txt'), (1, 'CMakeLists.txt', ''), (1, 'build.bat', ''), (1, 'README.md', ''),
          (1, 'LICENSE', '')]


def route(t, style, cols=3):
    """The six parts as a route from C++ to a renderer: one picture and two lines per part, COLS cards a row."""
    pad, gap, cw = 24, 28, 258
    w = 2 * pad + cols * cw + (cols - 1) * gap
    rows = 6 // cols
    ph = cw * 9 // 16
    ch = ph + 74
    top = 110
    h = top + rows * ch + (rows - 1) * 40 + 76
    counts = [25, 29, 27, 32, 20, 21]
    out = frame(w, h, t, 'From C++ to your own Vulkan renderer: six parts, each with a picture you draw in it', style)
    out += [text(pad, 42, 20, t['ink'], 'From C++ to your own Vulkan renderer', bold=True),
            text(pad, 66, 13, t['muted'], '154 lessons in 6 parts. Each picture is drawn by code you write.'),
            f'<rect x="{pad + 0.5}" y="80.5" width="{w - 2 * pad - 1}" height="1" fill="{t["line"]}"/>',
            text(pad, top - 8, 11, t['acc'], 'YOU START WITH', bold=True),
            text(pad + round(15 * 11 * EM), top - 8, 11, t['ink'], 'C++: classes and the standard library. No Vulkan, no shaders.')]
    for k in range(6):
        col, rowi = k % cols, k // cols
        x = pad + col * (cw + gap)
        y = top + 6 + rowi * (ch + 40)
        img, crop, lines = ROUTE[k]
        out += [f'<rect x="{x + 0.5}" y="{y + 0.5}" width="{cw - 1}" height="{ch - 1}" fill="none" stroke="{t["line"]}"/>',
                f'<image x="{x + 1}" y="{y + 1}" width="{cw - 2}" height="{ph}" preserveAspectRatio="xMidYMid slice" '
                f'href="{picture(img, cw - 2, ph, crop)}"/>',
                text(x + 12, y + ph + 20, 11, t['muted'], f'PART {k + 1} - {counts[k]} LESSONS'),
                text(x + 12, y + ph + 38, 13, t['ink'], PARTS[k], bold=True)]
        out += [text(x + 12, y + ph + 54 + 14 * i, 12, t['ink'], s) for i, s in enumerate(lines)]
        for s in lines:
            assert len(s) * 12 * EM < cw - 20, s
        if col < cols - 1:
            out.append(arrow(x + cw + 6, y + ph // 2, x + cw + gap - 6, y + ph // 2, t['acc']))
        elif rowi < rows - 1:   # to the next row: out of the right edge, back along the gap, down into its first card
            y1, y2 = y + ph // 2, y + ch + 20
            xr, xl = w - 12, pad + cw // 2
            out += [f'<polyline points="{x + cw + 2},{y1} {xr},{y1} {xr},{y2} {xl},{y2}" fill="none" '
                    f'stroke="{t["acc"]}" stroke-width="1.5"/>', arrow(xl, y2, xl, y + ch + 38, t['acc'])]
    ey = h - 26
    out += [f'<rect x="{pad + 0.5}" y="{ey - 28.5}" width="{w - 2 * pad - 1}" height="1" fill="{t["line"]}"/>',
            text(pad, ey, 11, t['acc'], 'YOU END WITH', bold=True),
            text(pad + round(13 * 11 * EM), ey, 11, t['ink'], 'a Vulkan renderer on a library you wrote and tested yourself.'),
            '</svg>']
    return '\n'.join(out) + '\n'


def takeaway(t, style, cols=3):
    """What you keep: the library (its 21 modules as layers), the apps, the export; COLS blocks a row."""
    pad, gap, cw = 24, 20, 264
    w = 2 * pad + cols * cw + (cols - 1) * gap
    top, body = 92, 196
    pitch = body + 104   # one row of blocks: heading, body, two lines of notes, a gap
    h = top + (2 if cols < 3 else 1) * pitch - (54 if cols < 3 else 14)   # narrow: row 2 has no notes under it
    assert sum(len(l.split()) for l in LAYERS) == 21
    out = frame(w, h, t, 'What you end up with: your library of 21 modules, 102 apps, and an export of the library', style)
    out += [text(pad, 42, 20, t['ink'], 'What you end up with', bold=True),
            text(pad, 66, 13, t['muted'], 'Yours to keep and build on after the course.')]
    heads = [('1', 'Your library'), ('2', '102 apps on it'), ('3', 'An export')]
    notes = [['21 modules, 101 headers, and', '1,325 tests your code passes'],
             ['Two per app lesson, each checked', 'by the picture it draws'],
             ['Your library as a CMake project,', 'once every engine lesson passes']]
    for k in range(3):
        x = pad + (k % cols) * (cw + gap)
        hy = top + (k // cols) * pitch
        out += [text(x, hy, 12, t['acc'], heads[k][0], bold=True), text(x + 16, hy, 13, t['ink'], heads[k][1], bold=True)]
        by = hy + 14
        if k == 0:   # the modules, bottom layer first, as the course builds them
            lh = body // len(LAYERS)
            for i, layer in enumerate(LAYERS):
                ly = by + i * lh
                out += [f'<rect x="{x + 0.5}" y="{ly + 0.5}" width="{cw - 1}" height="{lh - 5}" fill="none" '
                        f'stroke="{t["line"]}"/>',
                        text(x + 10, ly + lh // 2 + 2, 10.5, t['ink'], layer)]
                assert len(layer) * 10.5 * EM < cw - 16, layer
        elif k == 1:
            s = (cw - 12) // 4   # 4 x 3: the column's width, about the library's height
            for i, img in enumerate(APPS):
                ix, iy = x + (i % 4) * (s + 4), by + (i // 4) * (s + 4)
                out.append(f'<image x="{ix}" y="{iy}" width="{s}" height="{s}" preserveAspectRatio="xMidYMid slice" '
                           f'href="{picture(img, s, s, (512, 0, 768, 256) if img.startswith("152a") else None)}"/>')
        else:
            out.append(f'<rect x="{x + 0.5}" y="{by + 0.5}" width="{cw - 1}" height="{body - 5}" fill="none" stroke="{t["line"]}"/>')
            step, col = round(2 * 10.5 * EM), x + 12 + round(16 * 10.5 * EM)   # SVG collapses spaces: lay out by x
            for i, (depth, name, inside) in enumerate(EXPORT):
                y = by + 24 + i * 19
                out.append(text(x + 12 + depth * step, y, 10.5, t['acc'] if i == 0 else t['ink'], name))
                if inside:
                    out.append(text(col, y, 10.5, t['muted'], inside))
                assert col + len(inside) * 10.5 * EM < x + cw - 8, inside
        beside = k == 2 and cols < 3   # narrow: the export's note goes beside its tree, not under it
        nx, ny = (x + cw + gap, by + 24) if beside else (x, hy + 30 + body + 8)
        out += [text(nx, ny + 15 * i, 12, t['muted'], s) for i, s in enumerate(notes[k])]
        for s in notes[k]:
            assert len(s) * 12 * EM < cw, s
    out.append('</svg>')
    return '\n'.join(out) + '\n'


STEPS = [('Warm-up', ['fix a small bug', 'in a program']), ('Read', ['the problem, then', 'where code goes']),
         ('Write', ['one step at a', 'time, in VS Code']), ('Run the checks', ['one button in', 'FRG Hub']),
         ('Green', ['the lesson ticks', 'itself'])]


def loop(t, style, narrow=False):
    """How one lesson goes: warm-up, read, write, run the checks; a failing run names what is missing. NARROW: top to
    bottom, for a column about 600 px wide."""
    pad = 24
    if not narrow:
        w, h, bw, gap, y0, bh = 880, 214, 140, 33, 66, 78
    else:
        w, bw, gap, y0, bh = 592, 330, 22, 66, 50
        h = y0 + 5 * bh + 4 * gap + 30
    out = frame(w, h, t, 'How a lesson goes: a warm-up, read, write one step at a time, run the checks until they pass', style)
    out += [text(pad, 42, 20, t['ink'], 'How a lesson goes', bold=True)]
    boxes = []
    for i, (head, lines) in enumerate(STEPS):
        x, y = (pad + i * (bw + gap), y0) if not narrow else (pad, y0 + i * (bh + gap))
        boxes.append((x, y))
        last = i == len(STEPS) - 1
        ink, sub = ('#0e0e0e', '#0e0e0e') if last else (t['ink'], t['muted'])
        out += [f'<rect x="{x + 0.5}" y="{y + 0.5}" width="{bw - 1}" height="{bh - 1}" fill="{t["lit"] if last else "none"}" '
                f'stroke="{t["lit"] if last else t["line"]}"/>']
        if not narrow:
            out.append(text(x + 12, y + 24, 13, ink, head, bold=True))
            out += [text(x + 12, y + 46 + 15 * j, 12, sub, s) for j, s in enumerate(lines)]
            for s in lines + [head]:
                assert len(s) * 12 * EM < bw - 16, s
            if not last:
                out.append(arrow(x + bw + 4, y + bh // 2, x + bw + gap - 4, y + bh // 2, t['acc']))
        else:   # the heading, then its two lines as one
            out += [text(x + 12, y + 21, 13, ink, head, bold=True), text(x + 12, y + 39, 12, sub, ' '.join(lines))]
            assert len(' '.join(lines)) * 12 * EM < bw - 16
            if not last:
                out.append(arrow(x + 40, y + bh + 3, x + 40, y + bh + gap - 3, t['acc']))
    (xw, yw), (xc, yc) = boxes[2], boxes[3]
    if not narrow:   # a failing run goes back to Write, under the boxes
        xw, xr, yb = xw + bw // 2, xc + bw // 2, y0 + bh + 26
        out += [f'<polyline points="{xr},{y0 + bh} {xr},{yb} {xw},{yb}" fill="none" stroke="{t["muted"]}" stroke-width="1.5"/>',
                arrow(xw, yb, xw, y0 + bh + 2, t['muted']),
                text(xw + 14, yb + 20, 12, t['muted'], 'a check fails: its message names what is missing')]
    else:            # ... beside them, on the right
        xr = pad + bw + 26
        out += [f'<polyline points="{pad + bw},{yc + bh // 2} {xr},{yc + bh // 2} {xr},{yw + bh // 2}" fill="none" '
                f'stroke="{t["muted"]}" stroke-width="1.5"/>', arrow(xr, yw + bh // 2, pad + bw + 2, yw + bh // 2, t['muted'])]
        for j, s in enumerate(['a check fails:', 'its message names', 'what is missing']):
            out.append(text(xr + 14, yw + bh // 2 + 26 + 16 * j, 12, t['muted'], s))
            assert xr + 14 + len(s) * 12 * EM < w - 8, s
    out.append('</svg>')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    # make_readme_art.py DONE [--narrow DIR]: DIR gets narrow dark copies of route, takeaway and loop, for a page whose
    # column is about 600 px wide (the project page on the owner's website)
    args = sys.argv[1:]
    narrow = args[args.index('--narrow') + 1] if '--narrow' in args else None
    args = [a for a in args if a not in ('--narrow', narrow)]
    if len(args) != 1: raise SystemExit(__doc__)
    style = font_css()
    for name, t in THEMES.items():
        (OUT / f'progress-{name}.svg').write_text(progress(int(args[0]), t, style), encoding='utf-8', newline='\n')
        (OUT / f'banner-{name}.svg').write_text(banner(t, style), encoding='utf-8', newline='\n')
        for kind, make in (('route', route), ('takeaway', takeaway), ('loop', loop)):
            (OUT / f'{kind}-{name}.svg').write_text(make(t, style), encoding='utf-8', newline='\n')
    print('wrote banner, progress, route, takeaway and loop, each -light.svg and -dark.svg')
    if narrow:
        d, t = Path(narrow), THEMES['dark']
        d.mkdir(parents=True, exist_ok=True)
        for kind, svg in (('route', route(t, style, cols=2)), ('takeaway', takeaway(t, style, cols=2)),
                          ('loop', loop(t, style, narrow=True))):
            (d / f'{kind}-narrow-dark.svg').write_text(svg, encoding='utf-8', newline='\n')
        print('wrote route, takeaway and loop -narrow-dark.svg in', d)
