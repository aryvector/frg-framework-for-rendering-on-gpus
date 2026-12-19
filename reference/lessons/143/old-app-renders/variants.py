"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson143) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 143: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, re, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson143')
APP = W / 'apps' / 'lesson143'
GIVEN = ('README.md', 'expected.spec')   # main.cpp and shader.comp from the reference app (job D: the learner writes both)
V = [
    ('the reference app, unchanged', []),
    ('paths ended at total internal reflection', [('shader.comp', "      const float F = Fresnel(cosi, eta, cost);\n", "      const float F = Fresnel(cosi, eta, cost);\n      if (F >= 1.0) break;\n")]),
    ('the index ratio upside down', [('shader.comp', "const float eta = inside ? kIndex : 1.0 / kIndex;", "const float eta = inside ? 1.0 / kIndex : kIndex;")]),
    ('the weight multiplied by F as well as chosen with F', [('shader.comp', "    float value = 0.0;\n", "    float value = 0.0, weight = 1.0;\n"),
        ('shader.comp', "        d = d + 2.0 * cosi * facing;\n", "        d = d + 2.0 * cosi * facing;\n        weight *= F;\n"),
        ('shader.comp', "        inside = !inside;\n", "        inside = !inside;\n        weight *= 1.0 - F;\n"),
        ('shader.comp', "    sum += value;\n", "    sum += value * weight;\n")]),
    ('Fresnel reflection ignored', [('shader.comp', "  return 0.5 * (rs * rs + rp * rp);", "  return 0.0;")]),
    ('16 paths pushed, not 256', [('main.cpp', "const uint32_t pushed[2] = {1u, 256u};", "const uint32_t pushed[2] = {1u, 16u};")]),
    ('the push constants never recorded', [('main.cpp', "        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);\n", "")]),
    ('the furnace count over the whole frame', [('main.cpp', "for (uint32_t x = 0; x < W / 2; ++x) off +=", "for (uint32_t x = 0; x < W; ++x) off +=")]),
    ("Lesson 135's ray-query device kept", [('main.cpp',
        "    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).Build(instance), \"Creating the device\");\n"
        "    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().Build(device), \"Creating the allocator\");\n",
        "    VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};\n"
        "    asFeatures.accelerationStructure = VK_TRUE;\n"
        "    VkPhysicalDeviceRayQueryFeaturesKHR rqFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};\n"
        "    rqFeatures.rayQuery = VK_TRUE;\n"
        "    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).SetBufferDeviceAddress(true)\n"
        "                           .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)\n"
        "                           .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)\n"
        "                           .AddExtensionStruct(&asFeatures).AddExtensionStruct(&rqFeatures).Build(instance), \"Creating the device\");\n"
        "    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(device), \"Creating the allocator\");\n")]),    # Added 11 November (job D).
    ("Schlick's approximation in place of the exact Fresnel", [('shader.comp',
        "  const float rs = (eta * cosi - cost) / (eta * cosi + cost), rp = (cosi - eta * cost) / (cosi + eta * cost);\n  return 0.5 * (rs * rs + rp * rp);",
        "  const float c = eta > 1.0 ? cost : cosi, r0 = (1.0 - kIndex) / (1.0 + kIndex);\n  return r0 * r0 + (1.0 - r0 * r0) * pow(1.0 - c, 5.0);")]),
    ('the outward normal used inside the glass, not turned round', [('shader.comp', "const vec3 facing = inside ? -n : n;", "const vec3 facing = n;")]),
    ('the store rounded up, as a GPU that rounds up', [('shader.comp', "  imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));",
        "  imageStore(frame, px, vec4(vec3(ceil(sum / float(pc.samples) * 255.0) / 255.0), 1.0));")]),
    ('the next rays from the hit point itself, not 1e-4 off it', [('shader.comp', "        o = p + facing * 1e-4;\n", "        o = p;\n"),
                                                                 ('shader.comp', "        o = p - facing * 1e-4;\n", "        o = p;\n")]),
]
LOGLINE = re.compile(r'\sLesson143\s+(.*?)\s{2,}main\.cpp:\d+\s*$')   # the app's own lines in build/run.log, without time and place
ONLY = os.environ.get('ONLY', '')
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in GIVEN:
        shutil.copy(C / 'apps' / 'lesson143' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        shutil.copy(REF / g, APP / g)
    for f, a, b in pairs:
        t = (APP / f).read_text()
        assert t.count(a) == 1, (name, a)
        (APP / f).write_text(t.replace(a, b))
    r = subprocess.run(['./RunApps.sh', '143'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    log = APP / 'build' / 'run.log'
    for line in (log.read_text().splitlines() if log.exists() else []):
        m = LOGLINE.search(line)
        if m: print('  run.log: ' + m.group(1))
