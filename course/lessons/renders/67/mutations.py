# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 67's mutations: each one change to the reference engine's Lesson 67 code (refimpl.cpp), a mistake against one
of the page's rules, named with the build step whose rule it breaks. Test67RenderPass.cpp must catch every one, except
those marked (passes): the ones the page says this lesson's tests cannot see. One more passes all 22 tests on
this machine, though not marked: "10 no reserve for the barriers" (the page's Step 10 says so).
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 67 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt, to read what the tests (and the layer, through them) said.
A mutation is a (name, search, replace) triple, or (name, [(search, replace), ...]) for one made of several changes,
applied in order; each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, the whole run crashes, or it never ends), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    # ---- the earlier edition's forty-one, renamed with their step
    ('07 use: input as colour', '    for (uint32_t i : s.input) if (i == a) return AttachmentUse::Input;', '    for (uint32_t i : s.input) if (i == a) return AttachmentUse::Colour;'),
    ('07 use: depth ignored', '    if (s.depth && *s.depth == a) return AttachmentUse::Depth;\n', ''),
    ('08 derive: input stage COLOR', 'case AttachmentUse::Input: return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT, false};', 'case AttachmentUse::Input: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT, false};'),
    ('08 derive: depth early only', 'case AttachmentUse::Depth: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,', 'case AttachmentUse::Depth: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,'),
    ('08 derive: not by region', 'now.stage, now.access, true});', 'now.stage, now.access, false});'),
    ('08 derive: reads in the source', 'Merge(out, DependencyDesc{e, s, before.stage, before.access & kWriteAccesses, now.stage, now.access, true});', 'Merge(out, DependencyDesc{e, s, before.stage, before.access, now.stage, now.access, true});'),
    ('08 derive: read after read too', '                if (before.writes || now.writes)\n', '                if (true)\n'),
    ('08 derive: only the use just before', '            for (uint32_t e = 0; e < s; ++e) {                     // every earlier use: Lesson 65\'s rule\n                if (UseIn(desc.subpasses[e], a) == AttachmentUse::None) continue;', '            for (uint32_t e = last ? *last : s; e < s; ++e) {\n                if (UseIn(desc.subpasses[e], a) == AttachmentUse::None) continue;'),
    ('08 derive: no store at the last use', '            if (storeWrites && s == *lastUse) { m.stage |= store.stage; m.access |= store.access; m.writes = true; }\n', ''),
    ('08 derive: DONT_CARE store no write', 'const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;', 'const bool storeWrites = stored;'),
    ('08 derive: NONE store never writes', 'const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;', 'const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE;'),
    ('08 derive: NONE store always writes', 'const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;', 'const bool storeWrites = true;'),
    ('08 derive: NONE: a colour use not counted as written', 'if (u == AttachmentUse::Colour || u == AttachmentUse::Depth) written = true;', 'if (u == AttachmentUse::Depth) written = true;'),
    ('08 derive: NONE: a depth use not counted as written', 'if (u == AttachmentUse::Colour || u == AttachmentUse::Depth) written = true;', 'if (u == AttachmentUse::Colour) written = true;'),
    ('08 derive: NONE: a CLEAR load not counted as written', 'bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_CLEAR || desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_DONT_CARE;', 'bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_DONT_CARE;'),
    ('08 derive: NONE: a DONT_CARE load not counted as written', 'bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_CLEAR || desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_DONT_CARE;', 'bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_CLEAR;'),
    ('08 derive: the store at every use', '            if (storeWrites && s == *lastUse) { m.stage', '            if (storeWrites) { m.stage'),
    ('08 derive: the store not counted as writing after a read', 'm.stage |= store.stage; m.access |= store.access; m.writes = true; }', 'm.stage |= store.stage; m.access |= store.access; }'),
    ('08 derive: depth store at COLOR', 'const UseMasks store = depth ? UseMasks{VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true}', 'const UseMasks store = false ? UseMasks{VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true}'),
    ('08 derive: nothing after', '        if (last && stored) {\n', '        if (false) {\n'),
    ('08 derive: after for DONT_CARE too', '        if (last && stored) {\n', '        if (last) {\n'),
    ('08 derive: after for an unused attachment', '        if (last && stored) {\n            const UseMasks before = masksAt(*last);\n            const StageAccess next = StageAccessFor(after);\n            Merge(out, DependencyDesc{*last,', '        if (stored) {\n            const UseMasks before = last ? masksAt(*last) : UseMasks{0u, 0u, false};\n            const StageAccess next = StageAccessFor(after);\n            Merge(out, DependencyDesc{last.value_or(0u),'),
    ('08 derive: after by region', 'next.stage, next.access, false});', 'next.stage, next.access, true});'),
    ('08 derive: after from the table ignored', 'next.stage, next.access, false});', 'VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, 0u, false});'),
    ('08 derive: no merge', '        if (e.src == d.src && e.dst == d.dst) {\n', '        if (false) {\n'),
    ('08 derive: unsorted', '    std::stable_sort(out.begin(), out.end(), [](const DependencyDesc& x, const DependencyDesc& y) {\n        return x.src != y.src ? x.src < y.src : x.dst < y.dst; });   // VK_SUBPASS_EXTERNAL is ~0u: last\n', ''),
    ('09 validate: range not checked', '            if (a >= count) { m.push_back(Sub(s)', '            if (false) { m.push_back(Sub(s)'),
    ('09 validate: depth format not checked', '            if (use == AttachmentUse::Depth && !isDepth(a)) m.push_back', '            if (false) m.push_back'),
    ('09 validate: colour format not checked', '            if (use == AttachmentUse::Colour && isDepth(a)) m.push_back', '            if (false) m.push_back'),
    ('09 validate: a depth input refused', '            if (use == AttachmentUse::Colour && isDepth(a)) m.push_back', '            if (use != AttachmentUse::Depth && isDepth(a)) m.push_back'),
    ('09 validate: feedback allowed', '                if (a == i) m.push_back(Sub(s) + ": attachment "', '                if (false) m.push_back(Sub(s) + ": attachment "'),
    ('09 validate: backwards allowed', 'if (d.src != VK_SUBPASS_EXTERNAL && d.dst != VK_SUBPASS_EXTERNAL && d.src > d.dst)', 'if (false)'),
    ('09 validate: ALL_GRAPHICS not enough', '        if (st & (VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) return true;\n', ''),
    ('09 validate: input stage not checked', "        if ((ac & VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT) && !(st & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT)) return false;\n", ''),
    ('09 validate: colour stage not checked', "        if ((ac & (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT)) && !(st & VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)) return false;\n", ''),
    ('09 validate: source access not checked', '        if (!supports(d.srcStage, d.srcAccess))\n', '        if (false)\n'),
    ('09 validate: missing dependency allowed', '            if (!covered)\n', '            if (false)\n'),
    ('09 validate: any dependency covers', '                if (d.src == *writer && d.dst == s &&\n', '                if (d.dst == s &&\n'),
    ('10 create info: input layout GENERAL', 'auto* p = ref(s.input[k], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);', 'auto* p = ref(s.input[k], VK_IMAGE_LAYOUT_GENERAL);'),
    ('10 create info: depth reference layout COLOR', 'x.pDepthStencilAttachment = ref(*s.depth, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);', 'x.pDepthStencilAttachment = ref(*s.depth, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);'),
    ('10 create info: aspect always COLOR', 'r.aspectMask = a < desc.attachments.size() ? AspectFromFormat(desc.attachments[a].format) : VkImageAspectFlags{VK_IMAGE_ASPECT_COLOR_BIT};', 'r.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;'),
    ('10 create info: load op always CLEAR', 'x.loadOp = a.load;', 'x.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;'),
    ('10 create info: initialLayout from final', 'x.initialLayout = a.initialLayout;', 'x.initialLayout = a.finalLayout;'),
    ('10 create info: no reserve', '    st.references.reserve(refs);                                   // no growth after the first pointer is taken\n', ''),
    ('10 create info: masks not chained', '        x.pNext = &st.barriers.back();\n', ''),
    ('10 create info: by region lost', '        x.dependencyFlags = d.byRegion ? VkDependencyFlags{VK_DEPENDENCY_BY_REGION_BIT} : 0u;\n', ''),
    ('10 create info: last colour first', 'if (k == 0) x.pColorAttachments = p; }', 'x.pColorAttachments = p; }'),
    ('11 create: no validation', '    if (const auto problems = ValidateRenderPass(desc); !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        Error e(ErrorCode::InvalidArgument, "the render pass is not valid:"', '    if (const auto problems = std::vector<std::string>{}; !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        Error e(ErrorCode::InvalidArgument, "the render pass is not valid:"'),
    ('11 create: subpass count lost', '    out.subpasses_ = uint32_t(desc.subpasses.size());\n', ''),
    # ---- FRG edition (13 November): one for each rule that had none, and the four new steps (12 to 15)
    ('07 colour not looked for', '    for (uint32_t c : s.colour) if (c == a) return AttachmentUse::Colour;\n', ''),
    ('07 None answered as Colour', '    if (s.depth && *s.depth == a) return AttachmentUse::Depth;\n    return AttachmentUse::None;', '    if (s.depth && *s.depth == a) return AttachmentUse::Depth;\n    return AttachmentUse::Colour;'),
    ('07 input looked for before colour (passes)', '    for (uint32_t c : s.colour) if (c == a) return AttachmentUse::Colour;\n    for (uint32_t i : s.input) if (i == a) return AttachmentUse::Input;\n', '    for (uint32_t i : s.input) if (i == a) return AttachmentUse::Input;\n    for (uint32_t c : s.colour) if (c == a) return AttachmentUse::Colour;\n'),
    ('08 a colour use without COLOR_ATTACHMENT_READ', 'case AttachmentUse::Colour: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,\n        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};', 'case AttachmentUse::Colour: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,\n        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};'),
    ('08 a dependency from VK_SUBPASS_EXTERNAL too', '        if (last && stored) {\n', '        if (last) Merge(out, DependencyDesc{VK_SUBPASS_EXTERNAL, *last, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, false});\n        if (last && stored) {\n'),
    ('09 the first writer, not the latest (passes)', 'if (u == AttachmentUse::Colour || u == AttachmentUse::Depth) writer = e;', 'if ((u == AttachmentUse::Colour || u == AttachmentUse::Depth) && !writer) writer = e;'),
    ('09 feedback loops reported after the dependencies (passes)', [('    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)\n        for (uint32_t a : desc.subpasses[s].colour)\n            for (uint32_t i : desc.subpasses[s].input)\n                if (a == i) m.push_back(Sub(s) + ": attachment " + std::to_string(a) + " is both colour and input: a feedback loop, which this engine does not support");\n', ''), ('    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)\n        for (uint32_t a : desc.subpasses[s].input) {\n', '    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)\n        for (uint32_t a : desc.subpasses[s].colour)\n            for (uint32_t i : desc.subpasses[s].input)\n                if (a == i) m.push_back(Sub(s) + ": attachment " + std::to_string(a) + " is both colour and input: a feedback loop, which this engine does not support");\n    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)\n        for (uint32_t a : desc.subpasses[s].input) {\n')]),
    ('10 the storage not emptied first (passes)', '    st = RenderPassStorage{};\n', ''),
    ('10 no reserve for the barriers', '    st.barriers.reserve(desc.dependencies.size());\n', ''),
    ('10 no dependencies counted', 'ci.dependencyCount = uint32_t(st.dependencies.size());', 'ci.dependencyCount = 0u;'),
    ('11 a deleter without a device calls Vulkan (passes)', 'void RenderPass::RenderPassDeleter::operator()(VkRenderPass h) const noexcept { if (h && owner)', 'void RenderPass::RenderPassDeleter::operator()(VkRenderPass h) const noexcept { if (h)'),
    ('11 the failure names another call (passes)', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateRenderPass2", r);', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateFramebuffer", r);'),
    ('11 a framebuffer of one view', 'ci.attachmentCount = uint32_t(views.size()); ci.pAttachments = views.data();', 'ci.attachmentCount = 1u; ci.pAttachments = views.data();'),
    ('12 only the first clear value', 'begin.clearValueCount = static_cast<uint32_t>(clears.size()); begin.pClearValues = clears.data();', 'begin.clearValueCount = 1u; begin.pClearValues = clears.data();'),
    ('12 the render area halved', 'begin.renderArea = area;', 'begin.renderArea = VkRect2D{area.offset, VkExtent2D{area.extent.width / 2u, area.extent.height / 2u}};'),
    ("12 the first subpass's contents ignored", 'subpass.contents = contents;\n    vkCmdBeginRenderPass2', 'subpass.contents = VK_SUBPASS_CONTENTS_INLINE;\n    vkCmdBeginRenderPass2'),
    ('12 NextSubpass records nothing', '    vkCmdNextSubpass2(commandBuffer, &begin, &end);\n', '    (void)begin; (void)end;\n'),
    ('12 EndRenderPass records nothing', '    vkCmdEndRenderPass2(commandBuffer, &end);\n', '    (void)end;\n'),
    ('13 SetRenderPass keeps no pass', 'desc_.renderPass = pass; desc_.subpass = subpass; return *this;', '(void)pass; desc_.subpass = subpass; return *this;'),
    ('13 the pass not put in the create info', 'o.info.pNext = o.rendering.pNext; o.info.renderPass = d.renderPass; o.info.subpass = d.subpass;', 'o.info.pNext = o.rendering.pNext;'),
    ('13 the rendering structure chained too', 'o.info.pNext = o.rendering.pNext; o.info.renderPass = d.renderPass; o.info.subpass = d.subpass;', 'o.info.renderPass = d.renderPass; o.info.subpass = d.subpass;'),
    ('13 no rendering structure even without a pass (passes)', 'if (d.renderPass != VK_NULL_HANDLE) {', 'if (true) {'),
    ('14 the render pass not in the inheritance', 'info.renderPass = pass.renderPass; info.subpass = pass.subpass; info.framebuffer = pass.framebuffer;', 'info.subpass = pass.subpass; info.framebuffer = pass.framebuffer;'),
    ('14 no assertion for a null render pass', '        AssertionFailed("a render pass to inherit", "BeginSecondary for a render pass was given none");\n', ''),
    ('14 RENDER_PASS_CONTINUE not added', 'return cb.Begin(usage | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, &inheritance);', 'return cb.Begin(usage, &inheritance);'),
    ("14 begun with Lesson 61's inheritance", 'const VkCommandBufferInheritanceInfo inheritance = MakeInheritanceInfo(queries, pass);', 'const VkCommandBufferInheritanceInfo inheritance = MakeInheritanceInfo(queries, nullptr);'),
    ("15 only the first target's framebuffer (passes)", '        framebuffers.push_back(std::move(made).Value());\n    }\n    return framebuffers;', '        framebuffers.push_back(std::move(made).Value());\n        break;\n    }\n    return framebuffers;'),
    ('15 the others before the target (passes)', 'views.insert(views.end(), others.begin(), others.end());', 'views.insert(views.begin(), others.begin(), others.end());'),
    ("15 framebuffers half the target's size", 'auto made = FrameGraph::Framebuffer::Create(Device(), pass, views, target.Extent());', 'auto made = FrameGraph::Framebuffer::Create(Device(), pass, views, VkExtent2D{target.Extent().width / 2u, target.Extent().height / 2u});'),
]


