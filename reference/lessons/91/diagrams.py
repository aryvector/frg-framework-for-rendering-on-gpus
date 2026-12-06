"""Lesson 91's figures."""
from pathlib import Path
import math
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l91-route')
    boxes = [(170, ['Steps 1 to 5', 'meshlets, measured'], 'purple'), (90, ['Step 6', 'the file'], 'grey'),
             (110, ['Step 7', 'the cut'], 'blue'), (110, ['Step 8', 'the check'], 'blue'),
             (110, ['Step 9', 'the cone'], 'green'), (90, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def cut():
    """Steps 1 and 7: a strip of four quads cut at 4 triangles: each meshlet its own vertex list."""
    s = Svg(760, 250, 'l91-cut')
    s.text(20, 18, 'four quads, eight triangles, cut into meshlets of at most 4 triangles', 12, INK, bold=True)
    x0, y0, w = 40, 50, 110
    for q in range(4):
        col = '#BEE3F8' if q < 2 else '#C6F6D5'
        s.parts.append(f'<rect x="{x0 + q * w}" y="{y0}" width="{w}" height="80" fill="{col}" stroke="#2D3748" stroke-width="1.2"/>')
        s.line(x0 + (q + 1) * w, y0 + 80, x0 + q * w, y0, col="#2D3748")
    for v in range(5):
        for r, yy in enumerate((y0 + 80, y0)):
            n = 2 * v + r
            s.parts.append(f'<circle cx="{x0 + v * w}" cy="{yy}" r="9" fill="#FFFFFF" stroke="#2D3748" stroke-width="1.2"/>')
            s.text(x0 + v * w, yy + 4, str(n), 10, INK, 'middle')
    s.text(x0 + w, y0 + 104, 'meshlet 0: vertices 0 to 5, local 0 to 5', 12, '#1A365D', 'middle')
    s.text(x0 + 3 * w, y0 + 104, 'meshlet 1: vertices 4 to 9, local 0 to 5', 12, '#1C4532', 'middle')
    lines = ['vertices 4 and 5 are in both: each meshlet is drawn alone, from its own list, so they are stored twice',
             'a triangle keeps its three local indices, one byte each: at most 256 vertices a meshlet',
             'the map from mesh vertex to local index starts empty in each meshlet: kept from meshlet 0, vertex 4',
             'would keep local index 4 in meshlet 1, whose own list then holds only 6, 7, 8 and 9: it has no slot 4']
    for k, t in enumerate(lines):
        s.text(20, 182 + k * 18, t, 11, INK)
    return s.html()


def facing():
    """Steps 2 and 3: each patch, its type, and the pixels the GPU drew facing the camera and away (make.out 5-8)."""
    s = Svg(760, 280, 'l91-facing')
    s.text(20, 18, 'the sixteen patches: pixels facing the camera / facing away, as the rasterizer decided', 12, INK, bold=True)
    cells = []
    for line in OUT[4:8]:
        cells += re.findall(r'(\d+): ([A-E])\s+(\d+)\s+(\d+)', line)
    assert len(cells) == 16, cells
    x0, y0, c = 20, 32, 58
    for i, t, front, back in cells:
        i = int(i)
        gx, gy = i % 4, i // 4
        away = int(front) == 0
        col = 'red' if away else ('amber' if int(back) > 0 else 'green')
        s.box(x0 + gx * c + 3, y0 + gy * c + 3, c - 6, c - 6, [f'{i}: {t}', f'{front}/{back}'], col, 11, bold_first=True)
    lines = ['A: faces the camera; B: faces away',
             'C: turned 50 degrees, still toward; D: turned 130, away',
             'E: six triangles away, two toward, turned 30 degrees each way',
             '',
             'green: every pixel faces the camera; red: none does',
             'amber: some do; the cone test must keep it']
    for k, t in enumerate(lines):
        if t:
            s.text(270, 52 + k * 22, t, 12, INK)
    return s.html()


def cone():
    """Steps 3 and 9: patch D's cone, of no width, and patch E's, past a hemisphere (make.out 17, 19)."""
    s = Svg(760, 300, 'l91-cone')
    s.text(20, 18, 'a meshlet\'s normals, the cone around them, and the test against the direction (0, 0, 1)', 12, INK, bold=True)
    for cx, half, view, title, notes in [(170, 0, 50, 'patch D: every normal the same',
                                          ['half-angle 0, cutoff sin 0 = 0', 'dot(axis, view) 0.64 > 0: culled']),
                                         (530, 150, 0, 'patch E: six normals one way, two 150 degrees off',
                                          ['half-angle 150: cutoff 1, kept', 'sin 150 = 0.5 would cull it, and its 2',
                                           'triangles that face the camera with it'])]:
        cy, L = 120, 70
        if half:
            for sign in (-1, 1):
                a = math.radians(half) * sign
                s.line(cx, cy, cx + L * math.sin(a), cy - L * math.cos(a), dashed=True, col='#C05621')
        s.arrow(cx, cy, cx, cy - L - 8)
        if view:
            v = math.radians(view)
            s.arrow(cx, cy, cx + (L + 8) * math.sin(v), cy - (L + 8) * math.cos(v), dashed=True)
            s.text(cx + (L + 8) * math.sin(v) + 6, cy - (L + 8) * math.cos(v) + 4, 'view (0, 0, 1), 50 degrees off', 11, INK)
            s.text(cx - 34, cy - L, 'axis', 11, INK)
        else:
            s.text(cx + 6, cy - L, 'axis, and the view (0, 0, 1) along it', 11, INK)
        s.text(cx, cy + 92, title, 12, INK, 'middle', bold=True)
        for k, t in enumerate(notes):
            s.text(cx, cy + 112 + k * 18, t, 11, INK, 'middle')
    s.text(20, 292, 'culled when dot(axis, view) > cutoff: sin(half-angle) when it is under 90 degrees, else 1', 11, INK)
    return s.html()


def check():
    """Step 8: one meshlet through ValidateMeshlets, then the one comparison; the lines are those the tests expect."""
    return flow('l91-check', [
        ('start', ['meshlet i of the build, i from 0', 'every line starts "meshlet i"']),
        ('if', ['over a limit?', 'its vertexCount or triangleCount past the maximum'],
         ['a line for each, and go on down:', '"meshlet 0: 10 vertices, more than 4"'], 'red', 'join'),
        ('if', ['a range past its array?', 'offset + count, in 64 bits; triangles times 3'],
         ['a line for each, none of it read, next meshlet:', '"meshlet 1: 6 vertices from 10,', 'past the build\'s 12"'], 'red', 'exit'),
        ('do', ['each triangle t from 0, each of its 3 corners:', 'read the local index from the triangles']),
        ('if', ['local index >= its vertexCount?', 'a slot this meshlet never filled'],
         ['a line, ~0u onto the list given back,', 'then the next corner', '"meshlet 1, triangle 0: local index 60,', 'past its 6 vertices"'], 'red', 'exit'),
        ('if', ['its vertex >= the mesh\'s vertexCount?', 'a vertex the mesh does not have'],
         ['a line, and go on down:', '"meshlet 0: vertex 99, past the mesh\'s 10"'], 'red', 'join'),
        ('do', ['the vertex onto the list given back', 'then the next corner, triangle, meshlet']),
        ('end', ['after every meshlet, the list against the index list:', 'lengths differ: one line, the two triangle counts', 'else the first index that differs, and only that one']),
    ], main_w=370, side_w=320, size=12).html()

