"""Lesson 28's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def texel_fill(i, j=0):
    """The colour of texel (i, j) in shader-specs/texels.png."""
    return f'rgb({16 + 32 * i},{16 + 32 * j},96)'


def cell(s, x, y, w, h, i, j=0, label=None):
    s.parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{texel_fill(i, j)}" '
                   f'stroke="#FFFFFF" stroke-width="1"/>')
    if label:
        s.parts.append(f'<text x="{x + w / 2:.1f}" y="{y + h / 2 + 4:.1f}" text-anchor="middle" font-size="11" '
                       f'fill="#FFFFFF">{label}</text>')


def route():
    s = Svg(760, 92, 'l28-route')
    s.box(10, 22, 160, 50, ['Steps 1 to 9', 'filters, measured'], 'purple', 12, bold_first=True)
    s.arrow(172, 47, 186, 47)
    s.box(188, 22, 110, 50, ['Step 10', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(300, 47, 314, 47)
    s.box(316, 22, 280, 50, ['Steps 11 to 13', 'the filter, six numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(598, 47, 612, 47)
    s.box(614, 22, 136, 50, ['Step 14', '13 and 1 checks'], 'green', 12, bold_first=True)
    return s.html()


def centres():
    """Where a texel's colour lives, and the half texel."""
    s = Svg(760, 214, 'l28-centres')
    s.text(20, 20, 'a texel\'s colour belongs to its centre: positions are measured from centres, half a texel in', 13, INK,
           bold=True)
    x0, y, tw = 60, 48, 160
    for i in range(4):
        cell(s, x0 + i * tw, y, tw, 40, i)
        cx = x0 + (i + 0.5) * tw
        s.parts.append(f'<circle cx="{cx:.1f}" cy="{y + 20}" r="4" fill="#FFFFFF"/>')
        s.text(x0 + i * tw + 8, y + 25, f'texel {i}', 11, '#FFFFFF')
        s.text(cx, y + 58, f'centre {i}.5', 11, INK, 'middle')
    for k in range(5):
        s.text(x0 + k * tw, y + 74, str(k), 10, SOFT, 'middle')
    sx = x0 + 1.8 * tw
    s.line(sx, y - 6, sx, y + 46, col=RED)
    s.text(sx, y - 10, 'a sample at 1.8 texels', 11, RED, 'middle')
    s.text(20, 150, 'From centres: 1.8 - 0.5 = 1.3. The centres either side are texel 1\'s and texel 2\'s, and the sample is 0.3', 12,
           INK)
    s.text(20, 168, 'of the way from the first to the second: 70% texel 1, 30% texel 2.', 12, INK)
    s.text(20, 194, 'Without the half: 1.8 gives texels 1 and 2 again, but 0.8 of the way: 20% and 80%.', 12, RED)
    return s.html()


def four():
    """The four texels and their weights."""
    s = Svg(760, 290, 'l28-four')
    s.text(20, 20, 'linear filtering in 2D: the four centres around the sample, weighted by how close it is to each', 13, INK, bold=True)
    x0, y0, d = 90, 50, 150
    pts = [(0, 0, 'i0, j0', ''), (1, 0, 'i1, j0', ''), (0, 1, 'i0, j1', ''), (1, 1, 'i1, j1', '')]
    s.parts.append(f'<rect x="{x0}" y="{y0}" width="{d}" height="{d}" fill="none" stroke="#A0AEC0" stroke-dasharray="4 3"/>')
    for (cx, cy, name, w) in pts:
        x, y = x0 + cx * d, y0 + cy * d
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="6" fill="#2B6CB0"/>')
        s.text(x + (-10 if cx == 0 else 10), y + (-10 if cy == 0 else 20), name, 11, INK, 'end' if cx == 0 else 'start')
    px, py = x0 + 0.3 * d, y0 + 0.6 * d
    s.parts.append(f'<circle cx="{px:.1f}" cy="{py:.1f}" r="5" fill="{RED}"/>')
    s.text(px + 8, py + 4, 'the sample', 12, RED)
    s.line(x0, py, px, py, dashed=True, col=RED)
    s.text(x0 + 0.15 * d, py + 16, 'α = 0.3', 10, RED, 'middle')
    s.line(px, y0, px, py, dashed=True, col=RED)
    s.text(px + 34, y0 + 0.3 * d, 'β = 0.6', 10, RED, 'middle')
    tx = 330
    s.text(tx, 66, 'i0, j0: the centre at or before it on each axis; i1, j1: the next', 12, INK)
    s.text(tx, 92, 'weight of (i0, j0): (1 - α)(1 - β) = 0.7 x 0.4 = 0.28', 12, INK)
    s.text(tx, 112, 'weight of (i1, j0): α (1 - β) = 0.3 x 0.4 = 0.12', 12, INK)
    s.text(tx, 132, 'weight of (i0, j1): (1 - α) β = 0.7 x 0.6 = 0.42', 12, INK)
    s.text(tx, 152, 'weight of (i1, j1): α β = 0.3 x 0.6 = 0.18', 12, INK)
    s.text(tx, 178, 'They add up to 1. The same, as three blends:', 12, INK)
    s.text(tx, 198, 'the two upper centres blended by α, the two lower by α,', 12, INK)
    s.text(tx, 218, 'then those two results blended by β.', 12, INK)
    s.text(20, 252, 'The nearest centre gets the most: the sample is 0.3 across and 0.6 down, so (i0, j1), 0.42.', 12, INK)
    s.text(20, 272, 'α is how far the sample is past i0 across, β how far past j0 down, each from 0 to 1 (Step 11 uses the same names).', 12, INK)
    return s.html()


