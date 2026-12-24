lesson: 36
title: The swapchain
emoji: 🔁
kind: Engine
time: about three hours, in two sittings: the warm-up and Steps 1 to 13 (the frame loop measured, then the choices and the plan, which need no GPU), then Steps 14 to 20 (the swapchain and its frames on the GPU). Step 13 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 35, about ten minutes. A colleague's ball gets brighter all over as it gets shinier: before you
open a hint, say which part of the BRDF the factor (s + 8) / (8π) was worked out for.

@fixit 35a

# Before you start

@outcome
How a program shows what it draws in a window: a {{swapchain|swapchain|swapchain,swapchains|A set of images that the program and the presentation engine pass back and forth: the program borrows one, draws into it, and hands it back to be shown.}} of
images, borrowed from the {{presentation engine|presentation-engine|presentation engine|What takes a finished image from the program and puts it on the screen: the window system, the compositor and the display, as Vulkan sees them.}},
drawn into and handed back, frame after frame. The choices made before it exists, against what the window offers;
the two signals and the fence of each frame; the three barriers a frame needs, each measured wrong. Your FRG gains 51
functions in `Swapchain.cpp`, `Sync.cpp` and `Device.cpp`.

**Time:** about three hours, in two sittings. First the warm-up and Steps 1 to 13: the frame loop measured, then the
choices and the plan, which need no GPU. Then Steps 14 to 20: the swapchain and its frames on the GPU. Step 13 is a
good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A frame, borrowed and handed back {background}

**What it is for.** Every lesson so far drew into an image the program made itself, and read it back. A window shows
images too, but not the program's own: they belong to a *swapchain*, and the program has one only between two calls.

**Where it sits.** Three calls make a frame:

@figure loop

`vkAcquireNextImageKHR` borrows an image: it returns the image's index, a number from 0. `vkQueueSubmit2` runs the
frame's commands, which draw into that image. `vkQueuePresentKHR` hands the image back, to be shown. The swapchain
owns several images, so the program can draw into one while another is on the screen.

**One loop, by numbers.** Eight frames of the swapchain you will write, on the course's GPU, in {os|a 320 x 240 window|a surface with no window (Step 2)}.
For each frame, the *frame slot* (Step 4) and the image the acquire returned:

@terminal renders/make.out 18-21

The swapchain had {os|3 images, and every acquire returned image 0|4 images, and the acquires returned them in no fixed order}. Which image an acquire returns is the presentation
engine's choice, not the program's.

Every `renders/make.out` block on this page comes from the maintainer's measuring program. It is not shipped: it
writes the frame loop of Steps 16 and 17 by hand. Built against the reference engine, it ran on Mesa's lavapipe on
{os|Windows 11 (`llvmpipe (LLVM 21.1.7, 256 bits)`, a GPU in software). It used validation layer 1.4.357|Linux (`llvmpipe (LLVM 23.1.7, 256 bits)`, a GPU in software). It used validation layer 1.4.370} and FRG's own
messenger, which lets a reported call go on:

@terminal renders/make.out 31-31

## Step 2 · What the window offers {background}

**What it is for.** A swapchain must fit its window: its size, the formats the screen can show, how many images the
window system needs. Vulkan reports all of that before the swapchain exists.

**Where it sits.** A window becomes a
{{surface|surface|surface,surfaces|The window as Vulkan sees it: what a swapchain presents to. It belongs to the instance, and the platform makes it.}}
through a platform call: `vkCreateWin32SurfaceKHR`, given the window's handle{os||, on Windows; `vkCreateWaylandSurfaceKHR` or `vkCreateXcbSurfaceKHR` on Linux}. The surface belongs to the instance;
`vkGetPhysicalDeviceSurfaceCapabilitiesKHR` and two more calls ask a GPU what it can do with it.

@linux A surface with no window
On Windows the tests of this lesson open a small window. On Linux they make a surface that belongs to no window, with
`VK_EXT_headless_surface`: it runs the same code on Wayland, on X11 and on a machine with no screen. What you write is the
same, and your apps do open a real window. But such a surface has no size, and that changes some answers on this page.
Boxes like this one give them.
@end

{os|**One window, by numbers.** The tests open a window of 320 x 240 pixels, border and title bar included. Its surface, on the course's GPU:|**One surface, by numbers.** The headless surface the tests make, on the course's GPU:}

@terminal renders/make.out 1-9 linux 1-11

@linux How it reads
- `currentExtent` is 4294967295 twice, the special value 0xFFFFFFFF: the surface has no size, and takes the
  swapchain's. The swapchain must choose one between the two limits. A Wayland window answers the same way.
- `minImageCount` is 4, not 1. `supportedCompositeAlpha` 0x3 lacks POST_MULTIPLIED.
- There are four formats, and two present modes: MAILBOX, then FIFO.
@end

