# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 78's mutations: each one change to the reference engine's Lesson 78 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10. Test78Robustness.cpp must catch every one, except those marked (passes): the ones the page says
no test can see ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the two tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 78 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
A crash's own lines (the exception, the access violation) are printed under its verdict, each after "    |".
The last eight were added for the FRG edition (13 November 2026), one for each rule that had none, and one for the input
attachment's null array, which no test writes; the last one on 22 November 2026, as no test writes a plain uniform
buffer with no buffer."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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

W = Path(tempfile.mkdtemp(prefix='mut78-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '78'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":42s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:42s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
