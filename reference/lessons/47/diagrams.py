"""Lesson 47's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l47-route')
    s.box(10, 22, 170, 50, ['Steps 1 to 7', 'caches, measured'], 'purple', 11, bold_first=True)
    s.arrow(181, 47, 191, 47)
    s.box(192, 22, 86, 50, ['Step 8', 'the files'], 'grey', 11, bold_first=True)
    s.arrow(279, 47, 289, 47)
    s.box(290, 22, 96, 50, ['Step 9', 'the verdict'], 'blue', 11, bold_first=True)
    s.arrow(387, 47, 397, 47)
    s.box(398, 22, 96, 50, ['Step 10', 'Create'], 'blue', 11, bold_first=True)
    s.arrow(495, 47, 505, 47)
    s.box(506, 22, 76, 50, ['Step 11', 'save'], 'blue', 11, bold_first=True)
    s.arrow(583, 47, 593, 47)
    s.box(594, 22, 76, 50, ['Step 12', 'load'], 'blue', 11, bold_first=True)
    s.arrow(671, 47, 681, 47)
    s.box(682, 22, 70, 50, ['13, 14', 'SetCache'], 'green', 11, bold_first=True)
    return s.html()


def lifecycle():
    """Step 1: a program's two runs, and the file between them."""
    s = Svg(760, 292, 'l47-life')
    s.text(20, 22, 'two runs of one program, and the file between them', 13, INK, bold=True)
    s.text(20, 50, 'the first run', 12, INK, bold=True)
    s.box(20, 60, 200, 56, ['FromFile: no file yet', 'a Warning, and an empty cache'], 'amber', 11, bold_first=True)
    s.arrow(221, 88, 259, 88)
    s.box(260, 60, 220, 56, ['pipelines built through it', 'the driver may keep their code'], 'blue', 11, bold_first=True)
    s.arrow(481, 88, 519, 88)
    s.box(520, 60, 220, 56, ['SaveToFile at shutdown', 'header, then the driver\'s data'], 'blue', 11, bold_first=True)
    s.path('M630,117 L630,150', arrow=True)
    s.box(560, 152, 140, 34, ['the cache file'], 'grey', 11, bold_first=True)
    s.path('M560,169 L120,169 L120,220', arrow=True)
    s.text(20, 212, 'the second run', 12, INK, bold=True)
    s.box(20, 222, 200, 56, ['FromFile: the file is read', 'InspectCache says Usable'], 'green', 11, bold_first=True)
    s.arrow(221, 250, 259, 250)
    s.box(260, 222, 220, 56, ['the same pipelines', 'built through it'], 'blue', 11, bold_first=True)
    s.arrow(481, 250, 519, 250)
    s.box(520, 222, 220, 56, ['what the driver kept is reused', '(on the course\'s GPU: nothing)'], 'green', 11, bold_first=True)
    return s.html()


def header():
    """Step 3: the blob's first 32 bytes."""
    s = Svg(760, 200, 'l47-header')
    s.text(20, 22, 'a cache blob: a 32-byte header, then whatever the driver keeps (nothing, on the course\'s GPU)', 13, INK, bold=True)
    x, y, unit = 20, 46, 18.5          # one byte, in figure units
    parts = [(4, ['size', '32'], 'grey'), (4, ['version', '1'], 'grey'), (4, ['vendor', '0x10005'], 'blue'),
             (4, ['device', '0x0'], 'blue'), (16, ['pipelineCacheUUID, 16 bytes', '"25.2.8-0ubuntu0."'], 'amber')]
    at = 0
    for n, lines, col in parts:
        s.box(x + at * unit, y, n * unit, 50, lines, col, 11, bold_first=True, rx=0)
        s.text(x + at * unit + 2, y + 66, str(at), 10, SOFT)
        at += n
    s.text(x + 32 * unit - 2, y + 66, '32', 10, SOFT, 'end')
    s.box(x + 32 * unit + 8, y, 760 - 20 - (x + 32 * unit + 8), 50, ['driver\'s', 'data'], 'grey', 11, dashed=True, rx=0)
    s.text(20, 146, 'The last three fields are the device\'s own: VkPhysicalDeviceProperties vendorID, deviceID, pipelineCacheUUID.', 12, INK)
    s.text(20, 164, 'Here the UUID is the first 16 characters of the driver\'s version text: a new Mesa version makes every saved', 12, INK)
    s.text(20, 182, 'cache foreign. The values are the course\'s GPU\'s, measured.', 12, INK)
    return s.html()


