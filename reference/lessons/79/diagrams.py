"""Lesson 79's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
IMPORT_INFO = 'VkImportMemoryWin32' + 'HandleInfoKHR'


def route():
    s = Svg(760, 92, 'l79-route')
    boxes = [(130, ['Steps 1 to 5', 'sharing, measured'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (95, ['Step 7', 'what it shares'], 'blue'), (85, ['Step 8', 'the rules'], 'blue'),
             (75, ['Step 9', 'exportable'], 'green'), (75, ['Step 10', 'fd import'], 'green'),
             (90, ['Step 11', 'NT handle'], 'green'), (70, ['Step 12', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def share():
    """Steps 1 and 3: one allocation, two devices, each on its own instance (renders/make.out 32-38)."""
    s = Svg(760, 250, 'l79-share')
    s.text(20, 18, 'device A, the exporter', 12, INK, bold=True)
    s.text(430, 18, 'device B, the importer', 12, INK, bold=True)
    s.box(20, 30, 310, 40, ['a buffer made for OPAQUE_WIN32,', 'memory allocated for export'], 'blue', 12)
    s.box(20, 82, 310, 40, ['vkGetMemoryWin32HandleKHR: an NT handle'], 'blue', 12)
    s.box(430, 30, 310, 40, ['its own instance and device'], 'green', 12)
    s.box(430, 82, 310, 40, [IMPORT_INFO + ' in', 'vkAllocateMemory: the same memory'], 'green', 12)
    s.arrow(175, 70, 175, 81)
    s.arrow(585, 70, 585, 81)
    s.arrow(331, 102, 429, 102)
    s.text(380, 96, 'the handle', 11, INK, 'middle')
    s.box(20, 140, 720, 44, ['one allocation, 1024 bytes: A\'s GPU wrote the values 1 to 256, B\'s GPU read them;',
                             'B\'s GPU wrote 1000 into word 1, A\'s GPU read it: every access a GPU copy, none mapped'], 'amber', 12)
    s.arrow(175, 123, 175, 139)
    s.arrow(585, 123, 585, 139)
    s.text(20, 210, 'here both devices are in one process: the handle passed as a value, closed right after the import', 12, INK)
    s.text(20, 230, 'each device\'s work waited for on the CPU before the other\'s began: that wait orders the two', 12, INK)
    return s.html()


def travels():
    """Steps 4 and 8: what goes with the handle, and why."""
    s = Svg(760, 230, 'l79-travels')
    s.text(20, 18, 'ExportedMemory: the handle, and what an importer cannot learn from it', 12, INK, bold=True)
    rows = [('win32Handle (or fd)', 'a reference to the memory; an NT handle stays the caller\'s, to close'),
            ('handleType', 'OPAQUE_WIN32: what kind of handle it is'),
            ('allocationSize', 'the import must use it (01743); half of it was accepted, and wrong'),
            ('memoryTypeIndex', 'the import must use it (01743); the handle is not to be asked (00666)'),
            ('ids: deviceUUID, driverUUID', 'for OPAQUE_WIN32 both "Must match" the importer\'s')]
    for k, (name, why) in enumerate(rows):
        y = 30 + k * 38
        s.box(20, y, 210, 32, [name], 'blue', 12, bold_first=True)
        s.box(240, y, 500, 32, [why], 'grey', 12)
    return s.html()


def import_flow():
    """Step 11: ImportMemoryWin32."""
    return flow('l79-import', [
        ('start', ['an ExportedMemory, and the importing buffer\'s handle types']),
        ('do', ['ValidateMemoryImport: this device\'s identifiers,', 'the exporter\'s size and type']),
        ('if', ['any problem'], ['InvalidArgument; nothing imported,', 'the handle still the caller\'s'], 'red', 'exit'),
        ('do', ['vkAllocateMemory with ' + IMPORT_INFO + ',', 'the exporter\'s size and type']),
        ('if', ['it failed'], ['VulkanCallFailed;', 'the handle still the caller\'s'], 'red', 'exit'),
        ('end', ['the memory; the handle still the caller\'s, to close']),
    ], main_w=430, side_w=250, size=12).html()