def magmin():
    """Which filter applies."""
    return flow('l28-magmin', [
        ('start', ['a sample', 'λ, the level of detail: how fast the coordinate', 'changes from pixel to pixel (Lesson 29)']),
        ('if', ['λ ≤ 0', 'a texel covers a pixel or more: magnified'], ['magFilter', 'near the camera, a close-up'],
         'green', 'exit'),
        ('end', ['minFilter, and mipmapMode between levels', 'many texels to a pixel: minified, far away']),
    ], main_w=430, side_w=230, size=12)


def footprint():
    """What a pixel covers on the texture, near and far, and what mipmaps and anisotropy do with it."""
    s = Svg(760, 300, 'l28-footprint')
    s.text(20, 20, 'what one pixel covers on the texture: a small square close up, a long thin shape far away', 13, INK, bold=True)
    def grid(x0, y0, n, size):
        for j in range(n):
            for i in range(n):
                c = '#E2E8F0' if (i + j) % 2 == 0 else '#CBD5E0'
                s.parts.append(f'<rect x="{x0 + i * size}" y="{y0 + j * size}" width="{size}" height="{size}" fill="{c}"/>')
    # near
    grid(20, 40, 4, 40)
    s.parts.append(f'<rect x="70" y="90" width="14" height="14" fill="none" stroke="{RED}" stroke-width="2"/>')
    s.text(100, 216, 'close up: inside one texel', 11, INK, 'middle')
    s.text(100, 232, 'magnified, λ below 0', 11, SOFT, 'middle')
    # far, mip level
    grid(220, 40, 8, 20)
    s.parts.append(f'<ellipse cx="300" cy="120" rx="10" ry="70" fill="none" stroke="{RED}" stroke-width="2"/>')
    s.parts.append(f'<rect x="230" y="50" width="140" height="140" fill="none" stroke="#2B6CB0" stroke-width="2" stroke-dasharray="5 3"/>')
    s.text(300, 216, 'far: 7 texels long, 1 wide', 11, INK, 'middle')
    s.text(300, 232, 'one mip level fits the long side (blue):', 11, SOFT, 'middle')
    s.text(300, 248, 'blurred across as much as along', 11, SOFT, 'middle')
    # far, anisotropic
    grid(440, 40, 8, 20)
    s.parts.append(f'<ellipse cx="520" cy="120" rx="10" ry="70" fill="none" stroke="{RED}" stroke-width="2"/>')
    for k in range(5):
        y = 64 + k * 28
        s.parts.append(f'<rect x="510" y="{y}" width="20" height="20" fill="none" stroke="#2F855A" stroke-width="2"/>')
    s.text(520, 216, 'anisotropic: several samples', 11, INK, 'middle')
    s.text(520, 232, 'along the long side, each from a', 11, SOFT, 'middle')
    s.text(520, 248, 'level that fits the short side (green)', 11, SOFT, 'middle')
    s.text(20, 280, 'Four texels of one level, linear or not, are far fewer than the far pixel covers: Step 8\'s noise.', 12, INK)
    return s.html()
