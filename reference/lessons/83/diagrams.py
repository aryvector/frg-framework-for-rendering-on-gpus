"""Lesson 83's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l83-route')
    boxes = [(150, ['Steps 1 to 6', 'one pool; two apps'], 'purple'), (80, ['Step 7', 'the files'], 'grey'),
             (190, ['Steps 8 to 14', 'App A: the village'], 'blue'), (190, ['Steps 15 to 20', 'App B: the skyline'], 'green'),
             (80, ['Step 21', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def pool():
    """Steps 1 and 2: the pool, and the commands that point into it: each command's arrow goes to the range it draws."""
    s = Svg(760, 236, 'l83-pool')
    s.text(20, 18, 'one pool of 9 vertices; each command says where its shape begins and how long it is', 12, INK, bold=True)
    for v in range(9):
        col = 'blue' if v < 3 else 'green'
        s.box(20 + v * 56, 46, 50, 34, [f'v{v}'], col, 12)
    ranges = {'triangle': (20, 20 + 2 * 56 + 50), 'quad': (20 + 3 * 56, 20 + 8 * 56 + 50)}
    for a, b in ranges.values():   # a bracket under each range
        s.line(a, 86, a, 92, col=INK)
        s.line(a, 92, b, 92, col=INK)
        s.line(b, 86, b, 92, col=INK)
    s.text((ranges['triangle'][0] + ranges['triangle'][1]) / 2, 40, 'the triangle: v0 to v2', 11, INK, 'middle')
    s.text((ranges['quad'][0] + ranges['quad'][1]) / 2, 40, 'the quad: v3 to v8, two triangles', 11, INK, 'middle')
    rows = [(['draw 0', 'firstVertex 0', 'vertexCount 3', 'firstInstance 0'], 'blue', 'triangle'),
            (['draw 1', 'firstVertex 3', 'vertexCount 6', 'firstInstance 1'], 'green', 'quad'),
            (['draw 2', 'firstVertex 0', 'vertexCount 3', 'firstInstance 2'], 'blue', 'triangle'),
            (['draw 3', 'firstVertex 3', 'vertexCount 6', 'firstInstance 3'], 'green', 'quad')]
    for k, (lines, col, shape) in enumerate(rows):
        x = 20 + k * 140
        s.box(x, 150, 120, 72, lines, col, 11, bold_first=True)
        a, b = ranges[shape]
        s.arrow(x + 60, 150, (a + b) / 2 + (k - 1.5) * 6, 96)
    s.text(590, 120, 'gl_VertexIndex counts', 11, INK)
    s.text(590, 136, 'from firstVertex: draw 1', 11, INK)
    s.text(590, 152, 'reads v3 to v8 without', 11, INK)
    s.text(590, 168, 'knowing it is a quad.', 11, INK)
    s.text(590, 196, 'gl_InstanceIndex is', 11, INK)
    s.text(590, 212, 'firstInstance: the draw\'s', 11, INK)
    s.text(590, 228, 'place and colour.', 11, INK)
    return s.html()


def indexed():
    """Step 3: an indexed command, vertexOffset and firstIndex (renders/make.out 13-22)."""
    s = Svg(760, 206, 'l83-indexed')
    s.text(20, 18, 'indexed: firstIndex says where in the index buffer, vertexOffset is added to each index', 12, INK, bold=True)
    idx = ['0', '1', '2', '0', '1', '2', '3', '4', '5']
    for k, v in enumerate(idx):
        s.box(20 + k * 56, 34, 50, 30, [v], 'blue' if k < 3 else 'green', 12)
    s.text(20 + 1.5 * 56, 82, 'indices 0 to 2', 11, INK, 'middle')
    s.text(20 + 6 * 56, 82, 'indices 3 to 8: the quad, counted from its own first vertex', 11, INK, 'middle')
    rows = [('firstIndex 3, vertexOffset 3', 'vertices 3 to 8: the quad, 676 pixels', 'green'),
            ('firstIndex 3, vertexOffset 0', 'vertices 0 to 5: the triangle and half the quad, 455', 'red'),
            ('firstIndex 0, vertexOffset 3', 'vertices 3, 4, 5 twice: half the quad, 351', 'red')]
    for k, (cmd, got, col) in enumerate(rows):
        y = 100 + k * 32
        s.box(20, y, 230, 26, [cmd], col, 11)
        s.text(262, y + 17, got, 11, INK)
    return s.html()


