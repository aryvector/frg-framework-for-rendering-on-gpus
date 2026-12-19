#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/132a, Moons), b.. App B (Apps/132b, Saltflat)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

M = 'Moons.cpp'; F = 'Shaders/scene.frag'
S = 'Saltflat.cpp'; FL = 'Shaders/floor.rchit'; ST = 'Shaders/stone.rchit'; CAM = 'Shaders/camera.rgen'

BLOCK = '        if (Blocked(OffsetRayOrigin(origin, ng)))\n            lit = 0.0;\n'
SHIFT = '            origin = wA * (A + tA) + wB * (B + tB) + wC * (C + tC);'
MINS = [(F, f'min(dot(t{c}, n{c}), 0.0)', f'max(dot(t{c}, n{c}), 0.0)') for c in 'ABC']
BIAS = '.SetDepthBias(-1.f, -1.f)'
ORIGIN = '    const vec3  origin = settings.rayStart == 0u ? OffsetRayOrigin(p, n) : p;'
TMIN = '    const float tmin   = settings.rayStart == 0u ? 0.0 : kStart;'
TRACE = '    traceRayEXT(scene, flags, 0xFF, rayType, kRayTypes, rayType, origin, tmin, d, 10000.0, 1);'
FRESNEL = '0.04 + 0.96 * pow(1.0 - cosine, 5.0)'
OFFSET = '''// Lesson 129's OffsetRayOrigin: p moved off its surface along the unit normal n, by float steps.
vec3 OffsetRayOrigin(vec3 p, vec3 n)
{
    const ivec3 of = ivec3(256.0 * n);
    const vec3  stepped = intBitsToFloat(floatBitsToInt(p) + ivec3(p.x < 0.0 ? -of.x : of.x, p.y < 0.0 ? -of.y : of.y,
                                                                    p.z < 0.0 ? -of.z : of.z));
    return vec3(abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x,
                abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y,
                abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z);
}
'''

