"""Lesson 139's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l139-route')
    boxes = [(160, ['Steps 1 to 6', 'the numbers, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the hash'], 'blue'), (120, ['Step 9', 'a stream'], 'blue'),
             (130, ['Step 10', 'a pixel\'s stream'], 'blue'), (80, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def stream():
    """Steps 2 and 9: a pixel's seed, and each draw: a step, then a permutation of the new state."""
    s = Svg(760, 190, 'l139-stream')
    s.box(10, 20, 240, 56, ['the seed: PixelRng', '`PcgHash(index ^ PcgHash(frame))`'], 'blue', 11, bold_first=True)
    s.arrow(250, 48, 266, 48)
    s.box(268, 20, 250, 56, ['the step: no fixed point', '`state * 747796405 + 2891336453`'], 'purple', 11, bold_first=True)
    s.arrow(518, 48, 528, 48)
    s.box(530, 20, 220, 56, ['the permutation', 'XOR with itself >> (4 + top 4),', 'x 277803737, XOR with itself >> 22'], 'green', 11, bold_first=True)
    s.path('M380,76 C380,104 300,104 300,78')
    s.text(392, 100, 'the next draw steps again from the new state', 10, SOFT)
    s.box(530, 120, 220, 50, ['32 random bits', '`NextUint`'], 'green', 12, bold_first=True)
    s.arrow(640, 76, 640, 118)
    s.box(270, 120, 220, 50, ['a float in [0, 1)', 'the top 24 bits, x 2^-24'], 'amber', 12, bold_first=True)
    s.arrow(528, 145, 492, 145)
    return s.html()


def bands():
    """Steps 3 and 4: the four bands of the measured image: one number's spread, then three questions about independence."""
    s = Svg(760, 190, 'l139-bands')
    rows = [('A: the first number', 'one draw a pixel', 'spread 0.289', 'blue'),
            ('B: over 64 frames', 'the first draws', 'spread 0.036', 'green'),
            ('C: 64 draws', 'one stream, averaged', 'spread 0.036', 'purple'),
            ('D: the neighbour', '0.5 + 2 (u - 0.5) ×', '(u_right - 0.5)', 'mean 0.5, spread 0.167', 'amber')]
    for k, (*lines, col) in enumerate(rows):
        x = 10 + k * 187
        s.box(x, 20, 180, 110, lines, col, 11, bold_first=True)
    s.text(10, 160, 'Band A checks one number\'s spread; in B, C and D a spread or mean that is off names the independence that failed.', 12, INK)
    s.text(10, 180, 'Band A is also compared with PixelRng and NextFloat on the CPU, pixel for pixel, in the image\'s 8 bits.', 12, INK)
    return s.html()
