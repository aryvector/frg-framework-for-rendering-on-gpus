"""Lesson 46's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, GREEN, BLUE = '#2D3748', '#718096', '#C53030', '#2F855A', '#2B6CB0'


def enc(l): return 12.92 * l if l <= 0.0031308 else 1.055 * l ** (1 / 2.4) - 0.055


def route():
    s = Svg(760, 92, 'l46-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 7', 'numbers and light, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 227, 47)
    s.box(228, 22, 130, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(359, 47, 375, 47)
    s.box(376, 22, 210, 50, ['Steps 9 to 11', 'maths, numbers, your shader'], 'blue', 11, bold_first=True)
    s.arrow(587, 47, 603, 47)
    s.box(604, 22, 146, 50, ['Step 12', '8 of 8 checks'], 'green', 11, bold_first=True)
    return s.html()


def curve():
    """Step 2: the stored number against the light, the curve, the 2.2 shortcut, and no encoding."""
    s = Svg(760, 520, 'l46-curve')
    s.text(20, 22, 'the number stored (up) for each amount of light (across), both from 0 to 1', 13, INK, bold=True)
    x0, y0, w, h = 70, 250, 400, 200
    s.line(x0, y0, x0 + w, y0, col=INK)
    s.line(x0, y0, x0, y0 - h, col=INK)
    for v in (0.0, 0.5, 1.0):
        s.text(x0 + w * v, y0 + 18, f'{v:g}', 11, INK, 'middle')
        s.text(x0 - 6, y0 - h * v + 4, f'{v:g}', 11, INK, 'end')
    s.text(x0 + w / 2, y0 + 36, 'light', 11, SOFT, 'middle')
    for col, f, dash in ((GREEN, enc, False), (RED, lambda l: l ** (1 / 2.2), True), (SOFT, lambda l: l, False)):
        pts = ' '.join(f'{x0 + w * i / 200:.1f},{y0 - h * f(i / 200):.1f}' for i in range(201))
        d = ' stroke-dasharray="5 4"' if dash else ''
        s.parts.append(f'<polyline points="{pts}" fill="none" stroke="{col}" stroke-width="2"{d}/>')
    s.parts.append(f'<line x1="{x0 + w * 0.5}" y1="{y0}" x2="{x0 + w * 0.5}" y2="{y0 - h * enc(0.5):.1f}" stroke="{INK}" stroke-dasharray="3 3"/>')
    s.parts.append(f'<line x1="{x0}" y1="{y0 - h * enc(0.5):.1f}" x2="{x0 + w * 0.5}" y2="{y0 - h * enc(0.5):.1f}" stroke="{INK}" stroke-dasharray="3 3"/>')
    s.text(500, 80, 'green: the sRGB curve', 12, GREEN, bold=True)
    s.text(500, 98, 'light 0.5 is stored as 0.735 (188)', 11, INK)
    s.text(500, 130, 'red, dashed: pow(light, 1 / 2.2)', 12, RED, bold=True)
    s.text(500, 148, 'close, but not the curve: up to 8 of', 11, INK)
    s.text(500, 164, '255 apart, near black', 11, INK)
    s.text(500, 196, 'grey: the number is the light', 12, SOFT, bold=True)
    s.text(500, 214, 'what a shader that does not encode', 11, INK)
    s.text(500, 230, 'writes: too dark on the screen', 11, INK)
    # the close-up: light 0 to 0.02 across, stored 0 to 0.2 up (0 to 51 of 255)
    s.text(20, 312, 'near black, closer: light 0 to 0.02 across, the number stored 0 to 0.2 up', 13, INK, bold=True)
    x0, y0, w, h, lx, ly = 70, 480, 400, 140, 0.02, 0.2
    s.line(x0, y0, x0 + w, y0, col=INK)
    s.line(x0, y0, x0, y0 - h, col=INK)
    for v in (0.0, 0.01, 0.02):
        s.text(x0 + w * v / lx, y0 + 18, f'{v:g}', 11, INK, 'middle')
    for v in (0.0, 0.1, 0.2):
        s.text(x0 - 6, y0 - h * v / ly + 4, f'{v:g}', 11, INK, 'end')
    for col, f, dash in ((GREEN, enc, False), (RED, lambda l: l ** (1 / 2.2), True), (SOFT, lambda l: l, False)):
        pts = ' '.join(f'{x0 + w * i / 200:.1f},{y0 - h * f(lx * i / 200) / ly:.1f}' for i in range(201))
        d = ' stroke-dasharray="5 4"' if dash else ''
        s.parts.append(f'<polyline points="{pts}" fill="none" stroke="{col}" stroke-width="2"{d}/>')
    px = x0 + w * (1 / 255) / lx
    for col, v in ((GREEN, 13 / 255), (RED, 21 / 255)):
        s.parts.append(f'<circle cx="{px:.1f}" cy="{y0 - h * v / ly:.1f}" r="4" fill="{col}"/>')
    s.parts.append(f'<line x1="{px:.1f}" y1="{y0}" x2="{px:.1f}" y2="{y0 - h * (21 / 255) / ly:.1f}" stroke="{INK}" stroke-dasharray="3 3"/>')
    s.text(500, 380, 'at light 1/255 (the dotted line):', 12, INK, bold=True)
    s.text(500, 398, 'the curve stores 13 (green dot),', 11, INK)
    s.text(500, 414, 'the shortcut 21 (red dot)', 11, INK)
    s.text(500, 446, 'the straight line of the curve ends', 11, INK)
    s.text(500, 462, 'at light 0.0031308, left of the dots', 11, INK)
    return s.html()


def steps():
    """Step 3: what one step of the stored number is in light, in the dark and in the bright."""
    s = Svg(760, 200, 'l46-steps')
    s.text(20, 22, 'one step of the stored number, in light: in the dark, and in the bright', 13, INK, bold=True)
    s.box(20, 44, 340, 60, ['from 1 to 2', 'light 0.000304 more'], 'blue', 12, bold_first=True)
    s.box(400, 44, 340, 60, ['from 254 to 255', 'light 0.008898 more: 29 times as much'], 'amber', 12, bold_first=True)
    s.text(20, 136, 'The encoding spends its 256 numbers unevenly: 128 of them, half, on the darkest 0.216 of the light.', 12, INK)
    s.text(20, 154, 'Stored as light itself, 8 bits would step by 1/255 = 0.0039 everywhere: 13 times the curve\'s step from', 12, INK)
    s.text(20, 172, '1 to 2, and 0.44 of its step from 254 to 255.', 12, INK)
    return s.html()


def mixing():
    """Step 4: mixing as numbers and mixing as light."""
    s = Svg(760, 218, 'l46-mix')
    s.text(20, 22, 'red and green, half and half', 13, INK, bold=True)
    s.box(20, 44, 340, 76, ['as stored numbers', 'mix(red, green, 0.5) = 0.5 0.5 0', 'shown as light 0.214 0.214 0: dark'], 'red', 12, bold_first=True)
    s.box(400, 44, 340, 76, ['as light', 'decode, mix, encode', 'light 0.5 0.5 0, stored 188 188 0'], 'green', 12, bold_first=True)
    s.text(20, 150, 'The curve bends one way everywhere, so mixing the numbers always comes out darker than mixing the light,', 12, INK)
    s.text(20, 168, 'or the same: never brighter (1,000,000 random mixes, above). Blending, filtering and averaging samples are', 12, INK)
    s.text(20, 186, 'all mixing, and are right only on light.', 12, INK)
    return s.html()


def srgb():
    """Step 5: what an _SRGB image does."""
    s = Svg(760, 236, 'l46-srgb')
    s.text(20, 22, 'an image of an _SRGB format holds encoded numbers, and the GPU converts at its edges', 13, INK, bold=True)
    s.box(20, 46, 220, 70, ['written (a draw, a clear)', 'light in, encoded on the way', '0.5 is stored as 188'], 'blue', 11, bold_first=True)
    s.box(270, 46, 220, 70, ['blended', 'what is there is decoded,', 'mixed as light, encoded again'], 'green', 11, bold_first=True)
    s.box(520, 46, 220, 70, ['read (sampled, blitted)', 'decoded on the way out', '188 is read as 0.5'], 'blue', 11, bold_first=True)
    s.box(20, 140, 720, 46, ['an _UNORM image converts nothing: the numbers are the shader\'s own, encoded or not'], 'grey', 11)
    s.text(20, 216, 'By the same rules (not measured here), an _SRGB swapchain image encodes what the shader writes.', 12, INK)
    return s.html()


def bands():
    """Steps 7 and 9: the picture's four bands, the thirds of the second, and the pixels the checks read."""
    s = Svg(760, 350, 'l46-bands')
    s.text(20, 22, 'the 512 by 256 picture, to scale: the bands, the thirds, and the pixels checked', 13, INK, bold=True)
    x0, y0 = 20, 40
    names = ['the ramp, encoded', '', 'red to green, mixed as light', 'red to green, mixed as numbers']
    cols = ['grey', 'blue', 'green', 'amber']
    for b in range(4):
        s.rect(x0, y0 + 64 * b, 512, 64, cols[b], rx=0)
        if names[b]:
            s.text(x0 + 256, y0 + 64 * b + 52, names[b], 11, INK, 'middle')
        s.text(548, y0 + 64 * b + 30, f'band {b}: rows {64 * b} to {64 * b + 63}', 12, INK, bold=True)
        s.text(548, y0 + 64 * b + 46, 'the top quarter' if b == 0 else f'quarter {b + 1} from the top', 11, SOFT)
    for e in (512 / 3, 1024 / 3):
        s.line(x0 + e, y0 + 64, x0 + e, y0 + 128, col=BLUE)
    for i, t_ in enumerate(['stripes', 'light 0.5, encoded', 'the number 0.5']):
        s.text(x0 + 512 / 6 * (2 * i + 1), y0 + 64 + 52, t_, 11, INK, 'middle')
    s.text(x0 + 512 / 3 + 4, y0 + 64 + 13, 'x 170.7', 10, BLUE)
    s.text(x0 + 1024 / 3 + 4, y0 + 64 + 13, 'x 341.3', 10, BLUE)
    for (px, py) in ((0, 32), (2, 32), (256, 32), (84, 96), (85, 96), (256, 96), (256, 160)):
        s.parts.append(f'<circle cx="{x0 + px + 0.5}" cy="{y0 + py + 0.5}" r="3" fill="{RED}"/>')
    for (px, py, lab) in ((8, 32, '(0, 32) and (2, 32)'), (256, 32, '(256, 32)'), 
                          (256, 96, '(256, 96)'), (256, 160, '(256, 160)')):
        s.text(x0 + px + 9, y0 + py + 4, lab, 11, RED, bold=True)
    s.text(x0 + 6, y0 + 86, '(84, 96) and (85, 96)', 11, RED, bold=True)
    s.text(20, 326, 'red dots: the seven pixels the checks read. The thirds split the second band at x 170.7 and 341.3.', 11, INK)
    return s.html()
