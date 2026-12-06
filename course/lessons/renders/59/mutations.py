# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 59's mutations: each one change to the reference engine's Lesson 59 code; Test59Lifecycle.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test59Lifecycle) are compiled once, before the loop, at -O0 as before (the tests'
results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a mutation
recompiles only the piece it changed, then everything is linked and run, one mutation at a time. ONLY='name|name' runs
only those (with "unchanged"); DRYRUN=1 only counts the search strings (python3 /home/you/frgtools/mutcheck.py 59
does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile. KEEP=DIR writes each run's
own output to DIR/<name>.txt, to read what the tests (and the layer, through them) said. A run is stopped after 600 s.
(Until 20 November "17 timeline: Signal never calls Vulkan" hung the run: the test's release guard signalled 1000 with a
signal of 11 pending, which layer 1.4.357 stops (VUID-VkSemaphoreSignalInfo-value-03259). The guard now signals 10, and
only below 10.)
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first forty are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see on the course's
machine: the page says "checked only by reading it", and the run shows that the tests pass.
The Step 20 mutations of Device::Create change the reference's own written-out choice (Create is Lesson 10's: it may not
call a Lesson 59 function), and those marked "(passes)" change the path of a GPU with a compute family beside its graphics
one, which the course's GPU (one family) never takes; Step 19's tests run that path on made-up families instead.
The Step 13 mutations change Lessons 15 and 36's Create functions, which the reference keeps filling their structures in
place: each breaks the rule that the structures stay what they were."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    # ---- the earlier edition's forty, renamed with their step
    ('15 lifecycle: completion to Initial', 'case S::Initial:    return from != S::Pending;', 'case S::Initial:    return true;'),
    ('15 lifecycle: no completion edge', 'return from == S::Recording || from == S::Pending;             // end; execution completes',
     'return from == S::Recording;'),
    ('15 lifecycle: begin from Executable', 'case S::Recording:  return from == S::Initial;', 'case S::Recording:  return from == S::Initial || from == S::Executable;'),
    ('15 lifecycle: Initial invalidated', 'case S::Invalid:    return from == S::Recording || from == S::Executable || from == S::Pending;',
     'case S::Invalid:    return from != S::Invalid;'),
    ('15 lifecycle: one-time never invalid', 'case S::Invalid:    return from == S::Recording || from == S::Executable || from == S::Pending;',
     'case S::Invalid:    return from == S::Recording || from == S::Executable;'),
    ('15 lifecycle: resubmit while pending', 'case S::Pending:    return from == S::Executable;', 'case S::Pending:    return from == S::Executable || from == S::Pending;'),
    ('16 buffer: complete always executable', '? RecordingState::Invalid : RecordingState::Executable;', '? RecordingState::Executable : RecordingState::Executable;'),
    ('16 buffer: complete always invalid', '? RecordingState::Invalid : RecordingState::Executable;', '? RecordingState::Invalid : RecordingState::Invalid;'),
    ('16 buffer: usage not kept', '    usage_ = usage;\n    state_ = RecordingState::Recording;', '    state_ = RecordingState::Recording;'),
    ('16 buffer: reset while pending', 'if (!IsLegalTransition(state_, RecordingState::Initial))\n        return Error(ErrorCode::InvalidArgument, "Reset on a pending',
     'if (false)\n        return Error(ErrorCode::InvalidArgument, "Reset on a pending'),
    ('16 buffer: reset keeps the state', '    FRG_CHECK(vkResetCommandBuffer(handle_, flags));\n    state_ = RecordingState::Initial;', '    FRG_CHECK(vkResetCommandBuffer(handle_, flags));'),
    ('16 buffer: submitted without assert', 'FRG_ASSERT(IsLegalTransition(state_, RecordingState::Pending), "MarkSubmitted', '(void)("MarkSubmitted'),
    ('16 buffer: submitted from anything', 'if (IsLegalTransition(state_, RecordingState::Pending)) state_ = RecordingState::Pending;', 'state_ = RecordingState::Pending;'),
    ('16 buffer: end from anything', 'if (state_ != RecordingState::Recording)   // Recording to Executable', 'if (false)   // Recording to Executable'),
    ('11 families: compute, no preference', '        if ((q.flags & VK_QUEUE_COMPUTE_BIT) && !(q.flags & VK_QUEUE_GRAPHICS_BIT)) return q.index;\n', ''),
    ('11 families: graphics without present', 'if ((q.flags & VK_QUEUE_GRAPHICS_BIT) && q.supportsPresent) return q.index;', 'if (q.flags & VK_QUEUE_GRAPHICS_BIT) return q.index;'),
    ('11 families: transfer by its bit only', 'if (q.flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) return q.index;',
     'if (q.flags & VK_QUEUE_TRANSFER_BIT) return q.index;'),
    ('11 families: transfer, compute counts as dedicated', '&& !(q.flags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))) return q.index;',
     '&& !(q.flags & VK_QUEUE_GRAPHICS_BIT)) return q.index;'),
    ('14 pool: resettable cannot clear', 'if (on) flags |= bit; else flags &= ~VkCommandPoolCreateFlags(bit);', 'if (on) flags |= bit;'),
    ('12 pool: family lost', 'i.flags = d.flags; i.queueFamilyIndex = d.queueFamily; return i;', 'i.flags = d.flags; return i;'),
    ('12 begin info: inheritance lost', 'i.flags = usage; i.pInheritanceInfo = inheritance; return i;', 'i.flags = usage; return i;'),
    ('12 fence: signalled ignored', 'i.flags = d.signalled ? VkFenceCreateFlags(VK_FENCE_CREATE_SIGNALED_BIT) : VkFenceCreateFlags(0u); return i;', 'return i;'),
    ('12 semaphore: binary chains the type', '    } else i.pNext = rest;\n', '    } else { type.pNext = rest; i.pNext = &type; }\n'),
    ('12 semaphore: yours before the type', 'type.initialValue = d.initialValue; type.pNext = rest; i.pNext = &type;', 'type.initialValue = d.initialValue; i.pNext = &type;'),
    ('17 semaphore: initial value lost', 'type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = initialValue;', 'type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;'),
    ('17 timeline: signal not checked', '    if (value <= *now)   // Vulkan requires more', '    if (false)   // Vulkan requires more'),
    ('17 timeline: signal of the same value', '    if (value <= *now)   // Vulkan requires more', '    if (value < *now)   // Vulkan requires more'),
    ('17 timeline: timeout as a failure', 'if (r == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", r);   // not logged',
     'if (r == VK_TIMEOUT) { Error e(ErrorCode::Timeout, "timeout", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }'),
    ('17 timeline: WaitValue on binary waits', 'if (!timeline_) return Error(ErrorCode::InvalidArgument, "WaitValue on a binary semaphore', 'if (false) return Error(ErrorCode::InvalidArgument, "WaitValue on a binary semaphore'),
    ('18 submit: waits not counted', 'i.waitSemaphoreInfoCount = uint32_t(d.waits.size());', 'i.waitSemaphoreInfoCount = 0u;'),
    ('18 submit: signal value lost', '    VkSemaphoreSubmitInfo w{}; w.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; w.semaphore = s; w.stageMask = stages; w.value = value;\n    desc_.signals.push_back(w);',
     '    VkSemaphoreSubmitInfo w{}; w.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; w.semaphore = s; w.stageMask = stages;\n    desc_.signals.push_back(w);'),
    ('18 submit: a wait twice allowed', '        if (w.semaphore == s) { AssertionFailed', '        if (false) { AssertionFailed'),
    ('18 submit: fence ignored', 'auto sent = queue.Submit(MakeSubmitInfo(desc_), fence);', 'auto sent = queue.Submit(MakeSubmitInfo(desc_), VK_NULL_HANDLE);'),
    ('18 submit: failure not logged', '    if (!sent) LogError() << LogCategoryName{"Sync"} << sent.GetError() << End();\n', ''),
    ('11 families: present alone qualifies', 'if ((q.flags & VK_QUEUE_GRAPHICS_BIT) && q.supportsPresent) return q.index;', 'if (q.supportsPresent) return q.index;'),
    ('18 submit info: pNext lost', 'i.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; i.pNext = LinkExtensionStructs(d.extensionStructs); i.flags = d.flags;',
     'i.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; i.flags = d.flags;'),
    ('18 submit info: flags lost', 'i.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; i.pNext = LinkExtensionStructs(d.extensionStructs); i.flags = d.flags;',
     'i.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; i.pNext = LinkExtensionStructs(d.extensionStructs);'),
    ('12 pool info: pNext lost', 'i.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; i.pNext = LinkExtensionStructs(d.extensionStructs);',
     'i.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;'),
    ('18 submit: signal stages lost', 'w.stageMask = stages; w.value = value;\n    desc_.signals', 'w.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; w.value = value;\n    desc_.signals'),
    ('18 submit: flags lost', 'SubmitBuilder::AddFlags(VkSubmitFlags f) { desc_.flags |= f; return *this; }', 'SubmitBuilder::AddFlags(VkSubmitFlags f) { (void)f; return *this; }'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('11 families: no compute family gives family 0', '        if (q.flags & VK_QUEUE_COMPUTE_BIT) return q.index;\n    return std::nullopt;',
     '        if (q.flags & VK_QUEUE_COMPUTE_BIT) return q.index;\n    return 0u;'),
    ('12 allocate info: count lost', 'i.level = level; i.commandBufferCount = count; return i;', 'i.level = level; i.commandBufferCount = 1u; return i;'),
    ('12 pool info: sType wrong', 'VkCommandPoolCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;', 'VkCommandPoolCreateInfo i{};'),
    ('13 pool: Create loses the flags', 'ci.flags = desc.flags; ci.queueFamilyIndex = desc.queueFamily;', 'ci.queueFamilyIndex = desc.queueFamily;'),
    ('13 fence: Create loses signalled', 'ci.flags = desc.signalled ? VkFenceCreateFlags(VK_FENCE_CREATE_SIGNALED_BIT) : VkFenceCreateFlags(0u);', 'ci.flags = 0u;'),
    ('13 semaphore: Create chains no timeline', 'type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = desc.initialValue; ci.pNext = &type;',
     'type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = desc.initialValue;'),
    ('13 fence: a failed Create not logged (passes)', 'Error e(ErrorCode::VulkanCallFailed, "vkCreateFence", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }',
     'Error e(ErrorCode::VulkanCallFailed, "vkCreateFence", r); return e; }'),
    ('14 pool: AddFlags replaces the flags', 'CommandPoolBuilder::AddFlags(VkCommandPoolCreateFlags f) { desc_.flags |= f; return *this; }',
     'CommandPoolBuilder::AddFlags(VkCommandPoolCreateFlags f) { desc_.flags = f; return *this; }'),
    ('14 pool: SetQueueFamily ignored', 'CommandPoolBuilder::SetQueueFamily(uint32_t i) { desc_.queueFamily = i; return *this; }',
     'CommandPoolBuilder::SetQueueFamily(uint32_t i) { (void)i; return *this; }'),
    ('14 pool: AddExtensionStruct ignored', 'CommandPoolBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }',
     'CommandPoolBuilder::AddExtensionStruct(void* s) { (void)s; return *this; }'),
    ('14 pool: Build with a default description (passes)', 'Result<CommandPool> CommandPoolBuilder::Build(const Device& device) const { return CommandPool::Create(device, desc_); }',
     'Result<CommandPool> CommandPoolBuilder::Build(const Device& device) const { return CommandPool::Create(device, CommandPoolDesc{}); }'),
    ('16 buffer: does not start Initial', 'CommandBuffer::CommandBuffer(VkCommandBuffer handle) noexcept : handle_(handle) {}',
     'CommandBuffer::CommandBuffer(VkCommandBuffer handle) noexcept : handle_(handle) { state_ = RecordingState::Executable; }'),
    ('16 buffer: Begin not checked', 'if (!IsLegalTransition(state_, RecordingState::Recording))\n        return Error(ErrorCode::InvalidArgument, std::string("Begin on a ")',
     'if (false)\n        return Error(ErrorCode::InvalidArgument, std::string("Begin on a ")'),
    ('17 timeline: the deleter destroys nothing', 'void TimelineSemaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { if (h && owner) vkDestroySemaphore(owner, h, nullptr); }',
     'void TimelineSemaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { (void)h; }'),
    ('17 timeline: device not kept', 'TimelineSemaphore out; out.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(h, SemaphoreDeleter{device.Handle()}); out.device_ = device.Handle();',
     'TimelineSemaphore out; out.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(h, SemaphoreDeleter{device.Handle()});'),
    ('17 timeline: Handle null', 'VkSemaphore TimelineSemaphore::Handle() const noexcept { return semaphore_.Get(); }',
     'VkSemaphore TimelineSemaphore::Handle() const noexcept { return VK_NULL_HANDLE; }'),
    ('17 timeline: Value never reads', 'uint64_t v = 0; FRG_CHECK(vkGetSemaphoreCounterValue(device_, semaphore_.Get(), &v)); return v;', 'uint64_t v = 0; return v;'),
    ('17 timeline: a lost device as VulkanCallFailed (passes)',
     'Error e(r == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed, "vkWaitSemaphores", r);\n    LogError() << LogCategoryName{"Sync"} << e << End();\n    return e;\n}\nResult<void> TimelineSemaphore::Signal',
     'Error e(ErrorCode::VulkanCallFailed, "vkWaitSemaphores", r);\n    LogError() << LogCategoryName{"Sync"} << e << End();\n    return e;\n}\nResult<void> TimelineSemaphore::Signal'),
    ('17 timeline: Signal never calls Vulkan', 'FRG_CHECK(vkSignalSemaphore(device_, &si)); return {};', 'return {};'),
    ('17 semaphore: CreateTimeline makes a binary one', 'SemaphoreDesc d; d.timeline = true; d.initialValue = initialValue; return Create(device, d);',
     'SemaphoreDesc d; d.initialValue = initialValue; return Create(device, d);'),
    ('17 semaphore builder: SetTimeline loses the value', 'SemaphoreBuilder& SemaphoreBuilder::SetTimeline(uint64_t v) { desc_.timeline = true; desc_.initialValue = v; return *this; }',
     'SemaphoreBuilder& SemaphoreBuilder::SetTimeline(uint64_t v) { desc_.timeline = true; (void)v; return *this; }'),
    ('18 submit: command buffer not added', 'b.commandBuffer = c; desc_.commandBuffers.push_back(b); return *this;', 'b.commandBuffer = c; return *this;'),
    # ---- added 20 November 2026 with the second queue (Steps 19 and 20): one for each rule
    ('19 separate: the graphics family not skipped', 'if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT) && !(other.flags & VK_QUEUE_GRAPHICS_BIT)) return other.index;',
     'if ((other.flags & VK_QUEUE_COMPUTE_BIT) && !(other.flags & VK_QUEUE_GRAPHICS_BIT)) return other.index;'),
    ('19 separate: no preference for compute alone', 'if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT) && !(other.flags & VK_QUEUE_GRAPHICS_BIT)) return other.index;',
     'if (false) return other.index;'),
    ('19 separate: the fallback takes the graphics family', '        if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT)) return other.index;\n',
     '        if (other.flags & VK_QUEUE_COMPUTE_BIT) return other.index;\n'),
    ('19 separate: none found gives the graphics family', '        if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT)) return other.index;\n    return std::nullopt;',
     '        if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT)) return other.index;\n    return graphicsFamily;'),
    ('19 create-infos: the graphics family twice', 'if (computeFamily && *computeFamily != desc.queueFamilyIndex) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }',
     'if (computeFamily) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }'),
    ('19 create-infos: no second', 'if (computeFamily && *computeFamily != desc.queueFamilyIndex) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }',
     'if (false) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }'),
    ('19 create-infos: the second for the graphics family', 'if (computeFamily && *computeFamily != desc.queueFamilyIndex) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }',
     'if (computeFamily && *computeFamily != desc.queueFamilyIndex) { out.push_back(q); }'),
    ('19 create-infos: two queues a family', 'q.queueFamilyIndex = desc.queueFamilyIndex; q.queueCount = 1; q.pQueuePriorities = &desc.queuePriority;',
     'q.queueFamilyIndex = desc.queueFamilyIndex; q.queueCount = 2; q.pQueuePriorities = &desc.queuePriority;'),
    ('19 create-infos: a priority of its own', 'q.queueFamilyIndex = desc.queueFamilyIndex; q.queueCount = 1; q.pQueuePriorities = &desc.queuePriority;',
     'static const float one = 1.0f; q.queueFamilyIndex = desc.queueFamilyIndex; q.queueCount = 1; q.pQueuePriorities = &one;'),
    ('19 create-infos: no sType', 'VkDeviceQueueCreateInfo q{}; q.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;', 'VkDeviceQueueCreateInfo q{};'),
    ('20 create: not asked, a second queue all the same (passes)', '    if (desc.asyncCompute) {\n        uint32_t fc = 0;', '    if (true) {\n        uint32_t fc = 0;'),
    ('20 create: asked, never looked for (passes)', '    if (desc.asyncCompute) {\n        uint32_t fc = 0;', '    if (false) {\n        uint32_t fc = 0;'),
    ('20 create: no preference for compute alone (passes)', 'for (const bool dedicated : {true, false})            // first a family without GRAPHICS',
     'for (const bool dedicated : {false})            // first a family without GRAPHICS'),
    ('20 create: the second create-info not given (passes)', 'if (computeFamily) { both[1].queueFamilyIndex = *computeFamily; ci.queueCreateInfoCount = 2; ci.pQueueCreateInfos = both; }',
     'if (computeFamily) { both[1].queueFamilyIndex = *computeFamily; }'),
    ('20 create: the compute queue fetched from the graphics family (passes)', 'vkGetDeviceQueue(handle, *computeFamily, 0, &c); out.computeQueue_ = Queue(c, *computeFamily);',
     'vkGetDeviceQueue(handle, desc.queueFamilyIndex, 0, &c); out.computeQueue_ = Queue(c, *computeFamily);'),
    ('20 create: the log names a compute family always', '(computeFamily ? ", compute queue family " + std::to_string(*computeFamily) : std::string())',
     '(", compute queue family " + std::to_string(computeFamily.value_or(desc.queueFamilyIndex)))'),
    ('20 ComputeQueue: its own, null or not', 'const Queue& Device::ComputeQueue() const noexcept { return computeQueue_.Handle() != VK_NULL_HANDLE ? computeQueue_ : graphicsQueue_; }',
     'const Queue& Device::ComputeQueue() const noexcept { return computeQueue_; }'),
    ('20 HasAsyncComputeQueue: always yes', 'bool Device::HasAsyncComputeQueue() const noexcept { return computeQueue_.Handle() != VK_NULL_HANDLE; }',
     'bool Device::HasAsyncComputeQueue() const noexcept { return true; }'),
    ('20 ApplyTo: the wish dropped', '.SetComputeRequired(compute_).SetAsyncCompute(asyncCompute_);   // Lesson 59: the wish', '.SetComputeRequired(compute_);   // Lesson 59: the wish'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test59Lifecycle'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)


def run(src, name='unchanged'):
    try:
        objs = fastref.objects(src, FLAGS, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        limit = 600
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=limit)
    except subprocess.TimeoutExpired:
        return f'TIMED OUT after {limit} s', ['(timed out)']
    if KEEP: (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
