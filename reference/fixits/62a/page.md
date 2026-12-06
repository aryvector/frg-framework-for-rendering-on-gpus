kind: debug
title: The running totals restart every 8
whose: a colleague's shader

A colleague's `scan.comp` works out a group's running totals, "with subgroupInclusiveAdd: one instruction, no shared
memory, no barrier": one group of 64, the value at each place `1 + place % 3`, each running total at its place's
column. FixIt runs it with shadertool, compiled for Vulkan 1.3 as Lesson 62's shader is, and checks it against
`fixit.spec`: four running totals, and two instructions the compiled shader must have. Fix `scan.comp`; leave
`fixit.spec` as it is.

@output
Column 2's total, 6, is right. Then (8, 0) is 3 where 18 belongs, (16, 0) 2 where 33 belongs, and (63, 0) 16 where
127 belongs: the totals start again at every eighth place. And the compiled shader has no `OpControlBarrier`: no
`barrier()`, which the shader needs once it shares the subgroups' totals.

@hint1
Lesson 62, Step 4: what does `subgroupInclusiveAdd` add up, the whole group's values or one subgroup's?

@hint2
It adds the values of the invocation's own subgroup, 8 of them on the course's GPU. The group's running total also needs
the sums of every subgroup before this one: Lesson 62's second level, a total for each subgroup in shared memory, one
barrier, and the totals before this subgroup added. Take each subgroup's sum where all its invocations are: inside
`if (subgroupElect())`, `subgroupAdd` sees only the elected one.

@answer
```
shared uint totals[64];                                          // each subgroup's sum

void main()
{
    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;
    const uint v = 1u + place % 3u;
    const uint upTo = subgroupInclusiveAdd(v);                   // the running total within this subgroup
    const uint sum = subgroupAdd(v);                             // by every invocation: inside the if, only one would add
    if (subgroupElect())
        totals[gl_SubgroupID] = sum;
    barrier();
    uint before = 0u;                                            // the subgroups before this one
    for (uint k = 0u; k < gl_SubgroupID; ++k)
        before += totals[k];
    imageStore(outImage, ivec2(int(place), 0), vec4(vec3(float(before + upTo) / 255.0), 1.0));
}
```

The colleague's claim was right for one subgroup: no shared memory and no barrier within it. A group of several
subgroups needs one barrier, for the totals.
