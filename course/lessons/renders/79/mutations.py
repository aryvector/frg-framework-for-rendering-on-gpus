# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 79's mutations: each one change to the reference engine's Lesson 79 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 11. Test79ExternalMemory.cpp must catch every one, except those marked (passes): the ones the page
says no test can see here ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. The GPU is an
AMD Radeon RX 9070 XT (AMD's driver 26.10.1), the only Vulkan device, with validation layer 1.4.357: the course's
lavapipe has no external memory. Its tests share memory through an NT handle (OPAQUE_WIN32), and one test, of a file
descriptor import, is skipped in every run: ImportMemoryFd never runs here, and ExportMemoryFd only on a device without
its extension, so a mutation of either that only a successful fd export or import would show is MISSED, marked (passes).
A mutation is a (name, search, replace) triple, applied to refimpl.cpp.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 79 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes or stops), MISSED (every test passes), WAITS (a
function is still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 13 December 2026. The earlier list's two mutations of code for other systems went with that code;
"allocate: always OPAQUE_FD" lost its "(passes)" (the tests ask for OPAQUE_WIN32 here); the fd export's and import's
mutations that only a working file descriptor shows gained it, and so did "buffer: export bit as import" (on this GPU the
two bits are equal for each type the tests ask); the "win32" ones are new, for the rules of Step 11 the
earlier run could not reach."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
CHECK_FD = ('    if (!problems.empty())\n    {\n        std::string detail;\n'
            '        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;\n'
            '        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR')
CHECK_NT = CHECK_FD.replace('VkImportMemoryFdInfoKHR', 'VkImportMemoryWin32' + 'HandleInfoKHR')
M = [
    ('buffer: export bit as import (passes)', '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,\n            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};', '    return {(f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,\n            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};'),
    ('buffer: dedicated never (passes)', '            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};', '            false};'),
    ('buffer: usage not asked', '    info.usage = usage;\n    info.handleType = handleType;\n    VkExternalBufferProperties', '    info.handleType = handleType;\n    VkExternalBufferProperties'),
    ('buffer: sType of the answer left out', '    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES;\n', ''),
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
    ('check: driver before device', '        if (exported.ids.device != import.ids.device)\n            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");\n        if (exported.ids.driver != import.ids.driver)\n            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");', '        if (exported.ids.driver != import.ids.driver)\n            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");\n        if (exported.ids.device != import.ids.device)\n            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");'),
    ('check: size not compared', '        if (import.allocationSize != exported.allocationSize)', '        if (false)'),
    ('check: size larger allowed', '        if (import.allocationSize != exported.allocationSize)', '        if (import.allocationSize < exported.allocationSize)'),
    ('check: type not compared', '        if (import.memoryTypeIndex != exported.memoryTypeIndex)', '        if (false)'),
    ('check: opaque rules for every type', '    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The', '    {\n        // The'),
    ('check: opaque rules not for Windows', '    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The', '    if (exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)\n    {\n        // The'),
    ('check: buffer types not checked', '    if ((import.bufferHandleTypes & exported.handleType) == 0u)', '    if (false)'),
    ('allocate: any type', '           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))', '           !(((requirements.memoryTypeBits >> type) & 1u)))'),
    ('allocate: properties any of', '           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))', '           !(((requirements.memoryTypeBits >> type) & 1u) && (properties == 0u || (memory.memoryTypes[type].propertyFlags & properties) != 0u)))'),
    ('allocate: none found not refused', '    if (type == memory.memoryTypeCount)\n        return Error(ErrorCode::FeatureUnsupported, "no memory type the buffer allows has the properties asked for");', '    if (type == memory.memoryTypeCount) type = 0u;'),
    ('allocate: always OPAQUE_FD', '    exportInfo.handleTypes = handleType;', '    exportInfo.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;'),
    ('allocate: no export info', '    allocate.pNext = &exportInfo;\n    allocate.allocationSize = requirements.size;', '    allocate.allocationSize = requirements.size;'),
    ('allocate: twice the requirement', '    allocate.allocationSize = requirements.size;\n    allocate.memoryTypeIndex = type;\n    ExportableMemory out{VK_NULL_HANDLE, requirements.size, type};', '    allocate.allocationSize = 2u * requirements.size;\n    allocate.memoryTypeIndex = type;\n    ExportableMemory out{VK_NULL_HANDLE, 2u * requirements.size, type};'),
    ('allocate: dedicated ignored (passes)', '    exportInfo.pNext = dedicated ? &only : nullptr;', '    exportInfo.pNext = nullptr;'),
    ('allocate: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory for export", r);', '    (void)r;'),
    ('fd export: no pointer check', '    if (getFd == nullptr)\n        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd");', ''),
    ('fd export: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryFdKHR", r);', '    (void)r;'),
    ('fd export: size not carried (passes)', '    out.allocationSize = memory.allocationSize;   // what an import must use (01742)', ''),
    ('fd export: type not carried (passes)', '(01742)\n    out.memoryTypeIndex = memory.memoryTypeIndex;\n    out.ids', '(01742)\n    out.ids'),
    ('fd export: ids not carried (passes)', '    out.ids = QueryDeviceIds(device.PhysicalHandle());\n    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryFd', '    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryFd'),
    ('fd import: check skipped (passes)', CHECK_FD, CHECK_FD.replace('    if (!problems.empty())', '    if (false)')),
    ('fd import: first problem only (passes)', CHECK_FD, CHECK_FD.replace('        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;', '        detail = problems[0];')),
    ('fd import: half the size (passes)', '    importInfo.fd = exported.fd;\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize;', '    importInfo.fd = exported.fd;\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize / 2u;'),
    ('fd import: Vulkan refusal as InvalidArgument (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing a file descriptor", r);', '    if (r != VK_SUCCESS) return Error(ErrorCode::InvalidArgument, "vkAllocateMemory importing a file descriptor", r);'),
    ('fd import: fd kept (passes)', '    exported.fd = -1;   // Vulkan\'s now: "must not perform any operations on the file descriptor after a successful import"', ''),
    ('fd import: fd taken on refusal (passes)', '        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR', '        exported.fd = -1;\n        return Error(ErrorCode::InvalidArgument, detail);\n    }\n    VkImportMemoryFdInfoKHR'),
    ('fd import: fd taken before the call (passes)', '    importInfo.fd = exported.fd;\n', '    importInfo.fd = exported.fd;\n    exported.fd = -1;\n'),
    ('win32 export: no pointer check', '    if (getHandle == nullptr)\n        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_win32");', ''),
    ('win32 export: handle type not set', '    out.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;\n    HANDLE handle', '    HANDLE handle'),
    ('win32 export: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryWin32HandleKHR", r);', '    (void)r;'),
    ('win32 export: size not carried', '    out.allocationSize = memory.allocationSize;    // what an import must use (01743)\n', ''),
    ('win32 export: type not carried (passes)', '(01743)\n    out.memoryTypeIndex = memory.memoryTypeIndex;\n', '(01743)\n'),
    ('win32 export: ids not carried', '    out.ids = QueryDeviceIds(device.PhysicalHandle());\n    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryWin32', '    return out;\n}\n\nResult<VkDeviceMemory> ImportMemoryWin32'),
    ('win32 import: check skipped', CHECK_NT, CHECK_NT.replace('    if (!problems.empty())', '    if (false)')),
    ('win32 import: first problem only', CHECK_NT, CHECK_NT.replace('        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;', '        detail = problems[0];')),
    ('win32 import: half the size', '    importInfo.handle = static_cast<HANDLE>(exported.win32Handle);\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize;', '    importInfo.handle = static_cast<HANDLE>(exported.win32Handle);\n    VkMemoryAllocateInfo allocate{};\n    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;\n    allocate.pNext = &importInfo;\n    allocate.allocationSize = exported.allocationSize / 2u;'),
    ('win32 import: Vulkan refusal as InvalidArgument (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing an NT handle", r);', '    if (r != VK_SUCCESS) return Error(ErrorCode::InvalidArgument, "vkAllocateMemory importing an NT handle", r);'),
]



def pairs(m):
    return m[1] if isinstance(m[1], list) else [(m[1], m[2])]


def mutate(m):
    text = REF
    for a, b in pairs(m):
        assert text.count(a) == 1, (m[0], a[:60], text.count(a))
        text = text.replace(a, b)
    return text


for m in M: mutate(m)
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut79-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '79'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    if passing == 'no summary' and failed: passing = f'no summary: the run stopped, exit {p.returncode}'
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [m for i, m in enumerate(M) if i % n == k - 1 and (not ONLY or m[0] in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for m in JOBS:
    v, p, f, lines = run(mutate(m))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', m[0]).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{m[0]:56s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
