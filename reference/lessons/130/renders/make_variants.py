#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/130a, Mirrors), b.. App B (Apps/130b, Neon)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

M = 'Mirrors.cpp'; MI = 'Shaders/mirror.rchit'; FL = 'Shaders/floor.rchit'
MIRROR_TRACE = 'point + normal * 0.001, 0.0, reflect(dir, normal), 100.0, 1);\n    ray.colour = fresnel * bounce.colour;'
N = 'Neon.cpp'; NF = 'Shaders/floor.rchit'; RGEN = 'Shaders/camera.rgen'
FLOOR_TRACE = 'point + normal * 0.001, 0.0, reflect(dir, normal), 100.0, 1);\n    ray.colour = mix(base, bounce.colour, fresnel);'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-mirror-way-back': ('130', "the balls' mirror ray reflects the way back to the camera, reflect(-dir, normal)", [
        (MI, MIRROR_TRACE, MIRROR_TRACE.replace('reflect(dir, normal)', 'reflect(-dir, normal)')),
    ]),
    'a02-floor-way-back': ('130', "the floor's mirror ray reflects the way back to the camera, reflect(-dir, normal)", [
        (FL, FLOOR_TRACE, FLOOR_TRACE.replace('reflect(dir, normal)', 'reflect(-dir, normal)')),
    ]),
    'a03-mirror-from-point': ('130', "the balls' mirror ray from the hit point itself, tmin 0", [
        (MI, MIRROR_TRACE, MIRROR_TRACE.replace('point + normal * 0.001, 0.0,', 'point, 0.0,')),
    ]),
    'a04-floor-from-point': ('130', "the floor's mirror ray from the hit point itself, tmin 0", [
        (FL, FLOOR_TRACE, FLOOR_TRACE.replace('point + normal * 0.001, 0.0,', 'point, 0.0,')),
    ]),
    'a05-depth-not-counted': ('130', "the mirror rays' depth never counted up: bounce.depth = ray.depth", [
        (MI, 'bounce.depth = ray.depth + 1u;', 'bounce.depth = ray.depth;'),
        (FL, 'bounce.depth = ray.depth + 1u;', 'bounce.depth = ray.depth;'),
    ]),
    'a06-recursion-depth-1': ('130', 'the pipeline made with a recursion depth of 1, not bounces + 1', [
        (M, 'rt.SetMaxRecursionDepth(bounces_ + 1u)', 'rt.SetMaxRecursionDepth(1u)'),
    ]),
    'a07-normal-from-origin': ('130', "the ball's normal from the world's origin, not the ball's centre", [
        (MI, 'normalize(point - gl_ObjectToWorldEXT[3])', 'normalize(point)'),
    ]),
    'a08-floor-not-reflecting': ('130', 'the floor traces no mirror ray: its own colour only', [
        (FL, '    bounce.depth = ray.depth + 1u;\n    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, ' + FLOOR_TRACE,
             '    ray.colour = base;'),
    ]),
    'a09-mirror-f0-only': ('38', "the balls' reflectance F0 at every angle, not Schlick's Fresnel", [
        (MI, 'const vec3  fresnel = f0 + (1.0 - f0) * pow(1.0 - facing, 5.0);', 'const vec3  fresnel = f0;'),
    ]),
    'a10-floor-f0-only': ('38', "the floor's reflectance 0.04 at every angle, not Schlick's Fresnel", [
        (FL, 'const float fresnel = kF0 + (1.0 - kF0) * pow(1.0 - facing, 5.0);', 'const float fresnel = kF0;'),
    ]),
    'a11-floor-cosine-sign': ('38', "the floor's cosine taken with the ray's own direction, dot(dir, normal)", [
        (FL, 'max(dot(-dir, normal), 0.0)', 'max(dot(dir, normal), 0.0)'),
    ]),
    'a12-floor-mix-reversed': ('38', "the floor's blend the other way round: the reflection by 1 - F, the floor by F", [
        (FL, 'mix(base, bounce.colour, fresnel)', 'mix(bounce.colour, base, fresnel)'),
    ]),
    'a13-mirror-power-1': ('38', "the balls' Fresnel with the first power of (1 - cosine), not the fifth", [
        (MI, 'pow(1.0 - facing, 5.0)', '(1.0 - facing)'),
    ]),
    'a14-hit-records-swapped': ('123', 'the hit records in the other order: the mirror first, the floor second', [
        (M, 'const uint32_t hit[]  = {kFloorGroup, kMirrorGroup};', 'const uint32_t hit[]  = {kMirrorGroup, kFloorGroup};'),
    ]),
    'a15-balls-offset-0': ('123', "the balls' instances with binding table offset 0, the floor's", [
        (M, 'add(place, k + 1u, kMirrorRecord, *ball_)', 'add(place, k + 1u, kFloorRecord, *ball_)'),
    ]),
    'a16-one-hit-record': ('123', 'the table planned for one hit record, not two', [
        (M, 'RayTracing::PlanSbt(limits, 1u, 2u, 0u)', 'RayTracing::PlanSbt(limits, 1u, 1u, 0u)'),
    ]),
    'a17-start-not-aligned': ('123', "the table's start not moved up to a multiple of baseAlignment", [
        (M, 'const VkDeviceAddress start = RayTracing::AlignUp(*address, limits.baseAlignment);',
            'const VkDeviceAddress start = *address + 16u;'),
    ]),
    'a18-hit-region-from-miss': ('123', "the hit region made from the layout's miss region", [
        (M, 'hitRegion_      = RayTracing::StridedRegion(layout.hit, start);',
            'hitRegion_      = RayTracing::StridedRegion(layout.miss, start);'),
    ]),
    'a19-bounces-not-pushed': ('130', 'the bounces never pushed: no vkCmdPushConstants', [
        (M, '    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(uint32_t), &bounces_);\n', ''),
    ]),
    'a20-mirror-no-ray': ('130', 'the balls trace no mirror ray: each shows its F0 as a flat colour', [
        (MI, '    traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, point + normal * 0.001, 0.0, reflect(dir, normal), 100.0, 1);\n    ray.colour = fresnel * bounce.colour;',
             '    ray.colour = f0;'),
    ]),
    'b01-lobe-from-point': ('130', 'the lobe rays from the hit point itself, tmin 0', [
        (NF, 'point + normal * 0.001, 0.0, l, 100.0, 1);', 'point, 0.0, l, 100.0, 1);'),
    ]),
    'b02-lobe-way-back': ('130', "the lobe ray mirrors the way back to the camera, reflect(view, h), not the way in", [
        (NF, 'const vec3  l    = reflect(dir, h);', 'const vec3  l    = reflect(view, h);'),
    ]),
    'b03-divided-by-taken': ('130', 'the sum divided by the rays that left above the floor, not by all of them', [
        (NF, '    vec3 sum = vec3(0.0);\n', '    vec3 sum = vec3(0.0);\n    uint taken = 0u;\n'),
        (NF, '        sum += weight * seen;\n', '        sum += weight * seen;\n        ++taken;\n'),
        (NF, 'sum / float(lobe.rays);', 'sum / float(max(taken, 1u));'),
    ]),
    'b04-uniform-facets': ('130', "the facet normals drawn evenly over the hemisphere's heights, not from GGX's D", [
        (NF, 'const float cosH = sqrt((1.0 - u) / (1.0 + (a * a - 1.0) * u));', 'const float cosH = 1.0 - u;'),
    ]),
    'b05-same-numbers-everywhere': ('130', "every pixel the same random numbers: the seed without the pixel", [
        (NF, 'const uint  seed = Hash(gl_LaunchIDEXT.x + Hash(gl_LaunchIDEXT.y + Hash(s)));', 'const uint  seed = Hash(s);'),
    ]),
    'b06-a-is-roughness': ('39', "GGX's a taken as the roughness, not its square", [
        (NF, 'const float a      = strip.roughness * strip.roughness;', 'const float a      = strip.roughness;'),
    ]),
    'b07-no-g': ('39', 'G left out: every facet reached by the light and seen by the eye', [
        (NF, 'const float g  = G1(nl, k) * G1(nv, k);', 'const float g  = 1.0;'),
    ]),
    'b08-f-of-nv': ('39', "Fresnel of N . V, not H . V", [
        (NF, 'pow(1.0 - vh, 5.0)', 'pow(1.0 - nv, 5.0)'),
    ]),
    'b09-g-of-view-only': ('39', "G of the view's cosine only: G1(N . V)", [
        (NF, 'const float g  = G1(nl, k) * G1(nv, k);', 'const float g  = G1(nv, k);'),
    ]),
    'b10-weight-without-vh': ('39', 'the weight G F only, without vh / (nv cosH)', [
        (NF, 'const float weight = g * f * vh / (nv * cosH);', 'const float weight = g * f;'),
    ]),
    'b11-camera-stride-1': ('124', 'the camera rays traced with record stride 1, not the plan\'s 2 ray types', [
        (RGEN, 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 2, 0,', 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 1, 0,'),
    ]),
    'b12-lobe-ray-type-0': ('124', 'the lobe rays traced with record offset 0, the camera\'s ray type', [
        (NF, 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 1, 2, 0,', 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 2, 0,'),
    ]),
    'b13-bars-offset-0': ('124', "the bars' instances with binding table offset 0, not the plan's", [
        (N, 'desc.sbtOffset   = plan_.instanceOffsets[instance];', 'desc.sbtOffset   = instance == 0u ? plan_.instanceOffsets[0] : 0u;'),
    ]),
    'b14-data-in-lobe-records': ('124', "each strip's data written into its lobe-ray record, not its camera-ray record", [
        (N, 'RayTracing::RecordFor(plan_, 0u, g, kCameraRay);', 'RayTracing::RecordFor(plan_, 0u, g, kLobeRay);'),
    ]),
    'b15-data-over-handle': ('124', "each strip's data written at the record's start, over its handle", [
        (N, 'layout.hit.offset + record * layout.hit.stride + limits.handleSize,', 'layout.hit.offset + record * layout.hit.stride,'),
    ]),
    'b16-no-data-bytes': ('124', 'the table planned with no bytes of record data', [
        (N, 'RayTracing::PlanSbt(limits, 1u, plan_.recordCount, 0u, sizeof(StripRecord))', 'RayTracing::PlanSbt(limits, 1u, plan_.recordCount, 0u)'),
    ]),
    'b17-one-ray-type': ('124', 'the plan made for one ray type, the traces left as they are', [
        (N, 'plan_ = RayTracing::PlanHitRecords(requests_, kRayTypes);', 'plan_ = RayTracing::PlanHitRecords(requests_, 1u);'),
    ]),
    'b18-bars-not-shared': ('124', "each bar's records its own: no shared block", [
        (N, '        requests_.push_back({1u, 1u});', '        requests_.push_back({1u, RayTracing::kUniqueBlock});'),
    ]),
    'b20-floor-no-lobe': ('130', 'the floor traces no lobe ray: its own colour only', [
        (NF, 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 1, 2, 0, point + normal * 0.001, 0.0, l, 100.0, 1);\n        sum += weight * seen;', 'sum += weight * kFloor;'),
    ]),
    'b21-recursion-depth-1': ('130', 'the pipeline made with a recursion depth of 1, not 2', [
        (N, 'rt.SetMaxRecursionDepth(2u)', 'rt.SetMaxRecursionDepth(1u)'),
    ]),
    'b19-strips-reversed': ('124', "the floor's geometries built in the other order: strip 3 first", [
        (N, '*stripsIndexAddress + g * 6u * sizeof(uint32_t), 6u, floorGeometries);',
            '*stripsIndexAddress + (kStrips - 1u - g) * 6u * sizeof(uint32_t), 6u, floorGeometries);'),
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
