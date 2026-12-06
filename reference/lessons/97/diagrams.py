"""Lesson 97's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).resolve().parent
RUNS = (HERE / 'renders' / 'appvariants.out').read_text()


def _run(name):
    """The lines of renders/appvariants.out for one run, as a block of text."""
    start = RUNS.index(f'==== {name}')
    end = RUNS.find('==== ', start + 5)
    return RUNS[start:end if end > 0 else len(RUNS)]


def route():
    s = Svg(760, 92, 'l97-route')
    boxes = [(150, ['Steps 1 to 7', 'two ways, measured'], 'purple'), (90, ['Step 8', 'the files'], 'grey'),
             (160, ['Steps 9 to 13', 'App A: the gems'], 'blue'), (170, ['Steps 14 to 18', 'App B: the copper ball'], 'green'),
             (90, ['Step 19', 'run both'], 'grey')]
    x = 20
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 13, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 15
    return s.html()


def bytes_():
    """Steps 1 and 3: what one pixel's targets hold at 4 samples, as App A logs it (renders/appvariants.out)."""
    log = _run('reference-a')
    assert 'the G-buffer: 12 bytes a sample, 48 a pixel, 3145728 in all' in log
    assert 'the visibility buffer: 4 bytes a sample, 16 a pixel, 1048576 in all' in log
    s = Svg(760, 236, 'l97-bytes')
    s.text(20, 18, 'one pixel of each pipeline\'s targets, 4 samples a pixel; 8 pixels of the drawing for a byte', 12, INK, bold=True)
    unit = 8
    rows = [('G-buffer', [('albedo', 4, 'amber'), ('normal', 8, 'blue')], '12 bytes a sample, 48 a pixel'),
            ('visibility buffer', [('id', 4, 'green')], '4 bytes a sample, 16 a pixel')]
    for r, (name, parts, total) in enumerate(rows):
        y = 44 + r * 96
        s.text(20, y + 22, name, 12, INK, bold=True)
        x = 150
        for sample in range(4):
            for label, n, col in parts:
                s.rect(x, y, n * unit - 2, 34, col, rx=2)
                x += n * unit
            s.text(x - sum(n for _, n, _ in parts) * unit / 2, y + 50, f'sample {sample}', 10, SOFT, 'middle')
            x += 10
        s.text(150, y + 70, total, 11, INK)
    s.text(600, 62, 'amber: albedo, 4 bytes', 11, INK)
    s.text(600, 78, 'blue: normal, 8 bytes', 11, INK)
    s.text(600, 166, 'green: id, 4 bytes', 11, INK)
    s.text(20, 228, 'the depth target, 4 bytes a sample, is the same for both and is left out of both counts', 11, SOFT)
    return s.html()


def oct():
    """Step 5: the octahedron seen from above, and its lower half folded out into the square's corners."""
    s = Svg(760, 330, 'l97-oct')
    s.text(20, 18, 'a unit normal as a point of a square: onto the octahedron, then seen from above', 12, INK, bold=True)

    def square(cx, cy, half, title):
        s.parts.append(f'<rect x="{cx - half}" y="{cy - half}" width="{2 * half}" height="{2 * half}" fill="#F7FAFC" stroke="#718096" stroke-width="1.5"/>')
        s.text(cx, cy - half - 10, title, 11, INK, 'middle', bold=True)
    half = 110
    cx1, cy = 150, 180
    square(cx1, cy, half, 'z at least 0: x and y as they are')
    fill, stroke, ink = COL['blue']
    s.parts.append(f'<polygon points="{cx1},{cy - half} {cx1 + half},{cy} {cx1},{cy + half} {cx1 - half},{cy}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')
    s.line(cx1 - half, cy, cx1 + half, cy, dashed=True)
    s.line(cx1, cy - half, cx1, cy + half, dashed=True)
    s.text(cx1 + 16, cy - 8, '+z', 12, ink, 'middle', bold=True)
    s.text(cx1 + half - 18, cy - 8, '+x', 11, ink, 'middle')
    s.text(cx1 + 16, cy + half - 16, '+y', 11, ink, 'middle')
    s.text(cx1 - half + 18, cy - 8, '-x', 11, ink, 'middle')
    s.text(cx1 + 16, cy - half + 24, '-y', 11, ink, 'middle')
    cx2 = 420
    square(cx2, cy, half, 'z below 0: folded out into the corners')
    s.parts.append(f'<polygon points="{cx2},{cy - half} {cx2 + half},{cy} {cx2},{cy + half} {cx2 - half},{cy}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')
    fill2, stroke2, ink2 = COL['amber']
    for sx, sy in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
        s.parts.append(f'<polygon points="{cx2 + sx * half},{cy} {cx2 + sx * half},{cy + sy * half} {cx2},{cy + sy * half}" '
                       f'fill="{fill2}" stroke="{stroke2}" stroke-width="1.5"/>')
        s.text(cx2 + sx * (half - 24), cy + sy * (half - 20) + 4, '-z', 11, ink2, 'middle', bold=True)
    s.text(cx2, cy + 4, '+z', 12, ink, 'middle', bold=True)
    # The worked example: n = (0.6, 0, -0.8) lands at (1, 0.571).
    px, py = cx2 + half * 1.0, cy + half * 0.571
    s.parts.append(f'<circle cx="{px}" cy="{py}" r="4" fill="#C53030"/>')
    s.text(560, 100, 'n = (0.6, 0, -0.8)', 11, INK, bold=True)
    s.text(560, 120, 'on the octahedron:', 11, INK)
    s.text(560, 136, '(0.43, 0, -0.57)', 11, INK)
    s.text(560, 156, 'z below 0, so folded:', 11, INK)
    s.text(560, 172, 'x = 1 - |0| = 1', 11, INK)
    s.text(560, 188, 'y = 1 - |0.43| = 0.57', 11, INK)
    s.text(560, 208, 'the red point, on the', 11, INK)
    s.text(560, 224, 'square\'s right edge', 11, INK)
    s.text(20, 316, 'every point of the square is a direction: no pair of numbers is wasted (y is drawn downwards)', 11, SOFT)
    return s.html()


