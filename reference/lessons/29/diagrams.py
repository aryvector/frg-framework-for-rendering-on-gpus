"""Lesson 29's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def route():
    s = Svg(760, 92, 'l29-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 8', 'levels and lambda, measured'], 'purple', 12, bold_first=True)
    s.arrow(212, 47, 226, 47)
    s.box(228, 22, 100, 50, ['Step 9', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(330, 47, 344, 47)
    s.box(346, 22, 260, 50, ['Steps 10 to 12', 'lambda, six numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(608, 47, 622, 47)
    s.box(624, 22, 126, 50, ['Step 13', '16 and 1 checks'], 'green', 12, bold_first=True)
    return s.html()


def chain():
    """The mip chain of checks.png, drawn level by level: squares while a texel is smaller than a square, then grey."""
    s = Svg(760, 272, 'l29-chain')
    s.text(20, 20, 'the mip chain of checks.png: each level half the size, each texel the average of four below', 13, INK, bold=True)
    x = 20
    for level in range(7):
        side = 64 >> level
        px = max(2, int(128 / (2 ** level)))      # drawn size: 128 pixels for level 0, halving
        y = 50
        if level <= 2:                              # 16 by 16 squares at every one of these levels
            sq = px / 16
            for j in range(16):
                for i in range(16):
                    c = 230 if (i + j) % 2 == 0 else 30
                    s.parts.append(f'<rect x="{x + i * sq:.2f}" y="{y + j * sq:.2f}" width="{sq:.2f}" height="{sq:.2f}" '
                                   f'fill="rgb({c},{c},{c})"/>')
        else:
            s.parts.append(f'<rect x="{x}" y="{y}" width="{px}" height="{px}" fill="rgb(130,130,130)"/>')
        s.parts.append(f'<rect x="{x}" y="{y}" width="{px}" height="{px}" fill="none" stroke="{INK}" stroke-width="1"/>')
        s.text(x + px / 2, 198, f'level {level}', 11, INK, 'middle')
        s.text(x + px / 2, 214, f'{side} x {side}', 10, SOFT, 'middle')
        x += px + (34 if level < 2 else 40)
    s.text(20, 244, 'Levels 0 to 2: a square is 4, 2, then 1 texel wide, and the 16 by 16 squares remain.', 12, INK)
    s.text(20, 262, 'From level 3 every texel covers light and dark alike: an even grey, 130, the average of 230 and 30.', 12, INK)
    return s.html()


def spec_lambda():
    """The specification's level of detail, without anisotropy, from the derivatives to the level read."""
    return flow('l29-spec-lambda', [
        ('start', ['the derivatives of the coordinate in the quad', '∂s/∂x, ∂t/∂x across; ∂s/∂y, ∂t/∂y down']),
        ('do', ['scaled by level 0\'s size', 'm_ux = |∂s/∂x| × w_base, m_vx = |∂t/∂x| × h_base, the same for y']),
        ('do', ['one scale factor per direction', 'ρ_x from m_ux and m_vx, ρ_y from m_uy and m_vy (Step 3: how)']),
        ('do', ['ρ_max = the larger of ρ_x and ρ_y', 'texels of level 0 per pixel, in the faster direction']),
        ('do', ['λ_base = log2(ρ_max)', 'one level each time ρ doubles']),
        ('do', ['plus the biases, then clamped to minLod and maxLod', 'Step 6']),
        ('end', ['the level, or the two levels, read', 'clamped into the chain (Step 4), blended or not (Step 5)']),
    ], main_w=500, side_w=170, size=12)


def blend():
    """Trilinear: lambda 1.3 reads levels 1 and 2."""
    s = Svg(760, 190, 'l29-blend')
    s.text(20, 20, 'between levels: lambda 1.3 reads level 1 and level 2, and blends them, 70% and 30%', 13, INK, bold=True)
    x0, w = 60, 640
    for k in range(5):
        x = x0 + k * w / 4
        s.line(x, 60, x, 76, col=INK)
        s.text(x, 94, f'level {k}', 11, INK, 'middle')
    s.line(x0, 68, x0 + w, 68, col=INK)
    lx = x0 + 1.3 * w / 4
    s.parts.append(f'<circle cx="{lx:.1f}" cy="68" r="6" fill="{RED}"/>')
    s.text(lx, 50, 'lambda = 1.3', 11, RED, 'middle')
    s.text(20, 126, 'mipmapMode LINEAR: a sample from level 1 and one from level 2, each filtered within its level,', 12, INK)
    s.text(20, 144, 'then 0.7 of the first and 0.3 of the second. NEAREST: level 1 alone, the nearer one, so the level jumps', 12, INK)
    s.text(20, 162, 'where lambda crosses 1.5, 2.5 and so on, and a line shows there on a floor.', 12, INK)
    return s.html()
