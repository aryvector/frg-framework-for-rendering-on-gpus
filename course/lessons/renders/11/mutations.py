# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 11's mutations: each one change to the reference framework's Lesson 11 code. Test11Allocator.cpp catches the
mistakes the page calls wrong; the ones marked (passes) are those the page says no test can see ("checked only by
reading it"), or that happen to work on this machine.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 11 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. ONLY='name|name' runs only those (a name that matches none runs only
"unchanged"). PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every
search string and stops before any compile. Each search string must occur exactly once in refimpl.cpp. VUIDS=1 adds,
under each line, the VUIDs the run's output names (the failing tests print the validation layer's last message).
Verdicts: CAUGHT (a test fails or crashes), MISSED (every test passes), NOT BUILT (the mutation itself is wrong)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    # Step 9: FreeList's constructor and counts
    ('list: a range of 0 bytes for a block of 0 (passes)', 'FreeList::FreeList(VkDeviceSize b):blockSize_{b}{ if(b>0u) ranges_.push_back({0u,b}); }',
     'FreeList::FreeList(VkDeviceSize b):blockSize_{b}{ ranges_.push_back({0u,b}); }'),
    ('counts: TotalFree is the largest', 'for(const auto& r:ranges_) t+=r.size; return t; }', 'for(const auto& r:ranges_) t=std::max(t,r.size); return t; }'),
    ('counts: LargestFree is the last range', 'for(const auto& r:ranges_) m=std::max(m,r.size); return m; }', 'for(const auto& r:ranges_) m=r.size; return m; }'),
    # Step 10: Take
    ('take: padding + size, one sum', 'if(pad>r.size||size>r.size-pad) continue;', 'if(pad+size>r.size) continue;'),
    ('take: size checked before aligning', 'if(pad>r.size||size>r.size-pad) continue;', 'if(size>r.size) continue;'),
    ('take: start rounded down', 'const VkDeviceSize a=((r.offset+align-1u)/align)*align;', 'const VkDeviceSize a=(r.offset/align)*align;'),
    ('take: the padding lost', 'if(pad>0u){ r.size=pad; if(tailSize>0u) ranges_.insert(ranges_.begin()+i+1,{tailOff,tailSize}); }',
     'if(pad>0u){ r.offset=tailOff; r.size=tailSize; }'),
    ('take: the rest put at the end of the list (passes)', 'ranges_.insert(ranges_.begin()+i+1,{tailOff,tailSize}); }', 'ranges_.insert(ranges_.end(),{tailOff,tailSize}); }'),
    ('take: a range used exactly left at size 0 (passes)', 'else ranges_.erase(ranges_.begin()+i); }\n        return a; }', 'else { r.offset=tailOff; r.size=0u; } }\n        return a; }'),
    ('take: a refused request changes the range', '        if(pad>r.size||size>r.size-pad) continue;            // no sum to overflow\n',
     '        if(pad>r.size||size>r.size-pad){ r.size=0u; continue; }\n'),
    # Step 11: Give
    ('give: merges only with the range after',
     '    if(i>0&&ranges_[i-1].offset+ranges_[i-1].size==ranges_[i].offset){\n        ranges_[i-1].size+=ranges_[i].size; ranges_.erase(ranges_.begin()+i); } }',
     ' }'),
    ('give: merges only with the range before',
     '    if(i+1<ranges_.size()&&ranges_[i].offset+ranges_[i].size==ranges_[i+1].offset){\n        ranges_[i].size+=ranges_[i+1].size; ranges_.erase(ranges_.begin()+i+1); }\n',
     ''),
    ('give: merges across a gap', 'if(i+1<ranges_.size()&&ranges_[i].offset+ranges_[i].size==ranges_[i+1].offset){',
     'if(i+1<ranges_.size()&&ranges_[i].offset+ranges_[i].size<=ranges_[i+1].offset){'),
    ('give: put at the end, not in order', '    size_t i=0; while(i<ranges_.size()&&ranges_[i].offset<off) ++i;', '    size_t i=ranges_.size();'),
    # Step 12: MakeMemoryAllocateInfo and the builder
    ('info: a flags structure even without flags', '    if (desc.allocateFlags != 0u) {\n        flags = VkMemoryAllocateFlagsInfo{};', '    if (true) {\n        flags = VkMemoryAllocateFlagsInfo{};'),
    ('info: your structures dropped after the flags', 'flags.flags = desc.allocateFlags; flags.pNext = rest;', 'flags.flags = desc.allocateFlags; flags.pNext = nullptr;'),
    ('info: memory type not set', 'info.allocationSize = size; info.memoryTypeIndex = typeIndex;\n    void* rest', 'info.allocationSize = size;\n    void* rest'),
    ('builder: a block of 0 bytes stored', 'AssertionFailed("bytes > 0", "a memory block of 0 bytes"); return *this; }', 'AssertionFailed("bytes > 0", "a memory block of 0 bytes"); }'),
    ('builder: addresses off clears every flag', 'else desc_.allocateFlags &= ~VkMemoryAllocateFlags(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);', 'else desc_.allocateFlags = 0u;'),
    ('builder: AddAllocateFlags replaces (passes)', 'AllocatorBuilder& AllocatorBuilder::AddAllocateFlags(VkMemoryAllocateFlags f) { desc_.allocateFlags |= f; return *this; }',
     'AllocatorBuilder& AllocatorBuilder::AddAllocateFlags(VkMemoryAllocateFlags f) { desc_.allocateFlags = f; return *this; }'),
    ('builder: AddExtensionStruct without the checks (passes)', 'AllocatorBuilder& AllocatorBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }',
     'AllocatorBuilder& AllocatorBuilder::AddExtensionStruct(void* s) { desc_.extensionStructs.push_back(s); return *this; }'),
    ('builder: Build ignores the description', 'Result<MemoryAllocator> AllocatorBuilder::Build(const Device& device) const { return MemoryAllocator::Create(device, desc_); }',
     'Result<MemoryAllocator> AllocatorBuilder::Build(const Device& device) const { return MemoryAllocator::Create(device); }'),
    # Step 13: Create, the destructor, the moves, Stats
    ('create: the block size in KiB', '"Memory allocator created: " << uint64_t(desc.blockSize >> 20)', '"Memory allocator created: " << uint64_t(desc.blockSize >> 10)'),
    ('destructor: blocks never freed', '    for (Block& b : blocks_) if (b.memory) { if (b.mapped) vkUnmapMemory(device_->Handle(), b.memory); vkFreeMemory(device_->Handle(), b.memory, nullptr); }\n}',
     '    for (Block& b : blocks_) if (b.memory) { if (b.mapped) vkUnmapMemory(device_->Handle(), b.memory); }\n}'),
    ('assign: no this != &other', '    if (this != &o) {\n        MemoryAllocator old(std::move(*this));', '    if (true) {\n        MemoryAllocator old(std::move(*this));'),
    ('assign: what = default does',
     "    if (this != &o) {\n        MemoryAllocator old(std::move(*this));           // takes this one's blocks; its destructor frees them at the end\n        device_ = o.device_; desc_ = std::move(o.desc_); blocks_ = std::move(o.blocks_); o.blocks_.clear(); o.device_ = nullptr;\n    }\n    return *this;",
     "    device_ = o.device_; desc_ = std::move(o.desc_); blocks_ = std::move(o.blocks_);\n    return *this;"),
    ('assign: own destructor called first',
     "        MemoryAllocator old(std::move(*this));           // takes this one's blocks; its destructor frees them at the end\n",
     "        this->~MemoryAllocator();\n"),
    ('move constructor: what = default does (passes)',
     ': device_(o.device_), desc_(std::move(o.desc_)), blocks_(std::move(o.blocks_)) { o.blocks_.clear(); o.device_ = nullptr; }',
     ': device_(o.device_), desc_(std::move(o.desc_)), blocks_(std::move(o.blocks_)) {}'),
    ('stats: empty slots counted', '        if (!b.memory) continue;\n        ++s.blockCount;', '        ++s.blockCount;'),
    ('stats: used bytes as the free bytes (passes)', '        s.usedBytes += b.size - b.ranges.TotalFree();', '        s.usedBytes += b.ranges.TotalFree();'),
    # Step 14: Allocate
    ('allocate: no type is OutOfMemory', 'Error e(ErrorCode::NotSupported, std::string("no memory type suits ")', 'Error e(ErrorCode::OutOfMemory, std::string("no memory type suits ")'),
    ('allocate: the usage not named', 'std::string("no memory type suits ") + NameOfUsage(usage)', 'std::string("no memory type suits")'),
    ('allocate: 0 bytes not asserted', '    if (size == 0u) { AssertionFailed("size > 0", "an allocation of 0 bytes"); return Error(ErrorCode::InvalidArgument',
     '    if (size == 0u) { return Error(ErrorCode::InvalidArgument'),
    ('allocate: existing blocks never searched', '        if (blocks_[bi].memory && blocks_[bi].memoryTypeIndex == *typeIndex) if (auto a = carve(bi)) return *a;',
     '        if (false) if (auto a = carve(bi)) return *a;'),
    ('allocate: live count not raised', '        if (!start) return std::nullopt;\n        ++b.liveCount;\n', '        if (!start) return std::nullopt;\n'),
    ('allocate: mapped pointer without the offset (passes)', 'a.mapped = b.mapped ? static_cast<char*>(b.mapped) + *start : nullptr;', 'a.mapped = b.mapped ? static_cast<char*>(b.mapped) : nullptr;'),
    ('allocate: a large one gets a block-sized block', 'const VkDeviceSize blockSize = std::max(desc_.blockSize, size);', 'const VkDeviceSize blockSize = desc_.blockSize;'),
    ('allocate: no warning for a large one', '    if (size > desc_.blockSize)\n        LogWarning()', '    if (false)\n        LogWarning()'),
    ('allocate: blocks made without the flags', 'MakeMemoryAllocateInfo(desc_, blockSize, *typeIndex, flags);', 'MakeMemoryAllocateInfo(AllocatorDesc{}, blockSize, *typeIndex, flags);'),
    ('allocate: host-visible memory not mapped', '    if (mem.memoryTypes[*typeIndex].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {\n        const VkResult mr',
     '    if (false) {\n        const VkResult mr'),
    ('allocate: every block type 0 (passes)', 'Block b; b.size = blockSize; b.memoryTypeIndex = *typeIndex;', 'Block b; b.size = blockSize; b.memoryTypeIndex = 0u;'),
    # Step 15: Free and TrimEmptyBlocks
    ('free: range not given back', '    b.ranges.Give(a.offset, a.size);', '    (void)b.ranges;'),
    ('free: live count not lowered', '    if (b.liveCount) --b.liveCount;\n}', '\n}'),
    ('free: memory not compared (passes)', '    if (b.memory != a.memory) return;\n    b.ranges.Give', '    b.ranges.Give'),
    ('trim: blocks still in use freed too', '        if (b.memory && b.liveCount == 0u) {\n            if (b.mapped) vkUnmapMemory',
     '        if (b.memory) {\n            if (b.mapped) vkUnmapMemory'),
    ('trim: emptied blocks erased',
     "            b = Block{};                                       // the slot stays, so other blocks' indices do not move\n        }\n}",
     "            b = Block{};\n        }\n    blocks_.erase(std::remove_if(blocks_.begin(), blocks_.end(), [](const Block& x) { return !x.memory; }), blocks_.end());\n}"),
]

for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut11-'))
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
LAST_VUIDS = []


def run(ref):
    global LAST_VUIDS
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '11'], cwd=W / 'frg', capture_output=True,
                       text=True, errors='replace', env=env)
    lines = r.stdout.splitlines()
    LAST_VUIDS = sorted(set(re.findall(r'VUID-[\w-]+', r.stdout + r.stderr)))   # what the validation layer named
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]]
    if passing is None:              # neither a count nor a failure: say what the run ended with
        return 'NO COUNT', 'no count', [l.strip() for l in (r.stdout + r.stderr).splitlines() if l.strip()][-6:]
    return ('CAUGHT' if failed else 'MISSED'), passing.split('.')[0], failed


ONLY = os.environ.get('ONLY', '')
VUIDS = os.environ.get('VUIDS', '')   # VUIDS=1: after each line, the VUIDs the run's output names (mutations.vuids.out)
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f = run(REF)
    print(f'{"unchanged":40s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f = run(REF.replace(a, b))
    print(f'{name:40s} {v} {p}  {f}', flush=True)
    if VUIDS: print(f'    the validation layer named: {", ".join(LAST_VUIDS) or "nothing"}', flush=True)
shutil.rmtree(W, ignore_errors=True)
