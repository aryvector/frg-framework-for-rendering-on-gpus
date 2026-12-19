"""Lesson 150's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 150, 'l150-route')
    rows = [[(150, ['Steps 1 to 4', 'points and J'], 'purple'), (150, ['Steps 5 and 6', 'two apps, measured'], 'purple'),
             (110, ['Step 7', 'two apps'], 'grey'), (150, ['Steps 8 to 14', 'App A: the room'], 'blue'),
             (150, ['Steps 15 to 20', 'App B: the check'], 'blue')],
            [(110, ['Step 21', 'run it'], 'grey')]]
    y = 14
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w - 10, 50, text, col, 11, bold_first=True)
            x += w
        y += 70
    s.text(130, 110, 'App A: a room lit by one lamp; the ceiling\'s light has bounced once, found by ReSTIR and reused with J.', 11, SOFT)
    s.text(130, 128, 'App B: the same light checked against a reference, and the reservoirs checked by Lesson 149\'s rules.', 11, SOFT)
    return s.html()


def frame():
    """Step 13: one frame's two passes in either app, and the reservoir buffer's three parts."""
    s = Svg(760, 330, 'l150-frame')
    s.box(10, 20, 230, 86, ['pass 0', 'one bounce: a fresh reservoir', '+ last frame\'s, same pixel'], 'blue', 12, bold_first=True)
    s.arrow(240, 63, 524, 63)
    s.text(382, 55, 'a barrier after each dispatch', 11, SOFT, 'middle')
    s.box(526, 20, 224, 86, ['pass 1', 'own + 3 neighbours, each with J', 'one visibility ray; count cut to 20'], 'green', 12, bold_first=True)
    s.box(10, 170, 230, 56, ['part 1 + (f + 1) % 2', 'last frame\'s results'], 'amber', 12, bold_first=True)
    s.box(268, 170, 230, 56, ['part 0', 'this frame\'s pass 0, every pixel'], 'amber', 12, bold_first=True)
    s.box(526, 170, 224, 56, ['part 1 + f % 2', 'this frame\'s results'], 'amber', 12, bold_first=True)
    s.arrow(125, 168, 125, 108)
    s.text(133, 142, 'read, own pixel', 11, SOFT)
    s.arrow(220, 106, 320, 168)
    s.text(282, 128, 'written', 11, SOFT)
    s.arrow(450, 168, 560, 108)
    s.text(500, 156, 'read, with neighbours', 11, SOFT)
    s.arrow(638, 106, 638, 168)
    s.text(646, 142, 'written, own pixel', 11, SOFT)
    s.text(10, 260, 'One storage buffer of 3 x 65,536 reservoirs, one a pixel of the 256 by 256 view in each part. Frame f + 1 reads,', 12, INK)
    s.text(10, 280, 'as last frame\'s, the part frame f wrote: the two result parts take turns. Beside them, pass 0 stores each', 12, INK)
    s.text(10, 300, 'pixel\'s point and normal, its surface: pass 1 reads its neighbours\' to judge them, and for J.', 12, INK)
    return s.html()


def bounce():
    """Step 1: one bounce from the floor to the panel, and what the reservoir keeps of it."""
    s = Svg(760, 330, 'l150-bounce')
    # Side view, x across: the floor at y = 0, the panel at y = 0.3 from x = -1.5 to 1.5; 1 unit = 200 px.
    X = lambda x: 380 + x * 200
    Y = lambda y: 170 - y * 400
    s.line(20, Y(0), 740, Y(0), col=INK)
    s.text(24, Y(0) + 18, 'the floor, albedo 0.5', 11, INK)
    s.rect(X(-1.5) + 1, Y(0.3) - 6, X(0) - X(-1.5) - 2, 10, 'blue', 2)
    s.rect(X(0) + 1, Y(0.3) - 6, X(1.5) - X(0) - 2, 10, 'amber', 2)
    s.text(X(-0.75), Y(0.3) - 14, 'the panel, x < 0: L 0.16', 11, BLUE, 'middle')
    s.text(X(0.75), Y(0.3) - 14, 'x >= 0: L 0.48', 11, AMBER, 'middle')
    p, q = (-0.2, 0.0), (0.35, 0.3)
    s.line(X(p[0]), Y(0.25), X(p[0]), Y(0) - 4, dashed=True, col=SOFT)
    s.text(X(p[0]) - 6, Y(0.25) + 30, 'the camera ray, straight down', 11, SOFT, 'end')
    s.arrow(X(p[0]), Y(0) - 2, X(q[0]), Y(0.3) + 6)
    s.rect(X(p[0]) - 4, Y(0) - 4, 8, 8, 'grey', 4)
    s.text(X(p[0]), Y(0) + 18, 'p', 12, INK, 'middle', bold=True)
    s.text(X(q[0]) + 10, Y(0.3) + 22, 's, where the bounce hit', 11, INK)
    s.box(10, 200, 236, 64, ['the candidate', 'one cosine-weighted bounce', 'pdf: cos(theta_p) / pi'], 'grey', 11, bold_first=True)
    s.box(262, 200, 236, 64, ['the target, p_hat', '(albedo / pi) x L(s) x cos(theta_p)', 'no visibility ray'], 'blue', 11, bold_first=True)
    s.box(514, 200, 236, 64, ['its weight, p_hat / pdf', 'albedo x L(s): 0.08 or 0.24', 'and 0 for a miss'], 'green', 11, bold_first=True)
    s.text(10, 294, 'The reservoir keeps the point s and the radiance leaving it, in a vec4, then the sum, the count and W: 32', 12, INK)
    s.text(10, 314, 'bytes. When it keeps a point, the pixel traces one visibility ray to it, from p.', 12, INK)
    return s.html()


def jacobian():
    """Steps 2 and 14: a neighbour's point, seen from here: the Jacobian."""
    s = Svg(760, 330, 'l150-jacobian')
    X = lambda x: 380 + x * 260
    Y = lambda y: 190 - y * 500
    s.line(20, Y(0), 740, Y(0), col=INK)
    s.rect(X(-1.4), Y(0.3) - 5, X(1.4) - X(-1.4), 10, 'grey', 2)
    s.text(X(-1.35), Y(0.3) - 12, 'the panel', 11, INK)
    sp, p, q = 0.1, -0.15, 0.85
    s.line(X(p), Y(0), X(sp), Y(0.3), col=BLUE)
    s.line(X(q), Y(0), X(sp), Y(0.3), col=AMBER)
    s.line(X(sp), Y(0.3), X(sp), Y(0) + 0, dashed=True, col=SOFT)
    for x, name, col in ((p, 'here', BLUE), (q, 'there, the neighbour', AMBER)):
        s.rect(X(x) - 4, Y(0) - 4, 8, 8, 'blue' if col == BLUE else 'amber', 4)
        s.text(X(x), Y(0) + 18, name, 12, col, 'middle', bold=True)
    s.rect(X(sp) - 4, Y(0.3) - 4, 8, 8, 'green', 4)
    s.text(X(sp) + 8, Y(0.3) - 12, 's: the neighbour\'s point', 11, GREEN)
    s.text(X((p + sp) / 2) - 10, Y(0.15), 'd_here, short', 11, BLUE, 'end')
    s.text(X((q + sp) / 2) + 12, Y(0.15), 'd_there, long', 11, AMBER)
    s.text(X(sp) + 6, Y(0.05), 'the panel\'s normal', 10, SOFT)
    s.box(10, 226, 420, 56, ['J = (cos phi_here / cos phi_there) x (d_there^2 / d_here^2)', 'phi: at s, between the normal and the line'], 'amber', 11, bold_first=True)
    s.box(440, 226, 310, 56, ['under a panel parallel to the floor', 'cos phi = 0.3 / d, so J = (d_there / d_here)^3'], 'green', 11, bold_first=True)
    dp, dq = ((sp - p) ** 2 + 0.09) ** 0.5, ((q - sp) ** 2 + 0.09) ** 0.5
    s.text(10, 310, f'The neighbour found s with its own bounce. From here, nearer, s covers a larger solid angle: J = {(dq / dp) ** 3:.1f} as drawn.', 12, INK)
    return s.html()