def pairs(m):
    return m[1] if isinstance(m[1], list) else [(m[1], m[2])]


def mutate(m):
    text = REF
    for a, b in pairs(m):
        assert text.count(a) == 1, (m[0], a[:60], text.count(a))
        text = text.replace(a, b)
    return text


for m in M: mutate(m)
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut67-'))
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
# A temporary folder of the copy's own: the targets test runs its app in TMP\frg-test67-offscreen, which two runs at once
# (PART=1/3 and 2/3) would otherwise share.
(W / 'tmp').mkdir()
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1', 'TMP': str(W / 'tmp'), 'TEMP': str(W / 'tmp')}
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    # The output goes to a file, not a pipe: a test program that outlives its cmd keeps a pipe open, and reading it
    # then waits for ever (8 December: FrgTests.exe stayed, unkillable, after taskkill ended its cmd).
    log = W / 'run.txt'
    with open(log, 'w', encoding='utf-8') as f:
        p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '67'], cwd=W / 'frg', stdout=f,
                             stderr=subprocess.STDOUT, env=env)
        stopped = False
        try:
            p.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and what it started
            subprocess.run(['powershell', '-NoProfile', '-Command',   # and any program of the copy left outside that tree
                            f"Get-CimInstance Win32_Process | Where-Object {{ $_.ExecutablePath -like '{W}\\*' }} | "
                            "ForEach-Object { Stop-Process -Id $_.ProcessId -Force }"], capture_output=True)
            stopped = True
    out = log.read_text(encoding='utf-8', errors='replace')
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped:   # a run that never ends never passes: the learner's TestEngine.bat would wait for ever
        return 'CAUGHT', f'stopped with taskkill after {LIMIT} s, still running; {passing}', failed, lines
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [m for i, m in enumerate(M) if i % n == k - 1 and (not ONLY or m[0] in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for m in JOBS:
    name = m[0]
    v, p, f, lines = run(mutate(m))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
