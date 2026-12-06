"""Lesson 93's figures."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
MESH_COL = ['red', 'green', 'blue']


def route():
    s = Svg(760, 92, 'l93-route')
    boxes = [(170, ['Steps 1 to 6', 'the idea and the runs'], 'purple'), (80, ['Step 7', 'the file'], 'grey'),
             (110, ['Step 8', 'the reference'], 'blue'), (100, ['Step 9', 'the check'], 'blue'),
             (120, ['Step 10', 'the comparison'], 'green'), (90, ['Step 11', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def phases():
    """Steps 1 and 8: count, prefix sum, place, with the scene's numbers (make.out 2, 4-6)."""
    s = Svg(760, 330, 'l93-phases')
    s.text(20, 18, 'the 32 visible objects of three meshes, made into three instanced draws', 12, INK, bold=True)
    assert 'visible on the CPU: 10 triangles, 11 quads, 11 diamonds, 32 in all' in OUT[1]
    counts, firsts = [10, 11, 11], [0, 10, 21]
    names = ['triangle', 'quad', 'diamond']
    # 1. count
    s.text(20, 50, '1. count', 12, INK, bold=True)
    for m in range(3):
        s.box(110 + m * 120, 34, 110, 30, [f'{names[m]}s: {counts[m]}'], MESH_COL[m], 11)
    # 2. prefix sum
    s.text(20, 104, '2. prefix sum', 12, INK, bold=True)
    for m in range(3):
        s.box(110 + m * 120, 88, 110, 30, [f'first {firsts[m]}'], MESH_COL[m], 11)
    s.text(480, 100, 'each the counts before it: 0, 0 + 10, 0 + 10 + 11', 11, INK)
    s.text(480, 116, 'the counts up to and with it would give 10, 21, 32', 11, SOFT)
    # 3. place
    s.text(20, 158, '3. place', 12, INK, bold=True)
    x0, w = 110, 19
    for slot in range(32):
        m = 0 if slot < 10 else (1 if slot < 21 else 2)
        fill, stroke, _ = COL[MESH_COL[m]]
        s.parts.append(f'<rect x="{x0 + slot * w}" y="142" width="{w - 2}" height="26" fill="{fill}" stroke="{stroke}" stroke-width="1"/>')
    for slot in (0, 10, 21, 31):
        s.text(x0 + slot * w + (w - 2) / 2, 184, str(slot), 10, INK, 'middle')
    s.text(110, 204, 'the instance list: each object into the next slot of its mesh\'s range, a cursor per mesh', 11, INK)
    # the commands
    s.text(20, 240, 'the draws', 12, INK, bold=True)
    for m in range(3):
        line = OUT[3 + m].strip()
        assert line.startswith(f'command {m}:'), line
        s.box(110 + m * 215, 224, 210, 44, [f'command {m}: {names[m]}', f'instanceCount {counts[m]}, firstInstance {firsts[m]}'],
              MESH_COL[m], 11, bold_first=True)
    s.text(20, 300, 'instance k of command m reads instances[firstInstance + k] at gl_InstanceIndex: the object it draws', 11, INK)
    s.text(20, 318, 'a counting sort: the mesh is the key, the objects the values', 11, SOFT)
    return s.html()


def ranges(first):
    """The three commands' (firstInstance, instanceCount), read from make.out's lines first to first + 2 (0-based)."""
    got = []
    for m, line in enumerate(OUT[first:first + 3]):
        f = re.fullmatch(r' +command (\d): vertexCount \d+, instanceCount (\d+), firstVertex \d+, firstInstance (\d+)', line)
        assert f and int(f.group(1)) == m, line
        got.append((int(f.group(3)), int(f.group(2))))
    return got


RANGES = ranges(23)                                   # Step 3's inclusive sum
assert RANGES == [(10, 10), (21, 11), (32, 11)], RANGES   # the figure's labels and caption say these numbers
assert ranges(3) == [(0, 10), (10, 11), (21, 11)]     # Step 2's, which phases() draws
assert '21 of 32 slots written' in OUT[42], OUT[42]


def shifted():
    """Step 3: the inclusive sum's ranges against the list, with room for 64 and with room for 32 (make.out 24-26, 40-43)."""
    s = Svg(760, 250, 'l93-shifted')
    s.text(20, 18, 'the inclusive sum: commands and cursors shifted alike, each range one count late', 12, INK, bold=True)
    w = 10
    for row, (room, title) in enumerate([(64, 'room for 64'), (32, 'room for 32, the visible objects')]):
        y = 50 + row * 90
        s.text(20, y - 8, title, 11, INK, bold=True)
        for slot in range(64):
            if slot >= room:
                continue
            s.parts.append(f'<rect x="{20 + slot * w}" y="{y}" width="{w - 1}" height="22" fill="#EDF2F7" stroke="#A0AEC0" stroke-width="0.5"/>')
        for m, (a, n) in enumerate(RANGES):
            fill, stroke, _ = COL[MESH_COL[m]]
            s.parts.append(f'<rect x="{20 + a * w}" y="{y + 26}" width="{n * w - 1}" height="10" fill="{fill}" stroke="{stroke}" stroke-width="1"/>')
        if room == 32:
            s.parts.append(f'<line x1="{20 + 32 * w}" y1="{y - 4}" x2="{20 + 32 * w}" y2="{y + 40}" stroke="#C53030" stroke-width="2"/>')
            s.text(20 + 32 * w + 6, y + 14, 'the list ends: the diamonds\' range reads 32 to 42', 11, '#742A2A')
        for slot in [0, 10, 21, 32, 43] + ([64] if room == 64 else []):   # slot numbers, at each slot's left edge
            s.text(20 + slot * w, y + 50, str(slot), 10, SOFT, 'middle' if slot else 'start')
    s.text(20, 222, 'grey: the list\'s slots; below each, a command\'s range: red triangles 10 to 19, green quads 21 to 31,', 11, INK)
    s.text(20, 240, 'blue diamonds 32 to 42. No command\'s: slots 0 to 9 and 20, and with room for 64, 43 to 63 too.', 11, INK)
    return s.html()
