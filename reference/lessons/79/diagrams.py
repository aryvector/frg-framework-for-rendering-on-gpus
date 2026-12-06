"""Lesson 79's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l79-route')
    boxes = [(130, ['Steps 1 to 5', 'sharing, measured'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (95, ['Step 7', 'what it shares'], 'blue'), (85, ['Step 8', 'the rules'], 'blue'),
             (75, ['Step 9', 'export'], 'green'), (75, ['Step 10', 'import'], 'green'),
             (90, ['Step 11', 'Windows'], 'green'), (70, ['Step 12', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def share():
    """Steps 1 and 3: one allocation, two devices, two processes (renders/make.out 19-33)."""
    s = Svg(760, 250, 'l79-share')
    s.text(20, 18, 'the exporting process', 12, INK, bold=True)
    s.text(430, 18, 'the importing process', 12, INK, bold=True)
    s.box(20, 30, 310, 40, ['its device: a buffer made for OPAQUE_FD,', 'memory allocated for export'], 'blue', 12)
    s.box(20, 82, 310, 40, ['vkGetMemoryFdKHR: a file descriptor'], 'blue', 12)
    s.box(430, 30, 310, 40, ['its own instance and device'], 'green', 12)
    s.box(430, 82, 310, 40, ['vkAllocateMemory with', 'VkImportMemoryFdInfoKHR: the same memory'], 'green', 12)
    s.arrow(175, 70, 175, 81)
    s.arrow(585, 70, 585, 81)
    s.arrow(331, 102, 429, 102)
    s.text(380, 96, 'the fd', 11, INK, 'middle')
    s.box(20, 140, 720, 44, ['one allocation, 1024 bytes: the exporter wrote the values 1 to 256, the importer read them;',
                             'the importer wrote 1000 into word 1, the exporter read it: every access the CPU\'s, mapped'], 'amber', 12)
    s.arrow(175, 123, 175, 139)
    s.arrow(585, 123, 585, 139)
    s.text(20, 210, 'here the fd crossed by fork(): the child process starts with the parent\'s descriptors', 12, INK)
    s.text(20, 230, 'the exporter read word 1 after waitpid() saw the child end: CPU accesses, ordered on the CPU', 12, INK)
    return s.html()


def travels():
    """Steps 4 and 8: what goes with the file descriptor, and why."""
    s = Svg(760, 230, 'l79-travels')
    s.text(20, 18, 'ExportedMemory: the handle, and what an importer cannot learn from it', 12, INK, bold=True)
    rows = [('fd', 'a reference to the memory; taken by the first import that succeeds'),
            ('handleType', 'OPAQUE_FD: what kind of handle the fd is'),
            ('allocationSize', 'the import must use it (01742); half of it was accepted, and wrong'),
            ('memoryTypeIndex', 'the import must use it (01742); the fd cannot be asked (00674)'),
            ('ids: deviceUUID, driverUUID', 'for OPAQUE_FD both "Must match" the importer\'s')]
    for k, (name, why) in enumerate(rows):
        y = 30 + k * 38
        s.box(20, y, 210, 32, [name], 'blue', 12, bold_first=True)
        s.box(240, y, 500, 32, [why], 'grey', 12)
    return s.html()


def import_flow():
    """Step 10: ImportMemoryFd."""
    return flow('l79-import', [
        ('start', ['an ExportedMemory, and the importing buffer\'s handle types']),
        ('do', ['ValidateMemoryImport: this device\'s identifiers,', 'the exporter\'s size and type']),
        ('if', ['any problem'], ['InvalidArgument; nothing imported,', 'the fd still the caller\'s'], 'red', 'exit'),
        ('do', ['vkAllocateMemory with VkImportMemoryFdInfoKHR,', 'the exporter\'s size and type']),
        ('if', ['it failed'], ['VulkanCallFailed;', 'the fd still the caller\'s'], 'red', 'exit'),
        ('end', ['the memory; exported.fd set to -1: Vulkan\'s now']),
    ], main_w=430, side_w=250, size=12).html()
