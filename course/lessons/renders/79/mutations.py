# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 79's mutations: each one change to the reference engine's Lesson 79 code; Test79ExternalMemory.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test79ExternalMemory) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); KEEP=folder keeps each run's whole output there; DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 79 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine (Linux, lavapipe): the
page says "checked only by reading it" (or only on Windows, or only on a GPU that says DEDICATED_ONLY), and the run
shows that the tests pass. "buffer: usage not asked" is not marked: whether the validation layer reports a usage of 0
depends on its version, and the run says. The Windows code (#ifdef _WIN32) is not compiled here, so a change to it
cannot change what runs: none is listed; the two #else answers are. The last eight were added for the FRG edition
(13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('buffer: export bit as import', '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,\n            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};', '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,\n            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};'),
    ('buffer: dedicated never (passes)', '            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};', '            false};'),
    ('buffer: usage not asked', '    info.usage = usage;\n    info.handleType = handleType;\n    VkExternalBufferProperties', '    info.handleType = handleType;\n    VkExternalBufferProperties'),
    ('semaphore: always exportable', '    return {(f & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u,\n            false};', '    return {true, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u, false};'),
    ('ids: driver from device', '        ids.driver[k] = id.driverUUID[k];', '        ids.driver[k] = id.deviceUUID[k];'),
    ('ids: half copied', '    for (uint32_t k = 0; k < VK_UUID_SIZE; ++k)\n    {\n        ids.device[k]', '    for (uint32_t k = 0; k < VK_UUID_SIZE / 2u; ++k)\n    {\n        ids.device[k]'),
    ('check: fd not checked', '    if (!windows && exported.fd < 0) problems.push_back("no file descriptor: none was exported, or an import has taken it");', ''),
    ('check: win32 handle not checked', '    if (windows && exported.win32Handle == nullptr)\n        problems.push_back("no handle: none was exported, or it was closed");\n', ''),
    ('check: win32 types as others', '    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT ||\n                         exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;', '    const bool windows = false;'),
    ('check: KMT left out', '    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT ||\n                         exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;', '    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;'),
    ('check: 01742 for the Windows types', '        const std::string vuid = windows ? "01743" : "01742";', '        const std::string vuid = "01742";'),
    ('check: device not compared', '        if (exported.ids.device != import.ids.device)', '        if (false)'),
    ('check: driver not compared', '        if (exported.ids.driver != import.ids.driver)', '        if (false)'),
    ('check: size not compared', '        if (import.allocationSize != exported.allocationSize)', '        if (false)'),
    ('check: size larger allowed', '        if (import.allocationSize != exported.allocationSize)', '        if (import.allocationSize < exported.allocationSize)'),
    ('check: type not compared', '        if (import.memoryTypeIndex != exported.memoryTypeIndex)', '        if (false)'),
    ('check: opaque rules for every type', '    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The', '    {\n        // The'),
    ('check: opaque rules not for Windows', '    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The', '    if (exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The'),
    ('check: buffer types not checked', '    if ((import.bufferHandleTypes & exported.handleType) == 0u)', '    if (false)'),
    ('allocate: any type', '           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))', '           !(((requirements.memoryTypeBits >> type) & 1u)))'),
    ('allocate: properties any of', '           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))', '           !(((requirements.memoryTypeBits >> type) & 1u) && (properties == 0u || (memory.memoryTypes[type].propertyFlags & properties) != 0u)))'),
    ('allocate: always OPAQUE_FD (passes)', '    exportInfo.handleTypes = handleType;', '    exportInfo.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;'),
    ('allocate: no export info', '    allocate.pNext = &exportInfo;\n    allocate.allocationSize = requirements.size;', '    allocate.allocationSize = requirements.size;'),
    ('allocate: none found not refused', '    if (type == memory.memoryTypeCount)\n        return Error(ErrorCode::FeatureUnsupported, "no memory type the buffer allows has the properties asked for");', '    if (type == memory.memoryTypeCount) type = 0u;'),
    ('export: no pointer check', '    if (getFd == nullptr)\n        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd");', ''),
    ('export: size not carried', '    out.allocationSize = memory.allocationSize;   // what an import must use (01742)', ''),
    ('export: type not carried (passes)', '(01742)\n    out.memoryTypeIndex = memory.memoryTypeIndex;\n    out.ids', '(01742)\n    out.ids'),
    ('export: ids not carried', '    out.ids = QueryDeviceIds(device.PhysicalHandle());\n    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryFd', '    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryFd'),
    ('win32: export off Windows answers otherwise', '    return Error(ErrorCode::FeatureUnsupported, "NT handles are Windows only: on Linux, ExportMemoryFd");', '    return Error(ErrorCode::NotSupported, "NT handles are Windows only: on Linux, ExportMemoryFd");'),
    ('win32: import off Windows answers otherwise', '    return Error(ErrorCode::FeatureUnsupported, "NT handles are Windows only: on Linux, ImportMemoryFd");', '    return Error(ErrorCode::NotSupported, "NT handles are Windows only: on Linux, ImportMemoryFd");'),
    ('import: check skipped', 'bufferHandleTypes)\n{\n    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),\n                              bufferHandleTypes};\n    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);\n    if (!problems.empty())\n    {\n        std::string detail;\n        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;\n        return Error(ErrorCode::InvalidArgument, detail);', 'bufferHandleTypes)\n{\n    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),\n                              bufferHandleTypes};\n    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);\n    if (false)\n    {\n        std::string detail;\n        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;\n        return Error(ErrorCode::InvalidArgument, detail);'),
    ('import: fd kept', '    exported.fd = -1;   // Vulkan\'s now: "must not perform any operations on the file descriptor after a successful import"', ''),
    ('import: fd taken on refusal', '        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR', '        exported.fd = -1;\n        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR'),
    ('import: fd taken before the call', '    importInfo.fd = exported.fd;\n', '    importInfo.fd = exported.fd;\n    exported.fd = -1;\n'),
    ('import: first problem only', '        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;\n        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR', '        detail = problems[0];\n        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('buffer: sType of the answer left out', '    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES;\n', ''),
    ('check: driver before device', '        if (exported.ids.device != import.ids.device)\n            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");\n        if (exported.ids.driver != import.ids.driver)\n            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");', '        if (exported.ids.driver != import.ids.driver)\n            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");\n        if (exported.ids.device != import.ids.device)\n            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");'),
    ('allocate: twice the requirement', '    allocate.allocationSize = requirements.size;\n    allocate.memoryTypeIndex = type;\n    ExportableMemory out{VK_NULL_HANDLE, requirements.size, type};', '    allocate.allocationSize = 2u * requirements.size;\n    allocate.memoryTypeIndex = type;\n    ExportableMemory out{VK_NULL_HANDLE, 2u * requirements.size, type};'),
    ('allocate: dedicated ignored (passes)', '    exportInfo.pNext = dedicated ? &only : nullptr;', '    exportInfo.pNext = nullptr;'),
    ('allocate: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory for export", r);', '    (void)r;'),
    ('export: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryFdKHR", r);', '    (void)r;'),
    ('import: half the size', '    importInfo.fd = exported.fd;\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize;', '    importInfo.fd = exported.fd;\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize / 2u;'),
    ('import: Vulkan refusal as InvalidArgument', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing a file descriptor", r);', '    if (r != VK_SUCCESS) return Error(ErrorCode::InvalidArgument, "vkAllocateMemory importing a file descriptor", r);'),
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
for t in ('TestMain', 'TestCraft', 'Test79ExternalMemory'):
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
    if os.environ.get('KEEP'):                        # KEEP=folder: each run's whole test output, as <name>.txt
        k = Path(os.environ['KEEP']); k.mkdir(parents=True, exist_ok=True)
        (k / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2)) and 'not run' not in p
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
