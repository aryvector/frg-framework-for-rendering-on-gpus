"""Lesson 44's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, GREEN, BLUE = '#2D3748', '#718096', '#C53030', '#2F855A', '#2B6CB0'


def route():
    s = Svg(760, 92, 'l44-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 7', 'over and its order, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 227, 47)
    s.box(228, 22, 130, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(359, 47, 375, 47)
    s.box(376, 22, 210, 50, ['Steps 9 to 11', 'maths, numbers, your shader'], 'blue', 11, bold_first=True)
    s.arrow(587, 47, 603, 47)
    s.box(604, 22, 146, 50, ['Step 12', '6 of 6 checks'], 'green', 11, bold_first=True)
    return s.html()


def depth():
    """Step 1: the depth test keeps one fragment; blending mixes two."""
    s = Svg(760, 236, 'l44-depth')
    s.text(20, 22, 'two fragments for one pixel, a near one and a far one, in either order', 13, INK, bold=True)
    s.text(20, 50, 'opaque, with the depth test', 12, INK, bold=True)
    s.box(20, 62, 160, 44, ['far, then near', 'near replaces far'], 'grey', 11, bold_first=True)
    s.box(200, 62, 160, 44, ['near, then far', 'far is discarded'], 'grey', 11, bold_first=True)
    s.box(110, 136, 160, 44, ['the pixel', 'the near colour'], 'green', 11, bold_first=True)
    s.arrow(100, 107, 160, 134)
    s.arrow(280, 107, 220, 134)
    s.text(400, 50, 'blended, depth writes off: both kept', 12, INK, bold=True)
    s.box(400, 62, 160, 44, ['far, then near', 'near over far'], 'grey', 11, bold_first=True)
    s.box(580, 62, 160, 44, ['near, then far', 'far over near'], 'grey', 11, bold_first=True)
    s.box(400, 136, 160, 44, ['one colour', ''], 'blue', 11, bold_first=True)
    s.box(580, 136, 160, 44, ['another colour', ''], 'red', 11, bold_first=True)
    s.arrow(480, 107, 480, 134)
    s.arrow(660, 107, 660, 134)
    s.text(20, 212, 'The depth test keeps one fragment, the nearest, whatever came first. Blending keeps both, mixed: what comes', 12, INK)
    s.text(20, 228, 'out depends on which was already in the pixel.', 12, INK)
    return s.html()


def over():
    """Step 2: one colour, two ways of storing it, and over in each, in words (the formulas follow in the text)."""
    s = Svg(760, 288, 'l44-over')
    s.text(20, 22, 'red at half coverage, two ways of writing it down', 13, INK, bold=True)
    s.text(20, 50, 'straight alpha: the colour and the coverage apart', 12, INK, bold=True)
    s.box(20, 62, 340, 40, ['rgb (1, 0, 0), alpha 0.5'], 'red', 12)
    s.box(20, 112, 340, 80, ['colour: the colour times its coverage, plus', 'what is behind times the part left uncovered',
                             'alpha: the coverage, plus what is behind\'s', 'alpha times the part left uncovered'], 'grey', 11)
    s.text(400, 50, 'premultiplied: the colour already times the coverage', 12, INK, bold=True)
    s.box(400, 62, 340, 40, ['rgb (0.5, 0, 0), alpha 0.5'], 'red', 12)
    s.box(400, 112, 340, 80, ['the colour as it is, plus what is behind', 'times the part left uncovered',
                              'the same rule for all four channels'], 'grey', 11)
    s.text(20, 222, 'The colour being drawn covers its alpha of the pixel, so one minus its alpha of what is behind still shows.', 12, INK)
    s.text(20, 240, 'Over an opaque background, alpha 1, the two give the same colour. The straight form is right only there: for a', 12, INK)
    s.text(20, 258, 'see-through background it also needs the background\'s alpha multiplied in, and a division by the new alpha.', 12, INK)
    return s.html()


def order():
    """Step 3: the same three layers, two orders."""
    s = Svg(760, 214, 'l44-order')
    s.text(20, 22, 'three colours at half coverage over black, where all three overlap', 13, INK, bold=True)
    for x0, title, parts, result in ((20, 'drawn far to near: red, green, blue', [('red', '1/8'), ('green', '1/4'), ('blue', '1/2')], '32 64 128'),
                                     (400, 'drawn near to far: blue, green, red', [('blue', '1/8'), ('green', '1/4'), ('red', '1/2')], '128 64 32')):
        s.text(x0, 52, title, 12, INK, bold=True)
        for k, (name, share) in enumerate(parts):
            s.box(x0 + k * 115, 66, 105, 44, [name, f'keeps {share}'], {'red': 'red', 'green': 'green', 'blue': 'blue'}[name], 11, bold_first=True)
            if k: s.arrow(x0 + k * 115 - 9, 88, x0 + k * 115 - 1, 88)
        s.text(x0, 136, f'the pixel: {result}', 12, INK)
    s.text(20, 174, 'Each colour covers half of what is behind it, so the last one drawn keeps half, the one before a quarter, the', 12, INK)
    s.text(20, 192, 'first an eighth. Over does not commute: the order the draws arrive in is part of the answer.', 12, INK)
    return s.html()


def layer():
    """Step 4: grouping through a layer."""
    s = Svg(760, 236, 'l44-layer')
    s.text(20, 22, 'green and blue drawn into a transparent layer first, then the layer put over the scene', 13, INK, bold=True)
    s.box(20, 50, 200, 56, ['the layer, cleared', 'colour 0, alpha 0: transparent'], 'grey', 11, bold_first=True)
    s.box(250, 50, 220, 56, ['green, then blue, drawn into it', 'colour 0 64 128, alpha 0.75'], 'blue', 11, bold_first=True)
    s.box(500, 50, 240, 56, ['put over red over black', 'premultiplied over: 32 64 128'], 'green', 11, bold_first=True)
    s.arrow(221, 78, 248, 78)
    s.arrow(471, 78, 498, 78)
    s.box(500, 126, 240, 56, ['straight formula over: 32 48 96', 'the layer times 0.75 a second time'], 'red', 11, bold_first=True)
    s.path('M485,78 L485,154 L498,154')
    s.text(20, 208, 'The layer\'s colour is already times its coverage: 0 64 128 with alpha 0.75, not 0 85 170. Premultiplied over', 12, INK)
    s.text(20, 226, 'adds it as it is; the straight formula multiplies it by the alpha again, and every colour from the layer comes out darker.', 12, INK)
    return s.html()


def blend():
    """Step 5: the two blend states of Lesson 21, read as the formulas of Step 2, in words."""
    s = Svg(760, 262, 'l44-blend')
    s.text(20, 22, 'Lesson 21\'s two blend modes for see-through colour, and what each computes', 13, INK, bold=True)
    s.box(20, 40, 290, 86, ['AlphaBlend', 'colour: the source times its alpha, plus', 'what is there times one minus that alpha',
                            'alpha: the source as it is, plus the same'], 'blue', 11, bold_first=True)
    s.box(330, 40, 410, 86, ['the shader gives straight colour', 'the blend unit multiplies it by its alpha, then puts it over:', 'premultiplied over, with the multiplying done for you'], 'grey', 11, bold_first=True)
    s.box(20, 140, 290, 86, ['PremultipliedAlpha', 'colour and alpha: the source as it is,', 'plus what is there times one minus', 'the source alpha'], 'green', 11, bold_first=True)
    s.box(330, 140, 410, 86, ['the shader gives premultiplied colour', 'the blend unit puts it over as it is:', 'for a layer, whose colour is already multiplied'], 'grey', 11, bold_first=True)
    s.arrow(311, 83, 328, 83)
    s.arrow(311, 183, 328, 183)
    s.text(20, 250, 'Both leave premultiplied colour in the target. Only what the source is differs: straight, or already multiplied.', 12, INK)
    return s.html()


def sorting():
    """Step 6: three ways a back-to-front sort of whole objects goes wrong."""
    s = Svg(760, 284, 'l44-sorting')
    s.text(20, 22, 'seen from above, the eye at the bottom: where sorting whole objects by distance goes wrong', 13, INK, bold=True)
    panels = [(20, 'two that cross'), (270, 'sorted by the centre'), (520, 'one that overlaps itself')]
    for x0, title in panels:
        s.rect(x0, 40, 220, 160, 'grey')
        s.text(x0 + 110, 58, title, 12, INK, 'middle', bold=True)
        s.text(x0 + 110, 194, 'eye', 11, SOFT, 'middle')
        s.arrow(x0 + 110, 180, x0 + 110, 150)
    # crossing: two lines in an X
    s.parts.append(f'<line x1="50" y1="80" x2="210" y2="140" stroke="{RED}" stroke-width="4"/>')
    s.parts.append(f'<line x1="50" y1="140" x2="210" y2="80" stroke="{BLUE}" stroke-width="4"/>')
    # by centre: a long slanted bar whose centre is far, and a small square nearer than that centre along the view (up the figure),
    # but behind the bar's near end
    s.parts.append(f'<line x1="366" y1="142" x2="460" y2="58" stroke="{RED}" stroke-width="4"/>')
    s.parts.append(f'<circle cx="413" cy="100" r="4" fill="{RED}"/>')
    s.parts.append(f'<rect x="368" y="104" width="24" height="10" fill="{BLUE}"/>')
    s.parts.append(f'<circle cx="380" cy="109" r="4" fill="{BLUE}"/>')
    # overlaps itself: a closed glass seen from above, its front wall in front of its back wall
    s.parts.append(f'<rect x="570" y="90" width="120" height="50" fill="none" stroke="{GREEN}" stroke-width="4"/>')
    s.text(20, 222, 'Left: each is in front of the other on one side, so neither order is right everywhere. Middle: red\'s centre is', 12, INK)
    s.text(20, 240, 'further from the eye than blue\'s, by distance and by depth, so red is drawn first, but its near end is in front of', 12, INK)
    s.text(20, 258, 'blue. Right: one object, a glass: its front wall is in front of its back wall, but a sort of objects draws the', 12, INK)
    s.text(20, 276, 'whole glass at once, so its walls come in the order its mesh lists them.', 12, INK)
    return s.html()


def panel():
    """Step 9: the panels' coordinates, the three discs, and the pixels the checks read."""
    s = Svg(760, 348, 'l44-panel')
    s.text(20, 22, 'the two panels, each 256 by 256: p from -1 to 1 across and down, 0 in the middle, y pointing down', 13, INK, bold=True)
    discs = ((-0.3, 0.2, RED, 'far (-0.3, 0.2)'), (0.3, 0.2, GREEN, 'mid (0.3, 0.2)'), (0.0, -0.3, BLUE, 'near (0, -0.3)'))
    checks = {0: [(0.004, 0.004, '(128, 128)'), (0.004, -0.598, '(128, 51)'), (0.004, 0.199, '(128, 153)')], 1: [(0.004, 0.004, '(384, 128)'), (0.301, -0.098, '(422, 115)')]}
    for k, (x0, title) in enumerate(((60, 'left panel: drawn far to near'), (420, 'right panel: through a layer'))):
        cx, cy, u = x0 + 120, 170, 100
        s.rect(x0 + 20, cy - u, 2 * u, 2 * u, 'grey')
        s.text(x0 + 120, 52, title, 12, INK, 'middle', bold=True)
        for dx, dy, col, lab in discs:
            s.parts.append(f'<circle cx="{cx + dx * u:.1f}" cy="{cy + dy * u:.1f}" r="{0.45 * u:.1f}" fill="{col}" fill-opacity="0.18" stroke="{col}" stroke-width="1.5"/>')
            s.parts.append(f'<circle cx="{cx + dx * u:.1f}" cy="{cy + dy * u:.1f}" r="2.5" fill="{col}"/>')
        for px, py, lab in checks[k]:
            X, Y = cx + px * u, cy + py * u
            s.parts.append(f'<rect x="{X - 4:.1f}" y="{Y - 4:.1f}" width="8" height="8" fill="none" stroke="{INK}" stroke-width="1.5"/>')
        s.text(x0 + 14, cy + 4, '-1', 10, SOFT, 'end')
        s.text(x0 + 226, cy + 4, '1', 10, SOFT)
        s.text(x0 + 120, cy - u - 4, '-1', 10, SOFT, 'middle')
        s.text(x0 + 120, cy + u + 14, '1', 10, SOFT, 'middle')
    s.text(20, 300, 'Red far at (-0.3, 0.2), green mid at (0.3, 0.2), blue near at (0, -0.3): blue is the top one. Each radius is 0.45.', 12, INK)
    s.text(20, 318, 'Small squares: the pixels the checks read, (128, 51), (128, 128) and (128, 153) on the left,', 12, INK)
    s.text(20, 336, '(384, 128) and (422, 115) on the right.', 12, INK)
    return s.html()
