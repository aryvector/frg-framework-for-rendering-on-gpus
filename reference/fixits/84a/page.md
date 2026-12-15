kind: debug
title: Hidden objects are drawn
whose: a colleague's predicates

A colleague's `Predicates.hpp` packs one predicate an object into the bytes conditional rendering reads, one byte
each, "all a yes or no needs". `main.cpp` writes the predicates of eight objects, objects 1, 2, 5 and 6 hidden, checks
each one's place with your Lesson 84 `ValidatePredicate`, reads each as the GPU does, the 32 bits at its offset, and
asks your `Executes` whether its draw would run (past the buffer's end nothing is defined; `main.cpp` reads 0 there).
It passes when nothing is reported and exactly the seen objects would be drawn. It builds on your Lesson 84, so FixIt
runs it only once `TestEngine.bat 84` has passed. Fix `Predicates.hpp`; leave `main.cpp` as it is.

@output
Your check reports most offsets. Hidden objects 1 and 2 would be drawn, and seen object 7 would not be.

@hint1
Lesson 84, Step 2: how many bits of the predicate are tested? Then: what else is in the 32 bits that start at object
1's byte?

@hint2
The predicate is a whole 32-bit value at a multiple of 4. Read at object 1's byte, it takes in objects 2, 3 and 4 as
well: any of them seen makes it not 0, and object 1 is drawn. Near the end, the four bytes run past the buffer.

@answer
```
    std::vector<uint8_t> bytes(visible.size() * 4u);
    for (size_t k = 0; k < visible.size(); ++k)
    {
        const uint32_t value = visible[k] ? 1u : 0u;
        std::memcpy(bytes.data() + 4u * k, &value, 4u);
    }
```

With `OffsetOf` returning `4u * object`. Each object then has a predicate of its own, at a place conditional rendering
can read, and a yes or no takes the 32 bits the GPU tests.
