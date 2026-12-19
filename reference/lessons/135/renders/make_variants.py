#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/135a, Furnace), b.. App B (Apps/135b, Cornell)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

F = 'Furnace.cpp'; FC = 'Shaders/furnace.comp'
C = 'Cornell.cpp'; TF = 'Shaders/terms.frag'; BV = 'Shaders/box.vert'

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-never-walked': ('126', 'no ray query walked: no rayQueryProceedEXT', [
        (FC, '            while (rayQueryProceedEXT(ray)) {}\n', ''),
    ]),
    'a02-one-bounce-short': ('134', 'the loop stops a bounce early: bounce < maxBounces', [
        (FC, 'bounce <= push.maxBounces;', 'bounce < push.maxBounces;'),
    ]),
    'a03-answer-one-bounce-more': ('134', "the CPU's answer asked for maxBounces + 1 bounces", [
        (F, '{1.f, 1.f, 1.f}, maxBounces_);', '{1.f, 1.f, 1.f}, maxBounces_ + 1u);'),
    ]),
    'a04-emission-after-weight': ('134', 'the throughput multiplied before the emission is added', [
        (FC, '            if (furnace)\n                radiance += throughput * kEmission;\n', ''),
        (FC, '            throughput *= f * cosTheta / pdf;\n', '            throughput *= f * cosTheta / pdf;\n            if (furnace)\n                radiance += throughput * kEmission;\n'),
    ]),
    'a05-emission-without-throughput': ('134', 'the emission added without the throughput', [
        (FC, 'radiance += throughput * kEmission;', 'radiance += kEmission;'),
    ]),
    'a06-groups-rounded-down': ('134', "the groups the size over 8, rounded down, not the plan's", [
        (F, '    groups_ = plan.groups;', '    groups_ = {TargetWidth() / kGroup, TargetHeight() / kGroup, 1u};'),
    ]),
    'a07-no-cosine': ('135', 'the cosine term left out of the weight', [
        (FC, 'throughput *= f * cosTheta / pdf;', 'throughput *= f / pdf;'),
    ]),
    'a08-f-not-over-pi': ('135', 'f the albedo, not the albedo over pi', [
        (FC, 'w = CosineDirection(n, state); f = 1.0 / kPi;', 'w = CosineDirection(n, state); f = 1.0;'),
        (FC, 'f = kGrey / kPi;', 'f = kGrey;'),
        (FC, 'w = UniformDirection(n, state); f = 1.0 / kPi;', 'w = UniformDirection(n, state); f = 1.0;'),
    ]),
    'a09-uniform-pdf-over-pi': ('135', 'the uniform pdf written 1 / pi', [
        (FC, 'pdf = 1.0 / (2.0 * kPi);', 'pdf = 1.0 / kPi;'),
    ]),
    'a10-uniform-weight-albedo': ('135', "the uniform band weighted by the albedo alone, as if its directions were cosine-weighted", [
        (FC, 'w = UniformDirection(n, state); f = 1.0 / kPi; pdf = 1.0 / (2.0 * kPi);', 'w = UniformDirection(n, state); f = 1.0 / kPi; pdf = dot(w, n) / kPi;'),
    ]),
    'a11-coat-no-one-minus-f': ('38', "the white under the coat given f = 1 / pi, not (1 - F) / pi", [
        (FC, 'f = (1.0 - F) / kPi;', 'f = 1.0 / kPi;'),
    ]),
    'a12-mirror-weight-f': ('38', "the mirror's weight F, not F over the probability of choosing it", [
        (FC, 'throughput *= F / F;', 'throughput *= F;'),
    ]),
    'a13-schlick-f0-half': ('38', "the coat's F0 0.5, not 0.04: another coat, still conserving", [
        (FC, 'const float kF0 = 0.04;', 'const float kF0 = 0.5;'),
    ]),
    'a14-sky-sees-room': ('115', "the sky half's rays given the furnace's mask: they meet the room", [
        (FC, 'const uint  mask    = furnace ? kFurnaceMask : kSkyMask;', 'const uint  mask    = kFurnaceMask;'),
    ]),
    'a15-cosine-pdf-without-cosine': ('135', "the cosine-weighted pdf written 1 / pi, without its cosine", [
        (FC, 'w = CosineDirection(n, state); f = 1.0 / kPi; pdf = dot(w, n) / kPi;\n            }\n            else if (n.y > 0.0)', 'w = CosineDirection(n, state); f = 1.0 / kPi; pdf = 1.0 / kPi;\n            }\n            else if (n.y > 0.0)'),
    ]),
    'a16-room-radius-10': ('134', 'the room 10 across in radius, not 100: its walls see the ball ten times larger', [
        (F, 'constexpr float    kRoomRadius = 100.f;', 'constexpr float    kRoomRadius = 10.f;'),
    ]),
    'a17-room-normal-out': ('134', "the room's normal taken as the ball's: pointing out of the room", [
        (FC, 'const vec3 n    = room ? -normalize(p) : normalize(p);', 'const vec3 n    = normalize(p);'),
    ]),
    'a18-no-lift': ('129', 'every bounce ray started on its surface itself, not lifted off it', [
        (FC, 'const float kLift = 0.001;', 'const float kLift = 0.0;'),
    ]),
    'b01-one-sample': ('45', 'no multisampling: the views drawn straight into the target at one sample a pixel', [
        (C, '    if (samples_ != VK_SAMPLE_COUNT_4_BIT)\n        return Failed(ErrorCode::NotSupported, "this GPU cannot draw the target\'s format and D32_SFLOAT with 4 samples");\n', '    samples_ = VK_SAMPLE_COUNT_1_BIT;\n'),
        (C, '    const VkRenderingAttachmentInfo colour =\n        Rasterizer::MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});\n', '    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};\n    colour.imageView   = frame.Target().View();\n    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;\n    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;\n'),
    ]),
    'b02-resolve-sample-zero': ('45', 'the resolve keeps sample 0 of each pixel, not the average of the four', [
        (C, 'frame.Target().View(), VkClearColorValue{});', 'frame.Target().View(), VkClearColorValue{},\n                                               VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);'),
    ]),
    'b03-pipeline-one-sample': ('45', 'the pipeline made for one sample a pixel, the images for four', [
        (C, '        .SetSampleCount(samples_)\n        .AddPushConstantRange', '        .AddPushConstantRange'),
    ]),
    'b04-no-resolve': ('45', 'no resolve: the four samples drawn and never written into the target', [
        (C, 'MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{});', 'MakeResolvingColorAttachment(colour_->View(), frame.Target().View(), VkClearColorValue{},\n                                               VK_RESOLVE_MODE_NONE);'),
    ]),
    'b05-normal-not-normalized': ('09', 'the blended normal used as it arrives, not made unit length', [
        (TF, 'const vec3  n    = normalize(worldNormal);', 'const vec3  n    = worldNormal;'),
    ]),
    'b06-normal-not-normalized-lamp-normalized': ('09', 'the blended normal used as it arrives, while the direction to the lamp is made unit length with normalize()', [
        (TF, 'const vec3  n    = normalize(worldNormal);', 'const vec3  n    = worldNormal;'),
        (TF, 'const vec3  l        = toLamp / sqrt(r2);', 'const vec3  l        = normalize(toLamp);'),
    ]),
    'b07-cosine-not-clamped': ('09', "Lambert's cosine not kept at 0 or above: a lamp below the horizon counted negative", [
        (TF, 'const float cosTheta = max(dot(n, l), 0.0);', 'const float cosTheta = dot(n, l);'),
    ]),
    'b08-lamp-direction-not-unit': ('09', 'the direction to the lamp not made unit length', [
        (TF, 'const vec3  l        = toLamp / sqrt(r2);', 'const vec3  l        = toLamp;'),
    ]),
    'b09-f-not-over-pi': ('135', 'f the albedo, not the albedo over pi', [
        (TF, 'const vec3 f       = surfaceAlbedo / kPi;', 'const vec3 f       = surfaceAlbedo;'),
    ]),
    'b10-no-lamp-cosine': ('135', "the lamp's own cosine left out of dw", [
        (TF, 'const float dw       = cosLamp * (area / float(kSide * kSide)) / r2;', 'const float dw       = (area / float(kSide * kSide)) / r2;'),
    ]),
    'b11-no-distance-squared': ('135', 'dw not divided by the distance squared', [
        (TF, 'const float dw       = cosLamp * (area / float(kSide * kSide)) / r2;', 'const float dw       = cosLamp * (area / float(kSide * kSide));'),
    ]),
    'b12-no-area': ('135', "dw without the lamp's area over its points, the pdf left out", [
        (TF, 'const float dw       = cosLamp * (area / float(kSide * kSide)) / r2;', 'const float dw       = cosLamp / r2;'),
    ]),
    'b13-no-cosine-in-sum': ('135', "the cosine term left out of what is reflected", [
        (TF, 'reflected += f * kLamp * visible * cosTheta * dw;', 'reflected += f * kLamp * visible * dw;'),
    ]),
    'b14-no-shadows': ('135', 'L_i without the balls in the way: the lamp counted wherever it is above the horizon', [
        (TF, '(dot(n, l) > 0.0 && !Blocked(worldPosition, q))', '(dot(n, l) > 0.0)'),
    ]),
    'b15-emission-not-added': ('135', 'L_o without L_e: the lamp reflects nothing and adds nothing', [
        (TF, 'const vec3 shown[6] = vec3[6](emitted * kShow, vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0), emitted);', 'const vec3 shown[6] = vec3[6](emitted * kShow, vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0));'),
    ]),
    'b16-f-shown-over-pi': ('135', 'the view of f shows f itself, the albedo over pi, not f times pi', [
        (TF, 'const vec3 shown[6] = vec3[6](emitted * kShow, surfaceAlbedo, kLamp', 'const vec3 shown[6] = vec3[6](emitted * kShow, f, kLamp'),
    ]),
    'b17-emission-from-albedo': ('135', "the emission attribute read at the albedo's offset: every wall gives off light", [
        (C, 'offsetof(Vertex, emission))', 'offsetof(Vertex, albedo))'),
    ]),
    'b18-emission-not-passed': ('135', 'the vertex shader passes 0 for the emission: the lamp gives off nothing', [
        (BV, 'surfaceEmission = emission;', 'surfaceEmission = 0.0;'),
    ]),
    'b19-one-lamp-point': ('135', "the lamp sampled at its centre alone, its whole area there", [
        (TF, 'const int   kSide       = 4;', 'const int   kSide       = 1;'),
    ]),
    'b20-floor-normal-down': ('09', "the floor's normal pointing down, out of the box", [
        (C, "quad({-1, 0, -1}, {2, 0, 0}, {0, 0, 2}, {0, 1, 0}, kWhite, 0.f);    // floor", "quad({-1, 0, -1}, {2, 0, 0}, {0, 0, 2}, {0, -1, 0}, kWhite, 0.f);   // floor"),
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
