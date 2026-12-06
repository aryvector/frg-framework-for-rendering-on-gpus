"""Lesson 02's figures. coverage and compile are the first edition's (coverage checked: 24 pixel centres lie inside
the drawn triangle and exactly those 24 cells are shaded)."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

OLD = Path(__file__).resolve().parent / 'old'

def _old(i, name):
    return f'<div class="fig"><!-- diagram:{name} -->\n' + (OLD / f'{i:02d}.svg').read_text() + '</div>'

def route():
    s = Svg(760, 92, 'l02-route')
    boxes = [(['Steps 1 to 6', 'what a shader is'], 'purple'), (['Step 7', 'where it goes'], 'purple'),
             (['Steps 8 to 10', 'three lines, one trap'], 'blue'), (['Step 11', '4 of 4 checks'], 'green'),
             (['Step 12', 'a fade of your own'], 'amber')]
    for i, (lines, col) in enumerate(boxes):
        x = 6 + i * 151
        s.box(x, 22, 139, 50, lines, col, 12, bold_first=True)
        if i < len(boxes) - 1: s.arrow(x + 140, 47, x + 150, 47)
    return s.html()

def coverage(): return _old(0, 'l02-coverage')
def compile_path():
    s = Svg(760, 150, 'l02-compile')
    boxes = [('You write GLSL', 'text, .frag / .vert', 'grey'), ('A compiler makes SPIR-V', 'portable binary', 'amber'),
             ('The driver compiles it', 'for this GPU', 'amber'), ('The GPU runs it', 'for every pixel', 'blue')]
    for i, (a, b, col) in enumerate(boxes):
        x = 10 + i * 188
        s.box(x, 20, 172, 58, [a, b], col, 12, bold_first=True)
        if i < 3: s.arrow(x + 173, 49, x + 186, 49)
    for i, t in enumerate(['once', 'when built or loaded', 'when a pipeline is made', 'every frame']):
        s.text(10 + i * 188 + 86, 100, t, 12, '#4A5568', 'middle')
    s.text(380, 136, 'The driver step is the expensive one: a pipeline cache keeps its work for next time.', 13, '#2D3748', 'middle')
    return s

def lockstep():
    """Eight lanes, one instruction stream: an if that splits them runs both sides, each with half the lanes off."""
    s = Svg(760, 250, 'l02-lockstep')
    s.text(14, 22, 'One group of 8 lanes running   if (x < 4) { A } else { B }', 14, '#1A202C', bold=True)
    rows = [('pass 1: A', [True] * 4 + [False] * 4, 'blue'), ('pass 2: B', [False] * 4 + [True] * 4, 'amber')]
    for r, (label, on, col) in enumerate(rows):
        y = 48 + r * 70
        s.text(14, y + 30, label, 14, '#2D3748')
        for i in range(8):
            x = 130 + i * 72
            if on[i]: s.box(x, y, 62, 46, [f'lane {i}', 'runs'], col, 12)
            else: s.box(x, y, 62, 46, [f'lane {i}', 'waits'], 'grey', 12, dashed=True)
    s.text(14, 210, 'Both sides run, one after the other: the group spends the time of A plus the time of B.', 14, '#2D3748')
    s.text(14, 234, 'Had all 8 lanes agreed, only one side would run, and the if would cost nothing extra.', 14, '#2D3748')
    return s.html()
