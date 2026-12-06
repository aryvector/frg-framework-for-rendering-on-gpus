"""Lesson 114's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
VERTS = [(-0.25, -0.18), (0.30, 0.0), (-0.25, 0.18), (-0.25, -0.06), (-0.25, 0.06), (-0.45, -0.06), (-0.45, 0.06)]
TRIS = [(0, 1, 2), (3, 4, 5), (5, 4, 6)]


def route():
    s = Svg(760, 92, 'l114-route')
    boxes = [(170, ['Steps 1 to 6', 'the inputs, measured'], 'purple'), (90, ['Step 7', 'one file'], 'grey'),
             (110, ['Step 8', 'the geometry'], 'blue'), (120, ['Step 9', 'the instances'], 'blue'),
             (110, ['Step 10', 'AlignUp'], 'green'), (90, ['Step 11', 'the tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    assert x - 10 <= 760
    return s.html()


def levels():
    """Step 1: the mesh in a BLAS, three instances of it in a TLAS, a ray through the TLAS."""
    s = Svg(760, 250, 'l114-levels')
    s.text(20, 18, 'two levels: the geometry once, at the bottom; the places it appears, at the top', 12, INK, bold=True)
    s.box(20, 50, 200, 80, ['the BLAS', 'the arrow: 7 vertices,', '9 indices, 3 triangles'], 'blue', 11, bold_first=True)
    s.box(300, 50, 200, 80, ['the TLAS', '3 instances, each a transform,', 'a custom index, the BLAS'], 'green', 11, bold_first=True)
    s.box(580, 50, 160, 80, ['a ray query', 'one ray per pixel,', 'the index of what it hit'], 'amber', 11, bold_first=True)
    s.arrow(222, 90, 298, 90)
    s.arrow(502, 90, 578, 90)
    s.text(260, 82, 'its address', 10, SOFT, 'middle')
    s.text(540, 82, 'traced', 10, SOFT, 'middle')
    rows = [('DescribeTriangles', 'the triangles and their counts: maxVertex, primitiveCount'),
            ('ValidateTriangles', 'what in the mesh cannot be built, one sentence each'),
            ('MakeInstance, ToTransformMatrix', 'each instance record: the 3 x 4 transform, the 24-bit fields'),
            ('AlignUp', 'the scratch address each build needs, rounded up')]
    for k, (name, what) in enumerate(rows):
        y = 160 + k * 20
        s.text(20, y, name, 11, INK, bold=True)
        s.text(250, y, what, 11, INK)
    return s.html()


def mesh():
    """Steps 1 and 4: the arrow's vertices and its three triangles; the counts DescribeTriangles gives."""
    s = Svg(760, 280, 'l114-mesh')
    s.text(20, 18, 'the arrow, pointing along +x: 7 vertices, 9 indices, 3 triangles', 12, INK, bold=True)
    ox, oy, k = 230, 150, 300

    def P(v):
        return ox + v[0] * k, oy - v[1] * k
    fills = ['#BEE3F8', '#C6F6D5', '#FEEBC8']
    for t, tri in enumerate(TRIS):
        pts = ' '.join(f'{P(VERTS[i])[0]:.1f},{P(VERTS[i])[1]:.1f}' for i in tri)
        s.parts.append(f'<polygon points="{pts}" fill="{fills[t]}" stroke="#4A5568" stroke-width="1"/>')
    for i, v in enumerate(VERTS):
        x, y = P(v)
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3" fill="#2D3748"/>')
        dx = 10 if v[0] > 0 else -10
        dy = -8 if v[1] > 0.1 else (16 if v[1] < -0.1 else (-6 if i in (4, 6) else 14))
        s.text(x + dx, y + dy, str(i), 10, INK, 'start' if dx > 0 else 'end')
    s.text(470, 60, 'indices: 0 1 2 | 3 4 5 | 5 4 6', 11, INK, bold=True)
    s.text(470, 84, 'the head, then the shaft in two', 11, SOFT)
    s.text(470, 120, 'maxVertex: 7 - 1 = 6', 11, INK, bold=True)
    s.text(470, 140, 'the last vertex\'s index, not the count', 11, SOFT)
    s.text(470, 176, 'primitiveCount: 9 / 3 = 3', 11, INK, bold=True)
    s.text(470, 196, 'triangles, not indices', 11, SOFT)
    s.text(20, 262, 'Measured: maxVertex 7, or 5, and primitiveCount 9 each built the same picture; validation layer 1.4.357 reported nothing.', 11, INK)
    return s.html()


