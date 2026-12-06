"""Lesson 05's figures. word, flow and bugs are the first edition's (flow's "dropped, cheaply" changed to "dropped, not
written": a message below the level is still built, and only End decides not to write it)."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

OLD = Path(__file__).resolve().parent / 'old'

def _old(i, name):
    return f'<div class="fig"><!-- diagram:{name} -->\n' + (OLD / f'{i:02d}.svg').read_text() + '</div>'

def route():
    s = Svg(760, 92, 'l05-route')
    s.box(10, 22, 140, 50, ['Steps 1 to 6', 'versions, names, a log'], 'purple', 11, bold_first=True)
    s.arrow(151, 47, 161, 47)
    s.box(162, 22, 140, 50, ['Step 7', 'four files'], 'purple', 11, bold_first=True)
    s.arrow(303, 47, 313, 47)
    s.box(314, 22, 140, 50, ['Steps 8 to 10', 'versions and plans'], 'blue', 11, bold_first=True)
    s.arrow(455, 47, 465, 47)
    s.box(466, 22, 140, 50, ['Steps 11 to 18', 'the log'], 'blue', 11, bold_first=True)
    s.arrow(607, 47, 617, 47)
    s.box(618, 22, 132, 50, ['Steps 19 to 21', 'builder, then 38'], 'green', 11, bold_first=True)
    return s.html()

def word(): return _old(0, 'l05-word')
def logflow(): return _old(1, 'l05-flow')
def bugs(): return _old(2, 'l05-bugs')

def plan():
    return flow('l05-plan', [
        ('start', ['for each name, required first', 'then each optional one']),
        ('if', ['`Contains(plan.enable, name) || ...`', 'in enable, or in a missing list, already?'], ['skip it', 'a name is listed once'], 'grey', 'exit'),
        ('if', ['`Contains(available, name)`', 'does this machine have it?'], ['`plan.enable.push_back(name)`', ''], 'green', 'exit'),
        ('end', ['missingRequired or missingOptional', 'by which list it came from']),
    ])

def columns():
    s = Svg(760, 120, 'l05-columns')
    cols = [('12:04:09.317', 12, 'time, 12'), ('INFO', 9, 'level, 9'), ('Instance', 18, 'category, 18'),
            ('Instance created: Vulkan 1.3 ...', 60, 'message, 60'), ('Instance.cpp:42', 0, 'file:line')]
    x, unit = 10, 6.2
    for i, (text, width, label) in enumerate(cols):
        w = (width if width else 15) * unit
        s.rect(x, 20, w - 4, 40, ['grey', 'blue', 'purple', 'green', 'amber'][i], rx=3)
        s.text(x + 4, 45, text, 10, '#1A202C')
        s.text(x + 2, 82, label, 11, '#4A5568')
        x += w + (2 * unit if i == 0 else 0)
    s.text(10, 110, 'Each column padded with spaces to its width; a text as wide as its column, or wider, is followed by two spaces.', 12, '#2D3748')
    return s.html()

def compare():
    return flow('l05-compare', [
        ('start', ['`a <=> b`']),
        ('if', ['`a.Major() != b.Major()`', 'majors differ?'], ['the majors decide:', '`a.Major() <=> b.Major()`'], 'green', 'exit'),
        ('end', ['the minors decide:', '`a.Minor() <=> b.Minor()`', 'patch and variant never']),
    ])

def message():
    return flow('l05-message', [
        ('start', ['`LogInfo() << ... << End();`', 'the constructor records level, place, time']),
        ('do', ['each << appends to the text,', 'or sets the category']),
        ('if', ['`written_`', 'End() already ran?'], ['do nothing'], 'grey', 'exit'),
        ('if', ['`!Enabled()`', 'below its category\'s level?'], ['dropped: not written'], 'grey', 'exit'),
        ('end', ['`Log::Dispatch(record_)`', 'to every sink, under the log\'s mutex']),
    ], note='The destructor streams End() too, so a forgotten End() still writes, exactly once.')

def assertion():
    return flow('l05-assertion', [
        ('start', ['`AssertionFailed(condition, message)`']),
        ('do', ['log it: Critical, category Assert,', 'at the line that failed']),
        ('if', ['a handler is set?', '(copied under the mutex)'], ['call it, and return', '(how tests look)'], 'green', 'exit'),
        ('if', ['a debugger attached?'], ['stop in it, in AssertionFailed'], 'amber', 'join'),
        ('end', ['`std::abort()`']),
    ])

def chain():
    """Step 20. Drawn by hand rather than with flow(): the two checks run once per kept structure, so the picture
    needs the way back to the top of the loop, which flow() has no shape for."""
    s = Svg(760, 590, 'l05-chain')
    x0, mw, x1, sw, size = 40, 380, 470, 280, 14
    cx = x0 + mw / 2
    def side(y, h, lines, col):
        sh = 16 + 18 * len(lines)
        sy = y + h / 2 - sh / 2
        s.box(x1, sy, sw, sh, lines, col, size)
        s.arrow(x0 + mw, y + h / 2, x1 - 2, y + h / 2)
        s.text(x0 + mw + (x1 - x0 - mw) / 2 - 4, y + h / 2 - 6, 'yes', 12, '#2D3748', 'middle')
    def down(y_from, y_to, label=None):
        s.arrow(cx, y_from, cx, y_to - 2)
        if label: s.text(cx + 8, y_from + (y_to - y_from) / 2 + 4, label, 12, '#2D3748')
    s.box(x0, 14, mw, 34, ['`AddExtensionStruct(structure)`'], 'grey', size)
    down(48, 82)
    s.box(x0, 82, mw, 52, ['`structure == nullptr`', 'no structure at all?'], 'amber', size)
    side(82, 52, ['assert "... a null structure"', 'add nothing, return'], 'red')
    down(134, 168, 'no')
    s.box(x0, 168, mw, 52, ['read its type, through VkBaseInStructure', '`type = ...->sType`'], 'blue', size)
    down(220, 254)
    s.box(x0, 254, mw, 52, ['every kept structure compared?', '(yes at once, when none is kept)'], 'amber', size, bold_first=True)
    side(254, 52, ['none objected: append it after', 'the others, and return the builder'], 'green')
    down(306, 340, 'no: take the next kept one')
    s.box(x0, 340, mw, 52, ['`kept == structure`', 'this same pointer?'], 'amber', size)
    side(340, 52, ['assert "... added twice"', 'add nothing, return'], 'red')
    down(392, 426, 'no')
    s.box(x0, 426, mw, 70, ['`kept->sType == type`', '`&& !MayRepeatInChain(type)`', 'the same type, and one that may not repeat?'], 'amber', size)
    side(426, 70, ['assert, naming the type', 'add nothing, return'], 'red')
    s.path(f'M{cx},496 L{cx},522 L18,522 L18,280 L{x0 - 2},280')
    s.text(cx + 8, 514, 'no', 12, '#2D3748')
    s.text(30, 544, 'back up: compare the next kept structure', 12, '#2D3748')
    s.text(380, 576, 'Every way out returns the builder; only the green one adds to it.', 12, '#2D3748', 'middle')
    return s
