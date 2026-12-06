"""Lesson 50's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l50-route')
    boxes = [(150, ['Steps 1 to 6', 'asked, measured'], 'purple'), (76, ['Step 7', 'the file'], 'grey'),
             (96, ['Step 8', 'features'], 'blue'), (96, ['Step 9', 'usages'], 'blue'), (96, ['Step 10', 'limits'], 'blue'),
             (96, ['Step 11', 'the check'], 'green'), (70, ['Step 12', 'run'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def three_sets():
    """Step 1: one format, three sets of features."""
    s = Svg(760, 240, 'l50-sets')
    s.text(20, 22, 'one format, three answers: what it can do in each place a format is used', 13, INK, bold=True)
    s.box(250, 40, 260, 36, ['VK_FORMAT_R8G8B8_UNORM'], 'grey', 12, bold_first=True)
    for x, lines, col in ((20, ['optimalTilingFeatures', 'images of OPTIMAL tiling:', 'the driver\'s own layout', 'here: none'], 'blue'),
                          (270, ['linearTilingFeatures', 'images of LINEAR tiling:', 'rows the CPU can address', 'here: none'], 'amber'),
                          (520, ['bufferFeatures', 'vertex and texel buffers', 'of this format', 'here: UNIFORM_TEXEL_BUFFER,', 'VERTEX_BUFFER'], 'green')):
        s.arrow(380, 76, x + 110, 112)
        s.box(x, 114, 220, 96, lines, col, 11, bold_first=True)
    s.text(20, 232, 'Three bytes a texel: no image of it on the course\'s GPU, but a vertex buffer of it, yes (the terminal below).', 12, INK)
    return s.html()


def usage_table():
    """Step 2: what each usage needs."""
    s = Svg(760, 346, 'l50-usage')
    s.text(20, 22, 'an image\'s usage, and the format feature it needs with the image\'s tiling', 13, INK, bold=True)
    s.text(20, 46, 'usage', 12, SOFT, bold=True)
    s.text(250, 46, 'format feature', 12, SOFT, bold=True)
    s.text(552, 46, 'where Vulkan states it', 12, SOFT, bold=True)
    rows = (('TRANSFER_SRC', 'TRANSFER_SRC', 'vkCmdCopyImageToBuffer 01998'),
            ('TRANSFER_DST', 'TRANSFER_DST', 'vkCmdCopyBufferToImage 01997'),
            ('SAMPLED', 'SAMPLED_IMAGE', 'a view: 02274'),
            ('STORAGE', 'STORAGE_IMAGE', 'a view: 02275'),
            ('COLOR_ATTACHMENT', 'COLOR_ATTACHMENT', 'a view: 08931'),
            ('DEPTH_STENCIL_ATTACHMENT', 'DEPTH_STENCIL_ATTACHMENT', 'a view: 02277'),
            ('INPUT_ATTACHMENT', 'COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT', 'the table only'))
    y = 58
    for usage, feature, where in rows:
        lines = feature.split(' or ')
        h = 28 if len(lines) == 1 else 44
        if len(lines) == 2: lines = [lines[0] + ' or', lines[1]]
        s.box(20, y, 210, h, [usage], 'purple', 11)
        s.arrow(231, y + h / 2, 249, y + h / 2)
        s.box(250, y, 290, h, lines, 'blue', 11)
        s.text(552, y + h / 2 + 4, where, 11, INK)
        y += h + 8
    s.text(20, y + 14, 'The first two are the copy commands\' rules; the others are the specification\'s table, stated again at a view.', 12, INK)
    return s.html()


def bits():
    """Step 3: 32 bits and 64."""
    s = Svg(760, 210, 'l50-bits')
    s.text(20, 22, 'VkFormatFeatureFlags (Vulkan 1.0): 31 flags in 32 bits; VkFormatFeatureFlags2 (1.3): 64', 13, INK, bold=True)
    s.box(20, 40, 236, 34, ['bits 0 to 23: named in 1.3'], 'blue', 11)
    s.box(258, 40, 164, 34, ['bits 24 to 30: extensions\''], 'grey', 11)
    s.box(424, 40, 60, 34, ['bit 31'], 'green', 11)
    s.box(486, 40, 254, 34, ['bits 32 to 63: only in 1.3\'s'], 'green', 11)
    s.text(20, 98, 'bit 0 SAMPLED_IMAGE ... bit 23 COSITED_CHROMA_SAMPLES', 11, INK)
    s.text(258, 116, 'bit 29: ACCELERATION_STRUCTURE_VERTEX_BUFFER', 11, INK)
    s.text(424, 134, 'bit 31: STORAGE_READ_WITHOUT_FORMAT', 11, INK)
    s.text(424, 98, 'bit 31: never a 1.0 flag', 11, INK, bold=True)
    s.text(486, 152, 'bit 32: STORAGE_WRITE_WITHOUT_FORMAT', 11, INK)
    s.text(486, 168, 'bit 33: SAMPLED_IMAGE_DEPTH_COMPARISON', 11, INK)
    s.text(486, 184, 'bit 46: HOST_IMAGE_TRANSFER (an EXT)', 11, INK)
    s.text(20, 202, 'vkGetPhysicalDeviceFormatProperties2 with a VkFormatProperties3 gives all of them.', 12, INK)
    return s.html()


def problems_flow():
    """Step 9: ImageFormatProblems."""
    return flow('l50-problems', [
        ('start', ['ImageFormatProblems(desc, features)']),
        ('do', ['take the features of the image\'s own tiling']),
        ('if', ['none at all?', 'the format has nothing with this tiling'], ['one message: no image of it', 'can be made (02251)'], 'red', 'exit'),
        ('do', ['for each of the six usage bits, in order, that the image has:', 'TRANSFER_SRC, TRANSFER_DST, SAMPLED, STORAGE,',
                'COLOR_ATTACHMENT, DEPTH_STENCIL_ATTACHMENT:', 'if the features lack its feature, a message (the usage, the',
                'feature, the format, the tiling, the VUID); then the next bit']),
        ('if', ['an input attachment, and neither', 'COLOR_ATTACHMENT nor DEPTH_STENCIL_ATTACHMENT?'], ['a message: either', 'would do (the table)'], 'amber', 'join'),
        ('end', ['every message, in that order; empty: it can serve them all']),
    ], main_w=440, side_w=250, size=12).html()


def check_flow():
    """Step 11: CheckImageSupport."""
    return flow('l50-check', [
        ('start', ['CheckImageSupport(physical, desc)']),
        ('do', ['ask the format\'s features, and what the', 'image\'s usage needs of them (Step 9)']),
        ('if', ['any usage it cannot serve?', 'the format lacks a feature'], ['NotSupported, listing them'], 'red', 'exit'),
        ('do', ['ask the limits of this kind of image (Step 10)']),
        ('if', ['no limits?', 'no such kind of image (NotSupported)'], ['NotSupported: its message', 'and 02251; another error:', 'returned as it is'], 'red', 'exit'),
        ('do', ['compare the image with the limits (Step 10)']),
        ('if', ['past any limit?', 'the image goes past a limit'], ['NotSupported, listing them'], 'red', 'exit'),
        ('end', ['success: the device can make it']),
    ], main_w=440, side_w=250, size=12).html()
