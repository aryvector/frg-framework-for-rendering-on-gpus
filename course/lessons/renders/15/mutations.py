# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 15's mutations: each one a change to the reference framework's Lesson 15 code, the mistake a page row talks about.
Test15Buffer.cpp catches the mistakes the page calls wrong; the ones marked (passes) are those the page says no test here
can see. Under a mutation's line, indented, any output lines it names (the number a double free leaves, the functions
still to write).
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 15 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds (the dropped fence waits for ever) is ended
with taskkill /T /F, and what it printed up to then is reported. ONLY='name|name' runs only those (a name that matches
none runs only "unchanged"). PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1
checks every search string and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is still to write),
NOT BUILT (the mutation itself is wrong)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


# (name, [(search, replacement), ...], regex of output lines to show under the result)
M = [
    ('choose: 0 bytes before the bounds',
     [('    if (offset > bufferSize) return UploadPath::Rejected;\n    if (byteCount > bufferSize - offset) return UploadPath::Rejected;\n    if (byteCount == 0u) return UploadPath::Direct;\n',
       '    if (byteCount == 0u) return UploadPath::Direct;\n    if (offset > bufferSize) return UploadPath::Rejected;\n    if (byteCount > bufferSize - offset) return UploadPath::Rejected;\n')], None),
    ('choose: offset + byteCount, one sum',
     [('    if (offset > bufferSize) return UploadPath::Rejected;\n    if (byteCount > bufferSize - offset) return UploadPath::Rejected;\n',
       '    if (offset + byteCount > bufferSize) return UploadPath::Rejected;\n')], None),
    ('create info: CONCURRENT for one family',
     [('    if (d.queueFamilies.size() >= 2u) {\n        info.sharingMode', '    if (d.queueFamilies.size() >= 1u) {\n        info.sharingMode')], None),
    ('wait: a timeout logged as an error',
     [('    if (r == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the fence was not signalled in time", r);          // not a failure: not logged\n',
       '    if (r == VK_TIMEOUT) { Error e(ErrorCode::Timeout, "the fence was not signalled in time", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }\n')], None),
    ('wait: device lost as VulkanCallFailed (passes)',
     [('Error e(r == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed, "vkWaitForFences", r);',
       'Error e(ErrorCode::VulkanCallFailed, "vkWaitForFences", r);')], None),
    ('create: the requirement\'s size kept (passes)',
     [('VkMemoryRequirements req{}; vkGetBufferMemoryRequirements(device.Handle(), handle, &req);\n    auto a = allocator.Allocate(req.size',
       'VkMemoryRequirements req{}; vkGetBufferMemoryRequirements(device.Handle(), handle, &req); out.size_ = req.size;\n    auto a = allocator.Allocate(req.size')], None),
    ('create: bound at offset 0',
     [('vkBindBufferMemory(device.Handle(), handle, a->memory, a->offset)', 'vkBindBufferMemory(device.Handle(), handle, a->memory, 0u)')], None),
    ('moves: copied, the source not emptied',
     [('usage_(o.usage_) { o.allocator_ = nullptr; o.allocation_ = {}; o.size_ = 0; o.usage_ = 0u; }', 'usage_(o.usage_) {}'),
      ('usage_ = o.usage_; o.allocator_ = nullptr; o.allocation_ = {}; o.size_ = 0; o.usage_ = 0u; }', 'usage_ = o.usage_; }')],
     r'every buffer gone the allocator reports'),
    ('assign: no this != &other',
     [('Buffer& Buffer::operator=(Buffer&& o) noexcept {\n    if (this != &o) {', 'Buffer& Buffer::operator=(Buffer&& o) noexcept {\n    if (true) {')], None),
    ('write: offset + size, one sum',
     [('if (offset > size_ || data.size() > size_ - offset) return Error(ErrorCode::InvalidArgument, "the write runs past the buffer\'s end");\n    if (data.empty())',
       'if (offset + data.size() > size_) return Error(ErrorCode::InvalidArgument, "the write runs past the buffer\'s end");\n    if (data.empty())')], None),
    ('write: the mapping asked before the empty case',
     [('    if (data.empty()) return {};                            // nothing to write: fine whatever the memory, as ChooseUploadPath\'s Direct says\n    if (!allocation_.mapped) return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");\n',
       '    if (!allocation_.mapped) return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");\n    if (data.empty()) return {};\n')], None),
    ('immediate: no wait',
     [('    const auto waited = fence->Wait();\n    if (!submitted) return submitted.GetError();\n    return waited;',
       '    if (!submitted) return submitted.GetError();\n    return {};')], None),
    ('stage: the size not checked',
     [('    if (data.size() > destination.Size()) return Error(ErrorCode::InvalidArgument, "the upload is larger than the destination buffer");\n    BufferDesc sd;',
       '    BufferDesc sd;')], None),
    ('stage: the usage not checked',
     [('    if (!(destination.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT))   // no copy may write it (VUID-vkCmdCopyBuffer-dstBuffer-00120)\n        return Error(ErrorCode::InvalidArgument, "the destination was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT, so no copy can write it");\n',
       '')], None),
    ('address: the usage not checked',
     [('    if (!(usage_ & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT))', '    if (false)')], None),
    ('submit: the fence dropped',
     [('FRG_CHECK(vkQueueSubmit2(handle_, 1, &submit, fence));', 'FRG_CHECK(vkQueueSubmit2(handle_, 1, &submit, VK_NULL_HANDLE));')],
     r'FAILED|CRASHED|crash|Sanitizer|interrupt|signal'),
    ('naming: SetObjectName not written',
     [('void Device::SetObjectName(VkObjectType type, uint64_t handle, std::string_view name) const noexcept {\n    if (name.empty() || !handle) return;\n    const auto setName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(Handle(), "vkSetDebugUtilsObjectNameEXT"));\n    if (!setName) return;                                    // no VK_EXT_debug_utils on the instance: nothing to name with\n    const std::string terminated(name);                      // the name must end in a zero byte; a string_view need not\n    VkDebugUtilsObjectNameInfoEXT info{}; info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;\n    info.objectType = type; info.objectHandle = handle; info.pObjectName = terminated.c_str();\n    setName(Handle(), &info);\n}\n',
       '')], r'needs \d+ function|^\s+Device::SetObjectName|waiting for functions'),
    # Added 11 November, with the naming test's direct calls: a null handle and an empty name must do nothing.
    ('naming: a null handle not ignored',
     [('    if (name.empty() || !handle) return;\n    const auto setName', '    if (name.empty()) return;\n    const auto setName')],
     r'FAILED|reported \d|wiped|replaced'),
    ('naming: an empty name not ignored',
     [('    if (name.empty() || !handle) return;\n    const auto setName', '    if (!handle) return;\n    const auto setName')],
     r'FAILED|reported \d|wiped|replaced'),
    # Added 13 November (FRG): one for each rule of Steps 9 to 18 that had none, so that every rule on the page is either
    # caught by a test here or said to be checked only by reading it.
    ('choose: host visible asked before the bounds',
     [('    if (offset > bufferSize) return UploadPath::Rejected;\n    if (byteCount > bufferSize - offset) return UploadPath::Rejected;\n    if (byteCount == 0u) return UploadPath::Direct;\n    if (hostVisible) return UploadPath::Direct;\n',
       '    if (hostVisible) return UploadPath::Direct;\n    if (offset > bufferSize) return UploadPath::Rejected;\n    if (byteCount > bufferSize - offset) return UploadPath::Rejected;\n    if (byteCount == 0u) return UploadPath::Direct;\n')], None),
    ('choose: an offset at the end refused (>=)',
     [('    if (offset > bufferSize) return UploadPath::Rejected;\n', '    if (offset >= bufferSize) return UploadPath::Rejected;\n')], None),
    ('choose: transfer usage asked before host visible',
     [('    if (hostVisible) return UploadPath::Direct;\n    if (!canTransfer) return UploadPath::Rejected;\n',
       '    if (!canTransfer) return UploadPath::Rejected;\n    if (hostVisible) return UploadPath::Direct;\n')], None),
    ('choose: no transfer usage not refused',
     [('    if (hostVisible) return UploadPath::Direct;\n    if (!canTransfer) return UploadPath::Rejected;\n',
       '    if (hostVisible) return UploadPath::Direct;\n')], None),
    ('create info: the family list given with EXCLUSIVE',
     [('    } else info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;\n',
       '    } else { info.sharingMode = VK_SHARING_MODE_EXCLUSIVE; info.queueFamilyIndexCount = uint32_t(d.queueFamilies.size()); info.pQueueFamilyIndices = d.queueFamilies.data(); }\n')], None),
    ('create info: pNext not linked',
     [('    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = d.flags; info.size = d.size; info.usage = d.usage;\n',
       '    info.flags = d.flags; info.size = d.size; info.usage = d.usage;\n')], None),
    ('builder: usage replaced, not ORed',
     [('BufferBuilder& BufferBuilder::AddUsage(VkBufferUsageFlags u) { desc_.usage |= u; return *this; }',
       'BufferBuilder& BufferBuilder::AddUsage(VkBufferUsageFlags u) { desc_.usage = u; return *this; }')], None),
    ('builder: flags replaced, not ORed',
     [('BufferBuilder& BufferBuilder::AddFlags(VkBufferCreateFlags f) { desc_.flags |= f; return *this; }',
       'BufferBuilder& BufferBuilder::AddFlags(VkBufferCreateFlags f) { desc_.flags = f; return *this; }')], None),
    ('builder: a size of 0 stored, no assertion',
     [('BufferBuilder& BufferBuilder::SetSize(VkDeviceSize bytes) { if (bytes == 0u) { AssertionFailed("bytes > 0", "a buffer of 0 bytes"); return *this; } desc_.size = bytes; return *this; }',
       'BufferBuilder& BufferBuilder::SetSize(VkDeviceSize bytes) { desc_.size = bytes; return *this; }')], None),
    ('builder: a family named twice kept',
     [('    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {\n        AssertionFailed("unique queue family", "queue family " + std::to_string(i) + " named twice"); return *this; }\n    desc_.queueFamilies.push_back(i); return *this;\n}\nBufferBuilder& BufferBuilder::AddExtensionStruct',
       '    desc_.queueFamilies.push_back(i); return *this;\n}\nBufferBuilder& BufferBuilder::AddExtensionStruct')], None),
    ('naming: the view\'s bytes, no zero byte added (passes)',
     [('info.pObjectName = terminated.c_str();\n    setName(Handle(), &info);', 'info.pObjectName = name.data();\n    setName(Handle(), &info);')], None),
    ('fence: the signalled flag ignored',
     [('    ci.flags = desc.signalled ? VkFenceCreateFlags(VK_FENCE_CREATE_SIGNALED_BIT) : VkFenceCreateFlags(0u);\n',
       '    ci.flags = VkFenceCreateFlags(0u);\n')], None),
    ('fence builder: the name not stored',
     [('FenceBuilder& FenceBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }',
       'FenceBuilder& FenceBuilder::SetDebugName(std::string n) { (void)n; return *this; }')], None),
    ('fence builder: the structure not appended',
     [('FenceBuilder& FenceBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }',
       'FenceBuilder& FenceBuilder::AddExtensionStruct(void* s) { (void)s; return *this; }')], None),
    ('pool: secondaries allocated as primary',
     [('{ return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_SECONDARY, count); }',
       '{ return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, count); }')], None),
    ('pool: the count ignored',
     [('    ai.commandPool = pool; ai.level = level; ai.commandBufferCount = count;\n',
       '    ai.commandPool = pool; ai.level = level; ai.commandBufferCount = 1u;\n')], None),
    ('pool: the queue family not passed (passes)',
     [('    ci.flags = desc.flags; ci.queueFamilyIndex = desc.queueFamily;\n    VkCommandPool h = VK_NULL_HANDLE;',
       '    ci.flags = desc.flags;\n    VkCommandPool h = VK_NULL_HANDLE;')], None),
    ('assign: the old buffer not freed',
     [('    if (this != &o) { buffer_.Reset(); if (allocator_) allocator_->Free(allocation_);\n',
       '    if (this != &o) {\n')], None),
    ('destroy: the memory given back before the buffer (passes)',
     [('Buffer::~Buffer() { buffer_.Reset(); if (allocator_) allocator_->Free(allocation_); }',
       'Buffer::~Buffer() { if (allocator_) allocator_->Free(allocation_); buffer_.Reset(); }')], None),
    ('host visible: always true (passes)',
     [('bool Buffer::IsHostVisible() const noexcept { return allocation_.mapped != nullptr; }',
       'bool Buffer::IsHostVisible() const noexcept { return true; }')], None),
    ('write: an unmapped buffer not refused (passes)',
     [('    if (!allocation_.mapped) return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");\n    std::memcpy',
       '    std::memcpy')], None),
    ('write: the offset ignored',
     [('    std::memcpy(static_cast<std::byte*>(allocation_.mapped) + offset, data.data(), data.size());\n    return {};\n}\nResult<void> Buffer::Flush',
       '    std::memcpy(static_cast<std::byte*>(allocation_.mapped), data.data(), data.size());\n    return {};\n}\nResult<void> Buffer::Flush')], None),
    ('immediate: the command buffer never freed (passes)',
     [('~FreeOnExit() { vkFreeCommandBuffers(d, p, 1, &b); } } freeOnExit{device.Handle(), pool.Handle(), buffer};',
       '~FreeOnExit() { (void)d; (void)p; (void)b; } } freeOnExit{device.Handle(), pool.Handle(), buffer};')], None),
    ('immediate: not ONE_TIME_SUBMIT (passes)',
     [('bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;\n    FRG_CHECK(vkBeginCommandBuffer(buffer, &bi));\n    record(buffer);',
       'bi.flags = 0u;\n    FRG_CHECK(vkBeginCommandBuffer(buffer, &bi));\n    record(buffer);')], None),
    ('immediate: a ValidationFailed submit not waited for (passes)',
     [('    if (!submitted && submitted.GetError().Code() != ErrorCode::ValidationFailed) return submitted.GetError();\n',
       '    if (!submitted) return submitted.GetError();\n')], None),
    ('stage: the staging buffer made without TRANSFER_SRC',
     [('sd.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT; sd.memory = MemoryUsage::HostVisible; sd.debugName = "staging";',
       'sd.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; sd.memory = MemoryUsage::HostVisible; sd.debugName = "staging";')], None),
    # Added 13 November (FRG), Step 19: HostBuffer, each mistake one of its rules names.
    ('host buffer: no data not refused',
     [('    if (data.empty()) {\n        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n        return e;\n    }\n',
       '')], None),
    ('host buffer: the refusal not logged',
     [('        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n',
       '        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n')], None),
    ('host buffer: the refusal logged twice',
     [('        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n',
       '        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n')], None),
    ('host buffer: the refusal logged under Memory',
     [('        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Buffer"} << e << End();\n',
       '        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");\n        LogError() << LogCategoryName{"Memory"} << e << End();\n')], None),
    ('host buffer: the size rounded up to 4',
     [('BufferBuilder().SetSize(data.size()).AddUsage(usage)', 'BufferBuilder().SetSize((data.size() + 3u) / 4u * 4u).AddUsage(usage)')], None),
    ('host buffer: the usage not added',
     [('BufferBuilder().SetSize(data.size()).AddUsage(usage)', 'BufferBuilder().SetSize(data.size())')], None),
    ('host buffer: device-local memory (passes)',
     [('.AddUsage(usage).SetMemory(MemoryUsage::HostVisible)\n                      .SetDebugName(std::move(debugName))',
       '.AddUsage(usage).SetMemory(MemoryUsage::DeviceLocal)\n                      .SetDebugName(std::move(debugName))')], None),
    ('host buffer: the name not given (passes)',
     [('.SetMemory(MemoryUsage::HostVisible)\n                      .SetDebugName(std::move(debugName)).Build(device, allocator);',
       '.SetMemory(MemoryUsage::HostVisible)\n                      .Build(device, allocator);')], None),
    ('host buffer: the data not written',
     [('    if (auto written = buffer->Write(data); !written) return written.GetError();\n    return buffer;\n}\nvoid Buffer::BindAsVertexBuffer',
       '    return buffer;\n}\nvoid Buffer::BindAsVertexBuffer')], None),
    ('host buffer: a failed Build logged again (passes)',
     [('    if (!buffer) return buffer.GetError();\n    if (auto written = buffer->Write(data); !written)',
       '    if (!buffer) { LogError() << LogCategoryName{"Buffer"} << buffer.GetError() << End(); return buffer.GetError(); }\n    if (auto written = buffer->Write(data); !written)')], None),
]
for name, pairs, _ in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut15-'))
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


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '15'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, pairs, show) for i, (name, pairs, show) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":48s} {p}  {f}', flush=True)
for name, pairs, show in JOBS:
    text = REF
    for a, b in pairs: text = text.replace(a, pad(a, b))
    v, p, f, lines = run(text)
    print(f'{name:48s} {v} {p}  {f}', flush=True)
    if os.environ.get('SHOWALL'): show = '.'
    if v == 'NO COUNT': show = show or '.'
    if p.startswith('the run crashed'): show = r'they crashed'
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
