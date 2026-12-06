"""Lesson 125's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l125-route')
    boxes = [(96, ['Steps 1 to 4', 'measured'], 'purple'), (96, ['Steps 5 and 6', 'two apps'], 'purple'),
             (62, ['Step 7', 'the files'], 'grey'), (150, ['Steps 8 to 12', 'A: the courtyard'], 'blue'),
             (150, ['Steps 13 to 18', 'B: the polished floor'], 'green'), (70, ['Step 19', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def twins():
    """Steps 5 and 12: the painted line against the paving, and the shadow ray against the surface it starts on."""
    s = Svg(760, 250, 'l125-twins')
    s.text(20, 18, 'one trouble, twice: a surface that meets itself, decided by rounding', 12, INK, bold=True)
    # Left: the paint and the paving, the same plane; depth along a pixel row, two roundings.
    s.box(20, 34, 340, 40, ['the paint on the paving (Lesson 25)', 'two triangles in one plane, two roundings of its depth'], 'amber', 11, bold_first=True)
    s.line(40, 150, 340, 150, col='#4A5568')
    s.text(345, 154, 'paving', 10, SOFT)
    for k in range(10):
        x = 50 + 29 * k
        dy = (-2, 2, 1, -1, 2, -2, -1, 1, -2, 2)[k]
        s.parts.append(f'<circle cx="{x}" cy="{150 + dy}" r="3" fill="{"#C05621" if dy < 0 else "#A0AEC0"}"/>')
    s.text(40, 176, 'orange: the paint nearer the eye, it wins; grey: the paving wins', 10, SOFT)
    s.box(20, 190, 340, 50, ['the fix: a depth bias towards the eye', 'constant -1 and slope -1: every paint fragment wins'], 'green', 11, bold_first=True)
    # Right: the shadow ray from the wall, starting on the wall.
    s.box(400, 34, 340, 40, ['the shadow ray on its own surface (this lesson)', 'it starts on the wall, where rounding put it'], 'amber', 11, bold_first=True)
    s.line(470, 92, 470, 176, col='#4A5568')
    s.text(475, 104, 'wall', 10, SOFT)
    for y, behind in ((110, True), (130, False), (150, True), (170, False)):
        x0 = 467 if behind else 473
        s.parts.append(f'<circle cx="{x0}" cy="{y}" r="3" fill="{"#C05621" if behind else "#2B6CB0"}"/>')
        s.arrow(x0 + 4, y - 2, 560, y - 22, dashed=not behind)
    s.text(570, 98, 'towards the lamp', 10, SOFT)
    s.text(410, 186, 'orange: started a hair behind, it meets the wall: acne', 10, SOFT)
    s.box(400, 190, 340, 50, ['the fix: tmin 0.001', 'a hit closer than that is not a hit: the ray leaves'], 'green', 11, bold_first=True)
    return s.html()


def mirror():
    """Steps 5 and 16: the eye, the floor's point, the mapped normal, the reflected ray, and Schlick's angle."""
    s = Svg(760, 260, 'l125-mirror')
    s.text(20, 18, "the floor's point asks what it mirrors: the eye's ray turned about the normal, then how much by Fresnel", 12, INK, bold=True)
    s.line(30, 210, 470, 210, col='#4A5568')
    s.text(30, 228, 'the floor; a bevel leans its normal', 10, SOFT)
    px, py = 250, 210
    s.parts.append(f'<circle cx="{px}" cy="{py}" r="5" fill="#2B6CB0"/>')
    s.parts.append('<circle cx="60" cy="70" r="7" fill="#2D3748"/>')
    s.text(52, 56, 'eye', 10, INK)
    s.arrow(px, py, 70, 76)
    s.text(120, 130, 'V, to the eye', 10, INK)
    s.arrow(px, py, px, 110)
    s.text(px + 6, 120, 'n', 11, INK, bold=True)
    s.arrow(px, py, 430, 76)
    s.text(350, 130, 'reflect(-V, n)', 10, INK)
    s.parts.append('<circle cx="445" cy="66" r="18" fill="#C53030" opacity="0.85"/>')
    s.text(470, 60, 'the first ball it meets,', 10, INK)
    s.text(470, 74, 'lit; or else the sky', 10, INK)
    s.box(500, 120, 240, 52, ['F = F0 + (1 - F0)(1 - n . V)^5', 'Schlick (Lesson 38): 0.04 square on'], 'blue', 11, bold_first=True)
    s.box(500, 184, 240, 52, ['colour = Lit x (1 - F)', '+ what the ray found x F'], 'green', 11, bold_first=True)
    return s.html()


def loop():
    """Steps 1 and 11: what rayQueryProceedEXT does with each triangle the ray meets, and what the shader decides."""
    s = Svg(760, 260, 'l125-loop')
    s.text(20, 18, 'a ray query: the traversal decides what it can; for the rest, Proceed returns true and the shader decides', 12, INK, bold=True)
    s.box(20, 44, 200, 50, ['rayQueryInitializeEXT', 'scene, flags, origin, direction'], 'grey', 11, bold_first=True)
    s.arrow(222, 69, 262, 69)
    s.box(264, 44, 200, 50, ['rayQueryProceedEXT', 'traversal runs until it must ask'], 'amber', 11, bold_first=True)
    s.box(520, 30, 220, 46, ['an opaque triangle', 'committed by the traversal itself'], 'blue', 11, bold_first=True)
    s.box(520, 96, 220, 60, ['a triangle that is not opaque', 'a candidate: Proceed returns true;', 'the shader confirms it, or not'], 'green', 11, bold_first=True)
    s.path('M 466 60 C 490 60, 495 53, 518 53')
    s.path('M 466 78 C 490 78, 495 126, 518 126')
    s.path('M 630 158 C 630 190, 364 190, 364 98', arrow=True)
    s.text(470, 205, 'back to Proceed: the next candidate', 10, SOFT)
    s.box(264, 214, 200, 40, ['Proceed returns false: done'], 'grey', 11)
    s.text(476, 230, 'then the committed hit, if any:', 10, INK)
    s.text(476, 246, 'rayQueryGetIntersectionTypeEXT(q, true)', 10, INK)
    s.arrow(364, 96, 364, 212)
    return s.html()


def side():
    """Step 1: a schematic side view, the two panes, and shadow rays from the backdrop towards the light."""
    s = Svg(760, 330, 'l125-side')
    s.text(20, 18, 'from the side, not to scale: each backdrop point asks whether anything lies between it and the light', 12, INK, bold=True)
    # z runs left to right: the backdrop at z -0.6, the arrow's plane at z 0, the near pane at z 1, the light at z 2,
    # the far pane at z 2.5. y up. Each bar is drawn where the ray it stops crosses its plane.
    def P(z, y):
        return 170 + (z + 0.6) * 150, 292 - (y + 0.9) * 95
    L = (2.0, 1.6)
    def on(yb, z):                                   # the ray from the backdrop at height yb, at depth z
        return yb + (z + 0.6) / (L[0] + 0.6) * (L[1] - yb)
    bx, _ = P(-0.6, 0)
    s.line(bx, 40, bx, 300, col='#4A5568')
    s.text(bx, 318, 'backdrop, z -0.6', 10, INK, 'middle')
    for z, label in ((0, 'arrow, z 0'), (1.0, 'near pane, z 1')):
        x, _ = P(z, 0)
        s.parts.append(f'<line x1="{x:.1f}" y1="44" x2="{x:.1f}" y2="300" stroke="#E2E8F0" stroke-width="1"/>')
        s.text(x, 318, label, 10, INK, 'middle')
    def bar(z, y, col, half=0.05):
        x, ya = P(z, y + half)
        _, yb = P(z, y - half)
        if col:
            s.parts.append(f'<line x1="{x:.1f}" y1="{ya:.1f}" x2="{x:.1f}" y2="{yb:.1f}" stroke="{col}" stroke-width="5"/>')
        else:
            s.parts.append(f'<line x1="{x:.1f}" y1="{ya:.1f}" x2="{x:.1f}" y2="{yb:.1f}" stroke="#4A5568" stroke-width="1.5" stroke-dasharray="2 2"/>')
    lx, ly = P(*L)
    rays = ((0.9, '#2B6CB0', 'lit: nothing in the way'), (-0.10, '#C53030', 'shadow: the head'),
            (-0.35, '#718096', 'lit: through a gap'), (-0.60, '#2F855A', 'shadow: a gap, then the pane'),
            (-0.85, '#D69E2E', 'shadow: a solid stripe'))
    for (y, col, what) in rays:
        _, yy = P(-0.6, y)
        s.parts.append(f'<line x1="{bx:.1f}" y1="{yy:.1f}" x2="{lx:.1f}" y2="{ly:.1f}" stroke="{col}" stroke-width="1.2" stroke-dasharray="4 3"/>')
        s.text(bx - 8, yy + 4, what, 10, INK, 'end')
    bar(0, on(-0.10, 0), '#C53030')
    bar(0, on(-0.35, 0), None)
    bar(0, on(-0.60, 0), None)
    bar(0, on(-0.85, 0), '#D69E2E')
    bar(1.0, on(-0.60, 1.0), '#D69E2E')
    # The lit ray carried on past the light, dotted, to the far pane: no ray goes there, its tmax ends it at the light.
    _, y9 = P(-0.6, 0.9)
    gx, gy = lx + (lx - bx) * 0.2, ly + (ly - y9) * 0.2
    s.parts.append(f'<line x1="{lx:.1f}" y1="{ly:.1f}" x2="{gx:.1f}" y2="{gy:.1f}" stroke="#A0AEC0" stroke-width="1" stroke-dasharray="1 3"/>')
    s.parts.append(f'<line x1="{gx:.1f}" y1="{gy - 12:.1f}" x2="{gx:.1f}" y2="{gy + 12:.1f}" stroke="#2B6CB0" stroke-width="5"/>')
    s.text(gx, gy + 28, 'far pane, z 2.5', 10, INK, 'middle')
    s.parts.append(f'<circle cx="{lx:.1f}" cy="{ly:.1f}" r="8" fill="#ECC94B" stroke="#B7791F"/>')
    s.text(lx - 2, ly + 24, 'the light, z 2', 10, INK, 'middle')
    s.text(470, 224, 'the bars:', 10, INK, bold=True)
    s.text(470, 240, 'red: the head, opaque', 10, INK)
    s.text(470, 256, 'yellow: a solid stripe, of the shaft or the pane', 10, INK)
    s.text(470, 272, 'dotted: a cut stripe, a gap', 10, INK)
    s.text(470, 288, 'blue: the far pane, beyond the light', 10, INK)
    return s.html()


def origin():
    """Step 3: the ray's origin moved to z 0, in the arrow's plane, its direction and tmax unchanged: a ray parallel to
    the true one, which could meet the arrow's plane only at its start, t = 0, under tmin. To scale along z."""
    s = Svg(760, 240, 'l125-origin')
    s.text(20, 18, 'the origin without its depth: (worldPos.xy, 0) starts every ray in the arrow\'s plane', 12, INK, bold=True)
    def X(z):
        return 100 + 180 * (z + 0.6)
    y0, ly = 150, 58
    s.line(X(-0.6), 44, X(-0.6), 200, col='#4A5568')
    s.text(X(-0.6), 222, 'backdrop, z -0.6', 10, INK, 'middle')
    s.parts.append(f'<line x1="{X(0)}" y1="44" x2="{X(0)}" y2="200" stroke="#A0AEC0" stroke-width="1" stroke-dasharray="4 3"/>')
    s.parts.append(f'<line x1="{X(0)}" y1="100" x2="{X(0)}" y2="140" stroke="#C53030" stroke-width="6"/>')
    s.text(X(0) - 10, 96, 'the arrow', 10, INK, 'end')
    s.text(X(0), 36, 'the arrow\'s plane, z 0', 10, INK, 'middle')
    s.parts.append(f'<circle cx="{X(2.0)}" cy="{ly}" r="8" fill="#ECC94B" stroke="#B7791F"/>')
    s.text(X(2.0), ly - 16, 'the light, z 2', 10, INK, 'middle')
    # The true ray, and the same ray moved 0.6 along z: the same direction, the same length.
    s.parts.append(f'<line x1="{X(-0.6)}" y1="{y0}" x2="{X(2.0)}" y2="{ly}" stroke="#2F855A" stroke-width="1.2" stroke-dasharray="4 3"/>')
    s.parts.append(f'<circle cx="{X(-0.6)}" cy="{y0}" r="5" fill="#2F855A"/>')
    s.text(X(-0.6) - 9, y0 + 4, 'worldPos', 10, INK, 'end')
    s.parts.append(f'<line x1="{X(0)}" y1="{y0}" x2="{X(2.6)}" y2="{ly}" stroke="#C53030" stroke-width="1.2"/>')
    s.parts.append(f'<circle cx="{X(0)}" cy="{y0}" r="5" fill="#C53030"/>')
    s.parts.append(f'<line x1="{X(2.6)}" y1="{ly - 7}" x2="{X(2.6)}" y2="{ly + 7}" stroke="#C53030" stroke-width="2"/>')
    s.text(X(2.6), ly + 24, 'it ends at z 2.6', 10, INK, 'middle')
    s.text(X(0) + 8, y0 + 18, '(worldPos.xy, 0)', 10, INK)
    s.text(330, 164, 'green: the true ray, from worldPos to the light. It crosses the arrow.', 10, INK)
    s.text(330, 180, 'red: from (worldPos.xy, 0), with the same direction and the same tmax:', 10, INK)
    s.text(330, 196, 'parallel to the true ray, beside the light, ending at z 2.6.', 10, INK)
    s.text(330, 212, 'It meets the arrow\'s plane only at its start, t = 0: under tmin 0.001.', 10, INK)
    s.text(330, 228, 'Measured: every shadow gone; the layer reported nothing.', 10, INK)
    return s.html()
