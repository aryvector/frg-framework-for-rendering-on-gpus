"""Lesson 32's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def route():
    s = Svg(760, 92, 'l32-route')
    boxes = [(180, ['Steps 1 to 8', 'three ways, measured'], 'purple'), (90, ['Step 9', 'one file'], 'grey'),
             (118, ['Steps 10 to 12', 'dynamic offsets'], 'blue'), (84, ['Steps 13, 14', 'push'], 'blue'),
             (84, ['Steps 15, 16', 'copies'], 'blue'), (64, ['Step 17', 'tests'], 'green')]
    x = 10
    for n, (w, lines, col) in enumerate(boxes):
        s.box(x, 22, w, 50, lines, col, 11, bold_first=True)
        if n + 1 < len(boxes):
            s.arrow(x + w + 1, 47, x + w + 22, 47)
        x += w + 24
    return s.html()


def three():
    """A written set, and the three other ways of this lesson, side by side."""
    s = Svg(760, 250, 'l32-three')
    s.text(20, 22, 'four ways a shader is given a buffer: what is made, and where the buffer is named', 13, INK, bold=True)
    rows = [('a written set (Lesson 31)', 'a set from a pool, written', 'when the set is written', 'grey'),
            ('a dynamic offset', 'one set, written once', 'its slice: at each bind', 'blue'),
            ('a push descriptor', 'no set, no pool', 'in the command buffer', 'amber'),
            ('a copy', 'a second set', 'copied from the first set', 'green')]
    s.text(20, 52, 'the way', 12, INK, bold=True)
    s.text(270, 52, 'what is made', 12, INK, bold=True)
    s.text(500, 52, 'where the buffer is named', 12, INK, bold=True)
    for i, (way, made, named, col) in enumerate(rows):
        y = 62 + i * 44
        s.box(20, y, 230, 36, [way], col, 12)
        s.box(270, y, 210, 36, [made], 'grey', 12)
        s.box(500, y, 240, 36, [named], 'grey', 12)
    return s.html()


def slices():
    """One descriptor's range, moved along a buffer by the dynamic offset of each bind."""
    s = Svg(760, 230, 'l32-slices')
    s.text(20, 22, 'one set: offset 0 and range 1024 written once; each bind adds its dynamic offset', 13, INK, bold=True)
    s.text(20, 56, 'the buffer, 8192 bytes', 12, INK)
    for k in range(8):
        x = 20 + k * 90
        col = 'amber' if k in (2, 6) else 'grey'
        s.box(x, 66, 86, 34, [f'{k * 1024}'], col, 11)
    s.box(20, 130, 250, 44, ['bind 1: dynamic offset 2048', 'fill.comp writes bytes 2048 to 3071'], 'blue', 11, bold_first=True)
    s.box(470, 130, 270, 44, ['bind 2: dynamic offset 6144', 'fill.comp writes bytes 6144 to 7167'], 'blue', 11, bold_first=True)
    s.arrow(222, 129, 222, 101)
    s.arrow(582, 129, 582, 101)
    s.text(20, 204, 'The effective offset is the written offset (0) plus the dynamic one; the range stays the written 1024.', 12, INK)
    return s.html()


def order():
    """Which offset goes to which descriptor: by binding number, then element."""
    s = Svg(760, 200, 'l32-order')
    s.text(20, 22, 'dynamic bindings declared as binding 5 (2 elements), then binding 0: offsets go by number', 13, INK, bold=True)
    labels = [('offset 0', 'binding 0', 'uniform, 256'), ('offset 1', 'binding 5, element 0', 'storage, 64'),
              ('offset 2', 'binding 5, element 1', 'storage, 64')]
    for i, (o, b, a) in enumerate(labels):
        x = 20 + i * 245
        s.box(x, 44, 230, 70, [o, b, 'alignment: ' + a], 'blue', 12, bold_first=True)
    s.text(20, 146, 'pDynamicOffsets is read in this order whatever order the bindings were added in. Each offset is', 12, INK)
    s.text(20, 166, 'checked against the alignment of its own binding\'s type: 256 for a uniform buffer and 64 for a', 12, INK)
    s.text(20, 186, 'storage buffer, in the test; 16 for both on the course\'s GPU.', 12, INK)
    return s.html()


def push():
    """What a push does instead of a set."""
    s = Svg(760, 210, 'l32-push')
    s.text(20, 22, 'a written set against a push: the same VkWriteDescriptorSet list, a different destination', 13, INK, bold=True)
    s.box(20, 46, 200, 48, ['the writes', 'one per binding'], 'grey', 12, bold_first=True)
    s.box(300, 40, 200, 30, ['vkUpdateDescriptorSets'], 'blue', 12)
    s.box(560, 40, 180, 30, ['a set, then bound'], 'blue', 12)
    s.box(300, 86, 200, 30, ['vkCmdPushDescriptorSetKHR'], 'amber', 12)
    s.box(560, 86, 180, 30, ['the command buffer'], 'amber', 12)
    s.arrow(221, 62, 298, 55)
    s.arrow(221, 78, 298, 101)
    s.arrow(501, 55, 558, 55)
    s.arrow(501, 101, 558, 101)
    s.text(20, 146, 'A push needs a set layout made with PUSH_DESCRIPTOR_BIT, at most one in a pipeline layout, and', 12, INK)
    s.text(20, 166, 'names the set number; each write\'s dstSet is ignored. It is an extension\'s command, found with', 12, INK)
    s.text(20, 186, 'vkGetDeviceProcAddr: on the course\'s GPU, null on a device made without VK_KHR_push_descriptor.', 12, INK)
    return s.html()


