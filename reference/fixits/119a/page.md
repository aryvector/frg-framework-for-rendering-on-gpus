kind: debug
title: Every group names stage 0
whose: a colleague's groups

A colleague's `Groups.hpp` copies a ray tracing pipeline's groups, for a tool that writes pipeline descriptions to
disk: the four stage fields of Vulkan's `VkRayTracingShaderGroupCreateInfoKHR`, and `kUnused`,
`VK_SHADER_UNUSED_KHR`'s value. Every group it writes names stage 0 in the fields it does not use. `main.cpp` makes
Lesson 119's three groups with the colleague's functions and checks each field a group does not use against the
specification's rule. It passes when every one is `VK_SHADER_UNUSED_KHR`. It needs no engine. Fix `Groups.hpp`; leave
`main.cpp` as it is.

@output
Nine fields are reported, the three each group does not use: each is 0, which names stage 0, the ray generation shader.

@hint1
Lesson 119, Step 3: what was each group's unused field after `{}`, and which stage does that name?

@hint2
`Group g{}` sets every field to 0, and 0 is an index: the first stage. "None" is `VK_SHADER_UNUSED_KHR`, which has to be
written into each field a group does not use. Lesson 119's builder starts every group from one with all four unused.

@answer
```
inline Group Unused(GroupType type)
{
    Group g{};
    g.type = type;
    g.general = g.closestHit = g.anyHit = g.intersection = kUnused;
    return g;
}
```

Then `GeneralGroup` and `TriangleHitGroup` each start from `Unused` of their type and set only the fields they use.
