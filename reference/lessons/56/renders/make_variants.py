#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong.
Every edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not
written. It reads the answer and the maintainer's unmark.py, so it does not ship (renders/.noship)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'
# name: (topic, words, [(file under Source/, old, new), ...])
A = 'Postcard.cpp'; AS = 'Shaders/postcard.comp'; B = 'Life.cpp'; BS = 'Shaders/life.comp'
VARIANTS = {
    'a01-groups-rounded-down': ('56', 'the group count rounded down on x and y: 60 x 40, not 61 x 41', [
        (A, 'groups_ = Pipelines::DispatchFor({kCardWidth, kCardHeight, 1u}, {kGroup, kGroup, 1u});',
            'groups_ = {kCardWidth / kGroup, kCardHeight / kGroup, 1u};')]),
    'a02-rows-rounded-down': ('56', 'the group count rounded down on y only: 61 x 40', [
        (A, 'groups_ = Pipelines::DispatchFor({kCardWidth, kCardHeight, 1u}, {kGroup, kGroup, 1u});',
            'groups_ = Pipelines::DispatchFor({kCardWidth, kCardHeight, 1u}, {kGroup, kGroup, 1u});\n'
            '    groups_.y = kCardHeight / kGroup;')]),
    'a03-local-id': ('56', 'the pixel from gl_LocalInvocationID, the place in the group, not gl_GlobalInvocationID', [
        (AS, 'const ivec2 p = ivec2(gl_GlobalInvocationID.xy);', 'const ivec2 p = ivec2(gl_LocalInvocationID.xy);')]),
    'a04-no-bounds-check': ('56', 'no bounds check: the invocations past the card\'s edge store too', [
        (AS, '    if (p.x >= size.x || p.y >= size.y)\n        return;                                            '
             '// past the card\'s edge: this invocation has no pixel\n', '')]),
    'a05-stops-not-decoded': ('46', 'the stops uploaded as their stored sRGB values, not decoded to light', [
        (A, 'view.stops[i] = {Common::SrgbToLinear(c.r), Common::SrgbToLinear(c.g), Common::SrgbToLinear(c.b), 1.f};',
            'view.stops[i] = {c.r, c.g, c.b, 1.f};')]),
    'a06-not-encoded': ('46', 'the colour stored as light, without the sRGB curve', [
        (AS, 'imageStore(card, p, vec4(Encode(colour), 1.0));', 'imageStore(card, p, vec4(colour, 1.0));')]),
    'a07-mixed-as-stored-numbers': ('46', 'neither decoded nor encoded: the stops mixed as stored numbers', [
        (A, 'view.stops[i] = {Common::SrgbToLinear(c.r), Common::SrgbToLinear(c.g), Common::SrgbToLinear(c.b), 1.f};',
            'view.stops[i] = {c.r, c.g, c.b, 1.f};'),
        (AS, 'imageStore(card, p, vec4(Encode(colour), 1.0));', 'imageStore(card, p, vec4(colour, 1.0));')]),
    'a08-view-filled-after-upload': ('15', 'HostBuffer made before the View is filled in', [
        (A, '    View view{};\n',
            '    View view{};\n    auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const View>(&view, 1u),\n'
            '                                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "view").MoveInto(view_);\n'),
        (A, '    return Resources::HostBuffer(Device(), Allocator(), std::span<const View>(&view, 1u), '
            'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,\n                                 "view")\n        .MoveInto(view_);\n',
            '    return made;\n')]),
    'a09-buffer-usage-uniform': ('15', 'the view\'s HostBuffer made with UNIFORM_BUFFER usage, bound as a storage buffer', [
        (A, 'std::span<const View>(&view, 1u), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,',
            'std::span<const View>(&view, 1u), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,')]),
    'a10-card-not-general': ('26', 'the card never moved to GENERAL before the dispatch', [
        (A, '    Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, '
            'VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    'a11-card-not-transfer-src': ('26', 'the card blitted from GENERAL, never moved to TRANSFER_SRC_OPTIMAL', [
        (A, '    Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')]),
    'a12-target-left-transfer-dst': ('26', 'the target left in TRANSFER_DST_OPTIMAL, not FinalLayout()', [
        (A, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
            '                               frame.Target().FinalLayout());\n', '')]),
    'a13-no-barrier-clear-blit': ('26', 'no barrier between the clear and the blit', [
        (A, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, '
            'VK_PIPELINE_STAGE_2_BLIT_BIT,\n                              VK_ACCESS_2_TRANSFER_WRITE_BIT);\n', '')]),
    'a14-no-clear': ('26', 'the target never cleared, only blitted onto', [
        (A, '    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &table, 1u, &all);\n', '')]),
    'a15-plane-mirrored': ('56', 'x of the plane growing to the left', [
        (AS, 'vec2(fromMiddle.x, -fromMiddle.y)', 'vec2(-fromMiddle.x, -fromMiddle.y)')]),
    'a16-no-image-store': ('56', 'the shader works out the colour and never stores it', [
        (AS, '    imageStore(card, p, vec4(Encode(colour), 1.0));\n', '')]),
    'a17-no-centring': ('56', 'the point from the pixel itself, not from its offset from the middle pixel', [
        (AS, 'vec2(fromMiddle.x, -fromMiddle.y) * view.scale', 'vec2(p.x, -p.y) * view.scale')]),

    'b01-groups-rounded-down': ('56', 'the group count rounded down: 15 x 15, not 16 x 16', [
        (B, 'groups_ = Pipelines::DispatchFor({kSize, kSize, 1u}, {kGroup, kGroup, 1u});',
            'groups_ = {kSize / kGroup, kSize / kGroup, 1u};')]),
    'b02-gpu-not-a-torus': ('56', 'the shader counts no neighbour past the board\'s edge: a plane, not a torus', [
        (BS, '            const ivec2 q = (p + ivec2(dx, dy) + size) % size;   // a torus: off one edge, on at the other\n',
             '            const ivec2 q = p + ivec2(dx, dy);\n'
             '            if (any(lessThan(q, ivec2(0))) || any(greaterThanEqual(q, size))) continue;\n')]),
    'b03-cpu-not-a-torus': ('53', 'the CPU\'s reference counts no neighbour past the board\'s edge', [
        (B, 'if ((dx != size || dy != size) && now[',
            'if ((dx != size || dy != size) && x + dx >= size && x + dx < 2u * size && y + dy >= size &&\n'
            '                        y + dy < 2u * size && now[')]),
    'b04-cpu-63-generations': ('53', 'the CPU\'s reference runs one generation fewer than the GPU', [
        (B, 'for (uint32_t g = 0; g < generations_; ++g)', 'for (uint32_t g = 1; g < generations_; ++g)')]),
    'b05-slot-fixed': ('37', 'the descriptor set not chosen by the frame: set 0 every frame', [
        (B, 'const uint32_t slot = ring_.SlotFor(frame.Index());', 'const uint32_t slot = 0u;')]),
    'b06-slot-one-ahead': ('37', 'the set chosen for the frame after: SlotFor(frame.Index() + 1)', [
        (B, 'const uint32_t slot = ring_.SlotFor(frame.Index());', 'const uint32_t slot = ring_.SlotFor(frame.Index() + 1u);')]),
    'b07-both-views-layer-0': ('48', 'both views of layer 0: each dispatch reads and writes the same layer', [
        (B, 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, layer, 1u};',
            'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};')]),
    'b08-views-2d-array': ('48', 'the views made 2D_ARRAY, while the shader declares image2D', [
        (B, 'view.type      = VK_IMAGE_VIEW_TYPE_2D;', 'view.type      = VK_IMAGE_VIEW_TYPE_2D_ARRAY;')]),
    'b09-no-barrier-between-frames': ('37', 'no barrier after the dispatch: the next frame reads what this one wrote', [
        (B, '    // The next frame\'s dispatch reads what this one wrote.\n'
            '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'b10-no-image-store': ('56', 'the shader works out the next generation and its colour, and stores neither', [
        (BS, '    imageStore(next, p, uvec4(older, 0u, 0u, 0u));\n    imageStore(picture, p, vec4(Colour(age), 1.0));\n', '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    for name, (topic, words, edits) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