def both(old, new):   # the same change in floor.rchit and stone.rchit: the learner writes Trace in each
    return [(FL, old, new), (ST, old, new)]

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # App A
    'a01-left-moon-shifted': ('132', "the left moon's shadow rays from Hanika's shift too", [
        (F, '        if (draw.start == kShifted)', '        if (true)'),
    ]),
    'a02-right-moon-unshifted': ('132', "the right moon's shadow rays from the offset origin alone: no shift", [
        (F, '        if (draw.start == kShifted)', '        if (false)'),
    ]),
    'a03-shift-max': ('132', 'the shift with max for min: every point pulled onto the corners\' planes', MINS),
    'a04-weights-swapped': ('132', "the corners' weights wA and wB swapped in the blend", [
        (F, SHIFT, '            origin = wB * (A + tA) + wA * (B + tB) + wC * (C + tC);'),
    ]),
    'a05-big-offset': ('132', 'the right moon\'s rays from a fixed 0.05 along the smooth normal, not the shift', [
        (F, BLOCK, '        if (Blocked(draw.start == kShifted ? p + 0.05 * ns : OffsetRayOrigin(origin, ng)))\n            lit = 0.0;\n'),
    ]),
    'a06-answer-unused': ('132', "the shadow ray asked, and its answer not used", [
        (F, BLOCK, '        if (Blocked(OffsetRayOrigin(origin, ng)))\n            lit = lit;\n'),
    ]),
    'a07-no-shadow-ray': ('132', 'no shadow ray at all', [
        (F, BLOCK, ''),
    ]),
    'a08-shift-summed-otherwise': ('132', 'the shift written another way: p plus the weighted lifts', [
        (F, SHIFT, '            origin = p + (wA * (tA - (p - A)) + wB * (tB - (p - B)) + wC * (tC - (p - C)));'),
    ]),
    'a09-from-point-tmin-0': ('129', 'the shadow ray from the point on the triangle itself, tmin 0: no offset', [
        (F, '        if (Blocked(OffsetRayOrigin(origin, ng)))', '        if (Blocked(origin))'),
    ]),
    'a10-offset-inward': ('129', 'the offset along the flat normal turned inwards', [
        (F, '        if (Blocked(OffsetRayOrigin(origin, ng)))', '        if (Blocked(OffsetRayOrigin(origin, -ng)))'),
    ]),
    'a11-offset-smooth-normal': ('129', 'the offset along the smooth normal, not the flat one', [
        (F, '        if (Blocked(OffsetRayOrigin(origin, ng)))', '        if (Blocked(OffsetRayOrigin(origin, ns)))'),
    ]),
    'a12-flat-normal-not-turned': ('129', "the flat normal not turned to the smooth normal's side", [
        (F, '        const vec3 ng = normalize(dot(face, ns) < 0.0 ? -face : face);', '        const vec3 ng = normalize(face);'),
    ]),
    'a13-no-depth-bias': ('25', 'the seams without depth bias', [
        (M, BIAS, ''),
    ]),
    'a14-constant-bias-only': ('25', 'the depth bias with its constant factor only: -1, 0', [
        (M, BIAS, '.SetDepthBias(-1.f, 0.f)'),
    ]),
    'a15-slope-bias-only': ('25', 'the depth bias with its slope factor only: 0, -1', [
        (M, BIAS, '.SetDepthBias(0.f, -1.f)'),
    ]),
    'a16-bias-away': ('25', 'the depth bias away from the eye: 1, 1', [
        (M, BIAS, '.SetDepthBias(1.f, 1.f)'),
    ]),
    'a17-less-or-equal-no-bias': ('25', 'no depth bias, the seams\' depth test LESS_OR_EQUAL', [
        (M, BIAS, ''),
        (M, '            .SetDepthTest(true, VK_COMPARE_OP_LESS)\n            .SetDepthWrite(!seam)',
            '            .SetDepthTest(true, seam ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_LESS)\n            .SetDepthWrite(!seam)'),
    ]),
    'a18-seams-write-depth': ('25', 'the seams writing depth too', [
        (M, '            .SetDepthWrite(!seam)', '            .SetDepthWrite(true)'),
    ]),
    'a19-no-fill-mode-non-solid': ('23', 'the feature fillModeNonSolid not asked for', [
        (M, 'geometryShader)      // gl_PrimitiveID in a fragment shader\n                 .Require(&VkPhysicalDeviceFeatures::fillModeNonSolid);   // the seams, drawn as lines',
            'geometryShader);     // gl_PrimitiveID in a fragment shader'),
    ]),
    'a20-no-geometry-shader': ('132', 'the feature geometryShader not asked for', [
        (M, '\n                 .Require(&VkPhysicalDeviceFeatures::geometryShader)      // gl_PrimitiveID in a fragment shader', ''),
    ]),
    'a21-no-storage-usage': ('132', 'the mesh buffers without the storage buffer usage', [
        (M, 'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;', 'VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;'),
    ]),
    'a22-vertex-six-floats': ('132', 'a vertex read as 6 floats, not the 8 of Common::Vertex3D', [
        (F, 'vec3 Position(uint v) { return vec3(vertexData[8u * v], vertexData[8u * v + 1u], vertexData[8u * v + 2u])',
            'vec3 Position(uint v) { return vec3(vertexData[6u * v], vertexData[6u * v + 1u], vertexData[6u * v + 2u])'),
        (F, 'vec3 Normal(uint v) { return vec3(vertexData[8u * v + 3u], vertexData[8u * v + 4u], vertexData[8u * v + 5u]); }',
            'vec3 Normal(uint v) { return vec3(vertexData[6u * v + 3u], vertexData[6u * v + 4u], vertexData[6u * v + 5u]); }'),
    ]),
    'a23-corners-not-placed': ('132', "the corners read without the moon's place", [
        (F, 'vertexData[8u * v + 2u]) + draw.place.xyz; }', 'vertexData[8u * v + 2u]); }'),
    ]),
    'a24-instances-not-moved': ('132', 'both instances left at the origin', [
        (M, '        instance.blas = moon_->Address();', '        instance.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};\n        instance.blas = moon_->Address();'),
    ]),
    'a25-pebble-indices-not-moved-on': ('132', "the pebble's indices not counted on from the moon's vertices", [
        (M, '        mesh.indices.push_back(first + i);', '        mesh.indices.push_back(i);'),
    ]),
    'a26-flat-shading': ('132', 'shaded with the flat normal', [
        (F, '        if (Blocked(OffsetRayOrigin(origin, ng)))\n            lit = 0.0;\n',
            '        lit = max(dot(ng, kSun), 0.0);\n        if (Blocked(OffsetRayOrigin(origin, ng)))\n            lit = 0.0;\n'),
    ]),
    'a27-no-offset-function': ('129', 'no OffsetRayOrigin written: the shadow ray from the point itself, tmin 0', [
        (F, OFFSET, ''),
        (F, '        if (Blocked(OffsetRayOrigin(origin, ng)))', '        if (Blocked(origin))'),
    ]),
    # App B
    'b01-tmin-start': ('132', 'every ray that leaves a surface from the hit point, tmin 0.001: --ray_start tmin the default', [
        (S, 'rayStart_, "offset");', 'rayStart_, "tmin");'),
    ]),
    'b02-point-tmin-0': ('132', 'every ray that leaves a surface from the hit point, tmin 0', both(TMIN, '    const float tmin   = 0.0;') + both(ORIGIN, '    const vec3  origin = p;')),
    'b03-offset-inward': ('129', 'the offset along the normal turned inwards', both(ORIGIN, '    const vec3  origin = settings.rayStart == 0u ? OffsetRayOrigin(p, -n) : p;')),
    'b04-shadow-rays-tmin': ('132', 'the shadow rays from the hit point, tmin 0.001; the reflection rays offset', both(ORIGIN, '    const vec3  origin = rayType == kColourRay ? OffsetRayOrigin(p, n) : p;') + both(TMIN, '    const float tmin   = rayType == kColourRay ? 0.0 : kStart;')),
    'b05-offset-and-tmin': ('132', 'the offset origin, and tmin 0.001 as well', both(TMIN, '    const float tmin   = kStart;')),
    'b06-flat-normal-untilted': ('132', "the flat's normal (0, 1, 0), not turned by its instance", [
        (FL, 'normalize(mat3(gl_ObjectToWorldEXT) * vec3(0.0, 1.0, 0.0));', 'vec3(0.0, 1.0, 0.0);'),
    ]),
    'b07-fresnel-constant': ('38', 'no Fresnel: a mirror share of 0.04 everywhere', [(FL, FRESNEL, '0.04')]),
    'b08-fresnel-one': ('38', 'a mirror share of 1 everywhere', [(FL, FRESNEL, '1.0')]),
    'b09-fresnel-power-1': ('38', 'Schlick with a power of 1, not 5', [(FL, FRESNEL, '0.04 + 0.96 * pow(1.0 - cosine, 1.0)')]),
    'b10-mix-swapped': ('38', 'the two colours mixed the other way round', [(FL, 'mix(diffuse, mirror, fresnel)', 'mix(mirror, diffuse, fresnel)')]),
    'b11-cosine-of-ray': ('38', "the cosine taken with the ray's own direction, not the direction back to the eye", [
        (FL, 'max(dot(n, v), 0.0)', 'max(dot(n, gl_WorldRayDirectionEXT), 0.0)'),
    ]),
    'b12-stride-1': ('124', 'every trace with sbtRecordStride 1', both(TRACE, TRACE.replace('rayType, kRayTypes, rayType', 'rayType, 1, rayType')) + [
        (CAM, '0xFF, 0, 2, 0, kEye', '0xFF, 0, 1, 0, kEye'),
    ]),
    'b13-shadow-offset-0': ('124', 'the shadow rays with sbtRecordOffset 0', both(TRACE, TRACE.replace('rayType, kRayTypes, rayType', '0, kRayTypes, rayType'))),
    'b14-instance-offsets-0': ('124', "the instances' record offsets not set: every instance at 0", [
        (S, '        desc.sbtOffset = plan.instanceOffsets[i];\n', ''),
    ]),
    'b15-materials-one-ray-type': ('124', 'the materials written to records 0, 1 and 2, as for one ray type', [
        (S, 'RayTracing::RecordFor(plan_, 1u, 0u, kColourRay)', '1u'),
        (S, 'RayTracing::RecordFor(plan_, 1u, 1u, kColourRay)', '2u'),
    ]),
    'b16-cairns-own-blocks': ('124', 'every cairn a block of its own', [
        (S, '        requests.push_back({2u, 1u});', '        requests.push_back({2u, RayTracing::kUniqueBlock});'),
    ]),
    'b17-shadow-miss-0': ('124', "the shadow rays with miss index 0, the sky's", both(TRACE, TRACE.replace('rayType, kRayTypes, rayType', 'rayType, kRayTypes, 0'))),
    'b18-no-offset-function': ('129', 'no OffsetRayOrigin written: every ray from the hit point, tmin 0.001', both(OFFSET, '') + both(ORIGIN, '    const vec3  origin = p;') + both(TMIN, '    const float tmin   = kStart;')),
    'b19-flat-sends-no-rays': ('132', 'the flat sends no rays: its colour lit by the sun with no shadow ray, and no mirror', [
        (FL, '    const vec3  sun    = facing > 0.0 && ray.depth < 2u ? kSunLight * facing * Trace(p, n, kSun, kShadowRay) : vec3(0.0);',
             '    const vec3  sun    = kSunLight * max(facing, 0.0);'),
        (FL, '    const vec3  mirror  = ray.depth == 0u ? Trace(p, n, reflect(-v, n), kColourRay) : diffuse;',
             '    const vec3  mirror  = diffuse;'),
    ]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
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
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