def matrix():
    """Steps 3 and 9: 16 floats column by column, and where each lands in the 3 x 4 row-major matrix."""
    s = Svg(760, 300, 'l114-matrix')
    s.text(20, 18, 'columnMajor[16], column by column, into matrix[3][4], row by row: matrix[r][c] = columnMajor[c * 4 + r]', 12, INK, bold=True)
    names = ['R00', 'R10', 'R20', '0', 'R01', 'R11', 'R21', '0', 'R02', 'R12', 'R22', '0', 'tx', 'ty', 'tz', '1']
    w = 38
    s.text(20, 52, 'columnMajor', 11, INK, bold=True)
    for i, n in enumerate(names):
        col = 'amber' if i >= 12 and i < 15 else ('grey' if i % 4 == 3 else 'blue')
        s.box(100 + i * w, 38, w - 4, 24, [n], col, 10)
        s.text(100 + i * w + (w - 4) / 2, 76, str(i), 9, SOFT, 'middle')
    for title, x0, fn in [('converted: matrix[r][c] = columnMajor[c * 4 + r]', 20, lambda r, c: c * 4 + r),
                          ('copied: matrix[r][c] = columnMajor[r * 4 + c]', 400, lambda r, c: r * 4 + c)]:
        s.text(x0, 108, title, 11, INK, bold=True)
        for r in range(3):
            for c in range(4):
                i = fn(r, c)
                col = 'amber' if 12 <= i < 15 else ('grey' if i % 4 == 3 else 'blue')
                s.box(x0 + c * 70, 120 + r * 32, 66, 28, [f'{names[i]}  ({i})'], col, 10)
    s.text(20, 238, 'Converted, row r is row r of the rotation and the last column is the move. Copied, the rotation is', 11, INK)
    s.text(20, 256, 'transposed, so it turns the other way, and the last column is zeros: floats 12 to 14, the move, are never read.', 11, INK)
    s.text(20, 284, 'Blue: the rotation; amber: the translation; grey: the fourth row, which the 3 x 4 matrix does not keep.', 11, SOFT)
    return s.html()


def fields():
    """Steps 5 and 9: the instance record's two packed words, and what a bitfield does with a value too large."""
    s = Svg(760, 210, 'l114-fields')
    s.text(20, 18, 'VkAccelerationStructureInstanceKHR after its transform: two 32-bit words of packed fields, then the BLAS', 12, INK, bold=True)
    x0, unit = 20, 22
    for k, (bits, name, col) in enumerate([(24, 'instanceCustomIndex: 24 bits', 'blue'), (8, 'mask: 8', 'green')]):
        x = x0 + (0 if k == 0 else 24 * unit)
        s.box(x, 40, bits * unit - 4, 30, [name], col, 11)
    for k, (bits, name, col) in enumerate([(24, 'instanceShaderBindingTableRecordOffset: 24 bits', 'blue'), (8, 'flags: 8', 'amber')]):
        x = x0 + (0 if k == 0 else 24 * unit)
        s.box(x, 80, bits * unit - 4, 30, [name], col, 11)
    s.text(20, 140, '16,777,216 is 2^24: a 1 followed by 24 zeros. The field keeps the low 24 bits, all zeros: index 0.', 11, INK)
    s.text(20, 160, 'Measured: the third instance stored as 0, its pixels reported as the first instance\'s, and nothing said so.', 11, INK)
    s.text(20, 188, 'MakeInstance refuses an index or offset of 2^24 or more, flags above 0xFF, and a BLAS address of 0.', 11, INK, bold=True)
    return s.html()