def panels():
    """Step 6: what each part of the two pictures shows (Apps/97a/README.md, Apps/97b/README.md)."""
    s = Svg(760, 300, 'l97-panels')
    s.text(20, 18, 'App A, 512 x 512: two columns', 12, INK, bold=True)
    s.text(400, 18, 'App B, 512 x 512: four panels', 12, INK, bold=True)
    w, h = 170, 110
    a = [(20, 30, ['lit from the G-buffer', 'albedo and normal', '12 bytes a sample'], 'blue'),
         (20 + w, 30, ['lit from the ids', 'triangle, then facet', '4 bytes a sample'], 'green'),
         (20, 30 + h, ['what is stored:', 'sample 0\'s normal', 'the bar: 48 bytes a pixel'], 'blue'),
         (20 + w, 30 + h, ['what is stored:', 'sample 0\'s id', 'the bar: 16 bytes a pixel'], 'green')]
    for x, y, text, col in a:
        s.box(x, y, w, h, text, col, 11, bold_first=True, rx=0)
    b = [(400, 30, ['x, y, z', '16-bit floats', '8 bytes'], 'purple'), (400 + w, 30, ['x, y, z', '8 bits each', '4 bytes'], 'amber'),
         (400, 30 + h, ['octahedral', 'two 8-bit numbers', '2 bytes'], 'amber'), (400 + w, 30 + h, ['octahedral', 'two 16-bit numbers', '4 bytes'], 'purple')]
    for x, y, text, col in b:
        s.box(x, y, w, h, text, col, 11, bold_first=True, rx=0)
    s.text(20, 270, 'each column is 256 wide: its targets, texel for pixel,', 11, SOFT)
    s.text(20, 286, 'the upper half lit, the lower half as stored', 11, SOFT)
    s.text(400, 270, 'each panel: the ball lit from one target; under it the bar', 11, SOFT)
    s.text(400, 286, 'of its bytes, and the bar of its worst angle', 11, SOFT)
    return s.html()


def frame_a():
    """Step 11: App A's frame, one command buffer, in order (answer/a/Source/Gems.cpp, ExecuteIteration)."""
    s = Svg(760, 344, 'l97-frame-a')
    s.text(20, 18, 'App A: one frame, one command buffer, top to bottom', 12, INK, bold=True)
    rows = [
        [(20, 720, ['albedo, normal and ids to COLOR_ATTACHMENT_OPTIMAL; depth to DEPTH_ATTACHMENT_OPTIMAL'], 'grey')],
        [(20, 350, ['first pass, G-buffer: gbuffer.frag', 'albedo and normal cleared to 0; depth to 1.0'], 'blue'),
         (390, 350, ['first pass, visibility buffer: vis.frag', 'ids cleared to 0; depth to 1.0 again'], 'green')],
        [(20, 720, ['the hand-over: albedo, normal and ids to SHADER_READ_ONLY_OPTIMAL'], 'grey')],
        [(20, 720, ['the frame\'s target to COLOR_ATTACHMENT_OPTIMAL; one rendering, cleared to the velvet'], 'grey')],
        [(20, 350, ['left column: lighting.frag', 'reads albedo and normal, sample by sample'], 'blue'),
         (390, 350, ['right column: resolve.frag', 'reads the ids, sample by sample, and the facets'], 'green')],
        [(20, 720, ['the target to its FinalLayout(); the command buffer ended and submitted, once'], 'grey')],
    ]
    y = 34
    for k, row in enumerate(rows):
        h = 46 if len(row[0][2]) > 1 else 30
        for x, w, text, col in row:
            s.box(x, y, w, h, text, col, 11, bold_first=len(text) > 1)
        if k + 1 < len(rows):
            s.arrow(380, y + h + 2, 380, y + h + 12)
        y += h + 14
    s.text(20, y + 6, 'between the two first passes, a barrier on depth: the second pass clears it again', 11, SOFT)
    return s.html()


