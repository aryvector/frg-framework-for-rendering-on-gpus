"""Lesson 42's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, GREEN = '#2D3748', '#718096', '#C53030', '#2F855A'


def route():
    s = Svg(760, 92, 'l42-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 6', 'the table, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 223, 47)
    s.box(224, 22, 100, 50, ['Step 7', 'three files'], 'grey', 11, bold_first=True)
    s.arrow(325, 47, 337, 47)
    s.box(338, 22, 130, 50, ['Steps 8, 9', 'flags, runs, count'], 'blue', 11, bold_first=True)
    s.arrow(469, 47, 481, 47)
    s.box(482, 22, 120, 50, ['Step 10', 'the table made'], 'blue', 11, bold_first=True)
    s.arrow(603, 47, 615, 47)
    s.box(616, 22, 134, 50, ['Steps 11, 12', 'Add, Remove, tests'], 'green', 11, bold_first=True)
    return s.html()


def parts():
    """Step 1: what a BindlessTable is made of."""
    s = Svg(760, 230, 'l42-parts')
    s.text(20, 22, 'a BindlessTable: one set of one binding, and Lesson 41\'s slots beside it', 13, INK, bold=True)
    s.box(20, 44, 230, 70, ['the set layout (Lesson 30)', 'binding 0: capacity combined', 'image samplers, the four flags'], 'blue', 11, bold_first=True)
    s.box(265, 44, 230, 70, ['the descriptor allocator (Lesson 30)', 'one update-after-bind pool,', 'one set, variable count = capacity'], 'blue', 11, bold_first=True)
    s.box(510, 44, 230, 70, ['the slots (Lesson 41)', 'which index is free, in use,', 'or waiting for the frames in flight'], 'green', 11, bold_first=True)
    s.box(140, 140, 480, 50, ['Add: a slot from the slots, then one descriptor write into that element', 'Remove: the slot back to the slots; EndFrame: the slots\' frame count'], 'grey', 11)
    s.arrow(135, 115, 260, 139)
    s.arrow(380, 115, 380, 139)
    s.arrow(625, 115, 500, 139)
    s.text(20, 218, 'The shader sees only the set: textures[index]. The index is the slot; the descriptor in that element is the texture.', 12, INK)
    return s.html()


def flags_flow():
    """Step 8: GroupWrites (RequiredBindingFlags is one line: the four flags ORed)."""
    return flow('l42-groupwrites-flow', [
        ('start', ['GroupWrites(updates)', 'the updates a frame collected, in any order']),
        ('if', ['no updates at all?'], ['no runs'], 'green', 'exit'),
        ('do', ['sort by index', 'neighbours in the table become neighbours in the list']),
        ('do', ['the first update opens a run of one element']),
        ('do', ['each later update is one of three:',
                'the run\'s last element again (a duplicate): skip it',
                'the element just after the run: the run grows by one',
                'anything further (a gap): this run is done, a new one of one opens']),
        ('end', ['after the last update: the run still open is done too', 'return the runs']),
    ], main_w=520, side_w=150, size=12)


def create_flow():
    """Step 10: Create."""
    return flow('l42-create-flow', [
        ('start', ['Create(device, capacity, framesInFlight)', 'the table\'s one way in']),
        ('if', ['the device lacks descriptor indexing?'], ['FeatureUnsupported', 'name SetDescriptorIndexing'], 'red', 'exit'),
        ('if', ['a capacity of 0?', 'an empty table'], ['InvalidArgument'], 'red', 'exit'),
        ('do', ['Lesson 41\'s slots, made with the capacity and the frames in flight']),
        ('do', ['the layout: binding 0, capacity combined image samplers,', 'the four binding flags, the UPDATE_AFTER_BIND_POOL layout flag']),
        ('do', ['the allocator: 1 set per pool,', 'capacity combined image samplers per set,', 'the UPDATE_AFTER_BIND pool flag']),
        ('end', ['the one set, allocated with a variable count of capacity', 'an error from the layout, the allocator or here', 'is returned as it is']),
    ], main_w=490, side_w=200, size=12)
