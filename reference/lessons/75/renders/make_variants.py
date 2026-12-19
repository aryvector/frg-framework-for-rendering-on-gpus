#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py            every patch, after removing the old ones
    python3 make_variants.py NAME...    only those, leaving the others as they are

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Orrery.cpp'; AH = 'Orrery.hpp'; AV = 'Shaders/orrery.vert'; AT = 'Shaders/trail.vert'; AF = 'Shaders/orrery.frag'
B = 'Soup.cpp'; BH = 'Soup.hpp'; BC = 'Shaders/soup.comp'; BV = 'Shaders/soup.vert'; BF = 'Shaders/soup.frag'

WALK = '        node = node.next;\n'
BODY = '    body = unpackUint2x32(uint64_t(node));\n'
BODIES_RANGE = ('        .SetCullMode(Pipelines::CullMode::None)\n'
                '        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push))\n')
BODIES_PUSH = 'vkCmdPushConstants(cb, bodies_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push), &push);'

# name: (topic, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # App A. Lesson 75: the chain, the addresses, the features.
    'a01-pool-order': ('75', 'the walk takes the node after this one in the pool (address + 32), not the one next names', [
        (AV, WALK, '        node = Node(uint64_t(node) + 32ul);\n'),
        (AT, WALK, '        node = Node(uint64_t(node) + 32ul);\n')]),
    'a02-next-is-slot': ('75', 'each node\'s next written as the next body\'s slot number, not its address', [
        (A, 'const VkDeviceAddress next = k + 1u < kBodies ? pool + kChain[k + 1u].slot * sizeof(Node) : 0u;',
            'const VkDeviceAddress next = k + 1u < kBodies ? kChain[k + 1u].slot : 0u;')]),
    'a03-head-is-pool': ('75', 'the head pushed as the pool\'s own address, slot 0, not the sun\'s slot 5', [
        (A, 'head_ = pool + kChain[0].slot * sizeof(Node);', 'head_ = pool;')]),
    'a04-colour-not-by-address': ('75', 'the colour handed down from the vertex shaders; the fragment shader reads no address', [
        (AV, BODY, '    body = uvec2(node.colour, 0u);\n'),
        (AT, BODY, '    body = uvec2(node.colour, 0u);\n'),
        (AF, '    Node node = Node(packUint2x32(body));\n    target = vec4(mix(unpackUnorm4x8(node.colour).rgb, kSky, fade), 1.0);',
             '    target = vec4(mix(unpackUnorm4x8(body.x).rgb, kSky, fade), 1.0);')]),
    'a05-const-reference': ('75', 'the fragment shader\'s reference declared const', [
        (AF, '    Node node = Node(packUint2x32(body));', '    const Node node = Node(packUint2x32(body));')]),
    'a06-colour-as-written': ('75', 'each colour stored as 0xRRGGBB as it is, not as the bytes red, green, blue', [
        (A, 'b.speed, Packed(b.colour), 0u};', 'b.speed, b.colour, 0u};')]),
    'a07-no-address-usage': ('75', 'the pool made without SHADER_DEVICE_ADDRESS usage', [
        (A, '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)',
            '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)')]),
    'a08-no-address-feature': ('75', 'the device made without the bufferDeviceAddress feature', [
        (A, 'features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)\n                 .Require(',
            'features.Require(')]),
    'a09-no-int64': ('75', 'the device made without the shaderInt64 feature', [
        (A, '\n                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);', ';')]),
    'a10-push-head-second': ('75', 'the C++ push block with the size first and the head after it; the shaders read the head at 0', [
        (AH, '        VkDeviceAddress head;      ///< the first body\'s node\n        float           size[2];   ///< the target\'s width and height\n',
             '        float           size[2];   ///< the target\'s width and height\n        VkDeviceAddress head;      ///< the first body\'s node\n'),
        (A, 'const Push push{head_, {static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight())},',
            'const Push push{{static_cast<float>(TargetWidth()), static_cast<float>(TargetHeight())}, head_,')]),
    # Lesson 21: the push-constant range, and what is pushed.
    'a11-time-not-pushed': ('21', 'the time pushed as 0 every frame, not the frame\'s index', [
        (A, '                    static_cast<float>(frame.Index()), trail_};', '                    0.f, trail_};')]),
    'a12-no-push-range': ('21', 'the bodies\' pipeline made without its push-constant range', [
        (A, BODIES_RANGE, '        .SetCullMode(Pipelines::CullMode::None)\n')]),
    'a13-range-fragment': ('21', 'the bodies\' range, and their push, for the fragment stage, not the vertex stage', [
        (A, BODIES_RANGE, '        .SetCullMode(Pipelines::CullMode::None)\n'
                          '        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Push))\n'),
        (A, BODIES_PUSH, BODIES_PUSH.replace('VERTEX', 'FRAGMENT'))]),
    'a14-range-of-an-address': ('21', 'the bodies\' range 8 bytes, an address\'s size, not the block\'s 24', [
        (A, BODIES_RANGE, '        .SetCullMode(Pipelines::CullMode::None)\n'
                          '        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(VkDeviceAddress))\n')]),
    # Lesson 45: four samples a pixel, resolved.
    'a15-one-sample': ('45', 'no samples image: everything drawn straight into the target, one sample a pixel', [
        (A, '        {"samples", [&] { return MakeSamples(); }},\n', ''),
        (A, '                        .SetSampleCount(samples_)\n', ''),
        (A, '        .SetSampleCount(samples_)\n', ''),
        (A, '    Resources::TransitionImage(cb, samplesImage_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', ''),
        (A, '    const VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(\n'
            '        samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());\n',
            '    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};\n'
            '    colour.imageView   = frame.Target().View();\n'
            '    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n'
            '    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;\n'
            '    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;\n'
            '    colour.clearValue.color = Common::Colour::FromHex(kSky).AsClearColor();\n')]),
    'a16-pipelines-one-sample': ('45', 'the samples image has 4 samples, the pipelines are made for 1', [
        (A, '                        .SetSampleCount(samples_)\n', ''),
        (A, '        .SetSampleCount(samples_)\n', '')]),
    'a17-no-resolve': ('45', 'the samples never resolved into the target (resolve mode NONE)', [
        (A, 'samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());',
            'samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor(),\n'
            '        VK_RESOLVE_MODE_NONE);')]),
    # The trails (the topic again: a walk for another time).
    'a18-trails-from-instance-0': ('75', 'the trails drawn as instances 0 to 3, not 1 to 4', [
        (A, 'vkCmdDraw(cb, trail_, kBodies - 1u, 0u, 1u);', 'vkCmdDraw(cb, trail_, kBodies - 1u, 0u, 0u);')]),
    'a20-default-culling': ('21', 'the bodies\' pipeline with the builder\'s default culling: back faces culled', [
        (A, '        .SetCullMode(Pipelines::CullMode::None)\n', '')]),
    'a21-not-flat': ('75', 'the fragment shader\'s input body not flat', [
        (AF, 'layout(location = 0) flat in uvec2 body;', 'layout(location = 0) in uvec2 body;')]),
    'a22-not-cleared': ('none: the frame', 'the samples image loaded, not cleared, when the rendering begins', [
        (A, '    const VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(\n'
            '        samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());\n',
            '    VkRenderingAttachmentInfo colour = Rasterizer::MakeResolvingColorAttachment(\n'
            '        samplesImage_->View(), frame.Target().View(), Common::Colour::FromHex(kSky).AsClearColor());\n'
            '    colour.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;\n')]),
    'a19-trail-at-one-time': ('75', 'every point of a trail walked at the frame\'s own time, not j frames ago', [
        (AT, '    const float time = push.time - ago;', '    const float time = push.time;')]),

    # App B. Lesson 75: two addresses into one buffer.
    'b01-colours-at-start': ('75', 'the colours\' address the soup\'s own, without the colours\' offset', [
        (B, '    colours_   = base + kColourOffset;', '    colours_   = base;')]),
    'b02-colours-12-bytes': ('75', 'the colours written as 3 floats each, 12 bytes; the shader reads a vec4, 16', [
        (B, '    std::vector<float> colours(4u * kParticles);', '    std::vector<float> colours(3u * kParticles);'),
        (B, '            colours[4u * i]      = c.r * dim;\n            colours[4u * i + 1u] = c.g * dim;\n'
            '            colours[4u * i + 2u] = c.b * dim;\n            colours[4u * i + 3u] = 1.f;\n',
            '            colours[3u * i]      = c.r * dim;\n            colours[3u * i + 1u] = c.g * dim;\n'
            '            colours[3u * i + 2u] = c.b * dim;\n')]),
    'b03-references-pushed': ('75', 'the push block holds the two Positions references themselves; no cast', [
        (BC, '    uint64_t read;      // the positions the frame before wrote\n    uint64_t written;   // the positions this frame writes\n',
             '    Positions read;      // the positions the frame before wrote\n    Positions written;   // the positions this frame writes\n'),
        (BC, '    Positions read = Positions(move.read);\n    Positions written = Positions(move.written);\n',
             '    Positions read = move.read;\n    Positions written = move.written;\n')]),
    'b04-time-of-the-frame': ('75', 'the compute shader pushed the frame\'s index as the time, not the index + 1', [
        (B, 'const Move move{read, written, static_cast<float>(frame.Index() + 1u), follow_};',
            'const Move move{read, written, static_cast<float>(frame.Index()), follow_};')]),
    'b05-no-address-usage': ('75', 'the soup made without SHADER_DEVICE_ADDRESS usage', [
        (B, '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)',
            '.AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)')]),
    # Lesson 37: the ring.
    'b06-in-place': ('37', 'the frame writes the positions it reads: both addresses SlotFor(frame)', [
        (B, 'const VkDeviceAddress written = positions_[ring_.SlotFor(frame.Index() + 1u)];',
            'const VkDeviceAddress written = positions_[ring_.SlotFor(frame.Index())];')]),
    'b07-ring-of-one': ('37', 'a FrameRing of 1: frame and frame + 1 get the same slot', [
        (BH, 'FRG::Presentation::FrameRing            ring_{2u};', 'FRG::Presentation::FrameRing            ring_{1u};')]),
    'b08-draw-what-was-read': ('37', 'the points drawn from the positions the frame read, not the ones it wrote', [
        (B, 'const Draw draw{written, colours_,', 'const Draw draw{read, colours_,')]),
    'b09-no-barrier': ('26', 'no barrier between the compute shader\'s writes and the vertex shader\'s reads', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'b14-not-cleared': ('none: the frame', 'the target loaded, not cleared, when the rendering begins', [
        (B, '    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;', '    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_LOAD;')]),
    # The padding: the buffer's own address need not be a multiple of 16 (on an AMD RX 9070 XT, a build-input buffer
    # in the framework's tests came at one ending ...6cc).
    'a23-pool-not-rounded': ('75', "the nodes at the buffer's own address, not rounded up to a multiple of 16", [
        (A, '    const VkDeviceAddress pool = (first + 15u) / 16u * 16u;', '    const VkDeviceAddress pool = first;')]),
    'a24-nodes-written-at-0': ('75', "the nodes written at the buffer's byte 0, while the addresses count from the rounded one", [
        (A, 'std::span(nodes)), pool - first);', 'std::span(nodes)));')]),
    'b16-soup-not-rounded': ('75', "the soup at the buffer's own address, not rounded up to a multiple of 16", [
        (B, '    const VkDeviceAddress base = (first + 15u) / 16u * 16u;', '    const VkDeviceAddress base = first;')]),
    'b17-soup-written-at-0': ('75', "the soup written from the buffer's byte 0, while the addresses count from the rounded one", [
        (B, 'std::span(start)), at);', 'std::span(start)), 0u);'),
        (B, 'std::span(colours)), at + kColourOffset);', 'std::span(colours)), kColourOffset);')]),
    'b15-strand-angle-in-integers': ('none: the README\'s path', 'a strand\'s angle from s / 64 in integers: every head on strand 0\'s path', [
        (BC, '    const float a = kTau * float(s) / float(kStrands);', '    const float a = kTau * float(s / kStrands);')]),
    # Lesson 23: points.
    'b10-no-point-size': ('23', 'the vertex shader writes no gl_PointSize', [
        (BV, '    gl_PointSize = j == 0u ? 9.0 : 4.0;\n', '')]),
    'b11-one-size': ('23', 'every point size 4, the heads too', [
        (BV, '    gl_PointSize = j == 0u ? 9.0 : 4.0;', '    gl_PointSize = 4.0;')]),
    'b12-square-points': ('23', 'no discard: every point drawn as its whole square', [
        (BF, '    if (length(gl_PointCoord - vec2(0.5)) > 0.5) discard;\n', '')]),
    'b13-no-large-points': ('23', 'the device made without the largePoints feature', [
        (B, '             features.Require(&VkPhysicalDeviceFeatures::largePoints);\n', '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    only = sys.argv[1:]
    if not only:
        for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    for name, (topic, words, edits) in VARIANTS.items():
        if only and name not in only: continue
        src = finals[name[0]] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: ' + (f'Lesson {topic}' if topic.isdigit() else topic) + '\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(only) if only else len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
