"""Lesson 65's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l65-route')
    boxes = [(128, ['Steps 1 to 6', 'a graph, measured'], 'purple'), (70, ['Step 7', 'the file'], 'grey'),
             (82, ['Step 8', 'edges'], 'green'), (82, ['Step 9', 'an order'], 'green'), (82, ['Step 10', 'needed'], 'green'),
             (82, ['Step 11', 'lifetimes'], 'green'), (82, ['Step 12', 'slots'], 'green'), (62, ['Step 13', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def frame():
    """Step 1: the frame of graph65.cpp. An arrow: a resource one pass writes and a later one reads."""
    s = Svg(760, 322, 'l65-frame')
    s.text(20, 20, 'six passes; an arrow is a resource one pass writes and a later pass reads', 12, INK, bold=True)
    P = {'shadow': (20, 40), 'gbuffer': (20, 170), 'ao': (250, 170), 'debug': (250, 250),
         'lighting': (470, 100), 'tonemap': (630, 100)}
    W, H = 110, 36
    for name, (x, y) in P.items():
        s.box(x, y, W, H, [name], 'grey' if name == 'debug' else 'blue', 12, bold_first=True, dashed=(name == 'debug'))

    def mid(n, side):
        x, y = P[n]
        return {'r': (x + W, y + H / 2), 'l': (x, y + H / 2), 't': (x + W / 2, y), 'b': (x + W / 2, y + H)}[side]

    def edge(a, sa, b, sb, label, lx, dy=-8):
        x1, y1 = mid(a, sa)
        x2, y2 = mid(b, sb)
        s.arrow(x1, y1, x2 - (2 if sb == 'l' else 0), y2 - (2 if sb == 't' else 0))
        ly = y1 + (y2 - y1) * (lx - x1) / (x2 - x1)               # the line's height at the label's left end
        s.text(lx, ly + dy if dy < 0 else ly + dy, label, 11, SOFT)
    edge('shadow', 'r', 'lighting', 'l', 'shadow map (0)', 250, -10)
    edge('gbuffer', 'r', 'lighting', 'l', 'albedo (1)', 270, -12)
    edge('gbuffer', 'r', 'ao', 'l', 'depth (2)', 160, 16)
    edge('ao', 'r', 'lighting', 'l', 'ao (3)', 400, 22)
    s.path(f'M{P["gbuffer"][0] + W / 2},{P["gbuffer"][1] + H} L{P["gbuffer"][0] + W / 2},{P["debug"][1] + H / 2} '
           f'L{P["debug"][0] - 2},{P["debug"][1] + H / 2}')
    s.text(150, 284, 'depth (2)', 11, SOFT)
    s.text(368, 272, 'writes debug view (5)', 11, SOFT)
    edge('lighting', 'r', 'tonemap', 'l', 'lit (4)', 586, -8)
    s.arrow(P['tonemap'][0] + W / 2, P['tonemap'][1] + H, P['tonemap'][0] + W / 2, 168)
    s.text(P['tonemap'][0] + W / 2, 184, 'final (6)', 11, INK, 'middle', bold=True)
    s.text(P['tonemap'][0] + W / 2, 200, 'kept: presented', 11, SOFT, 'middle')
    s.text(20, 312, 'dashed and grey: debug, a pass the frame does not need, which Step 4 finds', 11, SOFT)
    return s.html()


def hazards():
    """Step 2: the four orders of two uses of one resource, and which make an edge."""
    s = Svg(760, 236, 'l65-hazards')
    s.text(20, 20, 'two passes, one resource: the earlier pass\'s use, then the later one\'s', 12, INK, bold=True)
    rows = [('write', 'read', True, 'the reader needs what was written'),
            ('read', 'write', True, 'the writer must not overwrite what is still being read'),
            ('write', 'write', True, 'the later value must be the one left'),
            ('read', 'read', False, 'nothing changes: any order, or both at once')]
    for k, (a, b, edge, why) in enumerate(rows):
        y = 36 + k * 48
        s.box(20, y, 90, 34, [a], 'amber' if a == 'write' else 'blue', 12)
        s.arrow(114, y + 17, 146, y + 17, dashed=not edge)
        s.box(150, y, 90, 34, [b], 'amber' if b == 'write' else 'blue', 12)
        s.box(262, y, 110, 34, ['an edge' if edge else 'no edge'], 'green' if edge else 'grey', 12, bold_first=True)
        s.text(388, y + 22, why, 12, INK)
    return s.html()


def kahn():
    """Steps 3 and 9: Kahn's algorithm."""
    s = flow('l65-kahn', [
        ('start', ['for each pass: how many of its dependencies have not run', 'and, for each pass, the passes waiting for it']),
        ('do', ['ready: every pass waiting for nothing'], 'blue'),
        ('if', ['ready is empty?', 'asked each time round'], ['return the order: every', 'pass is in it (no loop: Step 2)'], 'green', 'exit'),
        ('do', ['take a ready pass; it is next in the order'], 'blue'),
        ('do', ['each pass waiting for it: one fewer to wait for', 'at 0, it is ready too; then the check again'], 'amber'),
    ], main_w=440, side_w=200, size=12)
    # the loop: from the last step back to the check (boxes at y 14, 96, 162, 244, 310; 16 + 16 a line high)
    s.path('M20,334 L8,334 L8,186 L18,186')
    return s.html()


