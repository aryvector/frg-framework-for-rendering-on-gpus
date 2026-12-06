# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 47's mutations: each one change to the reference engine's Lesson 47 code; Test47Cache.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test47Cache) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run.
The flags are the earlier runner's. ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the
search strings (python3 /home/you/frgtools/mutcheck.py 47 does the same without running anything).
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first thirty are the
earlier edition's, renamed.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O1', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('tests/TestMain.cpp', 'tests/TestCraft.cpp', 'tests/Test47Cache.cpp'):
    o = W / (Path(t).stem + '.o')
    subprocess.run(['g++', *FLAGS, '-c', t, '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


p, f = run(REF)
print(f'{"unchanged":56s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    print(f'{name:56s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
print('(Every "(passes)" mutation breaks a rule no test of this lesson can reach on the course\'s machine: the page says '
      '"checked only by reading it" for each. "12 load: the blob not passed" cannot be caught on this GPU: a cache made '
      'from the saved bytes and an empty one hold the same 32 bytes. "12 load: an unreadable file called missing": the '
      'tests run as root, who can open every file.)')
