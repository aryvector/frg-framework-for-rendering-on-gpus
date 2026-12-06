# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 30's mutations: each one a change to the reference engine's Lesson 30 code (refimpl.cpp); Test30Descriptors.cpp
must catch every one not marked "(passes)". Under a mutation's line, indented, any crash lines it printed.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357) and
Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 30 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number. Six are the earlier edition's (the first four found missing by Lesson 30's first review); the
rest were added for the FRG edition's rules. Moved to Windows on 4 December 2026, the list of mutations unchanged.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass.
The reference has two Allocate functions: the one with a variable count is its own (Lesson 42's); Step 18's mutations
are aimed at the one-argument Allocate, which the tests call, by search strings that occur in it alone."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# The one-argument Allocate's check of the impossible set, and its fits: the comment makes them its own.
IMPOSSIBLE = ('    for (const auto& [type, n] : need)                                      // no pool of this description could ever hold it\n'
              '        if (n > budget[type])\n'
              '            return fail(Error(ErrorCode::OutOfMemory, "one set of this layout needs " + std::to_string(n) + " " + DescriptorTypeName(type)\n'
              '                              + " descriptors, and a pool holds " + std::to_string(budget[type]) + ": raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"));\n')
FITS_SETS = ('    auto fits = [&](size_t pool) {\n'
             '        if (setsInPool_[pool] + 1u > desc_.setsPerPool) return false;\n')
FITS_DESC = ('        for (const auto& [type, n] : need) { const auto it = usedInPool_[pool].find(type); '
             'if ((it == usedInPool_[pool].end() ? 0u : it->second) + n > budget[type]) return false; }\n')
COUNTED = ('    ++setsInPool_[currentPool_];\n'
           '    for (const auto& [type, n] : need) usedInPool_[currentPool_][type] += n;\n    return set;\n}\nvoid DescriptorAllocator::ResetPools() {')
VALIDATE_IF = ('(b.flags & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) && b.binding != highest')
M = [
    # ---- Step 10: the pool arithmetic
    ('10 requirements: the array length not counted',
     [('        const uint32_t total = b.count * setCount;\n        if (total == 0u) continue;\n        bool merged = false;',
       '        const uint32_t total = setCount;\n        if (total == 0u) continue;\n        bool merged = false;')]),
    ('10 requirements: one entry per binding, not per type',
     [('        for (auto& r : out) if (r.type == b.type) { r.count += total; merged = true; break; }\n',
       '        (void)merged;\n')]),
    ('10 requirements: entries of 0 kept',
     [('    if (setCount == 0u) return out;\n    for (const auto& b : bindings) {\n        const uint32_t total = b.count * setCount;\n        if (total == 0u) continue;\n',
       '    for (const auto& b : bindings) {\n        const uint32_t total = b.count * setCount;\n')]),
    # ---- Step 11: the set layout described
    ('11 builder: AddBinding with stages and count swapped',
     [('DescriptorBinding b; b.binding = binding; b.type = type; b.stages = stages; b.count = count;',
       'DescriptorBinding b; b.binding = binding; b.type = type; b.stages = count; b.count = stages;')]),
    ('11 builder: SetBindingFlags on the first binding',
     [('{ if (auto* b = Last("SetBindingFlags")) b->flags = f; return *this; }',
       '{ if (Last("SetBindingFlags")) desc_.bindings.front().flags = f; return *this; }')]),
    ('11 builder: Last asserts nothing',
     [('    if (desc_.bindings.empty()) { AssertionFailed("!bindings.empty()", std::string(what) + " called before any binding was added"); return nullptr; }',
       '    if (desc_.bindings.empty()) { (void)what; return nullptr; }')]),
    ('11 builder: AddFlags replaces (passes)',
     [('DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags f) { desc_.flags |= f; return *this; }',
       'DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags f) { desc_.flags = f; return *this; }')]),
    ('11 builder: SetDebugName keeps nothing',
     [('DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }',
       'DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetDebugName(std::string n) { (void)n; return *this; }')]),
    # ---- Step 12: the create-info
    ('12 assembly: not cleared first (passes)',
     [('    o.bindings.clear(); o.bindingFlags.clear();\n    bool anyFlags = false;', '    bool anyFlags = false;')]),
    ('12 assembly: every count 1',
     [('v.descriptorCount = b.count; v.stageFlags = b.stages;', 'v.descriptorCount = 1u; v.stageFlags = b.stages;')]),
    ('12 assembly: data() even when empty (passes)',
     [('        v.pImmutableSamplers = b.immutableSamplers.empty() ? nullptr : b.immutableSamplers.data();',
       '        v.pImmutableSamplers = b.immutableSamplers.data();')]),
    ('12 assembly: flags only for bindings that have some',
     [('o.bindings.push_back(v); o.bindingFlags.push_back(b.flags); anyFlags = anyFlags || b.flags != 0u;',
       'o.bindings.push_back(v); if (b.flags != 0u) o.bindingFlags.push_back(b.flags); anyFlags = anyFlags || b.flags != 0u;')]),
    ('12 assembly: the flags structure always chained',
     [('    o.info.pNext = anyFlags ? static_cast<void*>(&o.flagsInfo) : rest;', '    o.info.pNext = &o.flagsInfo; (void)anyFlags;')]),
    ('12 assembly: your chain lost behind the flags',
     [('o.flagsInfo.pBindingFlags = o.bindingFlags.data(); o.flagsInfo.pNext = rest;',
       'o.flagsInfo.pBindingFlags = o.bindingFlags.data(); o.flagsInfo.pNext = nullptr;')]),
    ('12 assembly: the layout\'s flags left out (passes)',
     [('o.info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO; o.info.flags = d.flags;',
       'o.info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO; o.info.flags = 0u;')]),
    # ---- Step 13: the rules
    ('13 rules: every pair compared both ways',
     [('        for (size_t j = i + 1; j < d.bindings.size(); ++j)\n            if (d.bindings[j].binding == b.binding) p.push_back("binding "',
       '        for (size_t j = 0; j < d.bindings.size(); ++j)\n            if (d.bindings[j].binding == b.binding) p.push_back("binding "')]),
    ('13 rules: samplers on any type taken',
     [('            if (b.type != VK_DESCRIPTOR_TYPE_SAMPLER && b.type != VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)\n                p.push_back(',
       '            if (false)\n                p.push_back(')]),
    ('13 rules: samplers not counted',
     [('            else if (b.immutableSamplers.size() != b.count)', '            else if (false)')]),
    ('13 rules: variable count on the last added',
     [(VALIDATE_IF, '(b.flags & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) && i + 1 != d.bindings.size()')]),
    ('13 rules: update-after-bind not checked',
     [('        if ((b.flags & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) && !(d.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT))',
       '        if (false)')]),
    ('13 rules: the binding named by its place (passes)',
     [('            if (d.bindings[j].binding == b.binding) p.push_back("binding " + std::to_string(b.binding) + " is declared twice',
       '            if (d.bindings[j].binding == b.binding) p.push_back("binding " + std::to_string(i) + " is declared twice')]),
    # ---- Step 14: a set layout, for real
    ('14 build: the rules not read',
     [('    if (const auto problems = ValidateDescriptorSetLayout(desc_); !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        Error e(ErrorCode::InvalidArgument, "the descriptor set layout is not valid:" + all);',
       '    if (const auto problems = std::vector<std::string>{}; !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        Error e(ErrorCode::InvalidArgument, "the descriptor set layout is not valid:" + all);')]),
    ('14 build: refused as InvalidArgument without the messages',
     [('        Error e(ErrorCode::InvalidArgument, "the descriptor set layout is not valid:" + all);',
       '        Error e(ErrorCode::InvalidArgument, "the descriptor set layout is not valid"); (void)all;')]),
    ('14 build: the bindings not kept',
     [('    out.bindings_ = desc_.bindings;\n    NameObject(device.Handle(), VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT,',
       '    NameObject(device.Handle(), VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT,')]),
    ('14 build: not named (passes)',
     [('    NameObject(device.Handle(), VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, uint64_t(h), desc_.debugName);\n', '')]),
    # ---- Step 15: the set layout from reflection
    ('15 reflection: every set\'s bindings taken',
     [('        if (b.set != set) continue;\n        auto it = std::find_if(desc_.bindings.begin()',
       '        (void)set;\n        auto it = std::find_if(desc_.bindings.begin()')]),
    ('15 reflection: the stage always compute',
     [('    const VkShaderStageFlags stage = ToVulkan(reflection.stage);\n    for (const ReflectedBinding& b : reflection.bindings) {',
       '    const VkShaderStageFlags stage = VK_SHADER_STAGE_COMPUTE_BIT;\n    for (const ReflectedBinding& b : reflection.bindings) {')]),
    ('15 reflection: a shared binding added again',
     [('        if (it != desc_.bindings.end()) { it->stages |= stage; continue; }', '        (void)it;')]),
    ('15 reflection: the reflected count dropped',
     [('AddBinding(b.binding, b.type, stage, b.count);', 'AddBinding(b.binding, b.type, stage);')]),
    # ---- Step 16: set layouts into the pipeline builder
    ('16 pipeline: set layouts put first, not appended',
     [('GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { desc_.setLayouts.push_back(l); return *this; }',
       'GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { desc_.setLayouts.insert(desc_.setLayouts.begin(), l); return *this; }')]),
    ('16 pipeline: the object\'s handle not passed on',
     [('GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout) { return AddDescriptorSetLayout(layout.Handle()); }',
       'GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout) { (void)layout; return AddDescriptorSetLayout(VK_NULL_HANDLE); }')]),
    # ---- Step 17: how big a pool is
    ('17 pool sizes: not times the sets per pool',
     [('if (it != out.end()) it->descriptorCount += r.count * d.setsPerPool; else out.push_back({r.type, r.count * d.setsPerPool});',
       'if (it != out.end()) it->descriptorCount += r.count; else out.push_back({r.type, r.count});')]),
    ('17 pool sizes: 0-count entries kept',
     [('        if (r.count == 0u) continue;\n        auto it = std::find_if(out.begin(), out.end(), [&](const VkDescriptorPoolSize& s)',
       '        auto it = std::find_if(out.begin(), out.end(), [&](const VkDescriptorPoolSize& s)')]),
    ('17 builder: SetSetsPerPool(0) asserts, then stores 0',
     [('AssertionFailed("sets > 0", "a descriptor pool of 0 sets"); return *this; }',
       'AssertionFailed("sets > 0", "a descriptor pool of 0 sets"); } desc_.setsPerPool = n; return *this;')]),
    ('17 builder: the defaults kept',
     [('    if (!replacedDefaults_) { desc_.perSet.clear(); replacedDefaults_ = true; }', '    replacedDefaults_ = true;')]),
    ('17 builder: every call clears',
     [('    if (!replacedDefaults_) { desc_.perSet.clear(); replacedDefaults_ = true; }', '    desc_.perSet.clear(); replacedDefaults_ = true;')]),
    ('17 builder: a type set twice is added',
     [('    for (auto& r : desc_.perSet) if (r.type == t) { r.count = n; return *this; }', '    for (auto& r : desc_.perSet) if (r.type == t) { r.count += n; return *this; }')]),
    ('17 builder: AddFlags replaces (passes)',
     [('DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags f) { desc_.flags |= f; return *this; }',
       'DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags f) { desc_.flags = f; return *this; }')]),
    # ---- Step 18: the allocator
    ('18 create: 0 sets per pool taken',
     [('if (desc.setsPerPool == 0u) {', 'if (false) {')]),
    ('18 allocate: the impossible set not refused',
     [(IMPOSSIBLE, '')]),
    ('18 allocate: the type named by its number',
     [(IMPOSSIBLE, IMPOSSIBLE.replace('DescriptorTypeName(type)', '("descriptor type " + std::to_string(int(type)))'))]),
    ('18 allocate: sets not counted',
     [(IMPOSSIBLE + FITS_SETS, IMPOSSIBLE + '    auto fits = [&](size_t pool) {\n')]),
    ('18 allocate: descriptors not counted',
     [(IMPOSSIBLE + FITS_SETS + FITS_DESC, IMPOSSIBLE + FITS_SETS)]),
    ('18 allocate: a set handed out not counted',
     [(COUNTED, '    return set;\n}\nvoid DescriptorAllocator::ResetPools() {')]),
    ('18 allocate: maxSets 1 more than counted (passes)',
     [('ci.flags = desc_.flags; ci.maxSets = desc_.setsPerPool; ci.poolSizeCount = uint32_t(sizes.size()); ci.pPoolSizes = sizes.data();\n        VkDescriptorPool pool = VK_NULL_HANDLE;',
       'ci.flags = desc_.flags; ci.maxSets = desc_.setsPerPool + 1u; ci.poolSizeCount = uint32_t(sizes.size()); ci.pPoolSizes = sizes.data();\n        VkDescriptorPool pool = VK_NULL_HANDLE;')]),
    # ---- Step 19: every set back at once
    ('19 reset: only the first pool reset',
     [('    for (auto& p : pools_) vkResetDescriptorPool(device_->Handle(), p.Get(), 0);',
       '    if (!pools_.empty()) vkResetDescriptorPool(device_->Handle(), pools_.front().Get(), 0);')]),
    ('19 reset: the counts left as they were',
     [('    for (auto& n : setsInPool_) n = 0u;\n    for (auto& u : usedInPool_) u.clear();\n', '')]),
    ('19 reset: currentPool_ left where it was',
     [('    for (auto& u : usedInPool_) u.clear();\n    currentPool_ = 0u;\n}', '    for (auto& u : usedInPool_) u.clear();\n}')]),
    ('19 reset: the pools destroyed',
     [('    for (auto& u : usedInPool_) u.clear();\n    currentPool_ = 0u;\n}',
       '    for (auto& u : usedInPool_) u.clear();\n    pools_.clear(); setsInPool_.clear(); usedInPool_.clear();\n    currentPool_ = 0u;\n}')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut30-'))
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
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '30'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":48s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:48s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
