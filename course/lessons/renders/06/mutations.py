# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 06's mutations: each one change to the reference engine's Lesson 06 code; Test06Device.cpp must catch every one.
    python3 mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp (list M) or the reference Flags.hpp (list MF, Steps 8 and 9: the Flags bodies live in
the header), puts it in a copy of the course's frg/ (refimpl.cpp as its only source, src/Reference.cpp; the reference
headers over the course's), and runs TestEngine.bat 6 there, as the learner runs it from a Windows prompt (Git's Unix
tools off PATH). TestEngine.bat builds every file again on each run.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). DRYRUN=1 checks every search
string and stops before any compile. Each search string must occur exactly once in the text it edits.
Verdicts: CAUGHT (a test fails or crashes), MISSED (every test passes); a mutation that does not build prints
BUILD FAILED and the compiler's first error."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
FLAGS = (H / 'include' / 'Core' / 'Flags.hpp').read_text(encoding='utf-8')
M = [
    # Step 10: ScoreDevice
    ('score: no IsVulkan check', '    if(!d.apiVersion.IsVulkan()){ v.rejectReason="its version', '    if(false){ v.rejectReason="its version'),
    ('score: version check removed', '    if(d.apiVersion < r.minimumApiVersion){', '    if(false){'),
    ('score: extension check removed', '    for(const auto& e:r.requiredExtensions) if(!Has(d.extensions,e)){ v.rejectReason="missing extension "+e; return v; }\n', ''),
    ('score: subgroup check removed',
     '    if(!d.subgroupOps.Contains(r.requiredSubgroupOps)){ v.rejectReason="missing required subgroup operations"; return v; }\n', ''),
    ('score: subgroups compared with ==', 'if(!d.subgroupOps.Contains(r.requiredSubgroupOps)){', 'if(!(d.subgroupOps == r.requiredSubgroupOps)){'),
    ('score: no reason for subgroups', 'v.rejectReason="missing required subgroup operations";', 'v.rejectReason="";'),
    ('score: no reason for queue family', 'v.rejectReason="no queue family satisfies all requirements";', 'v.rejectReason="";'),
    ('score: no family is not a refusal', '    if(!v.queueFamily){ v.rejectReason="no queue family satisfies all requirements"; return v; }\n', ''),
    ('family: queueCount ignored', '        if(!q.graphics||q.queueCount==0u) continue;', '        if(!q.graphics) continue;'),
    ('family: needsCompute ignored', '        if(r.needsCompute&&!q.compute) continue;\n', ''),
    ('family: present always needed', '        if(r.needsPresent&&!q.present) continue;', '        if(!q.present) continue;'),
    ('family: the last one chosen', '        v.queueFamily=static_cast<uint32_t>(i); break; }', '        v.queueFamily=static_cast<uint32_t>(i); }'),
    ('weights: virtual above discrete', 'case DeviceType::VirtualGpu:s=200000;break;', 'case DeviceType::VirtualGpu:s=2000000;break;'),
    ('weights: other above CPU', 'case DeviceType::Cpu:s=10000;break; default:s=0; }', 'case DeviceType::Cpu:s=10000;break; default:s=20000; }'),
    ('weights: memory in MiB', 's+=static_cast<int>(d.deviceLocalBytes>>30);', 's+=static_cast<int>(d.deviceLocalBytes>>20);'),
    ('weights: memory not counted', 's+=static_cast<int>(d.deviceLocalBytes>>30);', ''),
    # Step 11: SelectBestDevice, DescribeRejections
    ('select: >= keeps the last tie', 'if(!best||v.score>bs){best=i;bs=v.score;}', 'if(!best||v.score>=bs){best=i;bs=v.score;}'),
    ('select: unsuitable not skipped', 'auto v=ScoreDevice(ds[i],r); if(!v.suitable) continue;', 'auto v=ScoreDevice(ds[i],r);'),
    ('select: the first suitable not taken whatever its score', 'if(!best||v.score>bs){best=i;bs=v.score;}', 'if(v.score>bs){best=i;bs=v.score;}'),
    ('summary: no reasons', 'out+=d.name+": "+(v.suitable?"suitable":v.rejectReason)+"\\n";', 'out+=d.name+": \\n";'),
    ('summary: no newline after each line', 'out+=d.name+": "+(v.suitable?"suitable":v.rejectReason)+"\\n";', 'out+=d.name+": "+(v.suitable?"suitable":v.rejectReason);'),
    # Step 12: FeatureChain
    ('chain: tail linked before the duplicate check',
     'bool FeatureChain::Add(ChainNode* n){ if(!n) return false; if(Contains(n->sType)) return false;\n    n->pNext=nullptr; if(!nodes_.empty()) nodes_.back()->pNext=n; nodes_.push_back(n); return true; }',
     'bool FeatureChain::Add(ChainNode* n){ if(!n) return false; if(!nodes_.empty()) nodes_.back()->pNext=n; if(Contains(n->sType)) return false;\n    n->pNext=nullptr; nodes_.push_back(n); return true; }'),
    ('chain: new node pNext not cleared', '    n->pNext=nullptr; if(!nodes_.empty()) nodes_.back()->pNext=n;', '    if(!nodes_.empty()) nodes_.back()->pNext=n;'),
    ('chain: old tail not linked', 'if(!nodes_.empty()) nodes_.back()->pNext=n; nodes_.push_back(n); return true; }', 'nodes_.push_back(n); return true; }'),
    ('chain: Head is the last node', 'return nodes_.empty()?nullptr:nodes_.front(); }', 'return nodes_.empty()?nullptr:nodes_.back(); }'),
    ('chain: Reset without unlinking', 'void FeatureChain::Reset() noexcept { for(auto* n:nodes_) n->pNext=nullptr; nodes_.clear(); }',
     'void FeatureChain::Reset() noexcept { nodes_.clear(); }'),
    # Step 13: the version gates
    ('gate 11: no IsVulkan', 'bool CanChainVulkan11Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,2u}; }',
     'bool CanChainVulkan11Features(ApiVersion v) noexcept { return v>=ApiVersion{1u,2u}; }'),
    ('gate 12: no IsVulkan', 'bool CanChainVulkan12Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,2u}; }',
     'bool CanChainVulkan12Features(ApiVersion v) noexcept { return v>=ApiVersion{1u,2u}; }'),
    ('gate 13: no IsVulkan', 'bool CanChainVulkan13Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,3u}; }',
     'bool CanChainVulkan13Features(ApiVersion v) noexcept { return v>=ApiVersion{1u,3u}; }'),
    ('gate 11: from 1.1, as its name suggests', 'bool CanChainVulkan11Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,2u}; }',
     'bool CanChainVulkan11Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,1u}; }'),
    ('gate 13: > where >= was meant', 'bool CanChainVulkan13Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,3u}; }',
     'bool CanChainVulkan13Features(ApiVersion v) noexcept { return v.IsVulkan() && v>ApiVersion{1u,3u}; }'),
    # Step 14: AppendExtensionStruct, LinkExtensionStructs
    ('append: the same pointer kept when its type may repeat', '    for (void* s : list)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {',
     '    for (void* s : list)\n        if ((static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {'),
    ('append: every type may repeat', '    for (void* s : list)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {',
     '    for (void* s : list)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && false)) {'),
    ('append: no type may repeat', '    for (void* s : list)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {',
     '    for (void* s : list)\n        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type)) {'),
    ('append: a refused structure still kept',
     ' is already in the chain, and Vulkan allows that type only once");\n            return;\n        }\n    list.push_back(structure);',
     ' is already in the chain, and Vulkan allows that type only once");\n            break;\n        }\n    list.push_back(structure);'),
    ('link: the last one ends the chain, not the tail', '    void* next = tail;\n    for (size_t i = list.size(); i-- > 0;)', '    void* next = nullptr;\n    for (size_t i = list.size(); i-- > 0;)'),
    ('link: walked from the first', '    for (size_t i = list.size(); i-- > 0;) { static_cast<VkBaseOutStructure*>(list[i])->pNext',
     '    for (size_t i = 0; i < list.size(); ++i) { static_cast<VkBaseOutStructure*>(list[i])->pNext'),
    # Step 15: the DeviceBuilder setters
    ('builder: GPU not marked chosen', '{ desc_.physicalDevice = d; physicalChosen_ = true; return *this; }', '{ desc_.physicalDevice = d; return *this; }'),
    ('builder: family not marked chosen', '{ desc_.queueFamilyIndex = i; queueChosen_ = true; return *this; }', '{ desc_.queueFamilyIndex = i; return *this; }'),
    ('priority: NaN accepted', '    if (!(p >= 0.0f && p <= 1.0f)) {', '    if (p < 0.0f || p > 1.0f) {'),
    ('priority: a refused one still stored', 'a queue priority must be from 0 to 1, got " + std::to_string(p)); return *this; }',
     'a queue priority must be from 0 to 1, got " + std::to_string(p)); }'),
    ('builder: subgroup operations replaced', 'requirements_.requiredSubgroupOps |= ops;', 'requirements_.requiredSubgroupOps = ops;'),
    ('builder: required extension only for selection', '{ requirements_.requiredExtensions.push_back(n); desc_.requiredExtensions.push_back(std::move(n)); return *this; }',
     '{ requirements_.requiredExtensions.push_back(std::move(n)); return *this; }'),
    ('builder: optional extension made required', 'DeviceBuilder& DeviceBuilder::AddOptionalExtension(std::string n) { desc_.optionalExtensions.push_back(std::move(n)); return *this; }',
     'DeviceBuilder& DeviceBuilder::AddOptionalExtension(std::string n) { desc_.requiredExtensions.push_back(std::move(n)); return *this; }'),
    ('builder: a setter writes the wrong field', 'SetMultiview(bool e) { desc_.features.multiview = e;', 'SetMultiview(bool e) { desc_.features.viewportIndexFromVertex = e;'),
    ('builder: AddExtensionStruct without the checks', '{ AppendExtensionStruct(desc_.extensionStructs, structure); return *this; }',
     '{ desc_.extensionStructs.push_back(structure); return *this; }'),
    # Step 16: DeviceFeatureSet, asking
    ('features: compute flag not set', 'DeviceFeatureSet& DeviceFeatureSet::ComputeOperations() & { compute_ = true; return *this; }',
     'DeviceFeatureSet& DeviceFeatureSet::ComputeOperations() & { return *this; }'),
    ('extensions: a required one left optional too', '    std::erase(optionalExtensions_, name);\n', ''),
    ('extensions: required listed twice', '    if (!Listed(requiredExtensions_, name)) requiredExtensions_.push_back(std::move(name));',
     '    requiredExtensions_.push_back(std::move(name));'),
    ('extensions: optional added though required', '    if (!Listed(requiredExtensions_, name) && !Listed(optionalExtensions_, name)) optionalExtensions_.push_back',
     '    if (!Listed(optionalExtensions_, name)) optionalExtensions_.push_back'),
    ('features: offset not checked', '    if (s == nullptr || FindFeatureMember(*s, offset) == nullptr) {\n        AssertionFailed("a feature member"',
     '    if (s == nullptr) {\n        AssertionFailed("a feature member"'),
    ('features: assertion with another condition', 'AssertionFailed("a feature member", "structure type "', 'AssertionFailed("feature", "structure type "'),
    ('features: added after the assertion', ' is not a feature");\n        return *this;\n    }', ' is not a feature");\n    }'),
    ('features: a repeat kept twice', '        if (f.sType == sType && f.offset == offset) { f.required = f.required || required; return *this; }',
     '        if (false) { f.required = f.required || required; return *this; }'),
    ('features: the later asking decides', 'f.required = f.required || required;', 'f.required = required;'),
    ('features: required flag dropped', '    features_.push_back(FeatureRequest{sType, offset, required});', '    features_.push_back(FeatureRequest{sType, offset, true});'),
    # Step 17: NameOf, MakeStructures, Find, Pointers
    ('name: no "Vulkan " before the version', '(s->extension.empty() ? "Vulkan " + std::string(s->version) : std::string(s->extension))',
     '(s->extension.empty() ? std::string(s->version) : std::string(s->extension))'),
    ('name: version and extension swapped', '(s->extension.empty() ? "Vulkan " + std::string(s->version) : std::string(s->extension))',
     '(!s->extension.empty() ? "Vulkan " + std::string(s->version) : std::string(s->extension))'),
    ('name: an unknown offset not caught (passes)', '    const FeatureMember* m = s ? FindFeatureMember(*s, request.offset) : nullptr;\n    if (m == nullptr) return "unknown feature";',
     '    if (s == nullptr) return "unknown feature";\n    const FeatureMember* m = FindFeatureMember(*s, request.offset);'),
    ('structures: one per feature, not per type', '        void* p = out.Find(r.sType);\n        if (p == nullptr) {', '        void* p = nullptr;\n        if (p == nullptr) {'),
    ('structures: an offset no member has, written anyway', '        if (s == nullptr || FindFeatureMember(*s, r.offset) == nullptr) continue;',
     '        if (s == nullptr) continue;'),
    ('structures: sType not written', '            reinterpret_cast<VkBaseOutStructure*>(bytes.get())->sType = r.sType;\n', ''),
    ('structures: the feature not turned on', '        std::memcpy(static_cast<std::byte*>(p) + r.offset, &on, sizeof on);\n', ''),
    ('structures: the offset ignored', '        std::memcpy(static_cast<std::byte*>(p) + r.offset, &on, sizeof on);', '        std::memcpy(static_cast<std::byte*>(p) + 16u, &on, sizeof on);'),
    ('structures: Find never finds', '    for (const Owned& o : structures_) if (o.sType == sType) return o.bytes.get();\n', ''),
    ('structures: Pointers in reverse', '    std::vector<void*> out; for (const Owned& o : structures_) out.push_back(o.bytes.get());\n    return out;',
     '    std::vector<void*> out; for (const Owned& o : structures_) out.insert(out.begin(), o.bytes.get());\n    return out;'),
]
MF = [
    # Steps 8 and 9: Flags, in the reference Flags.hpp
    ['flags: Contains as exactly these bits', '{ return (mask_ & o.mask_) == o.mask_; }', '{ return mask_ == o.mask_; }'],
    ['flags: Contains as any bit', '{ return (mask_ & o.mask_) == o.mask_; }', '{ return (mask_ & o.mask_) != 0; }'],
    ['flags: Intersects as every bit', '{ return (mask_ & o.mask_) != 0; }', '{ return (mask_ & o.mask_) == o.mask_; }'],
    ['flags: Empty inverted', '{ return mask_ == 0; }', '{ return mask_ != 0; }'],
    ['flags: FromMask drops the mask', '{ Flags f; f.mask_ = m; return f; }', '{ Flags f; return f; }'],
    ['flags: &= ORs', '{ mask_ &= o.mask_; return *this; }', '{ mask_ |= o.mask_; return *this; }'],
    ['flags: two-set & ORs', 'return Flags<E>::FromMask(a.Mask() & b.Mask()); }', 'return Flags<E>::FromMask(a.Mask() | b.Mask()); }'],
    ['flags: set & bit ORs', '{ return a & Flags<E>{b}; }', '{ return a | Flags<E>{b}; }'],
    ['flags: bit-OR-set ANDs', '{ return Flags<E>{a} | b; }', '{ return Flags<E>{a} & b; }'],
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
for name, a, b in MF: assert FLAGS.count(a) == 1, (name, FLAGS.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp and {len(MF)} of Flags.hpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut06-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
FLAGS_AT = W / 'frg' / 'include' / 'Core' / 'Flags.hpp'
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
def run(ref, flags):
    FLAGS_AT.write_text(flags, encoding='utf-8')
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    r = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '6'], cwd=W / 'frg', capture_output=True, text=True,
                       errors='replace', env=env)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'BUILD FAILED')
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if passing == 'BUILD FAILED':      # say why: cl's first error ("file(line): error Cnnnn: ..."), or the run's last lines
        why = [l.strip()[l.strip().index('error C'):] for l in lines if 'error C' in l][:1] or lines[-5:]
        passing += ': ' + ' | '.join(why)
    return passing, failed
p, f = run(REF, FLAGS)
print(f'{"unchanged":40s} {p if p.startswith("BUILD") else p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), FLAGS)
    print(f'{name:40s} {"CAUGHT" if f else "MISSED"} {p if p.startswith("BUILD") else p.split(".")[0]}  {f}', flush=True)
for name, a, b in MF:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF, FLAGS.replace(a, b))
    print(f'{name:40s} {"CAUGHT" if f else "MISSED"} {p if p.startswith("BUILD") else p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
