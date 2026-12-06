# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 109's mutations: each one change to the reference framework's Lesson 109 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test109LayerTools.cpp must catch every one, except those marked (passes):
the ones the page says no test can see here ("checked only by reading it").
    python3 mutations.py COURSE > mutations.out                         (the course's layer, 1.4.357)
The tests, TestMain and TestCraft are compiled once; refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then links. -O0, as before: the tests' results do not depend on the
optimisation. ONLY='name|name' runs only those (and "unchanged"). KEEP=folder keeps each run's whole test output. Each search string must occur exactly once.
The first line names the validation layer that ran."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref  # noqa: E402

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    # Step 8: asking for the tools
    ('8 plan: best practices first', '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);', '    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);\n    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);'),
    ('8 plan: sync never added', '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);', ''),
    ('8 plan: printf planned as GPU-assisted', '            plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);', '            plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);'),
    ('8 plan: printf kept with GPU-AV', '        if (asked(LayerTool::GpuAssisted))   // layer 1.3.275 turns printf off itself; say so, and leave it out', '        if (false)'),
    ('8 enables: semicolons', '        text += (text.empty() ? "" : ",") + std::string(name);', '        text += (text.empty() ? "" : ";") + std::string(name);'),
    ('8 enables: GPU-assisted misspelt', '? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT"', '? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED"'),
    ('8 request: never set', '    else setenv("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str(), 1);', '    else (void)enables;'),
    ('8 request: a name the layer does not read', '    else setenv("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str(), 1);', '    else setenv("VK_LAYER_ENABLES_UNREAD", enables.c_str(), 1);'),
    ('8 request: problems ignored', '    if (!plan.problems.empty()) return Error(ErrorCode::InvalidArgument, plan.problems.front());', ''),
    ('8 request: set, then refused', '    if (!plan.problems.empty()) return Error(ErrorCode::InvalidArgument, plan.problems.front());\n    const std::string enables = LayerToolEnables(plan);', '    const std::string enables = LayerToolEnables(plan);\n    setenv("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str(), 1);\n    if (!plan.problems.empty()) return Error(ErrorCode::InvalidArgument, plan.problems.front());'),
    ('8 request: VK_LAYER_ENABLES not checked', "    if (!enables.empty() && manifest != nullptr && *manifest != '\\0' && enables != manifest)", '    if (false)'),
    ('8 request: refused under the same tools', "*manifest != '\\0' && enables != manifest)", "*manifest != '\\0')"),
    ('8 request: an empty plan sets an empty value', '    if (enables.empty()) unsetenv("VK_KHRONOS_VALIDATION_ENABLES");', '    if (enables.empty()) setenv("VK_KHRONOS_VALIDATION_ENABLES", "", 1);'),
    # Step 9: hearing and reading what the tools say
    ('9 listener: null callback taken', '    if (!callback) return Error(ErrorCode::InvalidArgument, "a listener needs a callback");\n', ''),
    ('9 listener: no severity taken', '    if (severities == 0u) return Error(ErrorCode::InvalidArgument, "a listener needs at least one severity");\n', ''),
    ('9 listener: no function not checked', '    if (!create) return Error(ErrorCode::NotSupported, "the instance has no VK_EXT_debug_utils: it was made without validation");\n', ''),
    ('9 listener: user data the parameter, not the heap copy', '    info.pUserData = out.callback_.get();', '    info.pUserData = &callback;'),
    ('9 listener: every severity', '    info.messageSeverity = severities;', '    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;'),
    ('9 listener: general type only', '    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |\n                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;', '    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;'),
    ('9 listener: a failed create as NotSupported (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", r);', '    if (r != VK_SUCCESS) return Error(ErrorCode::NotSupported, "vkCreateDebugUtilsMessengerEXT");'),
    ('9 listener: messenger not kept', '    out.messenger_ = UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(messenger, MessengerDeleter{instance.Handle()});', '    (void)messenger;'),
    ('9 listener: never destroyed', '    if (destroy) destroy(owner, handle, nullptr);', '    (void)destroy; (void)handle;'),
    ('9 listener: ID not handed on', '    if (data && data->pMessageIdName) m.id = data->pMessageIdName;\n', ''),
    ('9 listener: text not handed on', '    if (data && data->pMessage) m.text = data->pMessage;\n', ''),
    ('9 listener: severity always info', '    m.severity = SeverityOf(severity);\n', ''),
    ('9 listener: VK_TRUE returned (passes)', '    return VK_FALSE;   // what the specification asks of an application: the call goes on', '    return VK_TRUE;'),
    ('9 tool: sync anywhere (passes)', '    if (messageId.starts_with("SYNC-")) return LayerTool::Synchronization;', '    if (messageId.find("SYNC") != std::string_view::npos) return LayerTool::Synchronization;'),
    ('9 tool: best practices by 1.3.275\'s prefix only', '    if (messageId.find("BestPractices") != std::string_view::npos) return LayerTool::BestPractices;', '    if (messageId.starts_with("UNASSIGNED-BestPractices")) return LayerTool::BestPractices;'),
    ('9 tool: VUIDs called GPU-assisted', '    return std::nullopt;   // a VUID: the core checks\', or GPU-assisted validation\'s', '    return LayerTool::GpuAssisted;'),
    ('9 printf: any message ID', '    if (message.id != "WARNING-DEBUG-PRINTF" && message.id != "VVL-DEBUG-PRINTF") return {};   // not printf\'s setup error\n', ''),
    ('9 printf: 1.4.357 ID not known', ' && message.id != "VVL-DEBUG-PRINTF") return {};', ') return {};'),
    ('9 printf: 1.4.357 layout not read', '    if (header != std::string_view::npos) return std::string(all.substr(header + 13u));\n', ''),
    ('9 printf: line break kept', 'return std::string(all.substr(header + 13u));', 'return std::string(all.substr(header + 12u));'),
    ('9 printf: last bar', '    const size_t bar = all.find("| ", id);', '    const size_t bar = all.rfind("| ");'),
    ('9 printf: call kept', '    if (text.starts_with("vk") && call != std::string_view::npos) text.remove_prefix(call + 4u);   // the call it came from', ''),
    ('9 printf: call stripped without vk', '    if (text.starts_with("vk") && call != std::string_view::npos) text.remove_prefix(call + 4u);', '    if (call != std::string_view::npos) text.remove_prefix(call + 4u);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))

V = C / 'frg'
W = Path(tempfile.mkdtemp())
shutil.copytree(V / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', str(V / 'third_party'), '-I', str(V / 'tests'), '-DFRG_HAS_SHADERC=1']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []
for t in ('TestMain', 'TestCraft', 'Test109LayerTools'):          # compiled once, before the loop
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
    if os.environ.get('KEEP'):                        # KEEP=folder: each run's whole test output, as <name>.txt
        Path(os.environ['KEEP'], CURRENT.replace('/', '_') + '.txt').write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), None)
    failed = [l.strip() for l in lines if l.strip().startswith('FAILED')]
    if passing is None: return f'CRASHED (exit {r.returncode})', failed or [f'CRASHED (exit {r.returncode})']
    return passing, failed


layer = subprocess.run('vulkaninfo --summary 2>/dev/null | grep -o "VK_LAYER_KHRONOS_validation .*" | head -1', shell=True,
                       capture_output=True, text=True).stdout.split()
print(f'the validation layer: {layer[-3] if len(layer) >= 3 else "not found"}', flush=True)
CURRENT = 'unchanged'
if os.environ.get('KEEP'): os.makedirs(os.environ['KEEP'], exist_ok=True)
p, f = run(REF)
print(f'{"unchanged":55s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    CURRENT = name
    p, f = run(REF.replace(a, b))
    verdict = 'BUILD FAILED' if p == 'BUILD FAILED' else 'CAUGHT' if f else 'MISSED'
    print(f'{name:55s} {verdict} {p.split(".")[0] if verdict != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