def copy():
    """A copy from set A to set B, and the rules it keeps."""
    s = Svg(760, 190, 'l32-copy')
    s.text(20, 22, 'one VkCopyDescriptorSet: count descriptors from (set, binding, element) to (set, binding, element)', 13, INK, bold=True)
    s.box(20, 46, 250, 70, ['set A, binding 0', 'written: the buffer, bytes 4096', 'to 5119'], 'green', 12, bold_first=True)
    s.box(490, 46, 250, 70, ['set B, binding 0', 'never written; after the copy,', "A's descriptor"], 'green', 12, bold_first=True)
    s.arrow(271, 81, 488, 81)
    s.text(300, 72, 'vkUpdateDescriptorSets', 11, SOFT)
    s.text(300, 102, '0 writes, 1 copy', 11, SOFT)
    s.text(20, 150, 'Both bindings of the same type (VUID 02632), both ranges within their bindings, no SAMPLER binding\'s', 12, INK)
    s.text(20, 170, 'immutable sampler replaced (02753), and within one set the two ranges apart (00349).', 12, INK)
    return s.html()


def validate_offsets():
    """ValidateDynamicOffsets, as Step 11 writes it."""
    return flow('l32-offsets', [
        ('start', ['ValidateDynamicOffsets', 'the offsets of one bind of one set']),
        ('if', ['not one offset per dynamic descriptor?', 'too many, or too few'],
         ['one message, 00359,', 'and stop: no offset can', 'be paired with a binding'], 'red', 'exit'),
        ('do', ['the dynamic bindings, sorted by binding number', 'each element takes the next offset']),
        ('do', ['each offset against its own type\'s alignment', 'uniform: 01971; storage: 01972']),
        ('end', ['one message per misaligned offset', 'naming its index, binding and element']),
    ], main_w=440, side_w=250, size=12)


def push_steps():
    """PushDescriptors, as Step 14 writes it: the pointer, then the writes, then the push."""
    return flow('l32-push-steps', [
        ('start', ['PushDescriptors',
                   'ask the device for the push command, by name']),
        ('if', ['the device has no such command?', 'it was made without the extension'],
         ['FeatureUnsupported, naming', 'VK_KHR_push_descriptor and', 'AddRequiredExtension; logged'], 'red', 'exit'),
        ('do', ['the writer\'s writes, as Vulkan reads them', 'with no set: a push ignores it']),
        ('if', ['no writes?', 'a push takes at least one write'],
         ['InvalidArgument, naming', 'descriptorWriteCount-arraylength;', 'logged; nothing recorded'], 'red', 'exit'),
        ('end', ['the push, recorded into the command buffer', 'at the set number given; success']),
    ], main_w=440, side_w=250, size=12)


def validate_copy():
    """ValidateDescriptorCopy, as Step 15 writes it."""
    return flow('l32-validate-copy', [
        ('start', ['ValidateDescriptorCopy', 'find the source and the destination binding']),
        ('if', ['a binding missing or of count 0, or a copy of 0?', 'nothing to compare against'],
         ['00345 or 12533 for the source,', '00347 or 12534 for the', 'destination, a copy of none;', 'return them'],
         'red', 'exit'),
        ('do', ['a range past the end of its binding: 00346, 00348', 'types differ: 02632',
                'a SAMPLER destination with immutable samplers: 02753']),
        ('if', ['one set, one binding, and the ranges meet?', 'an element in both ranges'],
         ['00349, which the layer', '(1.4.357) did not report'], 'red', 'join'),
        ('end', ['return the messages', 'empty: the copy fits']),
    ], main_w=440, side_w=250, size=12)


def max_push():
    """MaxPushDescriptors, as Step 13 writes it: the extension first, then the limit through the chain."""
    return flow('l32-max-push', [
        ('start', ['MaxPushDescriptors', 'the physical device\'s extensions, listed']),
        ('if', ['VK_KHR_push_descriptor not among them?', 'its structure may not be chained'],
         ['0: no push set layout', 'with a descriptor fits'], 'red', 'exit'),
        ('do', ['the extension\'s properties structure,', 'chained to the general properties query']),
        ('end', ['its maxPushDescriptors', 'at least 32 where the extension is']),
    ], main_w=440, side_w=250, size=12)
