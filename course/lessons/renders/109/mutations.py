# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 109's mutations: each one change to the reference engine's Lesson 109 code (refimpl.cpp), a mistake against
one of the page's rules, named with its step. Test109LayerTools.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test109LayerTools.cpp) are compiled once, before the loop, with
TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles the changed
refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=folder` keeps each run's whole test
output there, as <name>.txt; `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    # Step 8: asking for the tools
    ('8 plan: best practices first', '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);\n    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);\n    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);\n    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);', '    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);\n    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);\n    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);\n    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);'),
    ('8 plan: sync never added', '    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);', ''),
    ('8 plan: printf planned as GPU-assisted', '    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);', '    if (asked(LayerTool::DebugPrintf)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);'),
    ('8 enables: semicolons', '        text += (text.empty() ? "" : ",") + std::string(name);', '        text += (text.empty() ? "" : ";") + std::string(name);'),
    ('8 enables: GPU-assisted misspelt', '? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT"', '? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED"'),
    ('8 request: never set', '    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());', '    (void)enables;'),
    ('8 request: a name the layer does not read', '    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());', '    _putenv_s("VK_LAYER_ENABLES_UNREAD", enables.c_str());'),
    ('8 request: VK_LAYER_ENABLES not checked', "    if (!enables.empty() && manifest != nullptr && *manifest != '\\0' && enables != manifest)", '    if (false)'),
    ('8 request: refused under the same tools', "*manifest != '\\0' && enables != manifest)", "*manifest != '\\0')"),
    ('8 request: an empty plan leaves the variable', '    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());', '    if (!enables.empty()) _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());'),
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
    ('9 tool: VUIDs called GPU-assisted', '    return std::nullopt;   // a VUID: the core checks\', or GPU-assisted validation\'s', '    return LayerTool::GpuAssisted;'),
    ('9 printf: any message ID', '    if (message.id != "VVL-DEBUG-PRINTF") return {};   // a shader\'s print, and nothing else\n', ''),
    ('9 printf: the whole text when no landmark', '    if (header == std::string::npos) return {};', '    if (header == std::string::npos) return message.text;'),
    ('9 printf: line break kept', 'return message.text.substr(header + 13u);', 'return message.text.substr(header + 12u);'),
    ('9 printf: after the last line break', '    const size_t header = message.text.find("DebugPrintf:\\n");   // the call, then this line, then the words\n    if (header == std::string::npos) return {};\n    return message.text.substr(header + 13u);', '    const size_t header = message.text.rfind(\'\\n\');\n    if (header == std::string::npos) return {};\n    return message.text.substr(header + 1u);'),
]
if os.name != 'nt':   # Linux's branch of RequestLayerTools has no _putenv_s
    SET = 'setenv("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str(), 1);'
    WHOLE = '    if (enables.empty()) unsetenv("VK_KHRONOS_VALIDATION_ENABLES");\n    else ' + SET
    LINUX = {'8 request: never set': (WHOLE, '    (void)enables;'),
             '8 request: a name the layer does not read': ('    else ' + SET, '    else ' + SET.replace('KHRONOS_VALIDATION_ENABLES', 'LAYER_ENABLES_UNREAD')),
             '8 request: an empty plan leaves the variable': (WHOLE, '    if (!enables.empty()) ' + SET)}
    M = [(n, *LINUX.get(n, (a, b))) for n, a, b in M]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut109-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
for k in ('VK_KHRONOS_VALIDATION_ENABLES', 'VK_LAYER_ENABLES'): env.pop(k, None)
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test109LayerTools'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')
KEEP = os.environ.get('KEEP', '')
if KEEP: os.makedirs(KEEP, exist_ok=True)


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src, name):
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
    if KEEP: Path(KEEP, re.sub(r'[^A-Za-z0-9.-]+', '_', name) + '.txt').write_text(r.stdout + r.stderr, encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


p, f = run(REF, 'unchanged')
print(f'{"unchanged":55s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED':
        print(f'{name:55s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:55s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