def room():
    """Step 5: App A, what each panel adds, and the older lesson it uses."""
    s = Svg(760, 250, 'l150-room')
    s.box(10, 20, 230, 100, ['left: the lamp alone', '8 points on the lamp offered', 'to a reservoir, one kept,', 'one shadow ray (Lesson 146)'], 'amber', 11, bold_first=True)
    s.box(265, 20, 230, 100, ['middle: + one bounce', 'a cosine-weighted bounce; the', 'light leaving where it lands,', 'two samples, MIS (Lesson 141)'], 'blue', 11, bold_first=True)
    s.box(520, 20, 230, 100, ['right: + ReSTIR\'s reuse', 'the bounce\'s reservoir combined', 'with last frame\'s and with 3', 'neighbours\', each times J'], 'green', 11, bold_first=True)
    s.arrow(242, 70, 263, 70)
    s.arrow(497, 70, 518, 70)
    s.text(10, 160, 'The lamp faces down: the ceiling gets none of its light, so the ceiling shows the bounce alone. In the middle', 12, INK)
    s.text(10, 180, 'panel each pixel has one bounce a frame, and the ceiling is grain; on the right the same one bounce a frame,', 12, INK)
    s.text(10, 200, 'reused, and the ceiling is smooth. The lamp\'s own light, with the box\'s shadow, is in all three panels.', 12, INK)
    return s.html()


def check():
    """Steps 5, 19 and 20: App B, the two ways and the comparison, and the reservoirs checked on the CPU."""
    s = Svg(760, 300, 'l150-check')
    s.box(10, 20, 230, 84, ['left: ReSTIR', 'one bounce a frame, reused', 'with J; this frame\'s estimate'], 'green', 11, bold_first=True)
    s.box(265, 20, 230, 84, ['middle: the reference', '8 plain bounces a pixel a', 'frame, averaged over them all'], 'blue', 11, bold_first=True)
    s.box(520, 20, 230, 84, ['right: the difference', 'each 8 x 8 block: ReSTIR\'s', 'mean less the reference\'s'], 'grey', 11, bold_first=True)
    s.arrow(125, 106, 560, 136)
    s.arrow(380, 106, 600, 136)
    s.box(520, 138, 230, 50, ['grey 0.5 where they agree', 'lighter or darker where not'], 'grey', 11)
    s.box(10, 138, 400, 76, ['at the start of each frame, on the CPU', 'last frame\'s 65,536 reservoir headers read back,', 'ValidateReservoirs (Lesson 149): five rules, five counts'], 'purple', 11, bold_first=True)
    s.arrow(412, 176, 518, 210)
    s.box(520, 200, 230, 40, ['five tiles: green, red, or grey'], 'purple', 11)
    s.text(10, 260, 'The glass ball bends the camera\'s rays (Lesson 143), so the pixels inside it see the room upside down. Both', 12, INK)
    s.text(10, 280, 'ways find the same point a pixel, and the same light leaving a bounce\'s point: only the reuse differs.', 12, INK)
    return s.html()
