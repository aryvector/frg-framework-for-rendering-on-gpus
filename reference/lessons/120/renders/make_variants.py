#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py            (every patch, written afresh)
    python3 make_variants.py NAME...    (only those)

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

S = 'Sunset.cpp'; CAM = 'Shaders/camera.rgen'; SKY = 'Shaders/sky.rmiss'; SHADOW = 'Shaders/shadow.rmiss'
HIT = 'Shaders/surface.rchit'; L = 'Lens.cpp'; LH = 'Lens.hpp'; LENS = 'Shaders/lens.rgen'; SCENE = 'Shaders/scene.rchit'
SHADOW_RAY = '                0xFF, 0, 1, 1, point, 0.001, kSunDirection, 10000.0, 1);'
FLAGS = 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT'
ENCODE = 'return light <= 0.0031308 ? 12.92 * light : 1.055 * pow(light, 1.0 / 2.4) - 0.055;'
BUILD = 'return rt.SetMaxRecursionDepth(2u).AddDescriptorSetLayout(setLayout_->Handle()).Build(Device()).MoveInto(pipeline_);'
PIN = 'direction = normalize(camera.forward + q.x * camera.pinholeTan * camera.right - q.y * camera.pinholeTan * camera.up);'
FISH = 'direction = cos(theta) * camera.forward + sin(theta) * (around.x * camera.right - around.y * camera.up);'
BLOCK = '''        glm::vec3 eye;            ///< where the camera stands
        float     pinholeTan;     ///< the pinhole: the tangent of half its angle of view, across
        glm::vec3 forward;        ///< where it looks: the centre of both views
        float     fisheyeHalf;    ///< the fisheye: half its angle of view, in radians, centre to rim
        glm::vec3 right;
        float     unused0;
        glm::vec3 up;
        float     unused1;
'''
BLOCK_PACKED = '''        glm::vec3 eye;
        glm::vec3 forward;
        glm::vec3 right;
        glm::vec3 up;
        float     pinholeTan;
        float     fisheyeHalf;
'''

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, this lesson: the miss shaders, and the camera's rays that reach them.
    'a01-sky-not-normalised': ('120', 'the sky reads the ray\'s direction as it was traced, not normalised', [
        (SKY, 'normalize(gl_WorldRayDirectionEXT)', 'gl_WorldRayDirectionEXT')]),
    'a02-sun-compared-the-other-way': ('120', 'the disc where the dot product is less than the cosine, not more', [
        (SKY, 'if (toSun > kSunCosRadius)', 'if (toSun < kSunCosRadius)')]),
    'a03-sun-radius-in-degrees': ('120', 'the disc\'s radius given as 2.2, degrees, where the dot product is a cosine', [
        (SKY, 'const float kSunCosRadius = 0.99926; ', 'const float kSunCosRadius = 2.2;     ')]),
    'a04-height-without-square-root': ('120', 'the blend weight the height itself, without its square root', [
        (SKY, 'const float up = sqrt(clamp(direction.y * 2.5, 0.0, 1.0));', 'const float up = clamp(direction.y * 2.5, 0.0, 1.0);')]),
    'a05-colours-the-other-way': ('120', 'the horizon\'s colour and the zenith\'s the other way round', [
        (SKY, 'mix(kHorizon, kZenith, up)', 'mix(kZenith, kHorizon, up)')]),
    'a06-shadow-ray-miss-index-0': ('120', 'the shadow ray sent to miss index 0, the sky\'s', [
        (HIT, SHADOW_RAY, SHADOW_RAY.replace('0xFF, 0, 1, 1, point', '0xFF, 0, 1, 0, point'))]),
    'a07-shadow-miss-writes-nothing': ('120', 'the shadow miss shader leaves its payload alone', [
        (SHADOW, '    sunSeen = 1.0;\n', '')]),
    'a08-payload-not-set-before': ('120', 'sunSeen not set to 0 before the shadow ray', [
        (HIT, '    sunSeen = 0.0;   // in shadow, unless the shadow ray\'s miss shader says otherwise\n', '')]),
    'a09-no-skip-closest-hit': ('120', 'the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT', [
        (HIT, FLAGS, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT')]),
    'a10-no-terminate-on-first-hit': ('120', 'the shadow ray without gl_RayFlagsTerminateOnFirstHitEXT', [
        (HIT, FLAGS, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsSkipClosestHitShaderEXT')]),
    'a11-shadow-ray-from-0': ('120', 'the shadow ray starting at distance 0, on the surface it leaves', [
        (HIT, SHADOW_RAY, SHADOW_RAY.replace('point, 0.001,', 'point, 0.0,'))]),
    'a12-shadow-ray-away-from-sun': ('120', 'the shadow ray traced away from the sun', [
        (HIT, SHADOW_RAY, SHADOW_RAY.replace(' kSunDirection,', ' -kSunDirection,'))]),
    'a13-camera-ray-not-normalised': ('120', 'the camera\'s direction not normalised (the sky normalises it again)', [
        (CAM, 'normalize(vec3(screen.x * (size.x / size.y) * kTanHalf, -screen.y * kTanHalf, -1.0))',
         'vec3(screen.x * (size.x / size.y) * kTanHalf, -screen.y * kTanHalf, -1.0)')]),
    # ---- App A, Lesson 119: the ray tracing pipeline builder.
    'a14-miss-groups-swapped': ('119', 'the two miss groups added in the other order, the table as it is', [
        (S, '    rt.AddGeneralGroup(sky);           // group 1, kSkyGroup: miss index 0\n'
            '    rt.AddGeneralGroup(shadow);        // group 2, kShadowGroup: miss index 1\n',
            '    rt.AddGeneralGroup(shadow);        // group 2, kShadowGroup: miss index 1\n'
            '    rt.AddGeneralGroup(sky);           // group 1, kSkyGroup: miss index 0\n')]),
    'a15-no-set-layout': ('119', 'the pipeline built without the set\'s layout', [
        (S, BUILD, BUILD.replace('.AddDescriptorSetLayout(setLayout_->Handle())', ''))]),
    'a16-recursion-depth-1': ('119', 'recursion depth 1, though the closest-hit shader traces', [
        (S, BUILD, BUILD.replace('SetMaxRecursionDepth(2u)', 'SetMaxRecursionDepth(1u)'))]),
    'a17-hit-in-a-general-group': ('119', 'the closest-hit stage put in a general group', [
        (S, 'rt.AddTriangleHitGroup(surface);', 'rt.AddGeneralGroup(surface);     ')]),
    # ---- App A, Lesson 46: light stored by the sRGB curve.
    'a18-light-stored-as-it-is': ('46', 'the light stored as it is, not encoded', [
        (CAM, 'vec4(Encode(colour.r), Encode(colour.g), Encode(colour.b), 1.0)', 'vec4(colour, 1.0)')]),
    'a19-power-of-1-over-2-2': ('46', 'the shortcut, the power 1/2.2, in place of the curve', [
        (CAM, ENCODE, 'return pow(light, 1.0 / 2.2);')]),
    'a20-decoded-not-encoded': ('46', 'the curve the other way: decoded, not encoded', [
        (CAM, ENCODE, 'return light <= 0.04045 ? light / 12.92 : pow((light + 0.055) / 1.055, 2.4);')]),
    'a21-picture-made-srgb': ('46', 'the picture made R8G8B8A8_SRGB, for the GPU to encode', [
        (S, '        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)', '        .SetFormat(VK_FORMAT_R8G8B8A8_SRGB)')]),
    # ---- App A, this lesson: the binding table laid out by hand.
    'a22-shadow-record-not-written': ('120', 'the shadow miss record left empty', [
        (S, '    put(missAt + stride, kShadowGroup);\n', '')]),
    'a23-miss-region-one-record': ('120', 'the miss region\'s size one record, not two', [
        (S, 'missRegion_   = {start + missAt, stride, kMissRecords * stride};', 'missRegion_   = {start + missAt, stride, stride};')]),
    'a24-table-start-not-aligned': ('120', 'the table used from the buffer\'s own address, not moved up to the base alignment', [
        (S, 'const VkDeviceAddress start = RayTracing::AlignUp(*address, base);', 'const VkDeviceAddress start = *address;')]),
    'a25-raygen-size-two-records': ('120', 'the ray generation region\'s size two records, its stride one', [
        (S, 'raygenRegion_ = {start, raygenSize, raygenSize};', 'raygenRegion_ = {start, raygenSize, 2u * raygenSize};')]),
    # ---- App A, added after the first run: the device, the shader's version, the method the stage-3 check reads.
    'a26-no-ray-tracing-feature': ('120', 'the device made without the rayTracingPipeline feature', [
        (S, '                 .Require(&VkPhysicalDeviceRayTracingPipelineFeaturesKHR::rayTracingPipeline)\n', '')]),
    'a27-no-compute-operations': ('120', 'the device asked for a queue that can draw, not one that can also compute', [
        (S, '             features.ComputeOperations()\n                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)',
            '             features.RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)')]),
    'a28-sky-at-version-450': ('120', 'the sky\'s miss shader at #version 450', [
        (SKY, '#version 460', '#version 450')]),
    'a29-sun-by-distance': ('120', 'the angle\'s cosine from the distance between the two directions, not their dot product', [
        (SKY, 'const float toSun     = dot(direction, kSunDirection);',
              'const float toSun     = 1.0 - 0.5 * pow(length(direction - kSunDirection), 2.0);')]),
    'a30-stones-turned-after-the-move': ('114', 'each stone moved first and turned after, about the plain\'s centre', [
        (S, '''        const glm::mat4 place = glm::translate(one, {s.x, s.height * 0.5f, s.z}) *
                                glm::rotate(one, glm::radians(s.turn), glm::vec3{0.f, 1.f, 0.f}) *''',
            '''        const glm::mat4 place = glm::rotate(one, glm::radians(s.turn), glm::vec3{0.f, 1.f, 0.f}) *
                                glm::translate(one, {s.x, s.height * 0.5f, s.z}) *''')]),
    # ---- App B, this lesson: the camera's rays.
    'b01-rays-through-corners': ('120', 'the rays through the pixels\' corners, not their centres', [
        (LENS, 'gl_LaunchIDEXT.y) + 0.5;', 'gl_LaunchIDEXT.y);')]),
    'b02-pinhole-y-not-flipped': ('120', 'the pinhole\'s launch y not flipped', [
        (LENS, PIN, PIN.replace('- q.y * camera.pinholeTan', '+ q.y * camera.pinholeTan'))]),
    'b03-fisheye-angle-not-halved': ('120', 'the fisheye\'s angle given whole, not halved, in the block', [
        (L, 'block.fisheyeHalf = glm::radians(fisheyeFov_) * 0.5f;', 'block.fisheyeHalf = glm::radians(fisheyeFov_);')]),
    'b04-no-circle': ('120', 'no test of the circle: every pixel of the fisheye\'s view traced', [
        (LENS, 'if (r > 1.0)', 'if (false)')]),
    'b05-fisheye-y-not-flipped': ('120', 'the fisheye\'s launch y not flipped', [
        (LENS, FISH, FISH.replace('- around.y * camera.up', '+ around.y * camera.up'))]),
    'b06-sine-and-cosine-swapped': ('120', 'the fisheye\'s sine and cosine the other way round', [
        (LENS, FISH, 'direction = sin(theta) * camera.forward + cos(theta) * (around.x * camera.right - around.y * camera.up);')]),
    'b07-pinhole-not-normalised': ('120', 'the pinhole\'s direction not normalised', [
        (LENS, PIN, PIN.replace('normalize(', '(', 1))]),
    'b15-fisheye-by-the-tangent': ('120', 'the fisheye as a pinhole of its angle: the tangent of theta across, no sine or cosine', [
        (LENS, FISH, 'direction = normalize(camera.forward + tan(theta) * (around.x * camera.right - around.y * camera.up));')]),
    # ---- App B, Lesson 30: the camera in a uniform block, through the set.
    'b08-block-packed-tight': ('30', 'the C++ block with the floats at its end, the vec3s packed tight', [
        (LH, BLOCK, BLOCK_PACKED)]),
    'b09-block-for-the-miss-stage': ('30', 'the block\'s binding visible to the miss stage, not ray generation', [
        (L, '.AddBinding(2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)',
            '.AddBinding(2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_MISS_BIT_KHR)')]),
    'b10-binding-a-storage-buffer': ('30', 'the block\'s binding declared a storage buffer', [
        (L, '.AddBinding(2, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)',
            '.AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR)')]),
    'b11-pool-without-a-uniform': ('30', 'the pool given no uniform buffer', [
        (L, '                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)\n', '')]),
    'b12-buffer-without-uniform-usage': ('30', 'the block\'s buffer made with storage usage, not uniform', [
        (L, 'VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera")', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "camera")')]),
    # ---- App B, Lesson 115: the instances' custom indices.
    'b13-colour-by-instance-id': ('115', 'the pillar\'s colour by its instance id, not its custom index', [
        (SCENE, 'kPillar[clamp(gl_InstanceCustomIndexEXT, 1, 8) - 1]', 'kPillar[clamp(gl_InstanceID, 1, 8) - 1]')]),
    'b14-custom-index-the-position': ('115', 'each pillar\'s custom index its place in the top level', [
        (L, 'add(place, kPillars - k, *pillar_)', 'add(place, k + 1u, *pillar_)')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    only = sys.argv[1:]   # names given: write only those, and leave the others as they are
    if not only:
        for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        if only and name not in only: continue
        key = name[0]
        if key not in states:
            d = Path(tempfile.mkdtemp()) / key
            subprocess.run([sys.executable, UNMARK, str(ANSWER / key), str(d)], check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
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
    print(f'{len(only) if only else len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
