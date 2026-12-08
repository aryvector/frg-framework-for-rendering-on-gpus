kind: debug
title: The picture is right, and the layer objects
whose: a colleague's code

A colleague's `Pass.hpp` says what a pass's secondaries are told about the attachments they draw into: "one colour
attachment, the swapchain's format". `main.cpp` uses it for a pass that draws into an offscreen 64 by 64
`R8G8B8A8_UNORM` image: a secondary, begun with your Lesson 61 `BeginSecondary`, clears the image green inside the
primary's rendering. Before it runs, your `ValidateSecondaryInRendering` compares what the secondary was told with what
the rendering has. It passes when that check finds nothing, the validation layer reports nothing, and the picture is
green. It builds on your Lesson 61, so FixIt runs it only once `TestEngine.bat 61` has passed. Fix `Pass.hpp`; leave
`main.cpp` as it is.

@output
The picture is green. Your check and the validation layer (1.4.357) both object, with the same VUID: the secondary
was told `VK_FORMAT_B8G8R8A8_UNORM`, and the attachment is `VK_FORMAT_R8G8B8A8_UNORM`
(VUID-vkCmdExecuteCommands-imageView-06028). The framework's own messenger lets a call the layer reports go on (it
returns `VK_FALSE`), so the secondary still ran and drew. The handle in the layer's message, in the brackets after
`VkCommandBuffer`, is an address, and differs on every run.

@hint1
Lesson 61, Step 2: which attachment's format does a secondary have to be told, the one the pass might draw into on
another day, or the one this rendering has?

@hint2
The swapchain's format is right for a pass that draws into the swapchain. This pass draws into `target`, whose format
`PassAttachments` is given and ignores. On the course's GPU, with a messenger that lets the reported call go on, the
picture is right anyway: Lesson 61 measured each such mismatch it ran drawing as if it were not there, which is why the
check, and not the picture, has to find it.

@answer
```
inline FRG::Commands::InheritedRendering PassAttachments(VkFormat targetFormat)
{
    FRG::Commands::InheritedRendering rendering;
    rendering.colorFormats = {targetFormat};                             // the format of what this pass draws into
    return rendering;
}
```
