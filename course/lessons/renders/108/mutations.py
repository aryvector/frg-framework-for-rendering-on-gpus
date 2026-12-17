# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 108's mutations: each one change to the reference engine's Lesson 108 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test108Diagnostics.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test108Diagnostics.cpp: 4 + 8 = 12 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output of
the last run in that file; `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading", and the
run shows that the tests pass. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
OVERLAP = '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap'
UNMATCHED = '            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");'
M = [
    # Step 7: names and labels
    ('7 load: no check', '    if (!out.name_ || !out.begin_ || !out.end_ || !out.insert_ || !out.queueBegin_ || !out.queueEnd_)\n        return Error(ErrorCode::FeatureUnsupported, "the instance', '    if (false)\n        return Error(ErrorCode::FeatureUnsupported, "the instance'),
    ('7 load: the insert command asked by a wrong name', 'load("vkCmdInsertDebugUtilsLabelEXT")', 'load("vkCmdInsertDebugUtilsLabel")'),
    ('7 name: never given', '    return name_(device, &info);', '    (void)device;\n    return VK_SUCCESS;'),
    ('7 name: the type ignored', '    info.objectType = type;\n    info.objectHandle = handle;', '    info.objectType = VK_OBJECT_TYPE_UNKNOWN;\n    info.objectHandle = handle;'),
    ('7 name: result dropped (passes)', '    return name_(device, &info);', '    name_(device, &info);\n    return VK_SUCCESS;'),
    ('7 begin: colour ignored', '    std::memcpy(label.color, colour.data(), sizeof label.color);\n    begin_(cmd, &label);', '    begin_(cmd, &label);'),
    ('7 insert: never called', '    insert_(cmd, &label);', '    (void)label;'),
    ('7 end: never called (passes)', 'void DebugUtils::End(VkCommandBuffer cmd) const\n{\n    end_(cmd);\n}', 'void DebugUtils::End(VkCommandBuffer cmd) const\n{\n    (void)cmd;\n}'),
    ('7 queue: begin never called', '    queueBegin_(queue, &label);', '    (void)label;'),
    ('7 queue: end never called', '    queueEnd_(queue);', '    (void)queue;'),
    # Step 8: a queue's labels
    ('8 labels: a stack per command buffer', 'std::vector<std::string> QueueLabels::Submit(std::span<const LabelEvent> events)\n{\n    std::vector<std::string> problems;', 'std::vector<std::string> QueueLabels::Submit(std::span<const LabelEvent> events)\n{\n    open_.clear();\n    std::vector<std::string> problems;'),
    ('8 labels: the outermost ended', '        open_.pop_back();   // the innermost', '        open_.erase(open_.begin());'),
    ('8 labels: an end with none open not reported', UNMATCHED, ''),
    ('8 labels: break after an unmatched end', UNMATCHED + '\n            continue;', UNMATCHED + '\n            break;'),
    ('8 submit: a region left open reported', '        open_.pop_back();   // the innermost\n    }\n    return problems;', '        open_.pop_back();   // the innermost\n    }\n    if (!open_.empty()) problems.push_back("a label left open at the end of a command buffer");\n    return problems;'),
    ('8 where: innermost first', '    for (const std::string& name : open_) where += (where.empty() ? "" : " > ") + name;', '    for (auto it = open_.rbegin(); it != open_.rend(); ++it) where += (where.empty() ? "" : " > ") + *it;'),
    ('8 lost: any error', '    return result == VK_ERROR_DEVICE_LOST;', '    return result < 0;'),
    # Step 9: a device fault
    ('9 support: extension never found (passes)', '        if (std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0) support.extension = true;', ''),
    ('9 support: features without the extension (passes)', '    if (!support.extension) return support;\n    VkPhysicalDeviceFaultFeaturesEXT fault{};', '    VkPhysicalDeviceFaultFeaturesEXT fault{};'),
    ('9 range: precision 0 kept', '    const VkDeviceSize p = precision == 0u ? 1u : precision;', '    const VkDeviceSize p = precision;'),
    ('9 range: upper by adding', '    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};', '    return AddressRange{reported & ~(p - 1u), (reported & ~(p - 1u)) + p};'),
    ('9 range: reported as lower', '    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};', '    return AddressRange{reported, reported | (p - 1u)};'),
    ('9 describe: the first line without its prefix', '    lines.push_back("device fault: " + std::string(description));', '    lines.push_back(std::string(description));'),
    ('9 describe: only the first region named', '''                in += (in.empty() ? "" : ", ") + ("'" + k.name + "'");''', '''                { in += (in.empty() ? "" : ", ") + ("'" + k.name + "'"); break; }'''),
    ('9 describe: hexadecimal in decimal', '    std::snprintf(text, sizeof text, "0x%llx", static_cast<unsigned long long>(value));', '    std::snprintf(text, sizeof text, "0x%llu", static_cast<unsigned long long>(value));'),
    ('9 describe: execute named as read', 'case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT";', 'case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT";'),
    ('9 describe: regions by the reported address only', OVERLAP, '            if (k.size > 0u && a.reportedAddress >= k.address && a.reportedAddress < k.address + k.size)'),
    ('9 describe: last byte past the end', OVERLAP, '            if (k.size > 0u && r.lower < k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('9 describe: end by address + size (wraps)', OVERLAP, '            if (k.size > 0u && r.lower < k.address + k.size && k.address <= r.upper)'),
    ('9 describe: size 0 not excluded', OVERLAP, '            if (r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('9 describe: vendor faults dropped', '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        lines.push_back', '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        if (false) lines.push_back'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut108-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test108Diagnostics'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src):
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F, capture_output=True, text=True,
                       errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *TESTS, 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F, capture_output=True,
                       text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr, encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
p, f = run(REF)
print(f'{"unchanged":55s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:55s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:55s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