def inspect_flow():
    """Step 9: InspectCache, a field at a time."""
    return flow('l47-inspect', [
        ('start', ['InspectCache(blob, device)']),
        ('if', ['fewer than 32 bytes?', 'not even a header'], ['TooSmall'], 'red', 'exit'),
        ('do', ['copy the five fields out of the first 32 bytes']),
        ('if', ['the header size differs?', 'another layout'], ['BadHeaderSize'], 'red', 'exit'),
        ('if', ['the header version differs?', 'another version'], ['BadVersion'], 'red', 'exit'),
        ('if', ['the vendor differs?', 'another manufacturer'], ['WrongVendor'], 'red', 'exit'),
        ('if', ['the device differs?', 'another model'], ['WrongDevice'], 'red', 'exit'),
        ('if', ['any of the 16 UUID bytes differs?', 'another driver version'], ['WrongUuid'], 'red', 'exit'),
        ('end', ['Usable']),
    ], main_w=420, side_w=200, size=13).html()


def create_flow():
    """Step 10: Create, one call to Vulkan and one way to fail."""
    return flow('l47-create', [
        ('start', ['PipelineCache::Create(device, flags)']),
        ('do', ['MakePipelineCacheCreateInfo(empty span, flags)', 'no initial data: the cache starts empty']),
        ('do', ['vkCreatePipelineCache with the device\'s handle']),
        ('if', ['the result is negative?', 'Vulkan made no cache'], ['Error, logged once:', 'VulkanCallFailed'], 'red', 'exit'),
        ('do', ['the handle into its UniqueHandle, with CacheDeleter{device}', 'the device\'s handle into device_ as well']),
        ('end', ['the cache; when its owner goes,', 'the deleter destroys it']),
    ], main_w=490, side_w=200, size=13).html()


def fromfile_flow():
    """Step 12: FromFile never fails because of the file."""
    return flow('l47-fromfile', [
        ('start', ['PipelineCache::FromFile(device, path)']),
        ('if', ['the file did not open?', 'missing, or not readable'], ['Warning: does not exist yet,', 'or could not be read', 'then an empty cache'], 'amber', 'exit'),
        ('do', ['read every byte']),
        ('if', ['not this device\'s?', 'InspectCache against this device\'s header'],
         ['Warning: the verdict\'s reason', 'then an empty cache'], 'amber', 'exit'),
        ('if', ['the driver refused the bytes?', 'a cache made from them failed'], ['Warning: refused', 'then an empty cache'], 'amber', 'exit'),
        ('end', ['Info: loaded, with the size; the cache']),
    ], main_w=420, side_w=230, size=13).html()


def save_flow():
    """Step 11: SaveToFile, every failure the same way out."""
    return flow('l47-save', [
        ('start', ['PipelineCache::SaveToFile(path)']),
        ('if', ['asking how many bytes failed?', 'the first call'], ['Error, logged once:', 'VulkanCallFailed'], 'red', 'exit'),
        ('do', ['make room for that many']),
        ('if', ['asking for the bytes failed?', 'the second call'], ['Error, logged once:', 'VulkanCallFailed'], 'red', 'exit'),
        ('if', ['the file did not open, or the write failed?', 'opened as binary'], ['Error, logged once:', 'FileNotFound'], 'red', 'exit'),
        ('end', ['Info: saved, with the size']),
    ], main_w=490, side_w=200, size=13).html()
