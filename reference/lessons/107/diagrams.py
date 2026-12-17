"""Lesson 107's figures."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
_D = struct.pack('<60I', *(int(_w, 0) for _l in Path(__file__).with_name('renders').joinpath('card.txt').read_text().splitlines()
                           if not _l.startswith('#') for _w in _l.split()))                 # the test card, 240 bytes
COUNT, LIST, OBJECTS, _ = struct.unpack('4I', _D[:16])
CMDS = [struct.unpack('4I', _D[16 + 16 * k:32 + 16 * k]) for k in range(8)]
ROOM = (len(_D) - 144) // 4                                    # the list's room in the buffer: 24 slots
IDS = struct.unpack(f'{ROOM}I', _D[144:144 + 4 * ROOM])
LETTER = {'G': ('#00CC00', 'fine'), 'R': ('#E60000', 'range, or the verdict'), 'Y': ('#E6CC00', 'overlap'), 'M': ('#CC00CC', 'ids')}


def report_rows(title):
    k = next(i for i, l in enumerate(OUT) if l.startswith(title))
    return [OUT[k + 1 + r].split()[-1] for r in range(4)]


def route():
    s = Svg(760, 92, 'l107-route')
    boxes = [(130, ['Steps 1 to 5', 'measured'], 'purple'), (84, ['Step 6', 'the files'], 'grey'),
             (218, ['Steps 7 to 12 · App A', 'the draws inspected'], 'blue'),
             (178, ['Steps 13 to 16 · App B', 'fireflies'], 'green'), (90, ['Steps 17, 18', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def ranges():
    """Steps 1 and 2: the instance list, each command's range on it, and the ids (the test card, draws.bin)."""
    s = Svg(760, 330, 'l107-ranges')
    s.text(20, 18, 'the 20 slots of the instance list, each with its object id, the room after it, and each command\'s range', 12, INK, bold=True)
    x0, w = 190, 23
    for i in range(ROOM):
        past = i >= LIST
        s.parts.append(f'<rect x="{x0 + i * w}" y="36" width="{w - 2}" height="22" fill="{COL["red"][0] if past else "#EDF2F7"}" stroke="#A0AEC0" stroke-width="0.6"{" stroke-dasharray=\"3 2\"" if past else ""}/>')
        s.text(x0 + i * w + (w - 2) / 2, 51, 'none' if past else str(IDS[i]), 8 if past else 10, '#742A2A' if past or IDS[i] >= OBJECTS else INK, 'middle')
        if i % 5 == 0 or i == LIST:
            s.text(x0 + i * w + 2, 72, str(i), 9, SOFT)
    s.text(20, 51, 'object ids', 10, SOFT)
    s.text(x0 + LIST * w, 30, 'room: 0xFFFFFFFF', 9, '#742A2A')
    for c, (vc, n, fv, first) in enumerate(CMDS):
        y = 88 + c * 26
        if n == 0:
            s.text(20, y + 13, f'command {c}: empty', 11, INK, bold=True)
            where = 'past the list' if first >= LIST else 'inside command 6\'s range'
            if first < LIST:                                     # an empty draw inside the list: where it starts
                s.parts.append(f'<line x1="{x0 + first * w}" y1="{y + 1}" x2="{x0 + first * w}" y2="{y + 19}" stroke="#4A5568" stroke-width="2"/>')
            tx = x0 + first * w + 8 if first < LIST else x0
            s.text(tx, y + 13, f'starts at {first}, {where}: no slot drawn' if first < LIST else f'no instances; its first instance, {first}, is {where}, and nothing is read', 10, SOFT)
            continue
        s.text(20, y + 13, f'command {c}: slots {first} to {first + n - 1}', 11, INK, bold=True)
        col = 'red' if first + n > LIST else 'blue'
        s.rect(x0 + first * w, y + 2, n * w - 2, 16, col, rx=3)
    s.text(20, 304, 'Commands 1 and 7 share slots 5 and 6; 2 and 4 share 18 and 19. Command 4 runs past the list; slot 10 names object 70', 11, INK)
    s.text(20, 320, 'of 64. Command 5 is empty: it starts inside command 6\'s range and shares no slot. Slots 20 to 23 are room, no list.', 11, INK)
    return s.html()