def counts():
    """App A (Steps 5, 10, 11): the three commands in one buffer; the zoning pass writes each instanceCount and the plot
    lists; each draw reads its own command, and its instances read the list from its firstInstance."""
    s = Svg(760, 330, 'l83-counts')
    s.text(20, 18, 'App A: the counts are written on the GPU, into the commands themselves', 12, INK, bold=True)
    s.box(20, 34, 250, 70, ['the zoning pass', 'one invocation a plot, 144 of them;', 'a house: atomicAdd on its kind\'s count'],
          'amber', 11, bold_first=True)
    fields = ['indexCount', 'instanceCount', 'firstIndex', 'vertexOffset', 'firstInstance']
    rows = [('cottage', ['16', '49', '0', '0', '0'], 'red'), ('barn', ['16', '32', '16', '14', '144'], 'amber'),
            ('tower', ['14', '11', '32', '28', '288'], 'blue')]
    x0, y0, cw = 280, 40, 80
    s.text(x0, y0 - 6, 'the commands buffer: 3 x 20 bytes', 11, INK, bold=True)
    for j, f in enumerate(fields):
        s.text(x0 + 70 + j * cw + cw / 2, y0 + 12, f, 10, SOFT, 'middle')
    for i, (name, vals, col) in enumerate(rows):
        y = y0 + 20 + i * 30
        s.text(x0 + 62, y + 17, f'{i}: {name}', 11, INK, 'end')
        for j, v in enumerate(vals):
            s.box(x0 + 70 + j * cw, y, cw - 4, 24, [v], 'amber' if j == 1 else col, 11)
    s.arrow(250, 70, x0 + 70 + cw + cw / 2 - 30, y0 + 22)
    s.text(258, 122, 'written each frame from 0', 10, SOFT)
    # The plot lists.
    y1 = 190
    s.text(20, y1 - 6, 'the plot lists: 3 x 144 uints; each kind\'s list starts at its command\'s firstInstance', 11, INK, bold=True)
    for i, (name, col, used) in enumerate([('cottages', 'red', 49), ('barns', 'amber', 32), ('towers', 'blue', 11)]):
        x = 20 + i * 245
        s.rect(x, y1, 235, 30, 'grey', rx=2)
        s.rect(x, y1, 235 * used / 144, 30, col, rx=2)
        s.text(x + 4, y1 + 19, f'{name}: {used} plots written', 10, INK)
        s.text(x, y1 + 46, f'from {i * 144}', 10, SOFT)
        s.arrow(x0 + 70 + 4 * cw + cw / 2 - 40 + i * 12, y0 + 20 + i * 30 + 24, x + 30, y1)
    s.box(20, 260, 720, 56, ['three draws: vkCmdDrawIndexedIndirect, one command each (offset 0, 20, 40)',
                            'instance i of command k draws the house on plots[firstInstance + i]: in the vertex shader,',
                            'gl_InstanceIndex is firstInstance + i, so the list read is the kind\'s own'], 'green', 11, bold_first=True)
    return s.html()


