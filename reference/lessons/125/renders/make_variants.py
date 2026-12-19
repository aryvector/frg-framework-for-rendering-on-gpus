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

A = 'Courtyard.cpp'; AF = 'Shaders/scene.frag'; AV = 'Shaders/scene.vert'
CONFIRM = """            if (OnBar(p))
                rayQueryConfirmIntersectionEXT(q);
"""
FLAGS = 'rayQueryInitializeEXT(q, scene, gl_RayFlagsTerminateOnFirstHitEXT, 0x01, from, kStart, toLight / reach, reach);'
OBJECT_POINT = """rayQueryGetIntersectionObjectRayOriginEXT(q, false) +
                           rayQueryGetIntersectionObjectRayDirectionEXT(q, false) * """
BIAS = '            builder.SetDepthBias(-1.f, -1.f);   // towards the eye, by the slope as well: the paint wins over the paving'
B = 'Atrium.cpp'; BF = 'Shaders/floor.frag'; BB = 'Shaders/ball.frag'
TRACE = 'rayQueryInitializeEXT(q, scene, gl_RayFlagsNoneEXT, 0xFF, from, kStart, r, 100.0);'
FRESNEL = 'const float F    = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(n, V), 0.0), 5.0);'
MIX = 'outColour = vec4(Lit(dark ? kBlack : kWhite, n) * (1.0 - F) + Mirrored(worldPosition, reflect(-V, n)) * F, 1.0);'
BFRAME = 'const vec3  B     = cross(N, T) * (dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0);'
PLACE = 'std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, this lesson: the shadow query.
    'a01-never-confirmed': ('125', 'the candidates never confirmed', [(AF, CONFIRM, '')]),
    'a02-ray-flagged-opaque': ('125', 'the shadow ray flagged gl_RayFlagsOpaqueEXT as well', [
        (AF, FLAGS, FLAGS.replace('gl_RayFlagsTerminateOnFirstHitEXT,', 'gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsOpaqueEXT,'))]),
    'a03-trellis-built-opaque': ('125', "the trellises' bottom level built opaque", [
        (A, 'lattice = Describe(square_, false);', 'lattice = Describe(square_, true);')]),
    'a04-proceed-once': ('125', 'rayQueryProceedEXT called once, not in a loop', [
        (AF, 'while (rayQueryProceedEXT(q))', 'if (rayQueryProceedEXT(q))')]),
    'a05-tmax-past-the-lamp': ('125', "the ray's tmax 100, past the lamp", [
        (AF, FLAGS, FLAGS.replace('toLight / reach, reach);', 'toLight / reach, 100.0);'))]),
    'a06-direction-not-unit': ('125', "the ray's direction the vector to the lamp, not made of length 1", [
        (AF, FLAGS, FLAGS.replace('toLight / reach, reach);', 'toLight, reach);'))]),
    'a07-tmin-zero': ('125', "the ray's tmin 0: it starts on the surface it leaves", [
        (AF, 'const float kStart   = 0.001;', 'const float kStart   = 0.0;')]),
    'a08-bars-in-world-space': ('125', "the candidate's point found in world space, not the trellis's own", [
        (AF, OBJECT_POINT, 'rayQueryGetWorldRayOriginEXT(q) +\n                           rayQueryGetWorldRayDirectionEXT(q) * ')]),
    'a09-committed-read-as-candidate': ('125', "after the loop, the candidate's type read in place of the committed one", [
        (AF, 'rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT',
         'rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT')]),
    'a10-scene-for-vertex-stage': ('125', "the top level's binding for the vertex stage only", [
        (A, '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)',
         '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_VERTEX_BIT)')]),
    'a11-no-rayquery-feature': ('125', 'the rayQuery feature not asked for', [
        (A, '                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)\n', '')]),
    'a12-holes-drawn-as-bars': ('125', 'the trellis drawn with its bars cut and its holes kept', [
        (AF, 'if (draw.kind == kLattice && !OnBar(objectPosition))', 'if (draw.kind == kLattice && OnBar(objectPosition))')]),
    'a13-object-position-in-world': ('125', 'objectPosition written as the world position', [
        (AV, 'objectPosition = inPosition;', 'objectPosition = world.xyz;')]),
    'a14-version-450': ('125', 'scene.frag at #version 450', [(AF, '#version 460\n', '#version 450\n')]),
    'a25-no-proceed': ('125', 'no rayQueryProceedEXT: the committed type read straight after rayQueryInitializeEXT', [
        (AF, '''    while (rayQueryProceedEXT(q))
    {
        // A trellis's triangle: a hit where the ray crossed a bar, found in the trellis's own space.
        if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT)
        {
            const vec3 p = rayQueryGetIntersectionObjectRayOriginEXT(q, false) +
                           rayQueryGetIntersectionObjectRayDirectionEXT(q, false) * rayQueryGetIntersectionTEXT(q, false);
            if (OnBar(p))
                rayQueryConfirmIntersectionEXT(q);
        }
    }
''', '')]),
    # ---- App A, Lesson 25: the painted lines' depth bias.
    'a15-no-depth-bias': ('25', 'the paint drawn without depth bias', [
        (A, '        if (paint)\n' + BIAS + '\n', '')]),
    'a16-bias-away': ('25', 'the depth bias the other way, away from the eye: 1 and 1', [
        (A, BIAS, '            builder.SetDepthBias(1.f, 1.f);   // away from the eye')]),
    'a17-constant-only': ('25', 'the depth bias a constant only: -1 and 0', [
        (A, BIAS, '            builder.SetDepthBias(-1.f, 0.f);   // a constant only')]),
    'a18-slope-only': ('25', 'the depth bias the slope only: 0 and -1', [
        (A, BIAS, '            builder.SetDepthBias(0.f, -1.f);   // the slope only')]),
    'a19-less-or-equal': ('25', 'no depth bias; the paint tested with LESS_OR_EQUAL', [
        (A, BIAS, '            builder.SetDepthTest(true, VK_COMPARE_OP_LESS_OR_EQUAL);   // no bias: ties go to the paint')]),
    # ---- App A, Lesson 115: the bottom levels, the instances and the masks.
    'a20-lamp-mask-like-the-rest': ('115', "the lamp's instance given the mask 0x01, as every other", [
        (A, 'desc.mask = o.kind == kLamp ? kLampMask : kCasts;', 'desc.mask = kCasts;')]),
    'a21-cull-mask-all': ('115', "the shadow ray's cull mask 0xFF", [
        (AF, FLAGS, FLAGS.replace(', 0x01, from,', ', 0xFF, from,'))]),
    'a22-transform-transposed': ('115', "each instance's transform given row by row (transposed)", [
        (A, PLACE, 'const glm::mat4 rows = glm::transpose(place);\n        std::copy_n(glm::value_ptr(rows), 16, desc.transform.begin());')]),
    'a23-instances-without-turns': ('115', 'each instance placed by its scale and move only, without its turns', [
        (A, 'const glm::mat4 place = Place(o);',
         'const glm::mat4 place = glm::translate(glm::mat4(1.f), o.at) * glm::scale(glm::mat4(1.f), o.size);')]),
    'a24-every-square-opaque-slab': ('115', "the trellises' instances given the paving's bottom level", [
        (A, 'desc.blas = o.kind == kLattice ? lattice_->Address() :', 'desc.blas = o.kind == kLattice ? slab_->Address() :')]),
    # ---- App B, this lesson: the reflection query.
    'b01-first-hit-not-nearest': ('125', 'the reflection ray flagged gl_RayFlagsTerminateOnFirstHitEXT', [
        (BF, TRACE, TRACE.replace('gl_RayFlagsNoneEXT', 'gl_RayFlagsTerminateOnFirstHitEXT'))]),
    'b02-reflect-the-wrong-way': ('125', 'the ray sent along reflect(V, n), V not turned round', [
        (BF, 'reflect(-V, n)', 'reflect(V, n)')]),
    'b03-reach-too-short': ('125', "the reflection ray's tmax 2", [(BF, TRACE, TRACE.replace('r, 100.0);', 'r, 2.0);'))]),
    'b04-proceed-once': ('125', 'rayQueryProceedEXT called once, not in a loop', [
        (BF, '    while (rayQueryProceedEXT(q))\n    {\n    }\n', '    rayQueryProceedEXT(q);\n')]),
    'b05-centre-at-origin': ('125', "the ball's normal taken from the world's origin, not its centre", [
        (BF, 'normalize(hit - centre)', 'normalize(hit)')]),
    'b06-colour-bytes-reversed': ('125', "the custom index's bytes read as blue, green, red", [
        (BF, 'vec3((c >> 16) & 0xFFu, (c >> 8) & 0xFFu, c & 0xFFu)', 'vec3(c & 0xFFu, (c >> 8) & 0xFFu, (c >> 16) & 0xFFu)')]),
    'b07-hit-from-candidate': ('125', "the hit's distance read from the candidate after the loop", [
        (BF, 'r * rayQueryGetIntersectionTEXT(q, true)', 'r * rayQueryGetIntersectionTEXT(q, false)')]),
    'b08-scene-for-vertex-stage': ('125', "the top level's binding for the vertex stage only", [
        (B, '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT)',
         '.AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_VERTEX_BIT)')]),
    'b09-custom-index-left-zero': ('115', "the custom index left at 0: every ball's reflection black", [
        (B, '        desc.customIndex = b.colour;\n', '')]),
    'b20-no-proceed': ('125', 'no rayQueryProceedEXT: the committed type read straight after rayQueryInitializeEXT', [
        (BF, '    while (rayQueryProceedEXT(q))\n    {\n    }\n', '')]),
    'b21-instance-id-for-colour': ('125', "the colour read from the instance's id, its place in the top level, not its custom index", [
        (BF, 'rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)', 'rayQueryGetIntersectionInstanceIdEXT(q, true)')]),
    # ---- App B, Lesson 38: Fresnel.
    'b10-fresnel-constant': ('38', 'F the constant F0: no Fresnel', [(BF, FRESNEL, 'const float F    = kF0;')]),
    'b11-fresnel-without-one-minus-f0': ('38', "Schlick's term without (1 - F0): F0 plus the whole fifth power", [
        (BF, FRESNEL, 'const float F    = kF0 + pow(1.0 - max(dot(n, V), 0.0), 5.0);')]),
    'b12-fresnel-of-the-sun': ('38', "Schlick's cosine taken between n and the sun, not n and V", [
        (BF, FRESNEL, FRESNEL.replace('dot(n, V)', 'dot(n, kSun)'))]),
    'b13-diffuse-not-reduced': ('38', 'the floor\'s own colour not multiplied by (1 - F)', [
        (BF, MIX, MIX.replace(' * (1.0 - F)', ''))]),
    'b14-fresnel-of-flat-normal': ('38', "Schlick's cosine taken with the floor's flat N, not the mapped n", [
        (BF, FRESNEL, FRESNEL.replace('dot(n, V)', 'dot(N, V)'))]),
    # ---- App B, Lesson 33: the tangent frame.
    'b15-no-handedness': ('33', 'B = cross(N, T), never turned round', [(BF, BFRAME, 'const vec3  B     = cross(N, T);')]),
    'b16-map-used-as-world': ('33', "the map's normal used as the world's, without the frame", [
        (BF, 'normalize(mat3(T, B, N) * TileNormal(tile))', 'normalize(TileNormal(tile))')]),
    'b17-t-and-b-swapped': ('33', 'the frame written mat3(B, T, N): u and v the other way round', [
        (BF, 'mat3(T, B, N)', 'mat3(B, T, N)')]),
    'b18-no-map': ('33', "the floor's flat N, the map never read", [
        (BF, 'normalize(mat3(T, B, N) * TileNormal(tile))', 'N')]),
    'b19-bevels-lean-inwards': ('33', 'the map leaning in, towards the tile\'s middle', [
        (BF, 'lean.x = f.x < kBevel ? -kSlope : f.x > 1.0 - kBevel ? kSlope : 0.0;', 'lean.x = f.x < kBevel ? kSlope : f.x > 1.0 - kBevel ? -kSlope : 0.0;'),
        (BF, 'lean.y = f.y < kBevel ? -kSlope : f.y > 1.0 - kBevel ? kSlope : 0.0;', 'lean.y = f.y < kBevel ? kSlope : f.y > 1.0 - kBevel ? -kSlope : 0.0;')]),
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
