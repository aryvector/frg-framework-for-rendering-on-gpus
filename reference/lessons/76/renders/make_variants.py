#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step, or after the step a variant names), as a unified diff that appvariants.py applies with `git apply` inside a copy
of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and the step
whose state it changes. Every edit must find its text exactly once, or this script stops: a variant that no longer
matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

E = 'Explorer.cpp'; ES = 'Shaders/map.frag'; G = 'Glass.cpp'; GS = 'Shaders/floor.frag'
STAGING_A = '''    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging")
                        .MoveInto(staging_);
        !made)
        return made;
'''
FIRST_MOVE_A = '''    // The shader reads the map in SHADER_READ_ONLY_OPTIMAL: until an upload has moved it there, move it now.
    if (mapLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
    {
        Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        mapLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }
'''
# name: (lesson, words, step or None for the last, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-residency-ignored': ('76', 'the residency code asked, and the texel drawn whatever it says', None, [
        (ES, 'if (sparseTexelsResidentARB(code))', 'if (sparseTexelsResidentARB(code) || true)')]),
    'a02-evicted-not-unbound': ('76', 'an evicted tile not unbound: only the new tile is bound, to the freed page', None, [
        (E, '            plan.push_back({tileOf(victim), std::nullopt});\n'
            '            binds.push_back(GpuMemory::MakeTileBind(layout_, tileOf(victim), VK_NULL_HANDLE, 0u));\n', '')]),
    'a03-no-upload-limit': ('76', 'every wanted tile loaded in the frame it is wanted: no limit of uploads a frame', None, [
        (E, '        if (loaded.size() == uploads_)\n            break;\n', '')]),
    'a04-no-residency-feature': ('76', 'the device made without shaderResourceResidency', None, [
        (E, '                 .Require(&VkPhysicalDeviceFeatures::sparseResidencyImage2D)\n'
            '                 .Require(&VkPhysicalDeviceFeatures::shaderResourceResidency);',
            '                 .Require(&VkPhysicalDeviceFeatures::sparseResidencyImage2D);')]),
    'a05-no-sparse-residency-flag': ('76', 'the map made with SPARSE_BINDING alone, not SPARSE_RESIDENCY', None, [
        (E, 'mapDesc_.flags     = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;',
            'mapDesc_.flags     = VK_IMAGE_CREATE_SPARSE_BINDING_BIT;')]),
    'a06-no-sparse-read': ('76', 'the map read with textureLod, no code, and the texel drawn whatever it holds', None, [
        (ES, 'const int code = sparseTextureLodARB(map, uv, 0.0, texel);', 'texel = textureLod(map, uv, 0.0);'),
        (ES, 'if (sparseTexelsResidentARB(code))', 'if (true)')]),
    'a07-no-cleanup': ('76', 'Cleanup gives back nothing: the map and its pages left to the end', None, [
        (E, '''    mapView_.reset();
    if (map_ != VK_NULL_HANDLE)
        vkDestroyImage(Device().Handle(), map_, nullptr);
    map_ = VK_NULL_HANDLE;
    if (pages_ != VK_NULL_HANDLE)
        vkFreeMemory(Device().Handle(), pages_, nullptr);
    pages_ = VK_NULL_HANDLE;
    return Ok();''', '''    return Ok();''')]),
    'a08-not-refreshed': ('74', 'a resident tile the camera wants is not stamped with this frame: it keeps its load frame', None, [
        (E, '            r.lastUsedFrame = frame;', '            ;')]),
    'a09-none-in-flight': ('74', 'ChooseEvictions told 0 frames in flight, not 1', None, [
        (E, 'constexpr uint32_t kFramesInFlight = 1u;', 'constexpr uint32_t kFramesInFlight = 0u;')]),
    'a10-budget-in-pages': ('74', 'the budget given to ChooseEvictions in pages, 48, not in bytes', None, [
        (E, 'GpuMemory::ChooseEvictions(resident_, layout_.pageBytes * budget_,',
            'GpuMemory::ChooseEvictions(resident_, budget_,')]),
    'a11-evicted-kept-in-list': ('74', 'an evicted tile left in the list of resident tiles', None, [
        (E, '            std::erase_if(resident_, [victim](const auto& r) { return r.id == victim; });\n', '')]),
    'a12-buffer-offset-zero': ('15', 'every copy region from the start of the staging buffer', None, [
        (E, '        copy.bufferOffset     = i * texelsPerTile * sizeof(uint32_t);\n', '')]),
    'a13-offset-swapped': ('15', 'each tile copied to its place with x and y swapped', None, [
        (E, 'copy.imageOffset      = {static_cast<int32_t>(tx * side), static_cast<int32_t>(ty * side), 0};',
            'copy.imageOffset      = {static_cast<int32_t>(ty * side), static_cast<int32_t>(tx * side), 0};')]),
    'a14-staging-local': ('15', 'the staging buffer a local of Upload, destroyed before the frame runs', None, [
        (E, STAGING_A, '    std::optional<Resources::Buffer> staging_;\n' + STAGING_A)]),
    'a15-staging-no-transfer-src': ('15', 'the staging buffer made with STORAGE_BUFFER usage, not TRANSFER_SRC', None, [
        (E, 'VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging"', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "staging"')]),
    'a16-staged-before-painted': ('15', 'the staging buffer made before the tiles are painted', None, [
        (E, '    std::vector<VkBufferImageCopy> copies;\n    for (size_t i = 0; i < loaded.size(); ++i)',
            '    std::vector<VkBufferImageCopy> copies;\n' + STAGING_A + '    for (size_t i = 0; i < loaded.size(); ++i)'),
        (E, '    }\n    // The staging buffer is a member: the copy reads it when the frame runs, after this function has '
            'returned.\n' + STAGING_A, '    }\n')]),
    'a17-map-from-undefined': ('76', 'the map moved to TRANSFER_DST_OPTIMAL from UNDEFINED at every upload', None, [
        (E, 'Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, mapLayout_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);',
            'Resources::TransitionImage(cb, map_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, '
            'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);')]),
    'a18-never-moved': ('76', 'Step 11\'s state, the map never moved to SHADER_READ_ONLY_OPTIMAL before the draw', 11, [
        (E, FIRST_MOVE_A, '')]),
    'b01-no-clamp': ('76', 'the floor read at the level it wants, not clamped to the finest level with memory', None, [
        (GS, 'textureLod(glass, floorUv, max(wanted, residency.firstResident))', 'textureLod(glass, floorUv, wanted)')]),
    'b02-all-levels-at-once': ('76', 'every level due at the first frame: nothing streams', None, [
        (G, 'const uint64_t due = std::min<uint64_t>(kLevels, (frame.Index() + 1u) * levelsPerFrame_);',
            'const uint64_t due = kLevels;')]),
    'b03-bound-not-uploaded': ('76', 'each level bound to memory, and its texels never uploaded', None, [
        (G, '    return Upload(level, level + 1u, cb);', '    return Ok();')]),
    'b04-no-sparse-residency-feature': ('76', 'the device made without sparseResidencyImage2D', None, [
        (G, '                 .Require(&VkPhysicalDeviceFeatures::sparseBinding)\n'
            '                 .Require(&VkPhysicalDeviceFeatures::sparseResidencyImage2D);',
            '                 .Require(&VkPhysicalDeviceFeatures::sparseBinding);')]),
    'b05-staging-dropped': ('15', 'the staging buffer dropped when Upload returns, before the frame runs', None, [
        (G, '    staging_.push_back(std::move(*staging));\n', '')]),
    'b06-lambda-ignored': ('29', 'the floor read at the finest level with memory, whatever level it wants', None, [
        (GS, 'textureLod(glass, floorUv, max(wanted, residency.firstResident))',
             'textureLod(glass, floorUv, residency.firstResident)')]),
    'b07-smaller-change': ('29', 'the level from the smaller change, across or down, not the larger', None, [
        (GS, 'max(length(dFdx(texel)), length(dFdy(texel)))', 'min(length(dFdx(texel)), length(dFdy(texel)))')]),
    'b08-levels-point-sampled': ('29', 'each level one texel of four of the level before, not their mean', None, [
        (G, '                    const Rgb& t = levels[level - 1u][static_cast<size_t>(2u * y + k / 2u) * from + 2u * x + k % 2u];',
            '                    const Rgb& t = levels[level - 1u][static_cast<size_t>(2u * y) * from + 2u * x];')]),
    'b09-no-log2': ('29', 'the level taken as the change itself, not its log2', None, [
        (GS, 'const float wanted = log2(rho);', 'const float wanted = rho;')]),
    'b10-red-blue-swapped': ('49', 'the texels encoded as B5G6R5: red and blue swapped in the 16 bits', None, [
        (G, 'Formats::EncodeTexel(kFormat, ', 'Formats::EncodeTexel(VK_FORMAT_B5G6R5_UNORM_PACK16, ')]),
    'b11-encoded-rgba8': ('49', 'the texels encoded as R8G8B8A8, four bytes, for the two-byte image', None, [
        (G, 'Formats::EncodeTexel(kFormat, ', 'Formats::EncodeTexel(VK_FORMAT_R8G8B8A8_UNORM, ')]),
    'b12-image-rgba8': ('49', 'the image made R8G8B8A8_UNORM, its bytes still R5G6B5', None, [
        (G, '    textureDesc_.format    = kFormat;', '    textureDesc_.format    = VK_FORMAT_R8G8B8A8_UNORM;')]),
    'b13-mipmap-nearest': ('29', 'the sampler takes the nearest level, not a blend of the two around the level wanted', None, [
        (G, '.SetMipmapMode(Resources::MipmapMode::Linear)', '.SetMipmapMode(Resources::MipmapMode::Nearest)')]),
    'b14-one-frame-late': ('76', 'the levels due counted from frame 1: each level a frame late', None, [
        (G, 'const uint64_t due = std::min<uint64_t>(kLevels, (frame.Index() + 1u) * levelsPerFrame_);',
            'const uint64_t due = std::min<uint64_t>(kLevels, frame.Index() * levelsPerFrame_);')]),
    'b16-change-down-only': ('29', 'the level from the change down alone: no dFdx', None, [
        (GS, 'max(length(dFdx(texel)), length(dFdy(texel)))', 'length(dFdy(texel))')]),
    'b17-change-across-only': ('29', 'the level from the change across alone: no dFdy', None, [
        (GS, 'max(length(dFdx(texel)), length(dFdy(texel)))', 'length(dFdx(texel))')]),
    'b15-implicit-lod': ('29', 'the floor read with texture(): the GPU chooses the level, and nothing clamps it', None, [
        (GS, 'textureLod(glass, floorUv, max(wanted, residency.firstResident))', 'texture(glass, floorUv)')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, step, edits) in VARIANTS.items():
        key = (name[0], step)
        if key not in states:
            d = Path(tempfile.mkdtemp()) / name[0]
            subprocess.run([sys.executable, UNMARK, str(ANSWER / name[0]), str(d)] + ([str(step)] if step else []),
                           check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n' + (f'Step: {step}\n' if step else '')
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
