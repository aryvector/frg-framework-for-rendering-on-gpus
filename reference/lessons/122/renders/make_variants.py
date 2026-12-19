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

A = 'Helix.cpp'; AI = 'Shaders/bead.rint'; AC = 'Shaders/bead.rchit'
ROOT = 'const float t = (-b - sqrt(disc)) / a;'
NORMAL = '    normal = (o + t * d) / bead.w;\n'
REPORT = '    reportIntersectionEXT(t, 0u);\n'
DISC = """    if (disc < 0.0)
        return;   // the ray passes the bead by
"""
GROUP = 'rt.AddProceduralHitGroup(sphere, lit);'
BEADS_BINDING = """                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_INTERSECTION_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)"""
BOX = 'boxes.push_back({c.x - r, c.y - r, c.z - r, c.x + r, c.y + r, c.z + r});'
COUNT = 'geometry.range.primitiveCount = static_cast<uint32_t>(boxes.size());'
STRIDE = '    geometry.geometry.geometry.aabbs.stride             = sizeof(VkAabbPositionsKHR);\n'
COPY = 'std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());'
N = 'const vec3 N = normalize(mat3(gl_ObjectToWorldEXT) * normal);'
SPEC = 'const float specular = pow(max(0.0, dot(N, H)), kShininess);'
B = 'Terrain.cpp'; BT = 'Shaders/terrain.rint'; BCI = 'Shaders/cloud.rint'; BAH = 'Shaders/cloud.rahit'
BC = 'Shaders/surface.rchit'; BCAM = 'Shaders/camera.rgen'; BSH = 'Shaders/shadow.rmiss'
TILE = 'tiles.push_back({x0, kWater - 0.05f, z0, x0 + kTileWide, top + kMargin, z0 + kTileWide});'
CLOUD_GROUP = 'rt.AddProceduralHitGroup(layer, surface, gaps);      // group 4, kCloudGroup: geometry 1\'s hit record'
SHADOW_FLAGS = 'gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT'
SHADOW_CALL = '0xFF, 0, 1, 1,\n                point + normal * kLift, 0.001, kSunDirection, 1000.0, 1);'
ENTRY = '''    if (above <= 0.0)
    {
        Report(o + t * d, t);   // under the ground where it comes in: it went under at the box's side
        return;
    }
'''
HALVE = '''            for (int k = 0; k < kHalvings; ++k)'''

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, this lesson: the intersection shader and the procedural hit group.
    'a01-far-root': ('122', 'the far root of the quadratic, (-b + sqrt(disc)) / a', [
        (AI, ROOT, 'const float t = (-b + sqrt(disc)) / a;')]),
    'a02-normal-never-written': ('122', 'the hit attribute never written', [(AI, NORMAL, '')]),
    'a03-normal-after-report': ('122', 'the normal written after reportIntersectionEXT', [
        (AI, NORMAL + REPORT, REPORT + NORMAL)]),
    'a04-ray-in-world-space': ('122', 'the ray taken in world space: gl_WorldRayOriginEXT and gl_WorldRayDirectionEXT', [
        (AI, 'gl_ObjectRayOriginEXT - bead.xyz', 'gl_WorldRayOriginEXT - bead.xyz'),
        (AI, 'const vec3  d    = gl_ObjectRayDirectionEXT;', 'const vec3  d    = gl_WorldRayDirectionEXT;')]),
    'a05-a-taken-as-1': ('122', 'a taken as 1, as if the direction were of length 1', [
        (AI, 'const float a    = dot(d, d);', 'const float a    = 1.0;')]),
    'a06-no-discriminant-test': ('122', 'no test of the discriminant: the square root of a negative number', [(AI, DISC, '')]),
    'a07-no-report': ('122', 'reportIntersectionEXT left out', [(AI, REPORT, '')]),
    'a24-closest-approach': ('122', 't = -b / a, the point of the ray nearest the centre, without the square root', [
        (AI, ROOT, 'const float t = -b / a;')]),
    'a08-triangle-hit-group': ('122', 'a triangle hit group of the closest hit for the boxes', [
        (A, GROUP, 'rt.AddTriangleHitGroup(lit);')]),
    'a09-group-the-other-way-round': ('122', "the procedural group given the closest hit first and the intersection second", [
        (A, GROUP, 'rt.AddProceduralHitGroup(lit, sphere);')]),
    'a10-beads-not-for-intersection': ('122', "the beads' binding for the closest-hit stage only", [
        (A, BEADS_BINDING, '                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)')]),
    'a11-normal-left-in-object-space': ('122', "the closest hit uses the normal as the intersection shader left it, in the helix's own space", [
        (AC, N, 'const vec3 N = normalize(normal);')]),
    'a12-geometry-not-opaque': ('122', 'the geometry without VK_GEOMETRY_OPAQUE_BIT_KHR', [
        (A, 'geometry.geometry.flags        = VK_GEOMETRY_OPAQUE_BIT_KHR;', 'geometry.geometry.flags        = 0u;')]),
    # ---- App A, Lesson 114: the geometry, its count, the instance's transform.
    'a13-boxes-too-small': ('114', 'each box 60 per cent of the radius either side of the centre', [
        (A, BOX, 'boxes.push_back({c.x - 0.6f * r, c.y - 0.6f * r, c.z - 0.6f * r, c.x + 0.6f * r, c.y + 0.6f * r, c.z + 0.6f * r});')]),
    'a14-count-one-short': ('114', 'primitiveCount one less than the boxes', [
        (A, COUNT, 'geometry.range.primitiveCount = static_cast<uint32_t>(boxes.size()) - 1u;')]),
    'a15-stride-never-set': ('114', 'the stride never set: 0, as the geometry was made', [(A, STRIDE, '')]),
    'a16-transform-row-by-row': ('114', "the transform given row by row: glm's matrix transposed", [
        (A, COPY, 'std::copy_n(glm::value_ptr(glm::transpose(place)), 16, desc.transform.begin());')]),
    # ---- App A, Lesson 09: Blinn-Phong.
    'a17-lambert-not-clamped': ('09', 'the diffuse term without max: dot(N, L) as it is', [
        (AC, 'const float diffuse  = max(0.0, dot(N, L));', 'const float diffuse  = dot(N, L);')]),
    'a18-halfway-not-normalised': ('09', 'H = L + V, not normalised', [
        (AC, 'const vec3 H = normalize(L + V);', 'const vec3 H = L + V;')]),
    'a19-highlight-times-material': ('09', 'the highlight multiplied by the material, not added white', [
        (AC, 'colour = (kAmbient + diffuse) * material + vec3(specular);', 'colour = (kAmbient + diffuse + specular) * material;')]),
    'a20-normal-not-normalised': ('09', "N turned into the world and not normalised: the instance's scale left in it", [
        (AC, N, 'const vec3 N = mat3(gl_ObjectToWorldEXT) * normal;')]),
    'a21-view-along-the-ray': ('09', "V the ray's direction, not towards the camera", [
        (AC, 'const vec3 V = -normalize(gl_WorldRayDirectionEXT);', 'const vec3 V = normalize(gl_WorldRayDirectionEXT);')]),
    'a22-phong-reflect': ('09', "Phong's reflected ray in place of Blinn's halfway vector", [
        (AC, SPEC, 'const float specular = pow(max(0.0, dot(reflect(-L, N), V)), kShininess);')]),
    'a23-no-max-in-pow': ('09', 'the highlight without max: pow of a negative cosine', [
        (AC, SPEC, 'const float specular = pow(dot(N, H), kShininess);')]),

    # ---- App B, this lesson: the height field's march, its boxes, the hit kinds, the two hit groups.
    'b01-whole-height-steps': ('122', 'each step the whole height above the ground, not 0.4 of it', [
        (BT, 'const float kStepFraction = 0.4;', 'const float kStepFraction = 1.0;')]),
    'b02-no-halving': ('122', 'the first point found below the ground reported, without halving the gap', [
        (BT, HALVE, '            for (int k = 0; k < 0; ++k)')]),
    'b03-box-tops-at-corners': ('122', "each tile's box only as high as the ground at its four corners", [
        (B, 'top = std::max(top, Ground(x0 + kTileWide * static_cast<float>(u) / (kSamples - 1u),',
            'if ((u == 0u || u == kSamples - 1u) && (v == 0u || v == kSamples - 1u)) top = std::max(top, Ground(x0 + kTileWide * static_cast<float>(u) / (kSamples - 1u),'),
        (B, TILE, 'tiles.push_back({x0, kWater - 0.05f, z0, x0 + kTileWide, top, z0 + kTileWide});')]),
    'b04-box-bottoms-at-0': ('122', "each tile's box from height 0 up, not from below the lakes", [
        (B, TILE, 'tiles.push_back({x0, 0.f, z0, x0 + kTileWide, top + kMargin, z0 + kTileWide});')]),
    'b05-march-ignores-the-box': ('122', "the march from the ray's least distance, not from where it enters the box", [
        (BT, 'const float enter = max(max(near.x, near.y), max(near.z, gl_RayTminEXT));', 'const float enter = gl_RayTminEXT;')]),
    'b25-march-ignores-the-box-4000-steps': ('122', "b05's march from the ray's least distance, given 4000 steps in place of 96", [
        (BT, 'const float enter = max(max(near.x, near.y), max(near.z, gl_RayTminEXT));', 'const float enter = gl_RayTminEXT;'),
        (BT, 'const int   kMostSteps    = 96;', 'const int   kMostSteps    = 4000;')]),
    'b06-entry-under-ground-ignored': ('122', 'a ray that comes into a box already under the ground reports nothing', [
        (BT, ENTRY, '    if (above <= 0.0)\n        return;\n')]),
    'b07-cloud-reports-kind-0': ('122', 'the cloud layer reports hit kind 0, the ground\'s', [
        (BCI, 'reportIntersectionEXT(t, 1u);', 'reportIntersectionEXT(t, 0u);')]),
    'b08-hit-records-swapped': ('122', "the cloud's hit record first and the ground's second", [
        (B, '    put(hitAt, kGroundGroup);\n', '    put(hitAt, kCloudGroup);\n'),
        (B, '    put(hitAt + stride, kCloudGroup);\n', '    put(hitAt + stride, kGroundGroup);\n')]),
    'b09-tiles-not-for-intersection': ('122', "the tiles' binding for the closest-hit stage, not the intersection stage", [
        (B, '.AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_INTERSECTION_BIT_KHR)',
            '.AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)')]),
    'b10-ground-never-reported': ('122', "the ground found but never reported: Report's call to reportIntersectionEXT left out", [
        (BT, '    reportIntersectionEXT(t, 0u);\n', '')]),
    # ---- App B, Lesson 121: the any hit that cuts the gaps in the clouds.
    'b11-cloud-geometry-opaque': ('121', "the cloud layer's geometry opaque, as the ground's", [
        (B, 'boxes(*cloudAddress, 1u, 0u)};', 'boxes(*cloudAddress, 1u, VK_GEOMETRY_OPAQUE_BIT_KHR)};')]),
    'b12-camera-ray-opaque': ('121', "the camera's ray traced with gl_RayFlagsOpaqueEXT", [
        (BCAM, 'traceRayEXT(scene, gl_RayFlagsNoneEXT,', 'traceRayEXT(scene, gl_RayFlagsOpaqueEXT,')]),
    'b13-shadow-ray-opaque': ('121', 'the shadow ray traced with gl_RayFlagsOpaqueEXT as well', [
        (BC, SHADOW_FLAGS, 'gl_RayFlagsOpaqueEXT | ' + SHADOW_FLAGS)]),
    'b14-terminate-in-place-of-ignore': ('121', 'terminateRayEXT in place of ignoreIntersectionEXT', [
        (BAH, '        ignoreIntersectionEXT;', '        terminateRayEXT;')]),
    'b15-gaps-the-other-way': ('121', 'the candidate ignored where the cloud is thick, not where it is thin', [
        (BAH, 'if (Thickness(p.xz) < kCover)', 'if (Thickness(p.xz) >= kCover)')]),
    'b16-cloud-group-without-any-hit': ('121', "the cloud's hit group without its any hit", [
        (B, CLOUD_GROUP, 'rt.AddProceduralHitGroup(layer, surface);')]),
    # ---- App B, Lesson 120: the ground's shadow ray and its miss shader.
    'b17-shadow-ray-miss-index-0': ('120', "the shadow ray sent to miss index 0, the sky's", [
        (BC, SHADOW_CALL, SHADOW_CALL.replace('0xFF, 0, 1, 1,', '0xFF, 0, 1, 0,'))]),
    'b18-payload-not-set-before': ('120', 'sunSeen not set to 0 before the shadow ray', [(BC, '    sunSeen = 0.0;\n', '')]),
    'b19-shadow-miss-writes-nothing': ('120', 'the shadow miss shader leaves its payload alone', [(BSH, '    sunSeen = 1.0;\n', '')]),
    'b20-no-skip-closest-hit': ('120', 'the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT', [
        (BC, SHADOW_FLAGS, 'gl_RayFlagsTerminateOnFirstHitEXT')]),
    'b21-no-lift': ('120', 'the shadow ray from the point itself, not lifted along the normal', [
        (BC, 'point + normal * kLift, 0.001,', 'point, 0.001,')]),
    'b22-recursion-depth-1': ('120', "recursion depth 1, the camera's ray only", [
        (B, 'return rt.SetMaxRecursionDepth(2u)', 'return rt.SetMaxRecursionDepth(1u)')]),
    'b23-scene-not-for-closest-hit': ('120', "the top level's binding for the ray generation stage only", [
        (B, '''                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,
                                    VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)''',
            '                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)')]),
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