The same table for {os|this|Windows' 320 x 240} window, field by field:

| Reported | Here | What it means |
|---|---|---|
| `minImageCount`, `maxImageCount` | 1 and 0 | at least 1 image; a maximum of 0 means no maximum at all |
| `currentExtent` | 304 x 201 | the inside of the window: the swapchain must have this size |
| `supportedUsageFlags` | 0x8009f | TRANSFER_SRC, TRANSFER_DST, SAMPLED, STORAGE, COLOR_ATTACHMENT, INPUT_ATTACHMENT, and 0x80000, ATTACHMENT_FEEDBACK_LOOP_BIT_EXT |
| `supportedCompositeAlpha` | 0x7 | OPAQUE, PRE_MULTIPLIED and POST_MULTIPLIED: how the window's alpha mixes with what is behind it |
| `currentTransform` | 0x1 | IDENTITY: the screen is not rotated |
| formats | two, `_SRGB` first | each in SRGB_NONLINEAR, the ordinary colour space of a screen |
| present modes | FIFO alone | Step 3 |

The specification (Vulkan 1.4.357, the window system chapter) on `currentExtent`: "the current width and height of
the surface, or the special value (0xFFFFFFFF, 0xFFFFFFFF) indicating that the surface size will be determined by the
extent of a swapchain targeting the surface". A window has a size, so it reports it. And for Windows: "With Win32,
minImageExtent, maxImageExtent, and currentExtent must always equal the window size." This driver reports 1 x 1 and
16384 x 16384 for the two limits, not 304 x 201: a driver can differ from the text. FRG reads `currentExtent`, and
that one is the window's.

## Step 3 · The choices, against the offer {background}

**What it is for.** What a program asks for and what a window offers often differ. A swapchain that refused to exist
would show nothing, so four choices are made, each the nearest the window allows.

**Where it sits.** Before the swapchain is made:

| Choice | The rule | Why |
|---|---|---|
| format and colour space | yours if offered; else yours in another colour space; else an `_SRGB` one; else the first listed | every surface offers at least one, and drawing in the wrong colour space beats not drawing |
| present mode | the first of yours that is offered; else FIFO | FIFO is the one mode the specification requires every surface to offer |
| image count | yours, raised to the minimum, lowered to the maximum unless the maximum is 0 | 0 means "no limit" |
| extent | the surface's `currentExtent`, unless it is 0xFFFFFFFF; then yours, within the limits | a surface that has decided must be obeyed |

A *present mode* is how finished images reach the screen. FIFO [[queues]] them and shows one per refresh of the
screen: nothing tears, and the program waits when the [[queue]] is full. MAILBOX shows one per refresh too, but a newer
image replaces the one waiting. IMMEDIATE shows an image at once, even halfway through a refresh, and the picture can
tear.

**Two swapchains, by numbers.** The swapchain asked for the default and for 160 x 120, then for what this window
lacks:

@terminal renders/make.out 10-17 linux 12-19

{os|The first got the format asked for, FIFO, 3 images, and the window's 304 x 201, not 160 x 120. The second asked for `R16G16B16A16_SFLOAT`, not offered, and got `B8G8R8A8_SRGB`, the `_SRGB` one; it asked for IMMEDIATE, then MAILBOX, and got FIFO.|The first got the format asked for, FIFO, the 160 x 120 asked for, since the surface has no size of its own, and 4 images, the least it allows. The second asked for `R16G16B16A16_SFLOAT`, not offered, and got `R8G8B8A8_SRGB`, the first `_SRGB` one; it asked for IMMEDIATE, then MAILBOX, and got MAILBOX.} Each fallback is a warning in the log, not an error: the swapchain works, and the log says what it is.

## Step 4 · Two semaphores and a fence: who owns which {background}

**What it is for.** The CPU records frame 2 while the GPU still runs frame 1; that overlap is why a program has more
than one frame in flight. So a frame's command buffer, its signals and its fence cannot be one set used every frame.

**Where it sits.** A
{{semaphore|semaphore|semaphore,semaphores|A signal from one piece of GPU work to another: one submission or present signals it, another waits on it. The CPU cannot wait on a binary semaphore; it waits on a fence.}}
is such a signal. The acquire signals one when the presentation engine has finished reading the image (*image
available*), and the frame's submit waits on it. The submit signals a second (*render finished*), and the present waits
on that. A fence, which the submit signals too, is what the CPU waits on. (These are binary semaphores; Lesson 59 has
another kind.)

@figure owners

A {{frame slot|frame-slot|frame slot,frame slots|One of the sets of CPU-side things a frame in flight needs (a command buffer, a semaphore, a fence), used in turn, so that the CPU can record the next frame while the GPU still runs the last.}}
(two here) holds what the CPU records and waits on: a command pool and buffer, the image-available semaphore, and a
fence. Frame k uses slot k mod 2. Before using a slot again the CPU waits on its fence: once the slot's last submit has
run, its command buffer and its image-available semaphore are free.

The render-finished semaphore belongs to the image, not the slot. Core Vulkan gives no way to know when a present has
finished waiting on its semaphore: a present signals no fence. What [the Vulkan
guide](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html) gives is this: "Acquiring the image index
from vkAcquireNextImageKHR and then waiting on its semaphore or fence guarantees that the previous presentation
operation that used the just-acquired image index has completed". So a semaphore kept per image is signalled again only
after its image came back. A semaphore kept per slot is signalled again whenever the slot comes round, perhaps while a
present still waits on it.

**Twelve frames, by numbers.** The same loop written by hand, two slots, {os|3|4} images, once with the render-finished
semaphore per slot and once per image:

@terminal renders/make.out 25-30

{os|Every acquire returned image 0 in both runs, and layer 1.4.357 reported nothing for either: the two ways cannot be told apart here. The rule comes from the guide, not from this run. On a screen where the presentation engine hands images back in its own order, it keeps a present from losing its semaphore.|The acquires came back out of order, and the two ways differ. With a semaphore per slot, layer 1.4.370 reported `VUID-vkQueueSubmit2-semaphore-03868` twice: a submit signals a semaphore that is still signalled, because an earlier present waits on it. With one per image, nothing. On Windows every acquire returned image 0, and no run showed the mistake.} Lesson 37 works out frame by frame when a
per-slot semaphore is reused too early.

One more order, inside a frame's start: wait on the slot's fence, acquire, and only then reset the fence. An acquire
can fail (Step 8); with the fence already reset, no submit follows to signal it, and the next wait on that slot never
ends. No acquire failed here, so this order is the reasoning's, not a run's.

## Step 5 · The first barrier: after the presentation engine {background}

**What it is for.** An acquired image may still be on its way to the screen: the acquire returns as soon as it knows
which image, not when the image is free. The frame's first write to it must wait.

**Where it sits.** The frame [[moves]] the image to `COLOR_ATTACHMENT_OPTIMAL` from `UNDEFINED` (its old contents do
not matter: it is about to be cleared). A layout change writes the image, so it must come after the presentation
engine's read:

@figure chain

The submit waits on the image-available semaphore at COLOR_ATTACHMENT_OUTPUT: that stage, and every stage after it,
wait. A barrier whose source half is COLOR_ATTACHMENT_OUTPUT starts after that stage, so after the wait.
Lesson 26's table (Step 3) names no source stage for `UNDEFINED`, and a barrier that waits for nothing
can run before the semaphore's wait.

**One frame, by numbers.** The swapchain built with that barrier's source half NONE, synchronization validation on
(the layer's words, up to its hint):

@terminal renders/make.out 32-40

(The `0x...` numbers are handles, and yours will differ.) The barrier {os|"writes to VkImage"|"performs image layout transition on the VkImage"}: a layout change is a
write. The image "was previously accessed by vkAcquireNextImageKHR": the presentation engine's read. The submit waits
at COLOR_ATTACHMENT_OUTPUT, "but layout transition does not synchronize with these stages". With
COLOR_ATTACHMENT_OUTPUT in the barrier's source half, it does: the swapchain's own barriers ran the eight frames of
Step 1 with nothing reported.

The run stops at that first frame. The submit was made, but the layer reported an error during it, so `FRG_CHECK`
(Lesson 10) turned it into `Error{ValidationFailed}`, and `EndFrame` returned before presenting. An image never
presented is never handed back. The same program, going on after each failure:

@terminal renders/make.out 55-63 linux 59-72

Each failed frame returned before its slot moved on, so every frame used slot 0. It returned before its present too,
so its image stayed with the program, and the next acquire handed out another: {os|0, 1, 2. At frame 3 the program held all three|0, 1, 2, 3. At frame 4 the program held all four}. In the specification (1.4.357, the window system chapter), S counts the swapchain's images and M is the
surface's `minImageCount`. `vkAcquireNextImageKHR` "should not be called if the number of images that the
application has currently acquired is greater than S-M", and "Acquiring too many images at once may block
indefinitely". Here S-M is {os|3 - 1 = 2. The layer reported that acquire, `VUID-vkAcquireNextImageKHR-surface-07783`: "Application has already previously acquired 3 images from swapchain" (the last line of `renders/make.messages.txt`, the layer's whole messages). This driver did not block: the program crashed inside that fourth `BeginFrame`.|4 - 4 = 0, so the layer reported every acquire after the first, `VUID-vkAcquireNextImageKHR-surface-07783`. The fifth, with no image left, never returned: the program stood still for 60 seconds, until the measuring script stopped it. (On Windows, with 3 images, the driver did not block: the fourth `BeginFrame` crashed.)}

## Step 6 · The depth image, shared by every frame {background}

**What it is for.** The swapchain has one depth image, its own size, and every frame uses it. Two frames are in flight
at once, so frame 1 is recorded and submitted while frame 0 may still be writing depth.

**Where it sits.**

@figure depth

The depth barrier also starts from `UNDEFINED`, because each frame clears depth. As Lesson 26, Step 4 said,
`UNDEFINED` as the source "names nothing to wait for", which is right only when nothing earlier still uses the image.
Here frame 0 does. So the barrier names frame 0's writes in its source half, by hand: EARLY_ and LATE_FRAGMENT_TESTS,
where depth is written (the store at the end of rendering is at the late one), and `DEPTH_STENCIL_ATTACHMENT_WRITE`.

**Two frames, by numbers.** The depth barrier with its source half NONE:

@terminal renders/make.out 41-50

Frame 0 passed. Frame 1's layout change was found writing after frame 0's depth store, "at the end of the render pass
instance ... by the attachment storeOp", with nothing ordering the two. The colour image needs no such thing: each
frame's colour barrier already waits for the presentation engine, which had the image last.

## Step 7 · The last barrier: before the present {background}

**What it is for.** The present reads the image in `PRESENT_SRC_KHR`, so the frame's last command [[moves]] it there.
That change must be done before the present reads.

**Where it sits.** The present waits only on the render-finished semaphore, which the submit signals at ALL_COMMANDS:
the signal waits for every command of the frame, at every stage.

@figure present

The specification has a note on this very barrier (1.4.357, the window system chapter): "When transitioning the image
to the appropriate layout, there is no need to delay subsequent processing, or perform any visibility operations (as
vkQueuePresentKHR performs automatic visibility operations). To achieve this, the dstAccessMask member of the
VkImageMemoryBarrier should be 0, and the dstStageMask parameter should be VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT." In
synchronization2's terms that destination is NONE: the barrier orders nothing after the change.

That is enough because of the signal. For `vkQueueSubmit2`, the specification says the signal waits for "every command
in the same batch that the signal operation is defined in, and all commands that occur earlier in submission order".
The signal's stage limits that. And `VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT` "specifies all operations performed by all
commands supported on the queue it is used with". A layout change is an operation of a command, the barrier, so a
signal at ALL_COMMANDS waits for it without the barrier's help. A program that signals at COLOR_ATTACHMENT_OUTPUT needs
the change ordered before that stage, by the barrier. Lesson 26's table names COLOR_ATTACHMENT_OUTPUT as the destination
for `PRESENT_SRC_KHR`, which is right with either signal stage; FRG signals at ALL_COMMANDS, where NONE would do too.
Khronos's [synchronization examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples) say the
same for a render pass. With the semaphore signalled at ALL_COMMANDS, the dependency that would order the change "could
be omitted". Then the render pass's implicit dependency, whose destination stage is NONE, applies.

**Eight frames, by numbers.** The swapchain built with that row's destination stage NONE, synchronization validation
on:

@terminal renders/make.out 51-54

Nothing reported, and `EndFrame` succeeded every time: what the specification allows with the signal at ALL_COMMANDS,
though a layer's silence is not the proof; the text above is. One more
thing `EndFrame` shows: it reads the present's `VkResult` itself, without `FRG_CHECK` (Step 17 says why), so a message
from the layer at the present would be the only sign of a mistake there.

## Step 8 · When the window changes {background}

**What it is for.** A window resized, or [[moved]] to another screen, no longer fits its swapchain, and a swapchain
cannot be resized: it is replaced.

**Where it sits.** Vulkan can say so through two results:

@figure recreate

`VK_ERROR_OUT_OF_DATE_KHR` from the acquire means there is no image this frame: recreate, and skip it.
`VK_SUBOPTIMAL_KHR` means the image is usable but no longer the best fit: draw the frame, and recreate afterwards. The
present can say either. The caller recreates, because only the caller knows when it wants the new size. A minimised
window has a size of 0 x 0, and no swapchain can be that size: the specification says one "cannot be created until the
size changes". So `PlanSwapchain` returns `Error{WindowMinimized}`, which the caller waits out.

`Recreate` waits for the device to go idle, then builds a new swapchain with the old one passed as `oldSwapchain`, so
the driver may reuse what it can, and destroys the old one. Passing it is also required: "If oldSwapchain is
VK_NULL_HANDLE, and the native window referred to by pCreateInfo->surface is already associated with a Vulkan
swapchain, VK_ERROR_NATIVE_WINDOW_IN_USE_KHR must be returned". The frame slots are kept: they do not depend on the size.

**One window, by numbers.** After Step 1's eight frames, `Recreate` asked for 200 x 100:

@terminal renders/make.out 22-24

{os|The window decides the size, so the new swapchain is 304 x 201 again.|A surface with no size takes what it is given, so the new swapchain is 200 x 100. On Windows the window decides, and it stays 304 x 201.} Step 18 resizes the window and minimises it, on
this machine. After the resize, a frame still began and ended with success: the acquire did not say out of date, and
the present said neither out of date nor suboptimal. (`BeginFrame` takes a suboptimal acquire as success, so the trace
cannot tell whether the acquire said that.) The specification allows a present that says neither. `VK_SUBOPTIMAL_KHR` "may be returned if an image became
available, and the swapchain no longer matches the surface properties exactly", and "If the native surface and
presented image sizes no longer match, presentation may fail". So a program cannot count on either result: it
recreates when its window says it was resized, and handles the two results when they come.

# Part 2 · Where the code goes

## Step 9 · Three files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Presentation/Swapchain.cpp` (new) | the choices, the builder, the plan and create-info, the surface, the swapchain, its frame loop, its handle and images | 10 to 19 |
| `frg/src/Sync/Sync.cpp` (yours, from Lesson 15) | `Semaphore` and two of `SemaphoreBuilder`'s functions, after the fences | 14 |
| `frg/src/Devices/Device.cpp` (yours) | `DeviceBuilder::SetSurface` | 14 |

`frg/include/Presentation/Swapchain.hpp` declares everything; its comments say what each function does. The new file
starts as `frg/src/README.md` shows:

- the module's `Pch.hpp`, its own header and the headers it uses;
- a `using namespace` line for each other module it names (Core, Devices, GpuMemory, Resources, Commands, Sync);
- then the definitions inside `namespace FRG::Presentation`.

Run `TestEngine.bat 36` before writing anything. All 25 tests wait (the first two shown), and the list of what to
write follows:

@terminal sim/step-0.txt 4-9

@terminal sim/step-0.txt 60-67

The list goes on: 47 functions. Four more have no test of their own and are reached through others: `Swapchain::Create`,
the private `Swapchain::Build` it shares with `Recreate`, the swapchain's deleter, and
`Semaphore::Create(const Device&, const SemaphoreDesc&)`. Steps 14 and 15 write them.

From Step 14 on, the GPU traces run as the surface tests do. `instance` is an `Instance` with validation layer 1.4.357
and the two surface extensions (`VK_KHR_surface`, {os|`VK_KHR_win32_surface`|`VK_EXT_headless_surface`}); `WindowSurface(instance)` {os|opens a 320 x 240 window and makes its surface with the platform's call; `window` is that window's handle|makes the headless surface, and the sizes in the traces are those of Windows' 320 x 240 window: a headless surface gives the size asked for, 160 x 120}. In Steps 15 to 19, `device`,
`allocator` and `surface` are a device that can present to it, Lesson 11's allocator, and the adopted surface. FRG's
messenger lets a reported call go on, as in the surface tests, and each trace ends with no report unless it says one.

# Part 3 · Build it

## Step 10 · The choices {think sim=10} `VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& available, VkFormat wanted) noexcept;   VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& available, VkFormat wanted, VkColorSpaceKHR colorSpace) noexcept;   VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& available, VkPresentModeKHR wanted) noexcept;   VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& available, std::span<const VkPresentModeKHR> preferences) noexcept;   uint32_t ChooseImageCount(const SurfaceCapabilities& capabilities, uint32_t wanted) noexcept;   VkExtent2D ChooseExtent(const SurfaceCapabilities& capabilities, VkExtent2D wanted) noexcept;   VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported, VkCompositeAlphaFlagBitsKHR wanted) noexcept;`

Step 3's table, as seven small functions, the first code in the new `Swapchain.cpp`. Each takes the offer as plain
data, a list or a `SurfaceCapabilities` (FRG's copy of what Step 2 printed), so none needs a GPU, and each always
answers. On Step 2's window:

```
std::vector<VkSurfaceFormatKHR> offered = {{VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                           {VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};   // Step 2's
VkSurfaceFormatKHR a = ChooseSurfaceFormat(offered, VK_FORMAT_B8G8R8A8_UNORM);        // B8G8R8A8_UNORM, listed second
VkSurfaceFormatKHR b = ChooseSurfaceFormat(offered, VK_FORMAT_R16G16B16A16_SFLOAT);   // B8G8R8A8_SRGB: an _SRGB one
VkSurfaceFormatKHR c = ChooseSurfaceFormat({}, VK_FORMAT_B8G8R8A8_UNORM);             // UNDEFINED: nothing offered
VkPresentModeKHR m = ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR}, VK_PRESENT_MODE_MAILBOX_KHR);   // FIFO
SurfaceCapabilities caps;            // Step 2's window, in FRG's structure
caps.minImageCount = 1u;
caps.maxImageCount = 0u;             // no maximum
caps.currentExtent = {304u, 201u};
caps.minImageExtent = {1u, 1u};
caps.maxImageExtent = {16384u, 16384u};
uint32_t n = ChooseImageCount(caps, 3u);           // 3
VkExtent2D e = ChooseExtent(caps, {160u, 120u});   // 304 x 201: the window has decided
VkCompositeAlphaFlagBitsKHR alpha = ChooseCompositeAlpha(0x7u, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR);   // OPAQUE
```

**The contract.** Each choice is yours if offered, else the next best in the header's order. The format is looked for
level by level, each level through the whole list; a maximum of 0 and an extent of 0xFFFFFFFF are not numbers to
clamp against.

Further cases (the tests' own):

| Call | Answer |
|---|---|
| a list of `B8G8R8A8_UNORM`, `B8G8R8A8_SRGB`, and `A2B10G10R10_UNORM_PACK32` twice (SRGB_NONLINEAR, HDR10_ST2084), asked for `B8G8R8A8_SRGB` | `B8G8R8A8_SRGB` |
| that list's first two, asked for `R16G16B16A16_SFLOAT` | `B8G8R8A8_SRGB`: the `_SRGB` level beats the first listed |
| a list of `R8G8B8A8_UNORM` alone, asked for `B8G8R8A8_SRGB` | `R8G8B8A8_UNORM`, the first listed |
| the colour-space overload, `A2B10G10R10_UNORM_PACK32` in `HDR10_ST2084_EXT` | the HDR10 entry; the plain overload gives the SRGB_NONLINEAR one |
| `ChoosePresentMode` of FIFO and IMMEDIATE, preferring MAILBOX then IMMEDIATE | IMMEDIATE; preferring MAILBOX alone, FIFO |
| `ChooseImageCount` with a minimum of 2 and a maximum of 0: 6, then 1 | 6, then 2; with a maximum of 3, 6 gives 3 |
| `ChooseExtent` of a surface at 0xFFFFFFFF, limits 640 x 480 to 1920 x 1080: 320 x 240, 4000 x 4000, 1280 x 720 | 640 x 480, 1920 x 1080, 1280 x 720: each side clamped on its own |
| `ChooseCompositeAlpha` of INHERIT and POST_MULTIPLIED, asked for OPAQUE | POST_MULTIPLIED |
| `ChooseCompositeAlpha(0u, ...)` | OPAQUE: nothing is supported, and the function must still answer |

@byhand
Q: A version with one loop that returns the first entry matching any level. What does `a` hold?
A: `B8G8R8A8_SRGB`: the window lists it first, and the `_SRGB` level matches it before the loop reaches the format asked for.
Q: A version that always lowers the count to the maximum, `std::min(count, caps.maxImageCount)`. What is `n`?
A: 0: `std::min(3, 0)`. A maximum of 0 means no maximum, and `std::clamp(3, 1, 0)` is undefined behaviour besides.
Q: A version that clamps the size asked for whatever the surface reports. What is `e`?
A: 160 x 120, a swapchain that is not the window's size. On Windows the specification makes the extent's limits the window's size (Step 2), so no other size is allowed.
Q: The surface lists FIFO then IMMEDIATE; you prefer IMMEDIATE, then FIFO. A version walks the surface's list in the outer loop. What does it choose?
A: FIFO, where your first preference, IMMEDIATE, is offered. The tests never list two offered preferences, so only reading the code finds this.

**Also required.**

- `FRG_LOG_CATEGORY_FILE(Swapchain)` (Lesson 05, Step 5) at the top of the namespace.
- An empty format list gives `VK_FORMAT_UNDEFINED` in SRGB_NONLINEAR: it has no first entry. `PlanSwapchain` refuses
  such a surface before it asks (Step 12), so no test reaches this case: checked only by reading it.
- `ChooseCompositeAlpha` asks for `wanted` first: asked for INHERIT of OPAQUE and INHERIT, it gives INHERIT.

**Write** the seven functions in the new `Swapchain.cpp`, inside `namespace FRG::Presentation`.

@details Need a reminder? A set of bits
A `VkCompositeAlphaFlagsKHR` is a set of bits. `supported & wanted` is not 0 exactly when the bit `wanted` is in the
set. A braced list of values, `{A, B, C}`, can be walked by a range-`for` in that order.
@end

@nudge
Which levels of the format choice can match the same entry, and which level must win when they do?

@nudge
Which two numbers from the surface mean "no opinion" rather than a limit?

@nudge
When nothing you asked for is offered, which answer is always possible, and why?

@mine

@seen Nine: every choice, alone.

## Step 11 · The builder {quick sim=11} `SwapchainBuilder& SetExtent(uint32_t width, uint32_t height);   SwapchainBuilder& SetFormat(VkFormat format, VkColorSpaceKHR colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);   SwapchainBuilder& AddPresentMode(VkPresentModeKHR mode);   SwapchainBuilder& SetImageCount(uint32_t count);   SwapchainBuilder& SetFramesInFlight(uint32_t frames);   SwapchainBuilder& SetDepth(bool enabled);   SwapchainBuilder& AddDepthFormat(VkFormat format);   SwapchainBuilder& AddUsage(VkImageUsageFlags usage);   SwapchainBuilder& SetCompositeAlpha(VkCompositeAlphaFlagBitsKHR alpha);   SwapchainBuilder& SetPreTransform(VkSurfaceTransformFlagBitsKHR transform);   SwapchainBuilder& SetClipped(bool clipped);   SwapchainBuilder& SetArrayLayers(uint32_t layers);   SwapchainBuilder& AddFlags(VkSwapchainCreateFlagsKHR flags);   SwapchainBuilder& AddQueueFamily(uint32_t index);   SwapchainBuilder& AddExtensionStruct(void* structure);   SwapchainBuilder& SetDebugName(std::string name);`

The builder's setters fill its `SwapchainDesc` and return the builder, so that calls chain, as the instance builder's
do ([Lesson 05, Step 19](lesson:5#step-19)). With an assert handler that counts, as the tests install one:

```
SwapchainBuilder b;
b.AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).AddPresentMode(VK_PRESENT_MODE_FIFO_KHR);   // presentModes: MAILBOX, FIFO
b.AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT);       // imageUsage: COLOR_ATTACHMENT | TRANSFER_SRC
b.SetImageCount(0u);                               // an assertion; preferredImageCount still 3
b.AddQueueFamily(0u).AddQueueFamily(0u);           // an assertion; queueFamilies: 0
```

**The contract.** Each setter stores its value in its own field. The first `AddPresentMode` and the first
`AddDepthFormat` replace the default list. Usage and flags are added bit by bit. A 0 count, 0 frames, 0 layers or a
family named twice is an assertion, and nothing is stored.

`AssertionFailed` ([Lesson 05, Step 18](lesson:5#step-18)) reports a bug in the calling code. The default lists are
FIFO, and three depth formats: `D32_SFLOAT`, `D32_SFLOAT_S8_UINT`, `D24_UNORM_S8_UINT`. Further cases:
`AddDepthFormat(D16_UNORM)` then `(D32_SFLOAT)` leaves exactly those two; `SetFramesInFlight(0u)` and
`SetArrayLayers(0u)` assert and keep 2 and 1.

@byhand
Q: An `AddPresentMode` that only appends. What does `b.Desc().presentModes` hold?
A: FIFO, MAILBOX, FIFO: the default stays first, and Step 12's plan always chooses it.
Q: A `SetImageCount` that stores the 0 after its assertion. What is `preferredImageCount`?
A: 0. The test counts the assertions and expects the default, 3, still there.
Q: Why is a family named twice a bug, not a value to keep?
A: Vulkan requires the families of a shared swapchain to be unique (`VUID-VkSwapchainCreateInfoKHR-imageSharingMode-01428`).

**Also required.**

- The four assertions' words: `"count > 0"` and `"a swapchain of 0 images"`, `"frames > 0"` and `"0 frames in
  flight"`, `"layers > 0"` and `"a swapchain of 0 array layers"`, `"unique queue family"` and "queue family N named
  twice", N the number (`std::to_string`). No test reads them.
- Two members, `presentModesSet_` and `depthFormatsSet_`, start false: the first add clears its list and sets its flag.
- `AddExtensionStruct` hands the structure to `AppendExtensionStruct` ([Lesson 06, Step 14](lesson:6#step-14)).
- `SetFramesInFlight`'s value no test reads back: checked only by reading it (renders/mutations.out).

**Write** the sixteen setters, in `Swapchain.cpp`.

@mine

@seen Ten: the builder's defaults replaced, its zeros refused.

## Step 12 · The plan {think sim=12} `Result<SwapchainPlan> PlanSwapchain(const SurfaceCapabilities& capabilities, const SwapchainDesc& desc);   std::string DescribeSwapchain(const SwapchainPlan& plan);`

`PlanSwapchain` makes every choice a swapchain needs with Step 10's functions, notes which fell back, and refuses what
cannot be made. `DescribeSwapchain` turns a plan into the line the log prints. `caps` is Step 2's window in FRG's
structure, as in Step 10, with its two formats, FIFO, usage 0x8009f and composite alpha 0x7:

```
Result<SwapchainPlan> plan = PlanSwapchain(caps, SwapchainDesc{});   // the defaults: B8G8R8A8_UNORM, FIFO, 3 images
    // 304 x 201, B8G8R8A8_UNORM in SRGB_NONLINEAR, FIFO, 3 images, IDENTITY, OPAQUE; nothing fell back
std::string line = DescribeSwapchain(*plan);   // "304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images"
SwapchainDesc asked = SwapchainBuilder().SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
                          .AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).Desc();
Result<SwapchainPlan> fell = PlanSwapchain(caps, asked);
    // B8G8R8A8_SRGB, FIFO: formatFellBack and presentModeFellBack both true
caps.currentExtent = {0u, 0u};                 // the window minimised (Step 8)
Result<SwapchainPlan> none = PlanSwapchain(caps, SwapchainDesc{});
    // WindowMinimized: "the window is minimised (0 x 0): wait until it has a size"
```

**The contract.** No formats is refused first. Then the four choices, and a flag for each fallback. Then the checks,
in order. A side of 0 is `WindowMinimized`. Usage, transform, composite alpha and array layers the surface cannot
give are `NotSupported`, each naming what is missing.

A `SwapchainDesc` made with no arguments holds the header's defaults: `B8G8R8A8_UNORM`, FIFO, 3 images, 2 frames in
flight, depth, COLOR_ATTACHMENT usage, OPAQUE, and a transform of `VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR`, which
means "the surface's current one". `NameOf` (`Core/VkNames.hpp`, given; Lesson 05, Step 16) gives a value's name, or
an empty `std::string_view`. Further cases, on the same window:

| Asked | Answer |
|---|---|
| usage with `DEPTH_STENCIL_ATTACHMENT` | `NotSupported`: "the surface cannot be used as 0x20" (a bit with no name in the list, in hexadecimal) |
| 2 array layers | `NotSupported`: "2 array layers asked for; the surface allows 1" |
| the transform ROTATE_90 | `NotSupported`: "the surface does not support the transform 0x2" |
| a surface with no formats | `NotSupported`: "the surface offers no formats" |
| STORAGE and TRANSFER_SRC, of a surface with TRANSFER_SRC (the tests') | "the surface cannot be used as STORAGE": only what is missing |
| `DescribeSwapchain` of 1280 x 720, format 1234567, mode 99, 1 image | `"1280 x 720, VkFormat(1234567), VkPresentModeKHR(99), 1 image"` |

@byhand
Q: A version that never sets `formatFellBack`. What does Step 15's log then miss?
A: The warning "Format VK_FORMAT_R16G16B16A16_SFLOAT is not offered: using {os|VK_FORMAT_B8G8R8A8_SRGB|VK_FORMAT_R8G8B8A8_SRGB}" (Step 3's output). The test "A colour space of your own is honoured when the surface offers it" plans for a format the surface lacks, expects the flag, and fails (renders/mutations.out).
Q: A version that returns a minimised window as `NotSupported`. Why is that wrong?
A: `NotSupported` is final; a minimised window comes back. The render loop waits on `WindowMinimized` and tries again.
Q: Why are the checks after the choices, not before?
A: The size, the transform and the alpha mode are known only once chosen: a 0 side is a fact about the chosen extent.

**Also required.**

- `formatFellBack` is true when the format or the colour space differs from those asked for; `presentModeFellBack`
  when the list asked for is not empty and the mode is not its first.
- The minimised message has the real numbers: "the window is minimised (W x H): wait until it has a size".
- The usage names, in this order: TRANSFER_SRC, TRANSFER_DST, SAMPLED, STORAGE, COLOR_ATTACHMENT, INPUT_ATTACHMENT,
  joined by `" | "`; whatever is left, in `"0x%X"` form (`std::snprintf`). Two bits missing at once are in no test:
  checked only by reading it.
- `DescribeSwapchain`: `"W x H, format, mode, N images"`, `VkFormat(N)` or `VkPresentModeKHR(N)` for a nameless value,
  and "1 image" for one.

**Write** `PlanSwapchain`, `DescribeSwapchain` and a helper for the usage names in an unnamed namespace, in
`Swapchain.cpp`.

@details Need a reminder? A function only this file sees
A function inside `namespace { ... }` (an unnamed namespace) is visible only in its own `.cpp` file: no other file can
call it, and its name cannot clash with one elsewhere.
@end

@nudge
Which refusal must come before any choice is made, and what would the format choice answer without it?

@nudge
Of the plan's refusals, which one is not final, and what does the caller do with it?

@nudge
What is the usage the surface lacks, as one expression of two sets of bits?

@mine

@seen Fifteen: the plan, its fallbacks, its refusals and its log line.

## Step 13 · The create-info {quick sim=13} `VkSwapchainCreateInfoKHR MakeSwapchainCreateInfo(const SwapchainDesc& desc, const SwapchainPlan& plan, VkSurfaceKHR surface, VkSwapchainKHR oldSwapchain) noexcept;`

The `VkSwapchainCreateInfoKHR` that `vkCreateSwapchainKHR` takes, field by field from the description and the plan,
for a given surface, replacing a given old swapchain. `plan` is Step 12's first:

```
VkSurfaceKHR surface = reinterpret_cast<VkSurfaceKHR>(uintptr_t{0x5});   // made-up handles: nothing reaches the GPU
VkSwapchainKHR old = reinterpret_cast<VkSwapchainKHR>(uintptr_t{0x9});
SwapchainDesc desc = SwapchainBuilder().AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT).SetClipped(false)
                         .AddQueueFamily(0u).AddQueueFamily(2u).Desc();
VkSwapchainCreateInfoKHR info = MakeSwapchainCreateInfo(desc, plan, surface, old);
    // surface 0x5, minImageCount 3, B8G8R8A8_UNORM in SRGB_NONLINEAR, 304 x 201, 1 array layer,
    // usage COLOR_ATTACHMENT | TRANSFER_SRC, CONCURRENT with families 0 and 2, IDENTITY, OPAQUE, FIFO,
    // clipped VK_FALSE, oldSwapchain 0x9, pNext null
```

**The contract.** From the plan: the count (as `minImageCount`), format, colour space, extent, transform, alpha and
present mode. From the description: `pNext`, flags, array layers, usage and clipped. Two or more families share the
images (`CONCURRENT`); otherwise `EXCLUSIVE`.

@figure create_info

Further cases:

- one family gives `EXCLUSIVE` with a count of 0;
- a structure given to `AddExtensionStruct` comes back as `pNext` (`LinkExtensionStructs`,
  [Lesson 06, Step 14](lesson:6#step-14));
- no old swapchain gives a null `oldSwapchain`;
- the default `clipped` is `VK_TRUE`.

@byhand
Q: A version that shares the images whenever a family is named. What does it make of one family?
A: `CONCURRENT` with a count of 1, which Vulkan forbids (`VUID-VkSwapchainCreateInfoKHR-imageSharingMode-01278`: more than one family). The create-info test fails.
Q: `info.pQueueFamilyIndices` points into `desc`. What must therefore outlive the create call?
A: The description: the create-info holds a pointer to its list, not a copy (the header says so).

**Also required.** `sType` `VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR`; the family count cast to `uint32_t`.

**Write** `MakeSwapchainCreateInfo`, in `Swapchain.cpp`.

@mine

@seen Sixteen: the create-info is the plan, on your surface. A good place to stop.

## Step 14 · The surface, the semaphores and SetSurface {quick sim=14} `static Core::Result<Surface> Adopt(const Devices::Instance& instance, VkSurfaceKHR surface);   VkSurfaceKHR Handle() const noexcept;   static Core::Result<Semaphore> Create(const Devices::Device& device);   static Core::Result<Semaphore> Create(const Devices::Device& device, const SemaphoreDesc& desc);   VkSemaphore Handle() const noexcept;   bool IsTimeline() const noexcept;   SemaphoreBuilder& SetDebugName(std::string name);   Core::Result<Semaphore> Build(const Devices::Device& device) const;   DeviceBuilder& SetSurface(VkSurfaceKHR surface);`

Two small owners and a setter, in three files. FRG links no window library, so the platform makes the surface and
`Surface::Adopt` takes ownership of it. `Semaphore` owns one `VkSemaphore`. `DeviceBuilder::SetSurface` tells the
device builder which surface it must be able to present to:

```
VkSurfaceKHR raw = WindowSurface(instance);                // a 320 x 240 window's surface (Step 2)
Result<Surface> surface = Surface::Adopt(instance, raw);   // owns raw: Handle() is raw
Result<Surface> none = Surface::Adopt(instance, VK_NULL_HANDLE);
    // InvalidArgument: "Surface::Adopt was given a null surface"
Device device = DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)
                    .Build(instance).Value();              // a GPU, and a queue family, that can present to raw
Result<Semaphore> ready = Semaphore::Create(device);       // binary: IsTimeline() false
Result<Semaphore> named = SemaphoreBuilder().SetDebugName("image available").Build(device);   // binary too
```

**The contract.** `Adopt` refuses a null surface; otherwise the `Surface` owns it and destroys it with its instance.
`Semaphore` owns its handle, binary unless asked for a timeline. `SetSurface` only stores the surface.

@figure lifetimes

Lesson 10's `Build` already hands the stored surface to `DescribePhysicalDevice` ([Lesson 10, Step 27](lesson:10#step-27)),
which asks each queue family whether it can present to it, so a GPU without such a family is rejected. Each owner
keeps its handle in a `UniqueHandle` ([Lesson 01](lesson:1)) with a small deleter holding the owner's handle, as
Lesson 15's fences do.

@byhand
Q: A surface deleter that destroys nothing. What does the layer say when the instance goes?
A: `VUID-vkDestroyInstance-instance-00629`: a surface still alive as its instance is destroyed. The surface test watches the layer, and all seven surface tests fail (renders/mutations.out).
Q: Why does `vkDestroySurfaceKHR` take the instance, not the device?
A: A surface is the instance's child: it exists before any device is chosen, and the device only needed it to pick a queue family that can present.
Q: In `Create(device, desc)`, why must the `VkSemaphoreTypeCreateInfo` be declared at the function's own level, not inside `if (desc.timeline)`?
A: A variable declared inside the braces is gone at the closing brace, and the create-info would point at it when `vkCreateSemaphore` reads it.

**Also required.**

- The null surface's error: `ErrorCode::InvalidArgument`, "Surface::Adopt was given a null surface".
- `Create(device)` is `Create(device, SemaphoreDesc{})`. With `desc.timeline`, a `VkSemaphoreTypeCreateInfo`
  (TIMELINE, `desc.initialValue`) goes in front of your structures (`LinkExtensionStructs`). No test makes a timeline
  here (Lesson 59 does): checked only by reading it.
- A failed `vkCreateSemaphore`: logged at Error and returned as `VulkanCallFailed` naming `"vkCreateSemaphore"`. No
  test makes it fail: checked only by reading it.
- The semaphore is named with `SetObjectName` (`VK_OBJECT_TYPE_SEMAPHORE`, [Lesson 15, Step 11](lesson:15#step-11));
  `SemaphoreBuilder::Build` is `Semaphore::Create(device, desc_)`.

**Write** the surface's deleter, `Adopt` and `Handle` in `Swapchain.cpp`; the semaphore's deleter, both `Create`, `Handle`,
`IsTimeline`, `SetDebugName` and `Build` in `Sync.cpp`, after the fences; `SetSurface` in `Device.cpp`.

@mine

@seen Nineteen: a surface adopted, binary semaphores made both ways, and the setters' values stored.

## Step 15 · The swapchain, made {think sim=15} `static Core::Result<Swapchain> Create(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, const Surface& surface, const SwapchainDesc& desc);   ~Swapchain();   VkFormat ColorFormat() const noexcept;   VkFormat DepthFormat() const noexcept;   VkExtent2D Extent() const noexcept;   uint32_t ImageCount() const noexcept;   Result<void> Build(VkExtent2D extent, VkSwapchainKHR old);   Core::Result<Swapchain> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, const Surface& surface) const;`

`Create` makes everything a frame needs:

- the swapchain from Steps 12 and 13;
- a view of each of its images, with a render-finished semaphore for each;
- a depth image its size;
- the frame slots of Step 4.

It does that through the private `Build`, which `Recreate` (Step 18) calls again. With the log captured:

```
Swapchain sc = SwapchainBuilder().SetExtent(160u, 120u).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                   .Build(device, allocator, surface).Value();
    // log: Swapchain created: 304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images
    // Extent() 304 x 201, not 160 x 120: the window has decided. ImageCount() 3. DepthFormat() D32_SFLOAT
```

**The contract.** `Build` reads the surface afresh, plans, makes the swapchain replacing the old one, wraps its images,
makes the depth image and, once, the slots, then logs what it made. Each failure is returned and logged once, where it
is found; a minimised window is returned unlogged.

Further cases: asked for `R16G16B16A16_SFLOAT`, MAILBOX and 2 images without depth, the log has two warnings,
"Present mode VK_PRESENT_MODE_MAILBOX_KHR is not offered: using VK_PRESENT_MODE_FIFO_KHR" and "Format
VK_FORMAT_R16G16B16A16_SFLOAT is not offered: using VK_FORMAT_B8G8R8A8_SRGB". Then "Swapchain created: 304 x 201,
VK_FORMAT_B8G8R8A8_SRGB, VK_PRESENT_MODE_FIFO_KHR, 2 images" follows, and `DepthFormat()` is `VK_FORMAT_UNDEFINED`.

@linux
That log is a Windows window's. The headless surface offers MAILBOX (Step 2), so there only the format falls back, to
`VK_FORMAT_R8G8B8A8_SRGB`, and there are 4 images, as for Step 3's second swapchain.
@end

The pieces, each from an earlier lesson:

- `Image::Wrap` ([Lesson 26, Step 20](lesson:26#step-20)) wraps each swapchain image with a view, and never destroys
  it: the swapchain owns its images.
- `Device::FindSupportedFormat` ([Lesson 10, Step 33](lesson:10#step-33)) gives the first depth format the GPU can
  render depth into, or `NotSupported`, unlogged; `Image::Create` ([Lesson 26, Step 19](lesson:26#step-19)) makes it.
- A slot: `CommandPool::Create` ([Lesson 15, Step 13](lesson:15#step-13)) with `VK_COMMAND_POOL_CREATE_TRANSIENT_BIT`,
  `AllocatePrimary` (its error is `FRG_CHECK`'s, unlogged), a `Semaphore`, and a fence made signalled
  ([Lesson 15, Step 12](lesson:15#step-12)). So the first wait on each slot returns at once.
- An error a callee has logged is returned with a frame added (`Context`, [Lesson 10, Step 15](lesson:10#step-15));
  one nothing has logged yet is logged here, at Error.

@byhand
Q: Why one `Build` for both `Create` and `Recreate`?
A: Both make the same things against the surface as it is at that moment; only the old swapchain differs (none, or the current one). Reading the surface afresh is what picks up a window's new size.
Q: Asked for 3 images, a driver may make more. Which count goes in the Info line, and how many render-finished semaphores are made?
A: The count `vkGetSwapchainImagesKHR` gives, for both. Here Vulkan made the {os|3 asked for, so a count|4 the plan raises the 3 to (Step 3), so a count} taken from the plan passes every test too (renders/mutations.out): checked only by reading it.
Q: A version that wraps each image in `R8G8B8A8_UNORM`, whatever the swapchain's format. What does the layer say?
A: `VUID-VkImageViewCreateInfo-image-12397`: a view's format differs from its image's, which was made without MUTABLE_FORMAT.
Q: Why must the slots' fences be made signalled?
A: `BeginFrame` waits on the slot's fence first, with no time limit. A fence nothing has signalled would never let the first frame start.

**Also required.**

- What was made for the old swapchain (the images' views, the depth image, the render-finished semaphores) is let go
  before the new handle replaces the old, which destroys the old swapchain.
- A given extent with no side 0 becomes the copy's preferred extent; the swapchain is named with `SetObjectName`
  (`VK_OBJECT_TYPE_SWAPCHAIN_KHR`). A window decides its own size, so the extent ignored passes every test
  (renders/mutations.out): checked only by reading it.
- No old swapchain passed also passes every test here (renders/mutations.out), but only because this driver returned
  success where the specification says the create must fail with `VK_ERROR_NATIVE_WINDOW_IN_USE_KHR` (Step 8). A driver that
  follows the specification fails it.
- The log: a Warning per fallback (the first mode asked for and the one got; the format asked for and the one got).
  Then at Info `"Swapchain created: "` or `"Swapchain recreated: "` with `DescribeSwapchain` of the plan, its count
  Vulkan's. No test reads the log, so what is logged and how often is checked only by reading it: the warnings, the
  Info line, each failure once, a minimised window not at all. A `WindowMinimized` logged as a failure passes every
  test (renders/mutations.out).
- The deleter calls `vkDestroySwapchainKHR` with the device. The destructor waits for the device to go idle when it
  has a swapchain, the result ignored. Every test waits for the device itself first, so a missing wait passes them
  all: checked only by reading it.
- The slots are made only while there are fewer than `framesInFlight` (at least 1); made again at every `Build`, every
  test still passes: checked only by reading it.

**Write** a helper that reads the surface's capabilities, formats and present modes into a `SurfaceCapabilities` (an
unnamed namespace), the swapchain's deleter, the destructor, the four accessors, `Build`, `Create` and
`SwapchainBuilder::Build`, in `Swapchain.cpp`.

@details Need a reminder? A lambda that returns what it is given
A lambda is a small function written where it is used: `const auto twice = [](int x) { return 2 * x; };` makes one, and
`twice(4)` is 8. One that takes an `Error`, logs it, and returns it makes each "log it, then return it" a single
`return` line.
@end

@nudge
Which things does `Build` make again for every swapchain, and which once for the object's whole life?

@nudge
After `vkCreateSwapchainKHR` succeeds, what must go before the old swapchain does, and why?

@nudge
For each failure, has the function that failed already logged it?

@mine

@seen Twenty: a swapchain made on the window, its count and extent as the window allows, with a depth image.

## Step 16 · BeginFrame {think sim=16} `Result<FrameContext> BeginFrame();`

Begins a frame: a slot the GPU has finished with, an image borrowed from the presentation engine, its command buffer
recording, and the two barriers of Steps 5 and 6 in it. It returns a `FrameContext`, everything the caller needs to
record the frame. `sc` is a swapchain made with the defaults:

```
Result<FrameContext> f = sc.BeginFrame();
    // imageIndex 0, frameIndex 0, extent 304 x 201, a colour view and a depth view;
    // the slot's command buffer recording, the two barriers in it
```

**The contract.** Wait on the slot's fence; acquire, signalling the slot's image-available semaphore; only then reset
the fence and the pool, and begin recording. Then one command with both barriers, each `MakeImageBarrier`'s with its
source half by hand.

`MakeImageBarrier` ([Lesson 26, Step 14](lesson:26#step-14)) gives a whole barrier from the table: right in its
destination half, but its `UNDEFINED` row names nothing in the source half. Colour: its source stage becomes
COLOR_ATTACHMENT_OUTPUT (Step 5). Depth: its source stages EARLY_ and LATE_FRAGMENT_TESTS, its source access
`DEPTH_STENCIL_ATTACHMENT_WRITE` (Step 6); its aspect from `AspectFromFormat` ([Lesson 26, Step 12](lesson:26#step-12)),
and `DEPTH_STENCIL_ATTACHMENT_OPTIMAL` when that aspect has stencil, else `DEPTH_ATTACHMENT_OPTIMAL`.

@byhand
Q: A version without the fence wait. What does the layer say once the slots come round?
A: The image-available semaphore is given to an acquire while a wait on it is still pending (`VUID-vkAcquireNextImageKHR-semaphore-01779`), or the fence is reset while its submit runs (`VUID-vkResetFences-pFences-01123`). The frame tests fail (renders/mutations.out).
Q: A version that resets the fence before the acquire. What breaks, and when?
A: Nothing here: no acquire failed on this machine. Where one fails, no submit follows, and the next wait on that slot never ends. Checked only by reading it.
Q: The colour barrier left as `MakeImageBarrier` gives it. What does synchronization validation say?
A: Step 5's `SYNC-HAZARD-WRITE-AFTER-READ` at `vkQueueSubmit2`, and `EndFrame` returns `ValidationFailed`.
Q: Why does the acquire need no fence and no time limit?
A: The CPU has already waited, on the slot's fence; and the frame cannot go on without an image. With every frame presented, an image always comes back (Step 5 measured what happens when one is not).

**Also required.**

- `VK_ERROR_OUT_OF_DATE_KHR` from the acquire: `Error(ErrorCode::NotSupported, "the swapchain is out of date:
  Recreate, and skip this frame", result)`, not logged. `VK_SUBOPTIMAL_KHR` is success. Any other negative result:
  `VulkanCallFailed` naming `"vkAcquireNextImageKHR"`, logged. No acquire returned either result here: checked only by
  reading it.
- The command buffer begun with `VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT`, under `FRG_CHECK`.
- The depth image here is `D32_SFLOAT`, with no stencil: the stencil path is checked only by reading it.
- The `FrameContext`: the slot's command buffer, the image and view of the acquired index, the depth image and view
  (or `VK_NULL_HANDLE` for both), the extent, the image's index and the slot's. The slot does not move here.

**Write** `BeginFrame`, in `Swapchain.cpp`.

@details Need a reminder? An array of two, one or two used
`int pair[2]{};` makes an array of two `int`s, both 0. An array's name is a pointer to its first element. So a
structure that takes a count and a pointer, as `VkDependencyInfo` takes its image barriers, can be given the array and
1 or 2. It reads that many from the start.
@end

@nudge
Which of the slot's things may be touched only after its fence has been waited on?

@nudge
If the acquire fails, what must still be true of the slot's fence for the next frame on this slot?

@nudge
Which half of each barrier does the table already get right?

@mine

@seen Still twenty: a frame is begun but never ended, so the frame tests still wait, for `EndFrame`.

## Step 17 · EndFrame {think sim=17} `Result<void> EndFrame(const FrameContext& frame);`

Finishes the frame `BeginFrame` started: the image to `PRESENT_SRC_KHR`, the frame's work submitted, the image handed
back to be shown once that work is done, and the next slot ready. `ClearFrame(f, kGreen)` records rendering that
clears the frame's colour image to green and its depth image to 1, and draws nothing:

```
std::vector<std::pair<uint32_t, uint32_t>> seen;   // (frameIndex, imageIndex) of each frame
for (int i = 0; i < 6; ++i)
{
    FrameContext f = sc.BeginFrame().Value();
    seen.push_back({f.frameIndex, f.imageIndex});
    ClearFrame(f, kGreen);
    Result<void> shown = sc.EndFrame(f);   // success, each time
}
// seen: (0, 0), (1, 0), (0, 0), (1, 0), (0, 0), (1, 0): the slots in turn; image 0 every time
```

@linux
On Linux the slots are the same, and the images are not all 0: each acquire returns whichever image is free (Step 1).
@end

**The contract.** Move the image to `PRESENT_SRC_KHR` and end the recording. Submit: wait on the slot's semaphore at
COLOR_ATTACHMENT_OUTPUT, signal the image's at ALL_COMMANDS, and the slot's fence. Present, waiting on that same
semaphore; then the next slot, whatever the present said.

`TransitionImage` ([Lesson 26, Step 14](lesson:26#step-14)) records the move from `COLOR_ATTACHMENT_OPTIMAL`, as Lesson
26's table has it (this lesson's Step 7 says why that stage). `Queue::Submit` ([Lesson 15, Step 16](lesson:15#step-16)) takes the `VkSubmitInfo2` and
the fence. The slots took turns, 0 then 1{os|; every acquire returned image 0, as in Step 1|}.

@byhand
Q: A version whose slot never moves. What does `seen` hold?
A: Every frame on slot 0: the test that checks two frames in a row never share a slot fails.
Q: A present that waits on nothing. What does the layer say?
A: The render-finished semaphore stays signalled, so the next submit signals it again: `VUID-vkQueueSubmit2-semaphore-03868`. Under synchronization validation the layer also reports `SYNC-HAZARD-PRESENT-AFTER-WRITE` at the present. The frame tests fail (renders/mutations.out).
Q: The submit's wait at BOTTOM_OF_PIPE instead of COLOR_ATTACHMENT_OUTPUT. What does synchronization validation say?
A: Step 5's `SYNC-HAZARD-WRITE-AFTER-READ`: the colour barrier, whose source half is COLOR_ATTACHMENT_OUTPUT, is no longer after the wait.
Q: A version that signals the render-finished semaphore of the slot, not of the image. Which test notices?
A: {os|None here: the tests cannot see which semaphore a frame signals (Step 4). Checked only by reading it.|Three here (renders/mutations.out): "Frames are acquired, drawn and presented - and the image holds what was drawn", "Each frame in flight uses its own command buffer, in turn" and "The frame's barriers wait for the presentation engine and for the frame before". Step 4 shows the layer's report. On Windows, where every acquire returned image 0, all the tests pass.}

**Also required.**

- Without the move to `PRESENT_SRC_KHR`, the layer reports `VUID-VkPresentInfoKHR-pImageIndices-01430` at the present.
- A failed submit is returned at once: nothing is presented, and the slot stays. No submit failed in the tests:
  checked only by reading it.
- The present's result is read here, not through `FRG_CHECK`: `VK_ERROR_OUT_OF_DATE_KHR` or `VK_SUBOPTIMAL_KHR` gives
  `Error(ErrorCode::NotSupported, "the swapchain no longer matches the surface: Recreate", result)`; any other negative
  result is `VulkanCallFailed` naming `"vkQueuePresentKHR"`, logged. No present returned them here: checked only by
  reading it.
- `VkPresentInfoKHR` takes arrays: copy the swapchain's handle into a local, and point at it.

**Write** `EndFrame`, in `Swapchain.cpp`.

@nudge
Which semaphore does the submit wait on, and which does the present wait on?

@nudge
At which stage does the frame first write the image, and so what must wait for the presentation engine?

@nudge
Why does the slot move on even when the present returns an error?

@mine

@seen Twenty-three: frames acquired, drawn and presented, the image holding the green drawn; the slots in turn; and
the frame's barriers clean under synchronization validation.

## Step 18 · Recreate {quick sim=18} `Result<void> Recreate(VkExtent2D newExtent);`

Replaces the swapchain: wait until nothing of the old one is in use, then `Build` again with the current swapchain as
the one to replace. After three frames:

```
Result<void> same = sc.Recreate({96u, 72u});    // success; Extent() 304 x 201 still: the window decides
SetWindowPos(window, nullptr, 0, 0, 400, 300, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);   // the window resized
FrameContext f = sc.BeginFrame().Value();       // success: this driver does not say "out of date"
ClearFrame(f, kGreen);
Result<void> shown = sc.EndFrame(f);            // success too; the swapchain is still 304 x 201
Result<void> bigger = sc.Recreate({96u, 72u});  // success; Extent() 384 x 261: the window's new inside
ShowWindow(window, SW_MINIMIZE);
Result<void> gone = sc.Recreate({96u, 72u});
    // WindowMinimized: "the window is minimised (0 x 0): wait until it has a size"
```

@linux
The two calls that change the window are Windows' own, and this trace is Windows' run. On Linux the first `Recreate` gives
96 x 72, the size asked for. A Wayland surface never reports a size (Step 2), so a minimised window is not 0 x 0 there.
@end

**The contract.** Wait for the device to go idle, its error returned; then return `Build(newExtent, the current
swapchain)`, `WindowMinimized` included. The frame slots stay.

`Device::WaitIdle` ([Lesson 10, Step 34](lesson:10#step-34)) returns once the device has run everything it was
given. The test's own run (three frames, `Recreate(96 x 72)`, three frames) with the reference engine as it is, then
with its wait taken out:

@terminal renders/recreate.out

Without the wait, every call still succeeded (the program's own messenger, like FRG's, lets each call go on). The
layer reported {os||two old image views (01026), }the old depth image (01000), the old semaphores (05149) and the old swapchain's images (01282)
destroyed while work that uses them may still run.

@byhand
Q: Why is waiting for the whole device "the usual way", and not a guaranteed one?
A: Idle is defined by fences, and a present signals none. The Vulkan guide says "In theory, this means vkDeviceWaitIdle can't guarantee that it's safe to delete swapchain resources", and "In practice, applications do this because there is no better alternative." The Deeper box below has the exact way.
Q: The test is called "Recreate gives a swapchain of the new size". What does it check of the size?
A: Nothing: it recreates at 96 x 72 after three frames, and runs three more, watching the layer. {os|A window keeps its own size, as the trace shows.|On Windows a window keeps its own size, as the trace shows, and the test is the same on both systems.}

**Also required.** The handle to replace is `swapchain_.Get()`.

**Write** `Recreate`, in `Swapchain.cpp`.

@mine

@seen Twenty-four: every test but Step 19's, which waits for the handle and the images.

## Step 19 · The swapchain's handle and images {quick sim=19} `VkSwapchainKHR Handle() const noexcept;   std::span<const Resources::Image> Images() const noexcept;`

Two accessors, for code that acquires and presents on its own. The framework of [Lesson 37](lesson:37) keeps one frame
in flight and records its frames its own way, with its own calls to `vkAcquireNextImageKHR` and `vkQueuePresentKHR`.

```
VkSwapchainKHR handle = sc.Handle();              // the swapchain sc owns now
std::span<const Image> images = sc.Images();      // 3, in vkGetSwapchainImagesKHR's order, each borrowed
```

**The contract.** `Handle()` is the swapchain the object owns now; `Images()` the wrapped images, in
`vkGetSwapchainImagesKHR`'s order, so image i is the one an acquire's index i names.

A `std::span` is a [[view]] onto the vector, not a copy: nothing is made, nothing can fail. The price, which the header
states: `Recreate` replaces the images, and a span taken before it then points at images that are gone. The test
compares each image with Vulkan's i-th, and checks a view, the colour format, and `IsBorrowed()`
([Lesson 26, Step 19](lesson:26#step-19)).

@byhand
Q: A span taken, then `Recreate`. What may the span be used for afterwards?
A: Nothing: it points into the old vector's storage, whose images are gone. Take `Images()` again.

**Write** `Handle` and `Images`, in `Swapchain.cpp`.

@mine

@seen All 25.

# Run the tests

## Step 20 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 36
TestEngine.bat 36 upto
```

@tests
The wanted format is chosen when offered | the first loop
An unavailable format falls back rather than failing | the first listed
FIFO is the fallback for any present mode | `ChoosePresentMode`
Image count is raised to the surface minimum | `std::max`
A maximum of zero means no limit, not no images | 0 is no maximum
A surface that dictates its extent is obeyed | the sentinel
A surface with no opinion lets you choose, within limits | each side clamped
An SRGB format is preferred over a UNORM one at equal preference | the third loop
A colour space of your own is honoured when the surface offers it | HDR10, and `formatFellBack`
Present modes are tried in your order; FIFO is always there | the preference list
Composite alpha falls back in a fixed order | `ChooseCompositeAlpha`
A plan makes every choice, and the log describes it | `PlanSwapchain`, `DescribeSwapchain`
A minimised window is its own error, to wait out | `WindowMinimized`
What the surface cannot do is named | usage, transform, [[layers]], alpha, no formats
The create-info is the plan, on your surface, replacing the old swapchain | `MakeSwapchainCreateInfo`
The swapchain builder replaces defaults when you give your own | the flags, the asserts
A surface is adopted and destroyed with its instance; binary semaphores are made | `Adopt`, `Semaphore::Create`
A swapchain is made to fit the surface | `Create`, `Build`
Frames are acquired, drawn and presented - and the image holds what was drawn | `BeginFrame`, `EndFrame`
Each frame in flight uses its own command buffer, in turn | the slots
The frame's barriers wait for the presentation engine and for the frame before | Steps 5 and 6, under synchronization validation
Recreate gives a swapchain of the new size, and frames go on | `Recreate`; the size is not checked (Step 18)
The remaining swapchain and semaphore setters land in the description | the setters
SemaphoreBuilder builds a binary semaphore | `SemaphoreBuilder::Build`
The swapchain hands out its handle and its images, for code that acquires and presents itself | `Handle`, `Images`

**Done when** all 25 pass, and `TestEngine.bat 36 upto` passes too. Eight need a GPU, and seven of those a surface:
the tests {os|open a small window of their own|make a headless surface}, and present to it; without {os|`VK_KHR_win32_surface`|`VK_EXT_headless_surface`} they are skipped, and
say so.

DONE_WHEN_MUTATIONS

@box At work
A renderer's frame loop is this lesson's, with more in the frame: the same acquire, an image-available semaphore and a
fence per slot, a render-finished semaphore per image, the same three barriers. Debug builds usually run with the
validation layer. Its synchronization part belongs in the build that tests the renderer: in Steps 5 and 6 no Vulkan
call returned an error, and the layer's messages were the only sign. Swapchain recreation is tested by resizing
and minimising a real window in a loop, on more than one driver: this machine's said "success" after a resize
(Step 8), and another's may say out of date.
@end

# Going deeper

@details Present fences, and present modes changed without recreating
`VK_EXT_swapchain_maintenance1` (and its later KHR version) adds a fence to `vkQueuePresentKHR`
(`VkSwapchainPresentFenceInfoEXT`), signalled when the present has finished with its semaphores. With it, the
render-finished semaphore could be kept per slot after all, and freed exactly. The same extension lets a swapchain made
with several present modes (`VkSwapchainPresentModesCreateInfoEXT`, the structure the create-info test chains) switch
between them at a present, without recreating. FRG uses neither. `AddExtensionStruct` chains the create-time
structure; the present fence and the mode chosen at each present go on `VkPresentInfoKHR`, which `EndFrame` builds
itself, so a renderer using them changes `EndFrame`.
@end

@details Why the default is 3 images and 2 frames in flight
With FIFO, one image is on the screen and one waits for the next refresh; a third lets the program draw while both
are taken, so the GPU does not wait for the screen. Two frames in flight let the CPU record frame k + 1 while the GPU
draws frame k. A third would let the CPU run further ahead, and make what is shown one frame older still. The
{os|window here allows from 1 image, so the swapchain got the 3 it asked for.|headless surface here allows no fewer than 4 images, so the swapchain got 4. Windows' window allows from 1, and gave the 3 asked for.}
@end

# Where this shows up next

- [Lesson 37](lesson:37) is frame pacing: when each slot's things are really free, a ring of per-frame buffers, and
  the frame at which a render-finished semaphore kept per slot would be signalled too early. It also writes the
  Framework module, whose frames acquire and present with this swapchain's `Handle()` and `Images()`.
- [Lesson 46](lesson:46) is gamma and colour spaces: what an `_SRGB` swapchain format does on write.
