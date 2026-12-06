kind: debug
title: The window is there and the sky is gone
whose: a colleague's code

A colleague's `Frame.hpp` gives the two attachments of a frame drawn in two renderings into one 4-sample target: the
sky first, then a window over it, each resolved into the picture: "every rendering into a multisampled target is a
resolving one, and `MakeResolvingColorAttachment` does all of it". `main.cpp` draws one 16 by 16 frame with them on your
Lesson 45 engine: the first rendering clears the target to the sky, the second clears a window, pixels 4 to 11 across
and down, inside it; then it reads the picture back. It passes when the window is in the middle and the sky all round
it, the first rendering keeps its samples for the second (`storeOp` `STORE`), the second starts from them (`loadOp`
`LOAD`), and the validation layer reports nothing. It builds on your Lesson 45, so FixIt runs it only once
`TestEngine 45` has passed. Fix `Frame.hpp`; leave `main.cpp` as it is.

@output
The window is right; pixel (1, 1) is black, 0 0 0, where the sky belongs, and all 192 pixels round the window are
wrong. Neither rendering's attachment is as the frame needs, and the layer reports nothing.

@hint1
Lesson 45, Steps 6 and 15: what do `loadOp CLEAR` and `storeOp DONT_CARE` do to the samples at the start and at the end
of each rendering?

@hint2
`MakeResolvingColorAttachment` is for a rendering that is the target's whole life: it clears the samples, resolves them,
and lets them go. The window's rendering clears them again, to the clear value 0, so only the window is in the picture.
A frame in two renderings needs the first to keep its samples (`storeOp STORE`) and the second to start from them
(`loadOp LOAD`). Loading samples that were stored with `DONT_CARE` reads what the specification leaves undefined: it may
show the sky on one GPU and not on another, which is why `main.cpp` checks the fields as well as the picture.

@answer
```
inline VkRenderingAttachmentInfo SkyAttachment(VkImageView samples, VkImageView picture, VkClearColorValue sky)
{
    VkRenderingAttachmentInfo a = FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, sky);
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    a.resolveMode = VK_RESOLVE_MODE_NONE;
    a.resolveImageView = VK_NULL_HANDLE;
    return a;
}

inline VkRenderingAttachmentInfo WindowAttachment(VkImageView samples, VkImageView picture)
{
    VkRenderingAttachmentInfo a = FRG::Rasterizer::MakeResolvingColorAttachment(samples, picture, VkClearColorValue{});
    a.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    return a;
}
```

The first rendering keeps its samples and resolves nothing: the picture is made once, by the last rendering. Resolving
in the first as well would not be wrong, only work that the second overwrites.
