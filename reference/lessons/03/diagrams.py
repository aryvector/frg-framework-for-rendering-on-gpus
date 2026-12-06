"""Lesson 03's figures. clip is the first edition's (checked: the triangle's corners sit at half the axes' reach, as
(0.0, -0.5), (0.5, 0.5) and (-0.5, 0.5) should); wire is redrawn with the names the code uses."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

OLD = Path(__file__).resolve().parent / 'old'

def route():
    s = Svg(760, 92, 'l03-route')
    boxes = [(['Steps 1 to 5', 'two stages, a wire'], 'purple'), (['Step 6', 'what arrives here'], 'purple'),
             (['Steps 7 and 8', 'read it, clamp it'], 'blue'), (['Step 9', '5 of 5 checks'], 'green'),
             (['Step 10', 'your own triangle'], 'amber')]
    for i, (lines, col) in enumerate(boxes):
        x = 6 + i * 151
        s.box(x, 22, 139, 50, lines, col, 12, bold_first=True)
        if i < len(boxes) - 1: s.arrow(x + 140, 47, x + 150, 47)
    return s.html()

def clip():
    return '<div class="fig"><!-- diagram:l03-clip -->\n' + (OLD / '00.svg').read_text() + '</div>'

def wire():
    s = Svg(760, 210, 'l03-wire')
    s.box(20, 20, 200, 46, ['vertex 0', '`v_color = red`'], 'red', 13)
    s.box(20, 80, 200, 46, ['vertex 1', '`v_color = green`'], 'green', 13)
    s.box(20, 140, 200, 46, ['vertex 2', '`v_color = blue`'], 'blue', 13)
    s.box(280, 70, 200, 66, ['the rasteriser', 'weights b0, b1, b2', 'for each pixel'], 'amber', 13, bold_first=True)
    s.arrow(222, 43, 278, 88); s.arrow(222, 103, 278, 103); s.arrow(222, 163, 278, 118)
    s.box(540, 70, 200, 66, ['the fragment shader', 'v_color = b0 red +', 'b1 green + b2 blue'], 'purple', 13, bold_first=True)
    s.arrow(482, 103, 538, 103)
    return s.html()
