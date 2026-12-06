"""Lesson 01's figures. ticket, copy and units are the first edition's SVGs in old/ (copy and units relabelled on 27
November to the page's own words: no "owner" before Step 3, no "use-after-free" or "linker", which the page never
teaches; the "9 functions" in units matches what TestEngine prints before any code, sim/step-0.txt). assign, reset and
vector are no longer on the page: the fourth shape leaves the order of a function's checks to the learner."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

OLD = Path(__file__).resolve().parent / 'old'

def _old(name):
    return (OLD / name).read_text()

def route():
    s = Svg(760, 92, 'l01-route')
    s.box(14, 22, 168, 50, ['Steps 1 to 3', 'the problem'], 'purple', 12, bold_first=True)
    s.arrow(184, 47, 200, 47)
    s.box(202, 22, 168, 50, ['Step 4', 'where the code goes'], 'purple', 12, bold_first=True)
    s.arrow(372, 47, 388, 47)
    s.box(390, 22, 168, 50, ['Steps 5 to 12', 'nine functions'], 'blue', 12, bold_first=True)
    s.arrow(560, 47, 576, 47)
    s.box(578, 22, 168, 50, ['Step 13', '12 of 12 passing'], 'green', 12, bold_first=True)
    return s.html()

def ticket(): return _old('01-l01-ticket.svg.html')
def copy(): return _old('02-l01-copy.svg.html')
def units(): return _old('05-l01-units.svg.html')

def assign():
    """Step 10, in words: the questions and their order; the code is in the step's held parts."""
    return flow('l01-assign', [
        ('start', ['`a = std::move(b)`', 'inside it, this is a and other is b']),
        ('if', ['the same object?', 'are a and b one and the same?'], ['nothing changes', 'a is returned as it was'], 'green', 'exit'),
        ('if', ['does a hold a handle?', 'something it owned before'], ['destroy it first,', "with a's own deleter"], 'red', 'join'),
        ('do', ["a takes b's handle", "and b's deleter with it"]),
        ('do', ['b is left owning nothing']),
        ('end', ['a is returned']),
    ])

def reset():
    """Step 11, in words."""
    return flow('l01-reset', [
        ('start', ['`h.Reset(handle)`']),
        ('if', ['the same handle?', 'is it the one h holds already?'], ['nothing changes', 'it returns at once'], 'green', 'exit'),
        ('if', ['does h hold a handle?', 'something it owned before'], ['destroy it first,', "with h's own deleter"], 'red', 'join'),
        ('end', ['h now holds the new handle,', 'even when that is the empty value']),
    ], note='Reset() with no argument passes HandleT{}, so the wrapper ends empty.')

def vector():
    return flow('l01-vector', [
        ('start', ['push_back into a full vector', 'it must move or copy every element']),
        ('if', ['`is_nothrow_move_constructible_v<T>`', 'can a move not throw?'],
         ['move each element across', 'a failure leaves the vector as it was'], 'green', 'exit'),
        ('if', ['`!is_copy_constructible_v<T>`', 'is there no way to copy?'],
         ['move anyway: if a move throws,', 'the vector is left half-moved'], 'amber', 'exit'),
        ('end', ['copy each element across', 'slower; a failure changes nothing']),
    ])

def move():
    s = Svg(760, 250, 'l01-move')
    s.text(20, 26, 'Before', 14, '#1A202C', bold=True)
    s.box(20, 38, 160, 48, ['source', 'handle = 7'], 'blue', 13)
    s.box(200, 38, 160, 48, ['target', 'empty'], 'grey', 13, dashed=True)
    s.text(20, 128, 'After a correct move', 14, '#1A202C', bold=True)
    s.box(20, 140, 160, 48, ['source', 'empty'], 'grey', 13, dashed=True)
    s.box(200, 140, 160, 48, ['target', 'handle = 7'], 'green', 13)
    s.text(410, 128, 'After a move that forgot to empty the source', 14, '#742A2A', bold=True)
    s.box(410, 140, 150, 48, ['source', 'handle = 7'], 'red', 13)
    s.box(580, 140, 150, 48, ['target', 'handle = 7'], 'red', 13)
    s.text(410, 214, 'Both destructors destroy handle 7. The second', 13, '#742A2A')
    s.text(410, 234, 'destroy is undefined behaviour.', 13, '#742A2A')
    return s.html()

def states():
    s = Svg(760, 300, 'l01-states')
    s.box(30, 90, 210, 64, ['Empty', 'owns nothing'], 'grey', 14, bold_first=True, dashed=True)
    s.box(520, 90, 210, 64, ['Owning', 'holds one handle'], 'green', 14, bold_first=True)
    s.arrow(242, 108, 518, 108)
    s.text(380, 60, 'the owning constructor, Reset(h),', 13, '#1C4532', 'middle')
    s.text(380, 80, 'or being moved into', 13, '#1C4532', 'middle')
    s.arrow(518, 138, 242, 138)
    s.text(380, 168, 'Release(), Reset(),', 13, '#652B19', 'middle')
    s.text(380, 188, 'or being moved from', 13, '#652B19', 'middle')
    s.box(30, 220, 210, 64, ['destroying an empty', 'wrapper does nothing'], 'grey', 13)
    s.box(400, 212, 340, 80, ['the deleter runs when an owner is destroyed,', 'reset, or assigned over; never on Release,', 'Swap or the move constructor'], 'amber', 13)
    return s.html()