def needed():
    """Step 4: PassesNeeded, from the last pass back, on the frame of Step 1."""
    s = Svg(760, 316, 'l65-needed')
    s.text(20, 20, 'from the last pass back; the set: the resources whose value is still needed, final at first', 12, INK, bold=True)
    rows = [('tonemap', 'writes final (6): needed', 'final out, lit (4) in', '{ lit }', True),
            ('debug', 'writes debug view (5): not in the set', 'nothing changes', '{ lit }', False),
            ('lighting', 'writes lit: needed', 'lit out; 0, 1, 3 in', '{ shadow map, albedo, ao }', True),
            ('ao', 'writes ao: needed', 'ao out, depth (2) in', '{ shadow map, albedo, depth }', True),
            ('gbuffer', 'writes albedo and depth: needed', 'both out', '{ shadow map }', True),
            ('shadow', 'writes shadow map: needed', 'it out', '{ }', True)]
    for k, (p, test, change, after, keep) in enumerate(rows):
        y = 34 + k * 42
        s.box(20, y, 100, 32, [p], 'blue' if keep else 'grey', 12, bold_first=True, dashed=not keep)
        s.text(132, y + 21, test, 12, INK if keep else SOFT)
        s.text(380, y + 21, change, 12, SOFT)
        s.text(540, y + 21, after, 12, INK)
    s.text(20, 306, 'A pass that is not needed changes nothing: it will not run, so what it reads is not read.', 12, INK)
    return s.html()


def slots():
    """Steps 5 and 12: lifetimes over the needed passes, and the slot each gets (graph65's output)."""
    s = Svg(760, 280, 'l65-slots')
    order = ['shadow', 'gbuffer', 'ao', 'lighting', 'tonemap']
    life = [('shadow map', 0, 3, 0), ('albedo', 1, 3, 1), ('depth', 1, 2, 2), ('ao', 2, 3, 3), ('lit', 3, 4, 2), ('final', 4, 4, 0)]
    cols = ['blue', 'green', 'amber', 'purple']
    x0, cw = 140, 112
    s.text(20, 20, 'positions in the order of the needed passes; a bar: a resource\'s life; its colour: its slot', 12, INK, bold=True)
    for i, p in enumerate(order):
        s.text(x0 + i * cw + cw / 2, 44, f'{i}: {p}', 11, INK, 'middle', bold=True)
        s.line(x0 + i * cw, 52, x0 + i * cw, 236, dashed=True, col='#CBD5E0')
    s.line(x0 + 5 * cw, 52, x0 + 5 * cw, 236, dashed=True, col='#CBD5E0')
    for k, (name, a, b, slot) in enumerate(life):
        y = 60 + k * 29
        s.text(20, y + 16, name, 12, INK)
        s.box(x0 + a * cw + 4, y, (b - a + 1) * cw - 8, 22, [f'slot {slot}'], cols[slot], 11)
    s.text(20, 258, 'Four slots for six resources: at position 3 four are alive at once, so no plan uses fewer.', 12, INK)
    s.text(20, 276, 'Lit takes depth\'s slot, which is free from position 3; final takes the shadow map\'s, free from 4.', 12, INK)
    return s.html()


def one_block():
    """Step 6: the three uses of one memory block that were measured."""
    s = Svg(760, 210, 'l65-one-block')
    s.text(20, 20, 'A and B, two 16 x 16 images, both at offset 0 of one 1024-byte block', 12, INK, bold=True)
    rows = [('in turn', [('A: clear red, read', 'blue', 0, 2), ('B: clear blue, read', 'green', 2, 4)], 'right: A red, B blue'),
            ('at once', [('A: clear red', 'blue', 0, 1), ('B: clear blue', 'green', 1, 2), ('read A and B', 'grey', 2, 4)],
             'A reads blue: wrong'),
            ('in one pass', [('A: rows written', 'blue', 0, 1), ('a copy reading A, writing B', 'amber', 1, 4)],
             'right here; forbidden')]
    for k, (label, parts, result) in enumerate(rows):
        y = 40 + k * 54
        s.text(20, y + 22, label, 12, INK, bold=True)
        for text, col, a, b in parts:
            s.box(120 + a * 105 + 2, y, (b - a) * 105 - 4, 34, [text], col, 11)
        s.text(560, y + 22, result, 12, INK)
    s.text(20, 204, 'The layer reported nothing in any of the three.', 12, INK)
    return s.html()
