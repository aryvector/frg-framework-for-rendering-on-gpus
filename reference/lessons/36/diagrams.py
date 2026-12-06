"""Lesson 36's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, GREEN = '#2D3748', '#718096', '#C53030', '#2F855A'


def route():
    s = Svg(760, 92, 'l36-route')
    s.box(10, 22, 150, 50, ['Steps 1 to 8', 'the loop, measured'], 'purple', 11, bold_first=True)
    s.arrow(161, 47, 171, 47)
    s.box(172, 22, 90, 50, ['Step 9', 'the files'], 'grey', 11, bold_first=True)
    s.arrow(263, 47, 273, 47)
    s.box(274, 22, 130, 50, ['Steps 10 to 13', 'choices and plan'], 'blue', 11, bold_first=True)
    s.arrow(405, 47, 415, 47)
    s.box(416, 22, 120, 50, ['Steps 14, 15', 'the swapchain'], 'blue', 11, bold_first=True)
    s.arrow(537, 47, 547, 47)
    s.box(548, 22, 110, 50, ['Steps 16 to 19', 'frames, handle'], 'blue', 11, bold_first=True)
    s.arrow(659, 47, 669, 47)
    s.box(670, 22, 80, 50, ['Step 20', '25 of 25'], 'green', 11, bold_first=True)
    return s.html()


def loop():
    """Step 1: the images go round between the program and the presentation engine."""
    s = Svg(760, 300, 'l36-loop')
    s.text(20, 22, 'one frame: an image is borrowed from the presentation engine, drawn into, and handed back', 13, INK, bold=True)
    s.box(20, 50, 220, 92, ['1 acquire', '`vkAcquireNextImageKHR`', 'gives an image index now;', 'signals a semaphore when the', 'engine has finished reading it'], 'amber', 12, bold_first=True)
    s.box(270, 50, 220, 92, ['2 draw', 'record into the frame\'s', 'command buffer; submit it,', 'waiting on that semaphore,', 'signalling a second one'], 'blue', 12, bold_first=True)
    s.box(520, 50, 220, 92, ['3 present', '`vkQueuePresentKHR`', 'waits on the second semaphore,', 'then hands the image back', 'to be shown'], 'green', 12, bold_first=True)
    s.arrow(241, 96, 268, 96)
    s.arrow(491, 96, 518, 96)
    s.path('M 630 143 L 630 176 L 130 176 L 130 145', arrow=True)
    s.text(380, 170, 'the image goes back into the engine\'s hands; a later acquire may return it again', 11, SOFT, 'middle')
    s.box(20, 196, 720, 58, ['The swapchain owns several images (3 here). At any moment some are the program\'s, being drawn into,',
                             'and the rest the presentation engine\'s: on the screen, waiting to be, or free. Which one an acquire',
                             'returns is the engine\'s choice, not the program\'s.'], 'grey', 12)
    s.text(20, 280, 'The two semaphores order the GPU\'s work; a fence per frame slot tells the CPU when it may reuse that slot.', 12, INK)
    return s.html()


def owners():
    """Step 4: what belongs to a frame slot and what to an image."""
    s = Svg(760, 268, 'l36-owners')
    s.text(20, 22, 'two frame slots, three images: who owns what', 13, INK, bold=True)
    s.box(20, 44, 330, 96, ['each frame slot (2): the CPU\'s side', 'a command pool and command buffer', 'an image-available semaphore', 'a fence, made signalled'], 'blue', 12, bold_first=True)
    s.box(410, 44, 330, 96, ['each swapchain image (3): the screen\'s side', 'the image and its view', 'a render-finished semaphore', ''], 'green', 12, bold_first=True)
    s.text(20, 166, 'Frame k uses slot k mod 2, and whichever image the acquire returns. The slot\'s fence says when its command', 12, INK)
    s.text(20, 186, 'buffer and semaphore are free again: the submit that used them has finished. Nothing in core Vulkan says when a', 12, INK)
    s.text(20, 206, 'present has finished waiting on its semaphore, except this: once its image is acquired again, and that acquire\'s', 12, INK)
    s.text(20, 226, 'semaphore waited on, it is done. So the semaphore the present waits on belongs to the image, and is signalled', 12, INK)
    s.text(20, 246, 'again only after the image has come back.', 12, INK)
    return s.html()


def chain():
    """Step 5: the after-acquire barrier, chained to the semaphore wait, and not."""
    s = Svg(760, 330, 'l36-chain')
    s.text(20, 22, 'the colour image\'s first barrier, with its source half COLOR_ATTACHMENT_OUTPUT (left) and NONE (right)', 13, INK, bold=True)
    for x0, ok in ((20, True), (400, False)):
        s.box(x0, 44, 340, 40, ['the presentation engine reads the image', '(the acquire returned already)'], 'amber', 11, bold_first=True)
        s.box(x0, 104, 340, 40, ['the acquire\'s semaphore is signalled', 'the read is done'], 'amber', 11, bold_first=True)
        s.box(x0, 164, 340, 40, ['the submit\'s wait: COLOR_ATTACHMENT_OUTPUT', 'that stage, and later ones, wait for the semaphore'], 'grey', 11, bold_first=True)
        if ok:
            s.box(x0, 224, 340, 40, ['the layout change, src COLOR_ATTACHMENT_OUTPUT', 'after the wait: chained to it'], 'green', 11, bold_first=True)
        else:
            s.box(x0, 224, 340, 40, ['the layout change, src NONE', 'waits for nothing: may run during the read'], 'red', 11, bold_first=True)
        s.arrow(x0 + 170, 85, x0 + 170, 102)
        s.arrow(x0 + 170, 145, x0 + 170, 162)
        s.arrow(x0 + 170, 205, x0 + 170, 222, dashed=not ok)
    s.text(20, 290, 'A layout change writes the image. Its source half says what it waits for. COLOR_ATTACHMENT_OUTPUT is the stage', 12, INK)
    s.text(20, 310, 'the semaphore is waited at, so the change waits for the semaphore; with NONE it waits for nothing (Lesson 26).', 12, INK)
    return s.html()


def depth():
    """Step 6: one depth image, two frames in flight."""
    s = Svg(760, 240, 'l36-depth')
    s.text(20, 22, 'one depth image serves every frame: the next frame\'s first write must wait for the last one\'s', 13, INK, bold=True)
    s.box(20, 50, 330, 64, ['frame 0, slot 0, on the GPU', 'clears and writes depth', 'at EARLY_ and LATE_FRAGMENT_TESTS'], 'blue', 12, bold_first=True)
    s.box(410, 50, 330, 64, ['frame 1, slot 1, recorded at once', 'its first barrier on the depth image:', 'UNDEFINED to DEPTH_ATTACHMENT_OPTIMAL'], 'blue', 12, bold_first=True)
    s.arrow(351, 82, 408, 82)
    s.text(380, 74, 'must wait', 11, RED, 'middle')
    s.text(20, 146, 'Frame 1 waits on its own slot\'s fence and its own acquire, neither of which says anything about frame 0\'s', 12, INK)
    s.text(20, 166, 'depth writes. Its depth barrier is a write too (a layout change), so its source half must name frame 0\'s writes:', 12, INK)
    s.text(20, 186, 'the fragment-test stages, and DEPTH_STENCIL_ATTACHMENT_WRITE. The colour image needs no such thing: each', 12, INK)
    s.text(20, 206, 'frame draws into a different image, or into the same one only after the presentation engine handed it back.', 12, INK)
    return s.html()


def present():
    """Step 7: the before-present barrier, as FRG's table has it and as the specification's note has it."""
    s = Svg(760, 320, 'l36-present')
    s.text(20, 22, 'the end of the frame: the image\'s last layout change, then the semaphore the present waits on', 13, INK, bold=True)
    for x0, frg in ((20, True), (400, False)):
        s.text(x0, 44, 'FRG\'s table (Lesson 26)' if frg else 'the specification\'s note', 12, INK, bold=True)
        s.box(x0, 56, 340, 40, ['the clear: COLOR_ATTACHMENT_OUTPUT writes', 'the frame\'s last drawing'], 'blue', 11, bold_first=True)
        s.box(x0, 116, 340, 40, ['the layout change to PRESENT_SRC_KHR', 'src: those writes; dst: ' + ('COLOR_ATTACHMENT_OUTPUT' if frg else 'NONE')], 'green', 11, bold_first=True)
        s.box(x0, 176, 340, 40, ['the render-finished semaphore', 'signalled at ALL_COMMANDS: after every command'], 'grey', 11, bold_first=True)
        s.box(x0, 236, 340, 40, ['the present', 'waits on the semaphore, then reads'], 'amber', 11, bold_first=True)
        s.arrow(x0 + 170, 97, x0 + 170, 114)
        s.arrow(x0 + 170, 157, x0 + 170, 174)
        s.arrow(x0 + 170, 217, x0 + 170, 234)
    s.text(20, 302, 'A signal at ALL_COMMANDS waits for the frame\'s every command; FRG\'s row is right with a narrower signal too.', 12, INK)
    return s.html()


def recreate():
    """Step 8: what the frame loop does with each answer."""
    return flow('l36-recreate', [
        ('start', ['BeginFrame', 'wait, acquire']),
        ('if', ['`VK_ERROR_OUT_OF_DATE_KHR`', 'the swapchain no longer fits the surface'], ['Error{NotSupported}: Recreate,', 'and skip this frame'], 'red', 'exit'),
        ('do', ['VK_SUCCESS or VK_SUBOPTIMAL_KHR', 'the image is usable: draw the frame']),
        ('if', ['EndFrame: the present says OUT_OF_DATE or SUBOPTIMAL', 'the frame was handed over all the same'], ['Error{NotSupported}:', 'Recreate before the next'], 'amber', 'exit'),
        ('end', ['the next frame', 'and Recreate on a 0 x 0 window is WindowMinimized: wait']),
    ], main_w=430, side_w=240, size=12)


def create_info():
    """Step 13: where the plan and the description land in the create-info."""
    s = Svg(760, 262, 'l36-create-info')
    s.text(20, 22, 'VkSwapchainCreateInfoKHR: the plan\'s choices, and the description\'s settings, field by field', 13, INK, bold=True)
    s.box(20, 44, 360, 170, ['from the plan', 'the image count, as a minimum', 'the format and its colour space', 'the extent',
                             'the transform', 'the composite alpha', 'the present mode', ''], 'blue', 12, bold_first=True)
    s.box(400, 44, 340, 170, ['from the description', 'your structures, linked into the chain', 'the flags, the array layers, the usage', 'shared by two or more queue families, or not',
                              'whether hidden pixels may be skipped', 'and the arguments: the surface,', 'the swapchain being replaced', ''], 'green', 12, bold_first=True)
    s.text(20, 238, 'minImageCount is a minimum: the driver may make more, so the real count comes from vkGetSwapchainImagesKHR.', 12, INK)
    return s.html()


def lifetimes():
    """Step 14: what is made from what, and the order they are destroyed in."""
    s = Svg(760, 170, 'l36-lifetimes')
    s.text(20, 22, 'made left to right; destroyed right to left', 13, INK, bold=True)
    names = [('Instance', 'Lesson 05'), ('Surface', 'the instance\'s child'), ('Device', 'can present to it'), ('Swapchain', 'on device and surface')]
    for k, (n, why) in enumerate(names):
        x = 20 + k * 185
        s.box(x, 44, 165, 50, [n, why], ['grey', 'amber', 'blue', 'green'][k], 12, bold_first=True)
        if k: s.arrow(x - 19, 69, x - 2, 69)
    s.text(20, 126, 'The swapchain goes before its surface, and the surface before the instance: vkDestroySurfaceKHR takes the', 12, INK)
    s.text(20, 146, 'instance, not the device. The device needed the surface only to choose a queue family that can present.', 12, INK)
    return s.html()


