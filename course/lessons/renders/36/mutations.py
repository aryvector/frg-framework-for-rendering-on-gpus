# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 36's mutations: each one change to the reference engine's Lesson 36 code (refimpl.cpp), the mistake a rule of
the page talks about, and whether Test36Swapchain.cpp catches it. A name ending "(passes)" is a mistake the page says
no test here can see; the rest are expected CAUGHT. Under a mutation's line, indented, any output lines it names (the
validation layer's messages).
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3. The surface tests open a
small window of their own, and present to it.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and runs
TestEngine.bat 36 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported: no
mutation here is meant to hang (a fence nothing signals is left out of the list for that reason).
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
SHOWALL=1 prints every output line under each mutation. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
"""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
LAYER = r'VUID-|SYNC-HAZARD|hazard detected|Validation Error'   # layer 1.4.357 writes a hazard as "..._AFTER_... hazard detected"
# Of the lines LAYER finds, only these are the layer's own words: FRG's log line of a message, the specification sentence
# the layer quotes, and the test runner's "last:" quote of the latest message. A failing test's description and hint name
# VUIDs too, and a quoted URL is wrapped onto lines of its own: neither is shown (36-REVIEW G5).
LAYER_TEXT = r'ERROR\s+Validation|The Vulkan spec states|^\s*last: '


# (name, [(search, replacement), ...], regex of output lines to show under the result, or None)
M = [
    # ---- Step 10: the choices
    ('format: no _SRGB level',
     [("    for (const auto& f : av)\n        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) return f;\n", '')], None),
    ('format: one pass for every level (passes)',
     [("    for (const auto& f : av)\n        if (f.format == want && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;\n"
       "    for (const auto& f : av) if (f.format == want) return f;\n"
       "    for (const auto& f : av)\n        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) return f;\n",
       "    for (const auto& f : av) {\n        if (f.format == want) return f;\n"
       "        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) return f; }\n")], None),
    ('format: no empty-list check (passes)',
     [("    if (av.empty()) return VkSurfaceFormatKHR{VK_FORMAT_UNDEFINED, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};\n", '')], None),
    ('format: the colour space not compared',
     [('for (const auto& f : av) if (f.format == want && f.colorSpace == space) return f;',
       'for (const auto& f : av) if (f.format == want) return f;')], None),
    ('present mode: the one asked for, offered or not',
     [('    for (auto m : av) if (m == want) return m;\n    return VK_PRESENT_MODE_FIFO_KHR;\n}\nuint32_t ChooseImageCount',
       '    for (auto m : av) if (m == want) return m;\n    return want;\n}\nuint32_t ChooseImageCount')], None),
    ("present modes: the surface's order, not yours (passes)",
     [('for (auto want : prefs) for (auto m : av) if (m == want) return m;',
       'for (auto m : av) for (auto want : prefs) if (m == want) return m;')], None),
    ('present modes: none offered gives your first',
     [('    return VK_PRESENT_MODE_FIFO_KHR;\n}\nVkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha',
       '    return prefs.empty() ? VK_PRESENT_MODE_FIFO_KHR : prefs.front();\n}\nVkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha')], None),
    ('count: a maximum of 0 lowers the count to 0',
     [('    if (c.maxImageCount != 0u && n > c.maxImageCount) n = c.maxImageCount;',
       '    if (n > c.maxImageCount) n = c.maxImageCount;')], None),
    ("extent: the surface's own size ignored",
     [('    if (c.currentExtent.width != 0xFFFFFFFFu) return c.currentExtent;\n', '')], None),
    ('alpha: the one asked for not tried first',
     [('    if (supported & want) return want;\n', '')], None),
    # ---- Step 11: the builder
    ('builder: SetDepth stores nothing',
     [('SwapchainBuilder& SwapchainBuilder::SetDepth(bool e) { desc_.enableDepth = e; return *this; }',
       'SwapchainBuilder& SwapchainBuilder::SetDepth(bool e) { (void)e; return *this; }')], None),
    ('builder: SetFramesInFlight stores nothing (passes)',
     [('desc_.framesInFlight = n; return *this; }', '(void)n; return *this; }')], None),
    ('builder: AddPresentMode joins the default',
     [('    if (!presentModesSet_) { desc_.presentModes.clear(); presentModesSet_ = true; }\n', '')], None),
    ('builder: AddUsage replaces',
     [('{ desc_.imageUsage |= u; return *this; }', '{ desc_.imageUsage = u; return *this; }')], None),
    ('builder: AddExtensionStruct drops the structure',
     [('SwapchainBuilder& SwapchainBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }',
       'SwapchainBuilder& SwapchainBuilder::AddExtensionStruct(void* s) { (void)s; return *this; }')], None),
    ('builder: SetImageCount(0) stores the 0',
     [('{ if (n == 0u) { AssertionFailed("count > 0", "a swapchain of 0 images"); return *this; } desc_.preferredImageCount = n; return *this; }',
       '{ if (n == 0u) AssertionFailed("count > 0", "a swapchain of 0 images"); desc_.preferredImageCount = n; return *this; }')], None),
    ('builder: a family named twice accepted',
     [('SwapchainBuilder& SwapchainBuilder::AddQueueFamily(uint32_t i) {\n'
       '    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {\n'
       '        AssertionFailed("unique queue family", "queue family " + std::to_string(i) + " named twice"); return *this; }\n',
       'SwapchainBuilder& SwapchainBuilder::AddQueueFamily(uint32_t i) {\n')], None),
    # ---- Step 12: the plan
    ('plan: no formats accepted',
     [('    if (c.formats.empty()) return Fail<SwapchainPlan>(ErrorCode::NotSupported, "the surface offers no formats");\n', '')], None),
    ('plan: a format fallback never flagged',
     [('    p.formatFellBack = p.format.format != d.preferredFormat || p.format.colorSpace != d.preferredColorSpace;\n', '')], None),
    ('plan: a present-mode fallback never flagged',
     [('    p.presentModeFellBack = !d.presentModes.empty() && p.presentMode != d.presentModes.front();\n', '')], None),
    ('plan: the extent asked for, not chosen',
     [('    p.extent = ChooseExtent(c, d.preferredExtent);', '    p.extent = d.preferredExtent;')], None),
    ('plan: a minimised window as NotSupported',
     [('return Fail<SwapchainPlan>(ErrorCode::WindowMinimized, ', 'return Fail<SwapchainPlan>(ErrorCode::NotSupported, ')], None),
    ('plan: the usage asked for named, not the usage missing',
     [('"the surface cannot be used as " + UsageNames(missing)', '"the surface cannot be used as " + UsageNames(d.imageUsage)')], None),
    ("plan: the surface's current transform ignored",
     [('    p.transform = d.preTransform == VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR ? c.currentTransform : d.preTransform;',
       '    p.transform = d.preTransform == VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR ? VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR : d.preTransform;')], None),
    ('plan: no composite alpha accepted',
     [('    if (c.supportedCompositeAlpha == 0u) return Fail<SwapchainPlan>(ErrorCode::NotSupported, "the surface supports no composite alpha mode");\n', '')], None),
    ('plan: too many array layers accepted',
     [('    if (d.arrayLayers > c.maxImageArrayLayers)\n        return Fail<SwapchainPlan>(ErrorCode::NotSupported, std::to_string(d.arrayLayers) + " array layers asked for; the surface allows " + std::to_string(c.maxImageArrayLayers));\n', '')], None),
    ('describe: no number for a nameless format',
     [('(fmt.empty() ? "VkFormat(" + std::to_string(int(p.format.format)) + ")" : std::string(fmt))', 'std::string(fmt)')], None),
    ('describe: no number for a nameless mode',
     [('(mode.empty() ? "VkPresentModeKHR(" + std::to_string(int(p.presentMode)) + ")" : std::string(mode))', 'std::string(mode)')], None),
    ('describe: "1 images"', [('(p.imageCount == 1u ? " image" : " images")', '" images"')], None),
    # ---- Step 13: the create-info
    ("create-info: the transform not the plan's",
     [('i.preTransform = p.transform;', 'i.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;')], None),
    ('create-info: clipped always VK_TRUE', [('i.clipped = d.clipped ? VK_TRUE : VK_FALSE;', 'i.clipped = VK_TRUE;')], None),
    ('create-info: no old swapchain passed', [('i.oldSwapchain = old;', 'i.oldSwapchain = VK_NULL_HANDLE;')], None),
    ('create-info: one family CONCURRENT',
     [('if (d.queueFamilies.size() >= 2u) { i.imageSharingMode', 'if (d.queueFamilies.size() >= 1u) { i.imageSharingMode')], None),
    # ---- Step 14: the surface, the semaphores and SetSurface
    ("surface: the deleter destroys nothing",
     [('void Surface::SurfaceDeleter::operator()(VkSurfaceKHR h) const noexcept { if (h && owner) vkDestroySurfaceKHR(owner, h, nullptr); }',
       'void Surface::SurfaceDeleter::operator()(VkSurfaceKHR h) const noexcept { (void)h; }')], LAYER),
    ('adopt: a null surface accepted',
     [('    if (!surface) return Error(ErrorCode::InvalidArgument, "Surface::Adopt was given a null surface");\n', '')], None),
    ('semaphore: the deleter destroys nothing',
     [('void Semaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { if (h && owner) vkDestroySemaphore(owner, h, nullptr); }',
       'void Semaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { (void)h; }')], LAYER),
    ("semaphore: the description's structures left out (passes)",
     [('VkSemaphoreCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; ci.pNext = yours;',
       'VkSemaphoreCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; ci.pNext = nullptr;')], None),
    ('semaphore: a failed vkCreateSemaphore not logged (passes)',
     [('Error e(ErrorCode::VulkanCallFailed, "vkCreateSemaphore", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }',
       'return Error(ErrorCode::VulkanCallFailed, "vkCreateSemaphore", r); }')], None),
    ('semaphore: IsTimeline() says true',
     [('bool Semaphore::IsTimeline() const noexcept { return timeline_; }', 'bool Semaphore::IsTimeline() const noexcept { return true; }')], None),
    ('semaphore builder: SetDebugName stores nothing',
     [('SemaphoreBuilder& SemaphoreBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }',
       'SemaphoreBuilder& SemaphoreBuilder::SetDebugName(std::string n) { (void)n; return *this; }')], None),
    ('device builder: SetSurface stores nothing',
     [('DeviceBuilder& DeviceBuilder::SetSurface(VkSurfaceKHR s) { surface_ = s; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetSurface(VkSurfaceKHR s) { (void)s; return *this; }')], LAYER),
    # ---- Step 15: the swapchain, made
    ('build: the capabilities read once, and kept (passes)',
     [('    const SurfaceCapabilities caps = ReadCapabilities(device_->PhysicalHandle(), surface_);',
       '    static const SurfaceCapabilities caps = ReadCapabilities(device_->PhysicalHandle(), surface_);')], None),
    ('build: the new extent ignored (passes)', [('    if (extent.width && extent.height) d.preferredExtent = extent;\n', '')], None),
    ('build: WindowMinimized logged as a failure (passes)',
     [('        if (plan.GetError().Code() == ErrorCode::WindowMinimized) return plan.GetError();     // not a failure: wait for a size\n', '')], None),
    ('build: no present-mode warning (passes)',
     [('    if (plan->presentModeFellBack)\n        LogWarning() << LogCategoryName{"Swapchain"} << "Present mode " << d.presentModes.front() << " is not offered: using " << plan->presentMode << End();\n', '')], None),
    ('build: the old swapchain not passed on (passes)',
     [('MakeSwapchainCreateInfo(d, *plan, surface_, old);', 'MakeSwapchainCreateInfo(d, *plan, surface_, VK_NULL_HANDLE);')], LAYER),
    ('build: images wrapped in another format', [('id.format = colorFormat_;', 'id.format = VK_FORMAT_R8G8B8A8_SRGB;')], LAYER),
    ('build: render-finished from the plan count (passes)',
     [('        auto sem = Semaphore::Create(*device_); if (!sem) return std::move(sem).GetError().Context("making a render-finished semaphore");\n        renderFinished_.push_back(std::move(*sem));\n    }\n',
       '    }\n    for (uint32_t k = 0; k < plan->imageCount; ++k) { auto sem = Semaphore::Create(*device_); if (!sem) return std::move(sem).GetError().Context("making a render-finished semaphore");\n'
       '        renderFinished_.push_back(std::move(*sem)); }\n')], None),
    ('build: no depth image',
     [('    if (d.enableDepth) {\n        auto f = device_->FindSupportedFormat(', '    if (false) {\n        auto f = device_->FindSupportedFormat(')], None),
    ('build: the slots made again at every Build (passes)',
     [('    while (frames_.size() < std::max(1u, d.framesInFlight)) {',
       '    frames_.clear(); frameIndex_ = 0u; while (frames_.size() < std::max(1u, d.framesInFlight)) {')], LAYER),
    ('build: logged count from the plan (passes)',
     [('SwapchainPlan made = *plan; made.imageCount = uint32_t(images_.size());', 'SwapchainPlan made = *plan;')], None),
    ('swapchain: the deleter destroys nothing',
     [('void Swapchain::SwapchainDeleter::operator()(VkSwapchainKHR h) const noexcept { if (h && owner) vkDestroySwapchainKHR(owner, h, nullptr); }',
       'void Swapchain::SwapchainDeleter::operator()(VkSwapchainKHR h) const noexcept { (void)h; }')], LAYER),
    ('destructor: no WaitIdle (passes)',
     [('Swapchain::~Swapchain() { if (device_ && swapchain_.Get()) (void)device_->WaitIdle(); }', 'Swapchain::~Swapchain() {}')], None),
    # ---- Step 16: BeginFrame
    ("begin: no wait on the slot's fence",
     [('    if (auto w = f.inFlight.Wait(); !w) return w.GetError();\n    uint32_t index = 0;', '    uint32_t index = 0;')], LAYER),
    ('begin: fence reset before the acquire (passes)',
     [('    if (auto w = f.inFlight.Wait(); !w) return w.GetError();\n    uint32_t index = 0;',
       '    if (auto w = f.inFlight.Wait(); !w) return w.GetError();\n    (void)f.inFlight.Reset(); uint32_t index = 0;')], None),
    ('begin: OUT_OF_DATE as a failure (passes)',
     [('    if (r == VK_ERROR_OUT_OF_DATE_KHR) return Error(ErrorCode::NotSupported, "the swapchain is out of date: Recreate, and skip this frame", r);\n', '')], None),
    ('begin: SUBOPTIMAL as a failure (passes)',
     [('    if (r < 0) { Error e(ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", r);',
       '    if (r < 0 || r == VK_SUBOPTIMAL_KHR) { Error e(ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", r);')], None),
    ("begin: colour barrier's source half NONE",
     [('    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;\n', '')], LAYER),
    ("begin: colour barrier's destination half NONE",
     [('    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;\n',
       '    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; b[0].dstStageMask = VK_PIPELINE_STAGE_2_NONE; b[0].dstAccessMask = VK_ACCESS_2_NONE;\n')], LAYER),
    ('begin: depth barrier without its access',
     [('        b[1].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;\n', '')], LAYER),
    ('begin: the depth aspect always DEPTH (passes)',
     [('        const VkImageAspectFlags aspect = AspectFromFormat(depthFormat_);',
       '        const VkImageAspectFlags aspect = VK_IMAGE_ASPECT_DEPTH_BIT;')], None),
    ("begin: no depth image in the frame's context",
     [('    ctx.depthImage = depthImage_ ? depthImage_->Handle() : VK_NULL_HANDLE;\n', '')], None),
    # ---- Step 17: EndFrame
    ('end: no move to PRESENT_SRC_KHR',
     [('    TransitionImage(frame.commandBuffer, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n                    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);\n', '')], LAYER),
    ('end: the submit waits at BOTTOM_OF_PIPE',
     [('    wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;', '    wait.stageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;')], LAYER),
    ('end: render-finished per slot (passes)',
     [('const VkSemaphore renderFinished = renderFinished_[frame.imageIndex].Handle();',
       'const VkSemaphore renderFinished = renderFinished_[frame.frameIndex].Handle();')], None),
    ("end: a failed submit not returned (passes)",
     [('    if (auto s = device_->GraphicsQueue().Submit(submit, f.inFlight.Handle()); !s) return s.GetError();',
       '    (void)device_->GraphicsQueue().Submit(submit, f.inFlight.Handle());')], None),
    ('end: the present waits on nothing',
     [('pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &renderFinished;', 'pi.waitSemaphoreCount = 0; pi.pWaitSemaphores = nullptr;')], LAYER),
    ('end: the slot never moves', [('    frameIndex_ = (frameIndex_ + 1u) % uint32_t(frames_.size());\n', '')], None),
    ('end: slot kept after a failed present (passes)',
     [('    frameIndex_ = (frameIndex_ + 1u) % uint32_t(frames_.size());\n',
       '    if (r >= 0) frameIndex_ = (frameIndex_ + 1u) % uint32_t(frames_.size());\n')], None),
    ('end: SUBOPTIMAL as success (passes)',
     [('if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) return Error(ErrorCode::NotSupported, "the swapchain no longer matches the surface: Recreate", r);',
       'if (r == VK_ERROR_OUT_OF_DATE_KHR) return Error(ErrorCode::NotSupported, "the swapchain no longer matches the surface: Recreate", r);')], None),
    # ---- Step 18: Recreate
    ('recreate: no WaitIdle',
     [('Result<void> Swapchain::Recreate(VkExtent2D newExtent) {\n    if (auto w = device_->WaitIdle(); !w) return w.GetError();\n',
       'Result<void> Swapchain::Recreate(VkExtent2D newExtent) {\n')], LAYER),
]
for name, pairs, _ in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut36-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '36'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [m for i, m in enumerate(M) if i % n == k - 1 and (not ONLY or m[0] in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for name, pairs, show in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    if os.environ.get('SHOWALL'): show = '.'
    if v == 'NO COUNT': show = '.'
    if show:
        seen = set()
        for l in lines:
            if show == LAYER and not re.search(LAYER_TEXT, l): continue
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED') and l.strip() not in seen:
                seen.add(l.strip()); print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