def strips():
    """App A (Step 9): the cottage's roof and the tower's pyramid as strips; triangle i of a strip is provoked by vertex
    i, so each face's colour goes on that vertex."""
    s = Svg(760, 300, 'l83-strips')
    s.text(20, 18, 'a strip\'s triangle i takes its flat colour from vertex i (Lesson 22, Step 4)', 12, INK, bold=True)

    def pt(ox, oy, u, v, k=200):
        return ox + u * k, oy + v * k

    def tri(ox, oy, pts, col):
        fill, stroke, _ = COL[col]
        d = ' '.join(f'{pt(ox, oy, u, v)[0]:.1f},{pt(ox, oy, u, v)[1]:.1f}' for u, v in pts)
        s.parts.append(f'<polygon points="{d}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')

    # The cottage's roof: six vertices, four triangles.
    ox, oy = 30, 20
    v = [(0.15, 0.2), (0.85, 0.2), (0.15, 0.5), (0.85, 0.5), (0.15, 0.8), (0.85, 0.8)]
    tris = [((0, 1, 2), 'red'), ((1, 3, 2), 'red'), ((2, 3, 4), 'purple'), ((3, 5, 4), 'purple')]
    for (a, b, c), col in tris:
        tri(ox, oy, [v[a], v[b], v[c]], col)
    for k, (u, w) in enumerate(v):
        x, y = pt(ox, oy, u, w)
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="#2D3748"/>')
        s.text(x + (-14 if u < 0.5 else 8), y + 4, str(k), 12, INK, bold=True)
    for k, ((a, b, c), col) in enumerate(tris):
        cx = sum(v[i][0] for i in (a, b, c)) / 3; cy = sum(v[i][1] for i in (a, b, c)) / 3
        x, y = pt(ox, oy, cx, cy)
        s.text(x, y + 4, f't{k}: v{a}', 11, INK, 'middle')
    s.text(ox + 100, oy + 190, 'the cottage\'s roof: one strip, 0 1 2 3 4 5', 11, INK, 'middle')
    s.text(ox + 100, oy + 206, 't0, t1 north (v0, v1; red here)', 11, INK, 'middle')
    s.text(ox + 100, oy + 222, 't2, t3 south (v2, v3: the ridge; purple here)', 11, INK, 'middle')
    # The tower: a, b, apex, d, e; then the west face after a restart.
    ox = 300
    a, b, c, d, e = (0.2, 0.2), (0.8, 0.2), (0.5, 0.5), (0.8, 0.8), (0.2, 0.8)
    tri(ox, oy, [a, b, c], 'blue'); tri(ox, oy, [b, d, c], 'purple'); tri(ox, oy, [c, d, e], 'grey'); tri(ox, oy, [e, a, c], 'green')
    for name, (u, w), dx in [('0', a, -14), ('1', b, 8), ('2', c, 8), ('3', d, 8), ('4', e, -14)]:
        x, y = pt(ox, oy, u, w)
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="4" fill="#2D3748"/>')
        s.text(x + dx, y + 4, name, 12, INK, bold=True)
    for label, (u, w) in [('t0: v0', (0.5, 0.3)), ('t1: v1', (0.7, 0.5)), ('t2: v2', (0.5, 0.7)), ('west', (0.3, 0.5))]:
        x, y = pt(ox, oy, u, w)
        s.text(x, y + 4, label, 11, INK, 'middle')
    s.text(ox + 100, oy + 190, 'the tower: 0 1 2 3 4, restart, then the west', 11, INK, 'middle')
    s.text(ox + 100, oy + 206, 'face alone: t0 north (v0), t1 east (v1),', 11, INK, 'middle')
    s.text(ox + 100, oy + 222, 't2 south (v2, the apex)', 11, INK, 'middle')
    s.text(560, 60, 'One index buffer holds every', 11, INK)
    s.text(560, 76, 'strip: 0xFFFF ends one, and', 11, INK)
    s.text(560, 92, 'the next index starts another', 11, INK)
    s.text(560, 108, '(primitive restart, Lesson 22,', 11, INK)
    s.text(560, 124, 'Step 6). Each mesh: its', 11, INK)
    s.text(560, 140, 'shadow, restart, its roof,', 11, INK)
    s.text(560, 156, 'restart, its chimney, silo', 11, INK)
    s.text(560, 172, 'or west face.', 11, INK)
    s.text(20, 280, 'Vertices 4 and 5 of the cottage\'s roof and 3 and 4 of the tower\'s strip provoke nothing: their colours are never used.', 11, SOFT)
    return s.html()