def report():
    """Steps 2 to 4: the report the checks write, right and with each mistake (make.out)."""
    s = Svg(760, 372, 'l107-report')
    s.text(20, 18, 'the 8 x 4 report: a column a command, row 0 the verdict, rows 1 to 3 the range, the overlap, the ids', 12, INK, bold=True)
    cases = [('1. ', '1. as written'), ('2. ', '2. < for <='), ('3. ', '3. empty range checked'),
             ('4. ', '4. neighbours only'), ('5. ', '5. ids against 20'), ('6. ', '6. empty overlap tested'),
             ('7. ', '7. ids read past the list')]
    cpu = report_rows('worked out on the CPU:')
    for k, (key, title) in enumerate(cases):
        rows = report_rows(key)
        if k == 0:
            assert rows == cpu, (rows, cpu)
        x0, y0, c = 20 + (k % 4) * 185, 50 + (k // 4) * 120, 16
        s.text(x0, y0 - 8, title, 10, INK, bold=True)
        for r in range(4):
            for col in range(8):
                ch = rows[r][col]
                bad = ch != cpu[r][col]
                s.parts.append(f'<rect x="{x0 + col * c}" y="{y0 + r * c}" width="{c - 1}" height="{c - 1}" fill="{LETTER[ch][0]}" stroke="{"#1A202C" if bad else "#FFFFFF"}" stroke-width="{2 if bad else 0.5}"/>')
        s.text(x0, y0 + 4 * c + 16, 'unlike the CPU: ' + str(sum(rows[r][col] != cpu[r][col] for r in range(4) for col in range(8))), 10, SOFT)
    for k, (ch, (colour, name)) in enumerate(LETTER.items()):
        s.parts.append(f'<rect x="{20 + k * 170}" y="290" width="14" height="14" fill="{colour}"/>')
        s.text(40 + k * 170, 302, name, 11, INK)
    s.text(20, 336, 'Outlined: a pixel unlike the rules worked out on the CPU. As the lesson writes them, the checks agree with the CPU', 11, INK)
    s.text(20, 354, 'everywhere. Each mistake is a few pixels: a false alarm (2, 3, 5, 6, 7) or a miss (4), and nothing else shows it.', 11, INK)
    return s.html()


def overlap():
    """Step 8: half-open ranges: where a range ends, when two share a slot, and the empty one (the test card's commands)."""
    s = Svg(760, 330, 'l107-overlap')
    s.text(20, 18, 'a range runs from its first slot up to its end, the slot after its last: first + count', 12, INK, bold=True)
    x0, w = 330, 22

    def slots(y, lo, hi):
        for i in range(lo, hi):
            s.parts.append(f'<rect x="{x0 + (i - lo) * w}" y="{y}" width="{w - 2}" height="18" fill="#EDF2F7" stroke="#A0AEC0" stroke-width="0.6"/>')
            s.text(x0 + (i - lo) * w + (w - 2) / 2, y + 13, str(i), 9, SOFT, 'middle')

    def bar(y, lo, first, n, col):
        s.rect(x0 + (first - lo) * w, y, n * w - 2, 12, col, rx=3)

    def mark(y, lo, first):
        s.parts.append(f'<line x1="{x0 + (first - lo) * w - 1}" y1="{y - 2}" x2="{x0 + (first - lo) * w - 1}" y2="{y + 14}" stroke="#4A5568" stroke-width="2"/>')

    rows = [
        (40, 3, 9, [(1, 4, 3, 'blue'), (7, 5, 2, 'blue')], 'commands 1 and 7: slots 4 to 6, 5 to 6',
         'each starts before the other ends: they share 5 and 6'),
        (110, 0, 8, [(0, 0, 4, 'blue'), (1, 4, 3, 'blue')], 'commands 0 and 1: slots 0 to 3, 4 to 6',
         'command 0 ends at 4, where command 1 starts: no slot shared'),
        (180, 8, 14, [(6, 9, 3, 'blue'), (5, 10, 0, None)], 'command 6: slots 9 to 11; command 5: empty at 10',
         '10 is before 12 and 9 before 10, yet 5 draws no slot: empty first'),
        (250, 16, 24, [(4, 18, 4, 'red')], 'command 4: slots 18 to 21, a list of 20',
         'its end, 22, is past 20: the range is broken; its ids are read at 18 and 19 only'),
    ]
    for y, lo, hi, cmds, left, note in rows:
        s.text(20, y + 13, left, 10, INK, bold=True)
        slots(y, lo, hi)
        for k, (c, first, n, col) in enumerate(cmds):
            yy = y + 24 + k * 15
            if n == 0:
                mark(yy, lo, first)
            else:
                bar(yy, lo, first, n, col)
        s.text(20, y + 58, note, 10, SOFT)
    s.parts.append(f'<line x1="{x0 + 4 * w - 1}" y1="246" x2="{x0 + 4 * w - 1}" y2="290" stroke="#C53030" stroke-width="1.5" stroke-dasharray="3 2"/>')
    s.text(x0 + 6 * w + 4, 284, 'the list ends at 20', 9, '#742A2A')
    return s.html()


def frame_a():
    """Step 5: App A's frame: who writes the draws, and the three readers; the card beside; the read-back a frame on."""
    s = Svg(760, 318, 'l107-frame-a')
    s.text(20, 18, 'one frame of App A: the GPU writes the draws, and three readers follow', 12, INK, bold=True)
    s.box(20, 40, 150, 56, ['generate.comp', 'cull, count,', 'prefix sum, place'], 'blue', 11, bold_first=True)
    s.box(215, 40, 150, 56, ['the draws', 'header, 8 commands,', 'the instance list'], 'amber', 11, bold_first=True)
    s.arrow(170, 68, 213, 68)
    s.box(425, 30, 180, 34, ['check.comp', 'three rules'], 'purple', 11, bold_first=True)
    s.box(425, 76, 180, 34, ['vkCmdDrawIndirect', 'five commands'], 'green', 11, bold_first=True)
    s.box(425, 122, 180, 34, ['shape.vert', 'instances[index]'], 'green', 11, bold_first=True)
    s.arrow(365, 60, 423, 48)
    s.arrow(365, 70, 423, 92)
    s.arrow(365, 82, 423, 136)
    s.text(215, 112, 'a barrier, then its readers', 9, SOFT)
    s.box(645, 30, 100, 34, ['live report', '8 x 4'], 'grey', 11, bold_first=True)
    s.arrow(605, 47, 643, 47)
    s.box(645, 96, 100, 40, ['the field', 'the shapes'], 'grey', 11, bold_first=True)
    s.arrow(605, 93, 643, 108)
    s.arrow(605, 139, 643, 124)
    s.box(215, 176, 150, 44, ['the test card', '8 commands, known'], 'amber', 11, bold_first=True)
    s.box(425, 176, 180, 44, ['check.comp', 'the same shader'], 'purple', 11, bold_first=True)
    s.box(645, 176, 100, 44, ['card report', '8 x 4'], 'grey', 11, bold_first=True)
    s.arrow(365, 198, 423, 198)
    s.arrow(605, 198, 643, 198)
    s.text(20, 194, 'made once, on the CPU:', 10, SOFT)
    s.text(20, 208, 'what the check must', 10, SOFT)
    s.text(20, 222, 'say of it is known', 10, SOFT)
    s.box(215, 256, 150, 44, ['the CPU, a frame on', 'reads the draws back'], 'red', 11, bold_first=True)
    s.box(425, 256, 180, 44, ['ValidateGeneratedDraws', 'Lesson 93: in words'], 'red', 11, bold_first=True)
    s.box(645, 256, 100, 44, ['the log, and', 'a tile each'], 'grey', 11)
    s.arrow(365, 278, 423, 278)
    s.arrow(605, 278, 643, 278)
    s.text(20, 274, 'after the frame, when the', 10, SOFT)
    s.text(20, 288, 'framework has waited for it', 10, SOFT)
    return s.html()


def layout_a():
    """Step 5: where everything is in App A's picture, 512 x 512, at a third of its size."""
    s = Svg(760, 230, 'l107-layout-a')
    s.text(20, 18, 'App A\'s picture, 512 x 512: what is where', 12, INK, bold=True)
    k, x0, y0 = 0.375, 20, 30

    def r(x, y, w, h, fill, stroke='#4A5568', dash=False):
        s.parts.append(f'<rect x="{x0 + x * k}" y="{y0 + y * k}" width="{w * k}" height="{h * k}" fill="{fill}" stroke="{stroke}" stroke-width="1"{" stroke-dasharray=\"4 3\"" if dash else ""}/>')
    r(0, 0, 512, 512, '#0B1622')
    r(64, 0, 384, 384, 'none', '#A0AEC0', True)
    r(152, 88, 208, 208, '#16324F')
    for i in range(8):
        r(20, 72 + 32 * i, 24, 24, '#FFC94A' if i < 2 else '#1F2A38', '#0B1622')
    r(40, 400, 192, 96, '#00CC00')
    r(280, 400, 192, 96, '#00CC00')
    notes = [(40, 'the field: 384 x 384 from (64, 0), a viewport of its own (dashed)'),
             (62, 'the window: the field\'s (88, 88) to (296, 296), on the target from (152, 88)'),
             (84, 'object i: centre (88 + 48 column, 24 + 48 row) on the target, radius 21'),
             (116, 'left edge: a tile for each problem read back, tile k from (20, 72 + 32 k)'),
             (160, 'bottom left: the test card\'s report, from (40, 400), each pixel a tile of 24'),
             (182, 'bottom right: the live report, from (280, 400)'),
             (204, 'tile (c, r) of a report: command c; row 0 verdict, 1 range, 2 overlap, 3 ids')]
    for y, t in notes:
        s.text(240, y, t, 11, INK)
    return s.html()


def generate():
    """Step 9: the three phases on this scene, and what --mistake count does to the ranges."""
    s = Svg(760, 300, 'l107-generate')
    s.text(20, 18, 'the 32 visible objects, by mesh: count, prefix sum, place', 12, INK, bold=True)
    x0, w = 150, 18
    cols = ['#FF6B6B', '#FFC94A', '#A3E635', '#4FA3FF', '#C792EA']
    counts = [8, 8, 0, 8, 8]
    s.text(20, 46, 'count', 11, INK, bold=True)
    s.text(20, 60, 'visible, a mesh', 9, SOFT)
    x = x0
    for m, c in enumerate(counts):
        s.parts.append(f'<rect x="{x}" y="34" width="86" height="24" fill="{cols[m]}" stroke="#4A5568" stroke-width="0.6"/>')
        s.text(x + 43, 50, f'mesh {m}: {c}', 10, '#1A202C', 'middle')
        x += 96
    s.text(20, 92, 'prefix sum', 11, INK, bold=True)
    s.text(20, 106, 'first instance', 9, SOFT)
    firsts = [0, 8, 16, 16, 24]
    x = x0
    for m, f in enumerate(firsts):
        s.box(x, 80, 86, 24, [f'starts at {f}'], 'grey', 10)
        x += 96

    def strip(y, ranges, label, sub):
        s.text(20, y + 12, label, 11, INK, bold=True)
        s.text(20, y + 26, sub, 9, SOFT)
        for i in range(33):
            s.parts.append(f'<rect x="{x0 + i * w}" y="{y}" width="{w - 1}" height="16" fill="{"#EDF2F7" if i < 32 else "#FED7D7"}" stroke="#A0AEC0" stroke-width="0.5"/>')
            if i % 8 == 0:
                s.text(x0 + i * w + 1, y - 3, str(i), 8, SOFT)
        for row, (m, first, n) in enumerate(ranges):
            s.parts.append(f'<rect x="{x0 + first * w}" y="{y + 20 + (row % 2) * 12}" width="{n * w - 1}" height="9" fill="{cols[m]}" stroke="#4A5568" stroke-width="0.6"/>')
    strip(136, [(0, 0, 8), (1, 8, 8), (3, 16, 8), (4, 24, 8)], 'place', 'the list, 32 slots')
    s.text(x0, 196, 'each mesh\'s objects fill its own range; command 2 is empty and starts at 16, where command 3 starts', 10, SOFT)
    strip(222, [(0, 0, 8), (1, 8, 9), (3, 16, 8), (4, 24, 8)], '--mistake count', 'command 1: 9 instances')
    s.text(x0, 282, 'command 1 now ends at 17: slot 16 is drawn by commands 1 and 3, and the empty command 2 starts inside 1\'s range', 10, SOFT)
    return s.html()


def printf_path():
    """Step 5: how a line gets from the shader to the picture, across two frames."""
    s = Svg(760, 250, 'l107-printf')
    s.text(20, 18, 'App B: from the shader to the marker, across two frames', 12, INK, bold=True)
    s.text(20, 48, 'frame 0', 11, INK, bold=True)
    s.box(90, 30, 150, 44, ['meadow.frag', 'debugPrintfEXT(...)'], 'blue', 11, bold_first=True)
    s.box(280, 30, 190, 44, ['the layer\'s buffer', '1024 bytes by default'], 'amber', 11, bold_first=True)
    s.arrow(240, 52, 278, 52)
    s.text(20, 118, 'the wait', 11, INK, bold=True)
    s.text(20, 132, 'for frame 0', 9, SOFT)
    s.box(280, 100, 190, 44, ['the layer reads it', 'one message a line'], 'amber', 11, bold_first=True)
    s.arrow(375, 74, 375, 98)
    s.box(510, 100, 120, 44, ['your messenger', 'severity INFO'], 'purple', 11, bold_first=True)
    s.arrow(470, 122, 508, 122)
    s.box(660, 100, 90, 44, ['Heard', 'keeps (x, y)'], 'purple', 11, bold_first=True)
    s.arrow(630, 122, 658, 122)
    s.text(20, 202, 'frame 1', 11, INK, bold=True)
    s.box(510, 176, 240, 44, ['the app: logs the lines, and paints', 'a marker round each pixel reported'], 'green', 11)
    s.arrow(705, 144, 705, 174)
    s.box(90, 176, 150, 44, ['meadow.frag', 'prints again'], 'blue', 11, bold_first=True)
    s.arrow(240, 198, 278, 198, dashed=True)
    s.text(284, 202, 'heard after frame 1, for frame 2', 10, SOFT)
    s.text(20, 242, 'The framework\'s own messenger asks for warnings and errors only: it never hears a shader\'s line.', 10, SOFT)
    return s.html()


def hot():
    """Step 14: a firefly on a pixel's centre, and one beside it: what r2 is at the nearest pixel."""
    s = Svg(760, 210, 'l107-hot')
    s.text(20, 18, 'a pixel is shaded at its centre: (x + 0.5, y + 0.5)', 12, INK, bold=True)

    def grid(x0, y0, label, px, py, fx, fy, r2, note, bad):
        c = 36
        for j in range(3):
            for i in range(3):
                s.parts.append(f'<rect x="{x0 + i * c}" y="{y0 + j * c}" width="{c}" height="{c}" fill="#EDF2F7" stroke="#A0AEC0" stroke-width="0.8"/>')
                s.parts.append(f'<circle cx="{x0 + i * c + c / 2}" cy="{y0 + j * c + c / 2}" r="1.6" fill="#718096"/>')
        for i in range(3):
            s.text(x0 + i * c + c / 2, y0 - 4, str(px + i), 9, SOFT, 'middle')
            s.text(x0 - 6, y0 + i * c + c / 2 + 3, str(py + i), 9, SOFT, 'end')
        cx, cy = x0 + (fx - px) * c, y0 + (fy - py) * c
        s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="6" fill="{"#C53030" if bad else "#2F855A"}" stroke="#1A202C" stroke-width="1"/>')
        s.text(x0 + 3 * c + 16, y0 + 18, label, 11, INK, bold=True)
        s.text(x0 + 3 * c + 16, y0 + 38, r2, 10, INK)
        s.text(x0 + 3 * c + 16, y0 + 56, note, 10, '#742A2A' if bad else SOFT)
    grid(50, 44, 'firefly 17 at (155.5, 232.5)', 154, 231, 155.5, 232.5, 'pixel (155, 232): r2 = 0', 'power / 0 is not a finite number', True)
    grid(430, 44, 'firefly 27 at (32.5, 87.0)', 31, 85, 32.5, 87.0, 'pixels (32, 86), (32, 87): r2 = 0.25', 'a bright pixel, and a number', False)
    s.text(20, 190, 'About one place in sixteen of a quarter-pixel grid is a pixel\'s centre. With seed 110, three of the 48 fireflies are on one.', 10, SOFT)
    return s.html()


def marker():
    """Step 16: the marker's four rectangles around a reported pixel."""
    s = Svg(760, 230, 'l107-marker')
    s.text(20, 18, 'a marker: four rectangles around the reported pixel (x, y), 17 x 17 in all', 12, INK, bold=True)
    c, x0, y0 = 10, 60, 40
    for j in range(17):
        for i in range(17):
            top = j < 2
            bottom = j >= 15
            side = (i < 2 or i >= 15) and 2 <= j < 15
            fill = '#FF2BD6' if (top or bottom or side) else '#EDF2F7'
            if i == 8 and j == 8:
                fill = '#1A202C'
            s.parts.append(f'<rect x="{x0 + i * c}" y="{y0 + j * c}" width="{c}" height="{c}" fill="{fill}" stroke="#FFFFFF" stroke-width="0.6"/>')
    s.text(x0 - 8, y0 + 8, 'y - 8', 9, SOFT, 'end')
    s.text(x0 - 8, y0 + 8 * c + 8, 'y', 9, SOFT, 'end')
    s.text(x0 - 8, y0 + 16 * c + 8, 'y + 8', 9, SOFT, 'end')
    s.text(x0 + 5, y0 + 17 * c + 14, 'x - 8', 9, SOFT, 'middle')
    s.text(x0 + 8 * c + 5, y0 + 17 * c + 14, 'x', 9, SOFT, 'middle')
    s.text(x0 + 16 * c + 5, y0 + 17 * c + 14, 'x + 8', 9, SOFT, 'middle')
    notes = [(60, 'top: from (x - 8, y - 8), 17 wide, 2 high'), (82, 'bottom: from (x - 8, y + 7), 17 wide, 2 high'),
             (104, 'left: from (x - 8, y - 6), 2 wide, 13 high'), (126, 'right: from (x + 7, y - 6), 2 wide, 13 high'),
             (160, 'the pixel itself, black here, and the meadow round it stay'),
             (176, 'as the shader drew them: the marker says where to look')]
    for y, t in notes:
        s.text(270, y, t, 11, INK)
    return s.html()
