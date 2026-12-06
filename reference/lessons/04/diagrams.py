"""Lesson 04's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

def route():
    s = Svg(760, 92, 'l04-route')
    boxes = [(['Steps 1 to 6', 'pictures from maths'], 'purple'), (['Step 7', 'the task, its block'], 'purple'),
             (['Steps 8 to 10', 'an exact ramp'], 'blue'), (['Step 11', '6 of 6 checks'], 'green'),
             (['Step 12', 'a ring of your own'], 'amber')]
    for i, (lines, col) in enumerate(boxes):
        x = 6 + i * 151
        s.box(x, 22, 139, 50, lines, col, 12, bold_first=True)
        if i < len(boxes) - 1: s.arrow(x + 140, 47, x + 150, 47)
    return s.html()

def edges():
    """A row four pixels wide: where the centres are, and what each formula gives there."""
    s = Svg(760, 230, 'l04-edges')
    x0, w = 160, 130
    s.text(14, 24, 'A row 4 pixels wide. gl_FragCoord.x is the centre of each pixel:', 14, '#1A202C', bold=True)
    for i in range(4):
        s.rect(x0 + i * w, 40, w, 50, 'blue' if i % 2 == 0 else 'grey', rx=0)
        s.text(x0 + i * w + w / 2, 70, f'{i + 0.5}', 14, '#1A365D', 'middle')
    for i in range(5):
        s.text(x0 + i * w, 108, str(i), 12, '#4A5568', 'middle')
    s.text(14, 70, 'centre', 14, '#2D3748')
    s.text(14, 148, 'x / width', 14, '#2D3748')
    for i, v in enumerate(['0.125', '0.375', '0.625', '0.875']):
        s.text(x0 + i * w + w / 2, 148, v, 14, '#742A2A', 'middle')
    s.text(14, 184, '(x - 0.5) / (width - 1)', 13, '#2D3748')
    for i, v in enumerate(['0', '0.333', '0.667', '1']):
        s.text(x0 + i * w + w / 2, 184, v, 14, '#1C4532', 'middle')
    s.text(14, 216, 'Dividing by the width never reaches 0 or 1; mapping the first and last centres does.', 13, '#2D3748')
    return s.html()
