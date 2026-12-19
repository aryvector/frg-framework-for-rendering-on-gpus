#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
A run named a.. changes App A (Apps/127a, Twins), b.. App B (Apps/127b, Divergence)."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

T = 'Twins.cpp'; IN = 'Shaders/inline.comp'; PA = 'Shaders/panel.comp'; FL = 'Shaders/floor.rchit'; BA = 'Shaders/ball.rchit'
D = 'Divergence.cpp'; DV = 'Shaders/divergence.comp'

CAMERA_Q = 'rayQueryInitializeEXT(camera, scene, gl_RayFlagsOpaqueEXT, 0xFF, kEye'
SHADOW_CALL = '0xFF, 0, 0, 1, point, 0.001, sun.toSun.xyz, 100.0, 1);'
BALLOTS = ('    uint taken = 0u;\n    for (uint b = 0u; b < kBranches; ++b)\n'
           '        if (subgroupBallotBitCount(subgroupBallot(branch == b)) > 0u)\n            ++taken;\n')
SHUFFLE = ('    for (uint32_t i = static_cast<uint32_t>(rays.size()) - 1u; i > 0u; --i)\n'
           '        std::swap(rays[i], rays[random.Below(i + 1u)]);')
PANEL_BARRIER = ('    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
                 '                              VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
                 '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n')
CLEAR_BARRIER = ('    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
                 '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
                 '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n'
                 '    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,')
REVERSED = [
    (T, '    timer_->Begin(cb, 1u);\n    rayTracing_->Bind(cb);', '    timer_->End(cb, 1u);\n    rayTracing_->Bind(cb);'),
    (T, 'callableRegion_, view_, view_, 1u);\n    timer_->End(cb, 1u);', 'callableRegion_, view_, view_, 1u);\n    timer_->Begin(cb, 1u);'),
]

# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-instance-id': ('127', "the floor told from a ball by the instance's place, not its custom index", [
        (IN, 'rayQueryGetIntersectionInstanceCustomIndexEXT(camera, true)', 'rayQueryGetIntersectionInstanceIdEXT(camera, true)'),
    ]),
    'a02-camera-not-walked': ('127', "the inline camera's query never walked: no rayQueryProceedEXT", [
        (IN, '    while (rayQueryProceedEXT(camera)) {}\n', ''),
    ]),
    'a03-camera-first-hit': ('127', "the inline camera's query ended at its first hit", [
        (IN, CAMERA_Q, CAMERA_Q.replace('gl_RayFlagsOpaqueEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT')),
    ]),
    'a04-shadow-tmin-0': ('127', 'the inline shadow query from tmin 0', [
        (IN, 'point, 0.001,\n                          sun.toSun.xyz, 100.0);', 'point, 0.0,\n                          sun.toSun.xyz, 100.0);'),
    ]),
    'a05-shadow-not-walked': ('127', 'the inline shadow query never walked', [
        (IN, '    while (rayQueryProceedEXT(shadow)) {}\n', ''),
    ]),
    'a06-shadow-no-first-hit': ('127', 'the inline shadow query without gl_RayFlagsTerminateOnFirstHitEXT', [
        (IN, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, point', 'gl_RayFlagsOpaqueEXT, 0xFF, point'),
    ]),
    'a07-ball-normal-up': ('127', "the inline balls' normal taken as the floor's, up", [
        (IN, 'const vec3 normal = normalize(point - rayQueryGetIntersectionObjectToWorldEXT(camera, true)[3]);', 'const vec3 normal = vec3(0.0, 1.0, 0.0);'),
    ]),
    'a08-no-barrier-before-panel': ('127', 'no barrier between the two ways and the panel', [
        (T, PANEL_BARRIER, ''),
    ]),
    'a09-panel-compares-nothing': ('127', 'the panel compares each pixel of the left view with itself', [
        (PA, 'if (byPipeline != imageLoad(inlineView, pixel))', 'if (byPipeline != imageLoad(pipelineView, pixel))'),
    ]),
    'a10-balls-offset-0': ('119', "the balls' instances with binding table offset 0", [
        (T, 'add(place, k + 1u, kBallRecord, *ball_)', 'add(place, k + 1u, kFloorRecord, *ball_)'),
    ]),
    'a11-hit-records-swapped': ('119', "the hit records in the other order: the balls' group first", [
        (T, 'const uint32_t hit[]  = {kFloorGroup, kBallGroup};', 'const uint32_t hit[]  = {kBallGroup, kFloorGroup};'),
    ]),
    'a12-miss-records-swapped': ('119', "the miss records in the other order: the shadow's first", [
        (T, 'const uint32_t miss[] = {kSkyGroup, kShadowGroup};', 'const uint32_t miss[] = {kShadowGroup, kSkyGroup};'),
    ]),
    'a13-shadow-miss-index-0': ('119', "the shadow rays with miss index 0, the sky's", [
        (FL, SHADOW_CALL, SHADOW_CALL.replace('0, 0, 1,', '0, 0, 0,')),
        (BA, SHADOW_CALL, SHADOW_CALL.replace('0, 0, 1,', '0, 0, 0,')),
    ]),
    'a14-recursion-1': ('119', 'the pipeline made with a recursion depth of 1', [
        (T, 'rt.SetMaxRecursionDepth(2u)', 'rt.SetMaxRecursionDepth(1u)'),
    ]),
    'a15-shadow-runs-hit-shaders': ('119', 'the shadow rays without gl_RayFlagsSkipClosestHitShaderEXT', [
        (FL, ' | gl_RayFlagsSkipClosestHitShaderEXT,', ','),
        (BA, ' | gl_RayFlagsSkipClosestHitShaderEXT,', ','),
    ]),
    'a16-push-for-raygen': ('119', 'the push constant range declared for the ray generation stage, not closest hit', [
        (T, '.AddPushConstantRange(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, 0u, sizeof(glm::vec4))', '.AddPushConstantRange(VK_SHADER_STAGE_RAYGEN_BIT_KHR, 0u, sizeof(glm::vec4))'),
        (T, 'vkCmdPushConstants(cb, rayTracing_->Layout(), VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR,', 'vkCmdPushConstants(cb, rayTracing_->Layout(), VK_SHADER_STAGE_RAYGEN_BIT_KHR,'),
    ]),
    'a17-pipeline-shadow-no-first-hit': ('119', "the pipeline's shadow rays without gl_RayFlagsTerminateOnFirstHitEXT", [
        (FL, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsSkipClosestHitShaderEXT'),
        (BA, 'gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT', 'gl_RayFlagsOpaqueEXT | gl_RayFlagsSkipClosestHitShaderEXT'),
    ]),
    'a18-pipeline-region-reversed': ('80', "the pipeline's region ended before it began", REVERSED),
    'a19-inline-region-not-ended': ('80', 'the inline region never ended', [
        (T, '    timer_->End(cb, 2u);\n', ''),
    ]),
    'a20-timer-never-reset': ('80', "the timer's queries never reset", [
        (T, '    timer_->Reset(cb);\n', ''),
    ]),
    'a21-frame-region-not-ended': ('80', "the frame's region never ended", [
        (T, '    timer_->End(cb, 0u);\n', ''),
    ]),
    'a22-reversed-unvalidated': ('80', "the pipeline's region ended before it began, and ValidateTimings left out", REVERSED + [
        (T, 'if (took[k] && (!frameTime || !Profiling::ValidateTimings({{names[k], *took[k]}}, *frameTime).empty()))', 'if (took[k] && !frameTime)'),
    ]),
    'a23-inline-no-query': ('127', 'the inline view starts no query: no rayQueryInitializeEXT', [
        (IN, '    ' + CAMERA_Q + ', 0.001, dir, 100.0);\n', ''),
        (IN, '    rayQueryInitializeEXT(shadow, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, point, 0.001,\n'
             '                          sun.toSun.xyz, 100.0);\n', ''),
    ]),
    'a24-inline-sky-flat': ('127', "the inline sky branch gives the horizon's colour at every height", [
        (IN, 'colour = mix(vec3(0.95, 0.85, 0.70), vec3(0.35, 0.55, 0.85), sky);', 'colour = vec3(0.95, 0.85, 0.70);'),
    ]),
    'b01-not-walked': ('127', 'no query walked: no rayQueryProceedEXT at all', [
        (DV, '    while (rayQueryProceedEXT(camera)) {}\n', ''),
        (DV, '        while (rayQueryProceedEXT(mirror)) {}\n', ''),
    ]),
    'b02-stored-at-lane': ('127', "a shuffled lane's colour stored at its own pixel, not its ray's", [
        (DV, 'imageStore(picture, home + ivec2(int(side) * view, 0), vec4(colour, 1.0));', 'imageStore(picture, lane, vec4(colour, 1.0));'),
    ]),
    'b03-not-shuffled': ('127', 'the right half traces its own pixels: the shuffle never read', [
        (DV, 'const uint  ray = side == 0u ? uint(own.y * view + own.x) : shuffle.rays[own.y * view + own.x];', 'const uint  ray = uint(own.y * view + own.x);'),
    ]),
    'b04-mirror-tmin-0': ('127', "the mirror's second query from tmin 0", [
        (DV, 'rayQueryInitializeEXT(mirror, scene, gl_RayFlagsOpaqueEXT, 0xFF, point, 0.001, bounce, 100.0);', 'rayQueryInitializeEXT(mirror, scene, gl_RayFlagsOpaqueEXT, 0xFF, point, 0.0, bounce, 100.0);'),
    ]),
    'b05-ballot-after-branching': ('63', 'the ballots taken inside the branches, after the lanes have parted', [
        (DV, BALLOTS, BALLOTS.replace('if (subgroupBallotBitCount(subgroupBallot(branch == b)) > 0u)', 'if (branch == b && subgroupBallotBitCount(subgroupBallot(true)) > 0u)')),
    ]),
    'b06-inclusive-count': ('63', 'subgroupBallotInclusiveBitCount, not subgroupBallotBitCount', [
        (DV, 'if (subgroupBallotBitCount(subgroupBallot(branch == b)) > 0u)', 'if (subgroupBallotInclusiveBitCount(subgroupBallot(branch == b)) > 0u)'),
    ]),
    'b07-no-ballot': ('63', 'no ballot: each lane counts only its own branch', [
        (DV, '        if (subgroupBallotBitCount(subgroupBallot(branch == b)) > 0u)', '        if (branch == b)'),
    ]),
    'b08-every-lane-adds': ('63', "every lane adds its subgroup's count: no subgroupElect", [
        (DV, '    if (subgroupElect())\n', '    if (true)\n'),
    ]),
    'b09-no-barrier-after-clear': ('127', 'no barrier between the clear and the dispatch', [
        (D, CLEAR_BARRIER, CLEAR_BARRIER[CLEAR_BARRIER.index('    Resources::'):]),
    ]),
    'b11-sattolo': ('139', 'Below(i), not Below(i + 1): no place may keep its own ray', [
        (D, 'rays[random.Below(i + 1u)]', 'rays[random.Below(i)]'),
    ]),
    'b12-random-with-repeats': ('139', 'each lane a ray drawn at random, with repeats: not a shuffle', [
        (D, SHUFFLE, '    for (uint32_t& ray : rays)\n        ray = random.Below(static_cast<uint32_t>(rays.size()));'),
    ]),
    'b13-upwards': ('139', 'the shuffle run upwards, from place 0, each place swapped with any place', [
        (D, SHUFFLE, '    for (uint32_t i = 0u; i < static_cast<uint32_t>(rays.size()); ++i)\n'
                     '        std::swap(rays[i], rays[random.Below(static_cast<uint32_t>(rays.size()))]);'),
    ]),
    'b14-sky-flat': ('127', "the sky's branch gives the horizon's colour at every height", [
        (DV, '        colour = Sky(dir);', '        colour = vec3(0.93, 0.86, 0.74);'),
    ]),
    'b15-matte-unshaded': ('127', "the matte ball's branch without the light's cosine", [
        (DV, 'colour = vec3(0.85, 0.25, 0.20) * Lambert(normal);', 'colour = vec3(0.85, 0.25, 0.20);'),
    ]),
    'b16-bands-swapped': ('127', "the striped ball's bands the other way round: white where green belongs", [
        (DV, 'fract(point.y * 8.0) < 0.5 ?', 'fract(point.y * 8.0) >= 0.5 ?'),
    ]),
    'b17-ballot-of-the-others': ('63', 'each ballot asks which lanes do not take the branch', [
        (DV, 'subgroupBallot(branch == b)', 'subgroupBallot(branch != b)'),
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
