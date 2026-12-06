# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 108's mutations: each one change to the reference framework's Lesson 108 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test108Diagnostics.cpp must catch every one, except those marked (passes):
the ones the page says no test can see here ("checked only by reading it").
    python3 mutations.py COURSE > mutations.out
The tests, TestMain and TestCraft are compiled once; refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then links. -O0, as before: the tests' results do not depend on the
optimisation. ONLY='name|name' runs only those (and "unchanged"); KEEP=file keeps the last run's whole test output.
Each search string must occur exactly once.
The first line names the validation layer that ran."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref  # noqa: E402

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    ('8 labels: an end with none open not reported', '            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");', ''),
    ('8 labels: break after an unmatched end', '''            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");
            continue;''', '''            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");
            break;'''),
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
    ('9 describe: regions by the reported address only', '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap', '            if (k.size > 0u && a.reportedAddress >= k.address && a.reportedAddress < k.address + k.size)'),
    ('9 describe: last byte past the end', '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap', '            if (k.size > 0u && r.lower < k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('9 describe: end by address + size (wraps)', '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap', '            if (k.size > 0u && r.lower < k.address + k.size && k.address <= r.upper)'),
    ('9 describe: size 0 not excluded', '            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap', '            if (r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)'),
    ('9 describe: vendor faults dropped', '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        lines.push_back', '    for (const VkDeviceFaultVendorInfoEXT& v : vendor)\n        if (false) lines.push_back'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))

V = C / 'frg'
W = Path(tempfile.mkdtemp())
shutil.copytree(V / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', str(V / 'third_party'), '-I', str(V / 'tests'), '-DFRG_HAS_SHADERC=1']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []
for t in ('TestMain', 'TestCraft', 'Test108Diagnostics'):          # compiled once, before the loop
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', str(V / 'tests' / f'{t}.cpp'), '-o', str(o)], check=True)
    TESTS.append(str(o))


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=str(V))
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', [l for l in (e.stderr or '').splitlines() if 'error' in l][:2]
    b = subprocess.run(['g++', *TESTS, *objs, '-lshaderc', '-o', str(W / 't'), '-pthread', '-lvulkan'], capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', [l for l in b.stderr.splitlines() if 'error' in l or 'undefined' in l][:2]
    r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), None)
    failed = [l.strip() for l in lines if l.strip().startswith('FAILED')]
    if passing is None: return f'CRASHED (exit {r.returncode})', failed or [f'CRASHED (exit {r.returncode})']
    return passing, failed


layer = subprocess.run('vulkaninfo --summary 2>/dev/null | grep -o "VK_LAYER_KHRONOS_validation .*" | head -1', shell=True,
                       capture_output=True, text=True).stdout.split()
print(f'the validation layer: {layer[-3] if len(layer) >= 3 else "not found"}', flush=True)
p, f = run(REF)
print(f'{"unchanged":55s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    verdict = 'BUILD FAILED' if p == 'BUILD FAILED' else 'CAUGHT' if f else 'MISSED'
    print(f'{name:55s} {verdict} {p.split(".")[0] if verdict != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
