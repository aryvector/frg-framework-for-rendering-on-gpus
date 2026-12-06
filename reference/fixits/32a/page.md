kind: debug
title: Every object gets the wrong numbers
whose: a colleague's code

A colleague's object pass gives each object two slices through one set: binding 0, the object's input, and binding 1,
its output, both dynamic storage buffers. Their set layout, in `ObjectPass.hpp`, adds binding 1 first, and their
`ObjectOffsets` gives the two dynamic offsets in that order: "The set layout lists the output first, so the offsets are
given in that order: output, then input." `main.cpp` runs 4 objects on your Lesson 32 engine with the validation layer
on: each object's input slice holds its own numbers (object 0's start at 1000, object 1's at 2000), and `double.comp`
writes each input word times 2 plus 1 into the output. It passes when every object's output is its own input doubled
plus 1 and the layer reports nothing. It builds on your Lesson 32, so FixIt runs it only once `TestEngine.bat 32` has
passed. Fix `ObjectPass.hpp`; leave `main.cpp` as it is.

@output
Every object is wrong, and the validation layer (1.4.357) reports nothing: object 0's output is 0, object 1's is 1, object 2's
2001, object 3's 4001. Object 0's output slice was never written, and holds the zeros it started with; each other
object's output slice was written by the object before it, from the input of the object two before it, or from zeros
where there is none.

@hint1
Lesson 32, Step 3: which offset of `pDynamicOffsets` goes to which binding, and does the order the bindings were added
to the set layout come into it?

@hint2
Vulkan takes the offsets "ordered by the binding numbers in the descriptor set layouts", not in the order the set
layout was built. So the first offset, the colleague's output offset, goes to binding 0, the input, and the second to
binding 1, the output: each object reads the slice before its own input and writes the slice after its own output.
Every offset is aligned and every slice inside its buffer, so nothing breaks a rule the layer checks: the bug is in the
meaning, not the form. `ValidateDynamicOffsets` (Lesson 32, Step 11) sorts the bindings the same way Vulkan does,
and would not catch this either: both orders are aligned, and it cannot know which slice was meant.

@answer
```
// The dynamic offsets of object `index`'s two slices, `stride` bytes apart, in order of binding number: 0, then 1.
inline std::array<uint32_t, 2> ObjectOffsets(uint32_t index, uint32_t stride, uint32_t inputBase, uint32_t outputBase)
{
    return {inputBase + index * stride, outputBase + index * stride};
}
```

The offsets now go in binding-number order: the input's (binding 0) first, the output's (binding 1) second, whatever
order `MakeObjectLayout` adds the bindings in. Adding binding 0 before binding 1 in the set layout would read more
plainly, but would not by itself mend `ObjectOffsets`, which is where the order is decided. The validation layer could
not help here: it checks that each offset is aligned and inside its buffer, which both orders are, and cannot know
which slice was meant.