def samples():
    """Step 12: one pixel across an edge, its four samples lit one by one, against lit after averaging. The two
    results are the picture's: the check at (193, 183) and run a11 (renders/appvariants.out). The four samples were not
    read one by one: the split and the facet's colour are an example whose mean is the measured one."""
    assert 'pixel (193, 183) is rgb(25, 135, 144), expected rgb(53, 158, 164)' in _run('a11-')
    s = Svg(760, 250, 'l97-samples')
    s.text(20, 18, 'pixel (193, 183), across an edge. For example: two samples on the turquoise table, two on a dark facet', 12, INK, bold=True)

    def swatch(x, y, w, h, rgb, label):
        s.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="rgb{rgb}" stroke="#4A5568" stroke-width="1"/>')
        s.text(x + w / 2, y + h + 14, label, 10, INK, 'middle')
    table, facet = (91, 230, 237), (16, 85, 91)
    s.text(20, 56, 'every sample lit,', 11, INK, bold=True)
    s.text(20, 72, 'then averaged', 11, INK, bold=True)
    for k, rgb in enumerate((table, table, facet, facet)):
        swatch(170 + k * 66, 40, 56, 36, rgb, f'{rgb[0]} {rgb[1]} {rgb[2]}')
    s.arrow(440, 58, 476, 58)
    swatch(484, 40, 70, 36, (53, 158, 164), '53 158 164')
    s.text(570, 62, 'the mean of four (measured)', 11, INK)
    s.text(20, 156, 'averaged,', 11, INK, bold=True)
    s.text(20, 172, 'then lit once', 11, INK, bold=True)
    s.box(170, 138, 254, 40, ['the mean normal: a facet', 'that is not on the gem'], 'red', 11)
    s.arrow(440, 158, 476, 158)
    swatch(484, 140, 70, 36, (25, 135, 144), '25 135 144')
    s.text(570, 162, 'a third colour, measured', 11, INK)
    s.text(20, 232, 'light is not a straight line in the normal: the light of a mean is not the mean of the lights', 11, SOFT)
    return s.html()


def measure():
    """Step 18: what the measurement does to one direction, for one way (answer/b/Source/Copper.cpp, Stored)."""
    log = _run('reference-b')
    for line in ('x, y, z in 16-bit floats: 8 bytes, worst 0.0215 degrees', 'x, y, z in 8 bits: 4 bytes, worst 0.3777 degrees',
                 'octahedral in 8 bits: 2 bytes, worst 0.9269 degrees', 'octahedral in 16 bits: 4 bytes, worst 0.0036 degrees'):
        assert line in log, line
    s = Svg(760, 236, 'l97-measure')
    s.text(20, 18, 'one direction through one way, on the CPU; the worst of 100000 is the bar', 12, INK, bold=True)
    boxes = [(20, 120, ['a direction n', 'unit length'], 'grey'), (170, 130, ['encode', 'as pack.frag does'], 'blue'),
             (330, 150, ['round', 'as the format stores', 'Lesson 49'], 'amber'), (510, 110, ['decode', 'as show.frag'], 'blue'),
             (650, 90, ['the angle', 'to n'], 'green')]
    for k, (x, w, text, col) in enumerate(boxes):
        s.box(x, 36, w, 58, text, col, 11, bold_first=True)
        if k:
            px, pw = boxes[k - 1][0], boxes[k - 1][1]
            s.arrow(px + pw + 2, 65, x - 2, 65)
    rows = [('x, y, z in 16-bit floats', 8, 0.0215, 'purple'), ('x, y, z in 8 bits', 4, 0.3777, 'amber'),
            ('octahedral in 8 bits', 2, 0.9269, 'amber'), ('octahedral in 16 bits', 4, 0.0036, 'purple')]
    for r, (name, nbytes, worst, col) in enumerate(rows):
        y = 118 + r * 26
        s.text(20, y + 13, name, 11, INK)
        s.text(200, y + 13, f'{nbytes} bytes', 11, INK)
        s.rect(270, y, max(worst * 300, 2), 16, col, rx=2)
        s.text(270 + max(worst * 300, 2) + 8, y + 13, f'worst {worst:.4f} degrees', 11, INK)
    s.text(20, 230, 'the bars here are 300 pixels a degree; the app\'s are 200', 11, SOFT)
    return s.html()
