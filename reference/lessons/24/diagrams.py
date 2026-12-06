"""Lesson 24's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#A0AEC0'


def route():
    s = Svg(760, 92, 'l24-route')
    s.box(10, 22, 150, 50, ['Steps 1 to 8', 'clip, divide, map'], 'purple', 11, bold_first=True)
    s.arrow(161, 47, 171, 47)
    s.box(172, 22, 124, 50, ['Steps 9 and 10', 'three features'], 'blue', 11, bold_first=True)
    s.arrow(297, 47, 307, 47)
    s.box(308, 22, 118, 50, ['Steps 11 and 12', 'planes, viewport'], 'blue', 11, bold_first=True)
    s.arrow(427, 47, 437, 47)
    s.box(438, 22, 108, 50, ['Step 13', 'clipping'], 'blue', 11, bold_first=True)
    s.arrow(547, 47, 557, 47)
    s.box(558, 22, 110, 50, ['Step 14', 'viewport rules'], 'blue', 11, bold_first=True)
    s.arrow(669, 47, 679, 47)
    s.box(680, 22, 70, 50, ['Step 15', 'all pass'], 'green', 11, bold_first=True)
    return s.html()


def stages():
    """From gl_Position to a pixel: clip, divide, map."""
    s = Svg(760, 110, 'l24-stages')
    s.text(20, 20, 'what happens to gl_Position between the vertex shader and the pixels', 13, INK, bold=True)
    items = [(10, ['clip coordinates', '(x, y, z, w)'], 'grey'), (160, ['clipping', 'to the view volume'], 'amber'),
             (310, ['divide by w', 'normalised device'], 'blue'), (460, ['viewport', 'transform'], 'blue'),
             (610, ['framebuffer', 'pixels, depth'], 'green')]
    for i, (x, lines, col) in enumerate(items):
        w = 136
        s.box(x, 44, w, 52, lines, col, 12, bold_first=True)
        if i + 1 < len(items):
            s.arrow(x + w + 1, 70, items[i + 1][0] - 2, 70)
    return s.html()


def volume():
    """The view volume seen from the side: x against w, and z against w."""
    s = Svg(760, 280, 'l24-volume')
    s.text(20, 20, 'the view volume in clip coordinates, seen from the side: x against w, and z against w', 13, INK, bold=True)
    top, base, half = 90, 240, 130                  # w = 1 at the top edge, w = 0 at the base
    for ox, title, zpanel in [(30, '-w <= x <= w (y the same)', False), (420, '0 <= z <= w', True)]:
        cx = ox + 160 if not zpanel else ox + 40
        s.text(ox, 52, title, 12, INK, bold=True)
        s.line(ox, base, ox + 320, base, col=SOFT)                    # the x (or z) axis, w = 0
        s.line(cx, base, cx, top - 16, col=SOFT)                       # the w axis
        if zpanel:
            pts = f'{cx},{base} {cx},{top} {cx + 2 * half},{top}'
        else:
            pts = f'{cx},{base} {cx - half},{top} {cx + half},{top}'
        s.parts.append(f'<polygon points="{pts}" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1.5" opacity="0.8"/>')
        s.text(cx + 6, top - 20, 'w', 11, '#718096')
        s.text(ox + 316, base - 6, 'z' if zpanel else 'x', 11, '#718096', 'end')
        if zpanel:
            s.text(cx - 6, top - 6, 'z = 0', 11, '#2B6CB0', 'end')
            s.text(cx + 2 * half, top - 6, 'z = w', 11, '#2B6CB0', 'middle')
        else:
            s.text(cx - half, top - 6, 'x = -w', 11, '#2B6CB0', 'middle')
            s.text(cx + half, top - 6, 'x = w', 11, '#2B6CB0', 'middle')
        s.text(cx + 8, base - 6, '0', 10, '#718096')
    s.text(20, 272, 'Blue: inside, drawn up to w = 1. Below the axis, w < 0: nothing there is inside.', 11, INK)
    return s.html()


def viewport():
    """The viewport transform: normalised device coordinates onto a rectangle of pixels."""
    s = Svg(760, 230, 'l24-viewport')
    s.text(20, 20, 'the viewport transform: x_f = (width / 2) x_d + (x + width / 2), and y the same', 13, INK, bold=True)
    # NDC square
    ox, oy, sz = 60, 60, 140
    s.parts.append(f'<rect x="{ox}" y="{oy}" width="{sz}" height="{sz}" fill="#EDF2F7" stroke="#718096"/>')
    s.text(ox, oy - 8, '(-1, -1)', 11, INK)
    s.text(ox + sz, oy + sz + 16, '(1, 1)', 11, INK, 'end')
    s.text(ox + sz / 2, oy + sz / 2 + 4, 'NDC', 12, INK, 'middle')
    s.arrow(ox + sz + 20, oy + sz / 2, ox + sz + 90, oy + sz / 2)
    # framebuffer rect
    fx, fy, fw, fh = 320, 60, 240, 140
    s.parts.append(f'<rect x="{fx}" y="{fy}" width="{fw}" height="{fh}" fill="#C6F6D5" stroke="#2F855A"/>')
    s.text(fx, fy - 8, '(x, y)', 11, INK)
    s.text(fx + fw, fy + fh + 16, '(x + width, y + height)', 11, INK, 'end')
    s.text(fx + fw / 2, fy + fh / 2 + 4, 'pixels', 12, INK, 'middle')
    tx = 590
    for i, t in enumerate(['y down: -1 is the top', 'row, as in an image.']):
        s.text(tx, 80 + i * 18, t, 12, INK)
    return s.html()


def clamp():
    """Depth across a ramp from -0.5 to 1.5: clipped, or clamped."""
    s = Svg(760, 330, 'l24-clamp')
    s.text(20, 20, 'depth along a ramp from -0.5 to 1.5: clipped where it leaves [0, 1], or clamped to it', 13, INK, bold=True)
    for ox, title, clamped in [(40, 'depth clamp off: cut at the near and far planes', False), (420, 'depth clamp on: flattened to 0 and 1', True)]:
        x0, y0, w, h = ox, 220, 300, 100                 # depth 0 at y0, 1 at y0 - h: -0.5 is y0 + h / 2, 1.5 is y0 - 1.5 h
        s.line(x0, y0, x0 + w, y0, col=SOFT)
        s.line(x0, y0 + h / 2, x0, y0 - 1.5 * h, col=SOFT)
        s.line(x0, y0 - h, x0 + w, y0 - h, col='#E2E8F0')
        s.text(x0 - 6, y0 + 4, '0', 10, '#718096', 'end')
        s.text(x0 - 6, y0 - h + 4, '1', 10, '#718096', 'end')
        q = w / 4
        if clamped:
            d = f'M{x0},{y0} L{x0 + q},{y0} L{x0 + 3 * q},{y0 - h} L{x0 + w},{y0 - h}'
        else:
            d = f'M{x0 + q},{y0} L{x0 + 3 * q},{y0 - h}'
        s.parts.append(f'<path d="{d}" fill="none" stroke="#2B6CB0" stroke-width="3"/>')
        # the ramp itself, outside [0, 1]: red and dashed, the same slope as the blue part
        s.parts.append(f'<path d="M{x0},{y0 + h / 2} L{x0 + q},{y0}" fill="none" stroke="#C53030" stroke-width="1.5" stroke-dasharray="4 3"/>')
        s.parts.append(f'<path d="M{x0 + 3 * q},{y0 - h} L{x0 + w},{y0 - 1.5 * h}" fill="none" stroke="#C53030" stroke-width="1.5" stroke-dasharray="4 3"/>')
        s.text(x0, 46, title, 12, INK, bold=True)
        s.text(x0 + w / 2, y0 + h / 2 + 22, 'left edge \u2192 right edge of the canvas', 10, '#718096', 'middle')
    s.text(20, 322, 'Red, dashed: the ramp outside [0, 1]. Clipped, those parts are gone; clamped, they are drawn, flat at the near or far depth.', 11, INK)
    return s.html()


def cut():
    """One edge cut by one plane, and Step 3's triangle cut by the near plane, with their numbers."""
    s = Svg(760, 330, 'l24-cut')
    s.text(20, 20, 'a plane cuts an edge where its distance d is 0', 13, INK, bold=True)
    # left: the edge from a = (0, 0) to b = (3, 0) and the plane x = w = 1
    x0, y0, u = 40, 150, 100                       # x = 0 at x0, one unit is u pixels
    s.text(x0, 50, 'the edge from a to b, and the plane x = w', 12, INK, bold=True)
    s.line(x0 + u, 70, x0 + u, 230, col='#2B6CB0')
    s.text(x0 + u, 246, 'x = w = 1', 11, '#2B6CB0', 'middle')
    s.parts.append(f'<line x1="{x0}" y1="{y0}" x2="{x0 + u}" y2="{y0}" stroke="#2F855A" stroke-width="3"/>')
    s.parts.append(f'<line x1="{x0 + u}" y1="{y0}" x2="{x0 + 3 * u}" y2="{y0}" stroke="#C53030" stroke-width="1.5" stroke-dasharray="4 3"/>')
    for px, name, d in [(x0, 'a (0, 0, 0.5, 1)', 'd(a) = 1'), (x0 + u, 'new (1, 0, 0.5, 1)', 'd = 0, t = 1/3'),
                        (x0 + 3 * u, 'b (3, 0, 0.5, 1)', 'd(b) = -2')]:
        s.parts.append(f'<circle cx="{px}" cy="{y0}" r="4" fill="{INK}"/>')
        anchor = 'start' if px == x0 else 'end' if px == x0 + 3 * u else 'middle'
        below = px == x0 + u                        # the new vertex's labels go under the line, clear of a's
        s.text(px, y0 + (22 if below else -14), name, 11, INK, anchor)
        s.text(px, y0 + (38 if below else 22), d, 11, '#718096', anchor)
    # right: the triangle across the near plane, in normalised device coordinates (y down)
    ox, oy, half = 560, 170, 120                    # NDC (0, 0) at (ox, oy); 1 unit is half pixels
    P = lambda x, y: (ox + x * half, oy + y * half)
    s.text(ox - half, 50, "Step 3's triangle and the near plane z = 0", 12, INK, bold=True)
    s.parts.append(f'<rect x="{ox - half}" y="{oy - half}" width="{2 * half}" height="{2 * half}" fill="none" stroke="#A0AEC0"/>')
    kept = [P(-0.8, -0.8), P(0.8, -0.8), P(0.436, -0.073), P(-0.436, -0.073)]
    gone = [P(0.436, -0.073), P(0.0, 0.8), P(-0.436, -0.073)]
    s.parts.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in kept) + '" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1.5"/>')
    s.parts.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in gone) + '" fill="none" stroke="#C53030" stroke-width="1.5" stroke-dasharray="4 3"/>')
    for (x, y), t, anchor, dy in [(P(-0.8, -0.8), 'z 0.5', 'end', -6), (P(0.8, -0.8), 'z 0.5', 'start', -6),
                                  (P(0.436, -0.073), 'z 0', 'start', 4), (P(-0.436, -0.073), 'z 0', 'end', 4),
                                  (P(0.0, 0.8), 'z -0.6', 'start', 4)]:
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.5" fill="{INK}"/>')
        s.text(x + (6 if anchor == 'start' else -6), y + dy, t, 11, INK, anchor)
    s.text(20, 318, 'Blue: kept. Red, dashed: cut away. Each new vertex is where d is 0 on its edge.', 11, INK)
    return s.html()
