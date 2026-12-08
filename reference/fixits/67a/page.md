kind: debug
title: The lighting subpass waits at the wrong stage
whose: a colleague's render pass

A colleague's `Deferred.hpp` describes a deferred render pass as Lesson 67's `RenderPassDesc`: subpass 0 draws the
albedo, subpass 1 reads it as an input attachment and writes the lit picture, which a copy reads after the render
pass. They wrote the dependencies by hand. `main.cpp` makes the render pass with your Lesson 67 `RenderPass::Create`,
runs both subpasses (they only clear), and copies one pixel of the lit picture out, with the validation layer's
synchronization checks on. It passes when the render pass is made, the layer reports nothing, and the pixel is blue,
the lit picture's clear colour. It builds on your Lesson 67, so FixIt runs it only once `TestEngine.bat 67` has passed.
Fix `Deferred.hpp`; leave `main.cpp` as it is.

@output
`RenderPass::Create` refuses it, and Vulkan never sees it: your `ValidateRenderPass` reports VUID 03089 for the first
dependency, and, because of it, that the lighting's read has no dependency at all.

@hint1
Lesson 67, Step 3: at which stage does a subpass read an input attachment, and what else happens to the albedo at the
end of subpass 1?

@hint2
`INPUT_ATTACHMENT_READ` happens in the fragment shader: a dependency waiting at `COLOR_ATTACHMENT_OUTPUT` waits for
something that never reads it. Changing the stage alone is not enough either: subpass 1 is the albedo's last use, so
its `DONT_CARE` store writes there, and the dependency must wait for that write too. Both are what
`DeriveDependencies` works out.

@answer
```
    d.dependencies = FRG::FrameGraph::DeriveDependencies(d, FRG::FrameGraph::Usage::TransferSource);   // worked out, not written: Lesson 67
```

in place of the two written by hand. Written by hand, the first dependency's destination needs `FRAGMENT_SHADER` and
`COLOR_ATTACHMENT_OUTPUT`, `INPUT_ATTACHMENT_READ` and `COLOR_ATTACHMENT_WRITE`: that passes too, measured, and is
the kind of list a function should keep, not a person.
