"""Lesson 119's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 140, 'l119-route')
    boxes = [(170, ['Steps 1 to 6', 'measured and decided'], 'purple'), (90, ['Step 7', 'one file'], 'grey'),
             (110, ['Step 8', 'stages'], 'blue'), (110, ['Step 9', 'groups'], 'blue'), (110, ['Step 10', 'the setters'], 'blue')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    boxes2 = [(140, ['Step 11', 'the create-info'], 'blue'), (130, ['Step 12', 'the check'], 'green'), (110, ['Step 13', 'Build'], 'green'),
              (100, ['Step 14', 'the tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes2):
        if k:
            s.arrow(x - 9, 107, x - 1, 107)
        s.box(x, 82, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def pieces():
    """Steps 1 and 2: stages, groups that name them by index, and the binding table that names the groups."""
    s = Svg(760, 260, 'l119-pieces')
    s.text(20, 18, 'stages, groups that name stages by index, and the binding table: copies of the groups\' handles', 12, INK, bold=True)
    stages = [('0', 'ray generation', 'gen.rgen'), ('1', 'miss', 'miss.rmiss'), ('2', 'closest hit', 'hit.rchit')]
    groups = [('0', 'general', 'general: stage 0'), ('1', 'general', 'general: stage 1'), ('2', 'triangles hit', 'closest hit: stage 2')]
    regions = [('ray generation region', 'group 0\'s handle'), ('miss region', 'group 1\'s handle'), ('hit region', 'group 2\'s handle')]
    s.text(20, 48, 'stages', 11, INK, bold=True)
    s.text(270, 48, 'groups', 11, INK, bold=True)
    s.text(540, 48, 'the binding table', 11, INK, bold=True)
    for k in range(3):
        y = 60 + k * 58
        s.box(20, y, 200, 46, [f'stage {stages[k][0]}: {stages[k][1]}', stages[k][2]], 'blue', 11, bold_first=True)
        s.box(270, y, 220, 46, [f'group {groups[k][0]}: {groups[k][1]}', groups[k][2]], 'green', 11, bold_first=True)
        s.box(540, y, 200, 46, list(regions[k]), 'amber', 11, bold_first=True)
        s.arrow(268, y + 23, 222, y + 23)
        s.arrow(538, y + 23, 492, y + 23)
    s.text(20, 246, 'A group names its stages by index. Vulkan gives one handle a group, in group order; the table holds copies of them.', 11, INK)
    return s.html()


def fields():
    """Steps 3 and 9: each group type's four stage fields, and which must be VK_SHADER_UNUSED_KHR."""
    s = Svg(760, 230, 'l119-fields')
    s.text(20, 18, 'the four stage fields of a group, by its type: a stage index, or VK_SHADER_UNUSED_KHR', 12, INK, bold=True)
    cols = ['generalShader', 'closestHitShader', 'anyHitShader', 'intersectionShader']
    rows = [('general', ['the stage', 'unused', 'unused', 'unused']),
            ('triangles hit', ['unused', 'a closest hit, or unused', 'an any hit, or unused', 'unused']),
            ('procedural hit', ['unused', 'a closest hit, or unused', 'an any hit, or unused', 'the intersection'])]
    for j, c in enumerate(cols):
        s.text(160 + j * 150, 48, c, 11, INK, bold=True)
    for r, (title, cells) in enumerate(rows):
        y = 60 + r * 44
        s.text(20, y + 20, title, 11, INK, bold=True)
        for j, cell in enumerate(cells):
            s.box(160 + j * 150, y, 140, 32, [cell], 'grey' if cell == 'unused' else 'green', 10)
    s.text(20, 206, 'Left at zero, an unused field is 0, which names stage 0: measured, the layer reported four errors of three', 11, INK)
    s.text(20, 222, 'rules, and the trace was right: the same pixel counts.', 11, INK)
    return s.html()
