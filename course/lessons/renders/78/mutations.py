# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 78's mutations: each one change to the reference engine's Lesson 78 code; Test78Robustness.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test78Robustness) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time (the earlier runner ran two at once). The flags are the earlier runner's (-O0: the tests' results
do not depend on the optimisation). ONLY='name|name' runs only those (with "unchanged"); KEEP=dir keeps each run's whole test output in dir; DRYRUN=1 only counts the
search strings (python3 /home/you/frgtools/mutcheck.py 78 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine: the page says "checked
only by reading it", and the run shows that the tests pass. The last eight were added for the FRG edition
(13 November 2026), one for each rule that had none, and one for the input attachment's null array, which the page
says no test writes. The last one was added on 22 November 2026 and run by itself (ONLY=, with "unchanged"); its line
was added to mutations.out from that run."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('query: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME) == 0) support.robustness2 = true;', '        (void)e;'),
    ('query: structure never chained', '    features.pNext = support.robustness2 ? &features2 : nullptr;   // the extension\'s structure only where it is known', '    features.pNext = nullptr;'),
    ('query: core feature not read', '    support.robustBufferAccess = features.features.robustBufferAccess == VK_TRUE;', ''),
    ('query: image read as buffer (passes)', '    support.robustImageAccess2 = features2.robustImageAccess2 == VK_TRUE;', '    support.robustImageAccess2 = features2.robustBufferAccess2 == VK_TRUE;'),
    ('query: alignments swapped (passes)', '    support.storageAlignment = properties2.robustStorageBufferAccessSizeAlignment;\n    support.uniformAlignment = properties2.robustUniformBufferAccessSizeAlignment;', '    support.storageAlignment = properties2.robustUniformBufferAccessSizeAlignment;\n    support.uniformAlignment = properties2.robustStorageBufferAccessSizeAlignment;'),
    ('query: properties not chained', '    properties.pNext = &properties2;', ''),
    ('plan: 2 without 1', '    plan.robustBufferAccess = request.bufferAccess || request.bufferAccess2;   // robustBufferAccess2 needs it (04000)', '    plan.robustBufferAccess = request.bufferAccess;'),
    ('plan: 1 always', '    plan.robustBufferAccess = request.bufferAccess || request.bufferAccess2;   // robustBufferAccess2 needs it (04000)', '    plan.robustBufferAccess = true;'),
    ('plan: extension for 1 too', '    plan.needsRobustness2 = plan.robustBufferAccess2 || plan.robustImageAccess2 || plan.nullDescriptor;', '    plan.needsRobustness2 = plan.robustBufferAccess || plan.robustImageAccess2 || plan.nullDescriptor;'),
    ('plan: no extension for null', '    plan.needsRobustness2 = plan.robustBufferAccess2 || plan.robustImageAccess2 || plan.nullDescriptor;', '    plan.needsRobustness2 = plan.robustBufferAccess2 || plan.robustImageAccess2;'),
    ('plan: null not planned', '    plan.nullDescriptor = request.nullDescriptor;', ''),
    ('plan: support not checked', '    if (!lacking.empty()) return Error(ErrorCode::FeatureUnsupported, "the device lacks " + lacking);', ''),
    ('plan: first lacking only', '        if (wanted && !supported) lacking += (lacking.empty() ? "" : ", ") + std::string(name);', '        if (wanted && !supported && lacking.empty()) lacking = name;'),
    ('plan: 2 checked against 1', '    need(plan.robustBufferAccess2, support.robustBufferAccess2, "robustBufferAccess2");', '    need(plan.robustBufferAccess2, support.robustBufferAccess, "robustBufferAccess2");'),
    ('apply: core always', '    if (plan.robustBufferAccess)\n    {\n        chain.core.features.robustBufferAccess = VK_TRUE;\n        builder.AddExtensionStruct(&chain.core);\n    }', '    chain.core.features.robustBufferAccess = plan.robustBufferAccess ? VK_TRUE : VK_FALSE;\n    builder.AddExtensionStruct(&chain.core);'),
    ('apply: core feature not set', '        chain.core.features.robustBufferAccess = VK_TRUE;\n', ''),
    ('apply: no extension', '        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);', ''),
    ('apply: extension optional', '        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);', '        builder.AddOptionalExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);'),
    ('apply: structure not chained', '        builder.AddExtensionStruct(&chain.robustness2);', ''),
    ('apply: null not set', '        chain.robustness2.nullDescriptor = plan.nullDescriptor ? VK_TRUE : VK_FALSE;', ''),
    ('apply: 2 not set', '        chain.robustness2.robustBufferAccess2 = plan.robustBufferAccess2 ? VK_TRUE : VK_FALSE;', ''),
    ('range: not rounded', '    return (bytes + alignment - 1u) & ~(alignment - 1u);   // up to the next multiple of a power of two', '    return bytes;'),
    ('range: rounded down', '    return (bytes + alignment - 1u) & ~(alignment - 1u);   // up to the next multiple of a power of two', '    return bytes & ~(alignment - 1u);'),
    ('range: one alignment too many', '    return (bytes + alignment - 1u) & ~(alignment - 1u);   // up to the next multiple of a power of two', '    return (bytes + alignment) & ~(alignment - 1u);'),
    ('range: whole is the buffer', '    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes - offset : range;', '    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes : range;'),
    ('null: buffers never', '                if (write.pBufferInfo == nullptr || write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;', '                break;'),
    ('null: feature ignored for buffers', '                if (!nullDescriptorEnabled)\n                    problems.push_back(at + "no buffer, and the nullDescriptor', '                if (false)\n                    problems.push_back(at + "no buffer, and the nullDescriptor'),
    ('null: offset not checked', '                if (info.offset != 0u || info.range != VK_WHOLE_SIZE)', '                if (info.range != VK_WHOLE_SIZE)'),
    ('null: range not checked', '                if (info.offset != 0u || info.range != VK_WHOLE_SIZE)', '                if (info.offset != 0u)'),
    ('null: 02999 only without feature', '                if (info.offset != 0u || info.range != VK_WHOLE_SIZE)', '                if (!nullDescriptorEnabled && (info.offset != 0u || info.range != VK_WHOLE_SIZE))'),
    ('null: only element 0', '        for (uint32_t e = 0; e < write.descriptorCount; ++e)', '        for (uint32_t e = 0; e < 1u; ++e)'),
    ('null: dynamic not looked at', '            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:\n', ''),
    ('null: images ignore feature', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE)'),
    ('null: input attachment allowed with feature', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE)\n                    problems.push_back(at + "no image view for an input', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)\n                    problems.push_back(at + "no image view for an input'),
    ('null: texel views never', '                if (write.pTexelBufferView != nullptr && write.pTexelBufferView[e] == VK_NULL_HANDLE && !nullDescriptorEnabled)', '                if (false)'),
    ('null: storage image not looked at', '            case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:\n                if (write.pImageInfo', '                if (write.pImageInfo'),
    ('null: storage dynamic not looked at', '            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:\n', ''),
    ('null: storage texel not looked at', '            case VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:\n', ''),
    ('null: buffer infos not checked for null', '                if (write.pBufferInfo == nullptr || write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;', '                if (write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;'),
    ('null: image infos not checked for null', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)', '                if (write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)'),
    ('apply: core given twice', '        builder.AddExtensionStruct(&chain.robustness2);', '        builder.AddExtensionStruct(&chain.core);\n        builder.AddExtensionStruct(&chain.robustness2);'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('query: structures chained always (passes)', "    features.pNext = support.robustness2 ? &features2 : nullptr;   // the extension's structure only where it is known", '    features.pNext = &features2;'),
    ('query: no early return (passes)', '    if (!support.robustness2) return support;\n', ''),
    ('plan: request checked, not the plan (passes)', '    need(plan.robustBufferAccess, support.robustBufferAccess, "robustBufferAccess");', '    need(request.bufferAccess, support.robustBufferAccess, "robustBufferAccess");'),
    ('apply: robustness2 before core', '    if (plan.robustBufferAccess)\n    {\n        chain.core.features.robustBufferAccess = VK_TRUE;\n        builder.AddExtensionStruct(&chain.core);\n    }\n    if (plan.needsRobustness2)\n    {\n        chain.robustness2.robustBufferAccess2 = plan.robustBufferAccess2 ? VK_TRUE : VK_FALSE;\n        chain.robustness2.robustImageAccess2 = plan.robustImageAccess2 ? VK_TRUE : VK_FALSE;\n        chain.robustness2.nullDescriptor = plan.nullDescriptor ? VK_TRUE : VK_FALSE;\n        builder.AddExtensionStruct(&chain.robustness2);\n        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);\n    }\n', '    if (plan.needsRobustness2)\n    {\n        chain.robustness2.robustBufferAccess2 = plan.robustBufferAccess2 ? VK_TRUE : VK_FALSE;\n        chain.robustness2.robustImageAccess2 = plan.robustImageAccess2 ? VK_TRUE : VK_FALSE;\n        chain.robustness2.nullDescriptor = plan.nullDescriptor ? VK_TRUE : VK_FALSE;\n        builder.AddExtensionStruct(&chain.robustness2);\n        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);\n    }\n    if (plan.robustBufferAccess)\n    {\n        chain.core.features.robustBufferAccess = VK_TRUE;\n        builder.AddExtensionStruct(&chain.core);\n    }\n'),
    ('apply: a local structure', '        builder.AddExtensionStruct(&chain.robustness2);', '        VkPhysicalDeviceRobustness2FeaturesEXT local = chain.robustness2;   // dies at the end of this block\n        builder.AddExtensionStruct(&local);'),
    ('null: null buffer reported with the feature', '                if (!nullDescriptorEnabled)\n                    problems.push_back(at + "no buffer, and the nullDescriptor', '                if (true)\n                    problems.push_back(at + "no buffer, and the nullDescriptor'),
    ('null: real buffers looked at', '                if (write.pBufferInfo == nullptr || write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;', '                if (write.pBufferInfo == nullptr) break;'),
    ('null: input attachment infos not checked for null (passes)', '                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE)\n', '                if (write.pImageInfo[e].imageView == VK_NULL_HANDLE)\n'),
    # ---- added 22 November 2026 (review finding G7): no test writes a plain uniform buffer with no buffer
    ('null: uniform not looked at (passes)', '            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:\n            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:\n', '            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:\n'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test78Robustness'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, name='unchanged'):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    if os.environ.get('KEEP'):                        # KEEP=dir: each run's whole test output, kept as dir/<name>.txt
        k = Path(os.environ['KEEP']); k.mkdir(parents=True, exist_ok=True)
        (k / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    print(f'{name:40s} {v} {p.split(".")[0] if v != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