def frame_a():
    """App A (Step 12): one frame, top to bottom: the counts from 0, the zoning, the barriers, the rendering."""
    s = Svg(600, 430, 'l83-frame-a')
    s.text(20, 18, 'App A: one frame, top to bottom', 12, INK, bold=True)
    steps = [(['vkCmdFillBuffer x 3', 'each command\'s instanceCount: 4 bytes of 0 at 20 k + 4'], 'amber'),
             (['barrier: CLEAR, transfer write  ->  COMPUTE_SHADER, storage read and write'], 'grey'),
             (['the zoning: bind, set, push the seed, dispatch 3 groups', 'counts and plot lists written'], 'amber'),
             (['barrier: COMPUTE_SHADER, storage write  ->', 'DRAW_INDIRECT and VERTEX_SHADER: indirect and storage read'], 'grey'),
             (['the rendering: the target cleared to grass', 'three vkCmdDrawIndexedIndirect, then the census'], 'green')]
    x, w, y = 30, 540, 34
    for k, (lines, col) in enumerate(steps):
        h = 16 + 18 * len(lines)
        s.box(x, y, w, h, lines, col, 12, bold_first=True)
        if k + 1 < len(steps):
            s.arrow(x + w / 2, y + h, x + w / 2, y + h + 16)
        y += h + 18
    s.text(20, y + 12, 'Without the first barrier the zoning may add to counts not yet set to 0; without the second,', 11, SOFT)
    s.text(20, y + 28, 'the draws may read the commands, or the vertex shaders the lists, before the zoning wrote them.', 11, SOFT)
    return s.html()


def multidraw():
    """App B (Steps 5, 18): 65 commands, one call; firstInstance picks the building, the mesh range picks the shape."""
    s = Svg(760, 280, 'l83-multidraw')
    s.text(20, 18, 'App B: one vkCmdDrawIndexedIndirect of 65 commands, 20 bytes apart', 12, INK, bold=True)
    cmds = [('0', ['command 0', 'mesh: the ground', 'firstInstance 0'], 'grey'),
            ('1', ['command 1', 'the nearest building', 'its mesh, its entry'], 'blue'),
            ('2', ['command 2', 'the next nearest', 'its mesh, its entry'], 'blue'),
            ('...', [], 'grey'),
            ('64', ['command 64', 'the farthest', 'its mesh, its entry'], 'blue')]
    for k, (n, lines, col) in enumerate(cmds):
        x = 20 + k * 145
        if n == '...':
            s.text(x + 62, 66, '...', 14, INK, 'middle')
            continue
        s.box(x, 36, 135, 58, lines, col, 11, bold_first=True)
    s.text(20, 112, 'nearest the eye first; each command\'s firstIndex, indexCount and vertexOffset name its mesh in the pool', 11, SOFT)
    meshes = [('ground', 'grey'), ('box', 'blue'), ('setback', 'purple'), ('spire', 'green')]
    for k, (m, col) in enumerate(meshes):
        s.box(20 + k * 110, 140, 100, 30, [m], col, 11)
    s.text(20, 190, 'the pool: four meshes, one vertex buffer, one index buffer', 11, INK)
    s.box(480, 130, 260, 90, ['the table of buildings', 'entry 0 the ground, 1 to 64 the', 'buildings: place, size, colour;',
                              'read at gl_InstanceIndex'], 'amber', 11, bold_first=True)
    s.text(20, 240, 'The commands are written once, by the CPU; the GPU reads all 65 in one call (multiDrawIndirect).', 11, INK)
    s.text(20, 258, 'Each command draws one instance, so gl_InstanceIndex is its firstInstance: the building\'s entry.', 11, INK)
    return s.html()


def frame_b():
    """App B (Step 16): four samples a pixel and a depth test, resolved into the target when the rendering ends."""
    s = Svg(760, 210, 'l83-frame-b')
    s.text(20, 18, 'App B: what one rendering draws into', 12, INK, bold=True)
    s.box(20, 40, 210, 70, ['colour, 4 samples', 'the target\'s format, transient;', 'cleared to the sky'], 'blue', 11, bold_first=True)
    s.box(20, 124, 210, 70, ['depth, 4 samples', 'D32_SFLOAT, transient;', 'cleared to 1, not stored'], 'grey', 11, bold_first=True)
    s.box(290, 70, 200, 80, ['the draws', 'depth test LESS, writes on:', 'the nearer surface kept,', 'sample by sample'], 'green', 11, bold_first=True)
    s.box(550, 70, 190, 80, ['the target', '1 sample: each pixel the', 'average of its four,', 'written when rendering ends'], 'amber', 11, bold_first=True)
    s.arrow(230, 75, 290, 95); s.arrow(230, 159, 290, 125); s.arrow(490, 110, 550, 110)
    s.text(500, 100, 'resolve', 11, SOFT)
    return s.html()
