# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 47's mutations: each one change to the reference engine's Lesson 47 code (refimpl.cpp), the mistake a rule of
the page talks about, and whether Test47Cache.cpp catches it. A name ending "(passes)" breaks a rule the page says no
test here can see; the rest are expected CAUGHT.
    python mutations.py <course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with cl and TestEngine.bat's flags.
The tests (TestMain.cpp, TestCraft.cpp and Test47Cache.cpp: 19 tests, 4 of them TestCraft's) are compiled once, before
the loop, against the reference's headers copied over the course's; each mutation compiles the changed refimpl.cpp
again, links, and runs the tests. In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged");
`set KEEP=file` keeps the whole test output of the last run in that file; `set DRYRUN=1` only checks that every search
string occurs exactly once in refimpl.cpp.
A run that ends before the tests' summary (the whole program crashed) is CAUGHT, with its exit code and last line.
Each name starts with the build step whose rule it breaks."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    # ---- the earlier edition's thirty, renamed with their step
    ('09 inspect: fewer than 8 bytes is TooSmall', 'if (blob.size() < 32u) return CacheVerdict::TooSmall;', 'if (blob.size() < 8u) return CacheVerdict::TooSmall;'),
    ('09 inspect: the UUID not compared', 'if (std::memcmp(uuid, dev.uuid, 16) != 0) return CacheVerdict::WrongUuid;', ''),
    ('09 inspect: 8 UUID bytes compared', 'if (std::memcmp(uuid, dev.uuid, 16) != 0)', 'if (std::memcmp(uuid, dev.uuid, 8) != 0)'),
    ('09 inspect: device before vendor', '    if (vid != dev.vendorId) return CacheVerdict::WrongVendor;\n    if (did != dev.deviceId) return CacheVerdict::WrongDevice;',
     '    if (did != dev.deviceId) return CacheVerdict::WrongDevice;\n    if (vid != dev.vendorId) return CacheVerdict::WrongVendor;'),
    ('09 inspect: vendor before version', '    if (hv != dev.headerVersion) return CacheVerdict::BadVersion;\n    if (vid != dev.vendorId) return CacheVerdict::WrongVendor;',
     '    if (vid != dev.vendorId) return CacheVerdict::WrongVendor;\n    if (hv != dev.headerVersion) return CacheVerdict::BadVersion;'),
    ('09 inspect: header size not checked', 'if (hs != dev.headerSize) return CacheVerdict::BadHeaderSize;', ''),
    ('10 create info: flags dropped', 'i.flags = flags; i.initialDataSize', 'i.initialDataSize'),
    ('10 create info: size 0', 'i.initialDataSize = data.size();', 'i.initialDataSize = 0;'),
    ('10 Create: no device kept', 'out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(h, CacheDeleter{device.Handle()}); out.device_ = device.Handle();\n    return out;\n}\nResult<PipelineCache> PipelineCache::FromFile',
     'out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(h, CacheDeleter{device.Handle()});\n    return out;\n}\nResult<PipelineCache> PipelineCache::FromFile'),
    ('10 deleter destroys nothing', 'if (h && owner) vkDestroyPipelineCache(owner, h, nullptr); }', '(void)h; }'),
    ('10 Handle null', 'VkPipelineCache PipelineCache::Handle() const noexcept { return cache_.Get(); }', 'VkPipelineCache PipelineCache::Handle() const noexcept { return VK_NULL_HANDLE; }'),
    ('11 save: the write not checked', 'if (!out || !out.write(bytes.data(), std::streamsize(size))) {', 'if (false) { out.write(bytes.data(), std::streamsize(size));'),
    ('11 save: logged twice', 'LogError() << LogCategoryName{"Pipeline"} << e << End(); return e; }\n    LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache saved',
     'LogError() << LogCategoryName{"Pipeline"} << e << End(); LogError() << e << End(); return e; }\n    LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache saved'),
    ('11 save: no Info line', 'LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache saved: "', 'LogInfo() << LogCategoryName{"Pipeline"} << "Saved: "'),
    ('11 save: only the first 16 bytes', 'std::vector<char> bytes(size);', 'size = size > 16 ? 16 : size; std::vector<char> bytes(size);'),
    ('12 load: a missing file is an error', '        LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " " << why << ": starting empty" << End();\n        return Create(device);\n    }\n    std::vector<char> bytes',
     '        Error e(ErrorCode::FileNotFound, full); LogError() << e << End(); return e;\n    }\n    std::vector<char> bytes'),
    ('12 load: an unreadable file called missing (passes)', 'std::filesystem::exists(path, ec) ? "could not be read" : "does not exist yet"', '"does not exist yet"'),
    ('10 Create ignores its flags', 'const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo({}, flags);', 'const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo({}, 0u);'),
    ('12 load: WrongDevice as not a cache', '(verdict == CacheVerdict::WrongVendor || verdict == CacheVerdict::WrongDevice)', '(verdict == CacheVerdict::WrongVendor)'),
    ('12 load: TooSmall as another driver', 'const char* why = verdict == CacheVerdict::WrongUuid ?', 'const char* why = (verdict == CacheVerdict::WrongUuid || verdict == CacheVerdict::TooSmall) ?'),
    ('12 load: the path as given', 'const std::string full = std::filesystem::absolute(path).generic_string();\n    std::ifstream in(path, std::ios::binary);', 'const std::string full = path.generic_string();\n    std::ifstream in(path, std::ios::binary);'),
    ('11 save: the wrong error code', 'Error e(ErrorCode::FileNotFound, "could not write the pipeline cache to " + full)', 'Error e(ErrorCode::InvalidArgument, "could not write the pipeline cache to " + full)'),
    ('12 load: no byte count', '<< " (" << uint64_t(bytes.size()) << " bytes)"', '<< " (0 bytes)"'),
    ('12 load: no InspectCache', 'if (verdict != CacheVerdict::Usable) {', 'if (false) {'),
    ('12 load: one message for all', ': (verdict == CacheVerdict::WrongVendor || verdict == CacheVerdict::WrongDevice) ? "was saved on another GPU"', ': false ? ""'),
    ('12 load: a rejected blob is an error', '                        : "is not a pipeline cache this driver can read";\n        LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " " << why << ": starting empty" << End();\n        return Create(device);',
     '                        : "is not a pipeline cache this driver can read";\n        LogError() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " " << why << End();\n        return Error(ErrorCode::InvalidArgument, why);'),
    ('12 load: no Info line', 'LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache loaded: "', 'LogInfo() << LogCategoryName{"Pipeline"} << "Loaded: "'),
    ('12 load: the blob not passed (passes)', 'const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo(std::as_bytes(std::span(bytes)));', 'const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo({});'),
    ('13 SetCache(VkPipelineCache) ignored', 'GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(VkPipelineCache c) { desc_.cache = c; return *this; }', 'GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(VkPipelineCache c) { (void)c; return *this; }'),
    ('13 SetCache(PipelineCache) ignored', 'GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(const PipelineCache& cache) { return SetCache(cache.Handle()); }',
     'GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(const PipelineCache& cache) { (void)cache; return *this; }'),
    # ---- FRG edition (13 November): one for each rule that had none
    ('09 inspect: exactly 32 bytes is TooSmall', 'if (blob.size() < 32u) return CacheVerdict::TooSmall;', 'if (blob.size() <= 32u) return CacheVerdict::TooSmall;'),
    ("09 inspect: vendor and device read from each other's place", 'std::memcpy(&vid, blob.data()+8, 4);\n    std::memcpy(&did, blob.data()+12, 4);',
     'std::memcpy(&vid, blob.data()+12, 4);\n    std::memcpy(&did, blob.data()+8, 4);'),
    ('10 Create: a failed create not logged (passes)', 'Error e(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache", r); LogError() << LogCategoryName{"Pipeline"} << e << End(); return e; }',
     'Error e(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache", r); return e; }'),
    ('10 deleter: no guard (passes)', 'if (h && owner) vkDestroyPipelineCache(owner, h, nullptr); }', 'vkDestroyPipelineCache(owner, h, nullptr); }'),
    ('11 save: VK_INCOMPLETE taken as a failure (passes)', 'if (const VkResult r = vkGetPipelineCacheData(device_, cache_.Get(), &size, bytes.data()); r < 0)',
     'if (const VkResult r = vkGetPipelineCacheData(device_, cache_.Get(), &size, bytes.data()); r != VK_SUCCESS)'),
    ('11 save: a text stream (passes)', 'std::ofstream out(path, std::ios::binary);', 'std::ofstream out(path);'),
    ('11 save: the path as given (passes)', 'const std::string full = std::filesystem::absolute(path).generic_string();\n    std::ofstream out(path',
     'const std::string full = path.generic_string();\n    std::ofstream out(path'),
    ('12 HeaderOf: no vendor', 'mine.vendorId = p.vendorID; ', ''),
    ('12 load: a text stream (passes)', 'std::ifstream in(path, std::ios::binary);', 'std::ifstream in(path);'),
    ('12 load: refused bytes are an error (passes)', 'LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " was refused by the driver: starting empty" << End();\n        return Create(device);',
     'return Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache");'),
    ('12 load: no device kept (passes)', 'out.device_ = device.Handle();\n    LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache loaded: "',
     'LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache loaded: "'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut47-'))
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
for t in ('TestMain', 'TestCraft', 'Test47Cache'):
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
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        t = tempfile.gettempdir()                     # the temporary folder holds the account's name: shown as %TEMP%
        Path(os.environ['KEEP']).write_text((r.stdout + r.stderr).replace(t.replace('\\', '/'), '%TEMP%').replace(t, '%TEMP%'),
                                            encoding='utf-8')
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    if passing is None:                               # the whole program crashed before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


p, f = run(REF)
print(f'{"unchanged":56s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    print(f'{name:56s} {"CAUGHT" if f or p == "BUILD FAILED" or p.startswith("no summary") else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
print('(Every "(passes)" mutation breaks a rule no test of this lesson can reach on the course\'s machine: the page says '
      '"checked only by reading it" for each. "12 load: the blob not passed" cannot be caught on this GPU: a cache made '
      'from the saved bytes and an empty one hold the same 32 bytes. "12 load: an unreadable file called missing": no '
      'test makes a file that is there and cannot be opened.)')
