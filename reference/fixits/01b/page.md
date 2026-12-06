kind: test
title: All their tests pass, and a texture still vanishes
whose: a colleague's code

The tools team's `ScopedHandle` owns an integer handle, like your `UniqueHandle`. Their four tests pass. But in the
editor, the "move texture to slot" command runs `slots[to] = std::move(slots[from])`, and when you drop a texture back
on the slot it came from, the slot goes empty and the texture is destroyed.

It builds on your Lesson 01, so FixIt runs it only once `TestEngine 1` has passed. Do not fix their class. Write **one test** in `MyTest.cpp` that proves the bug: it must fail on their `ScopedHandle`
and pass on your `FRG::Core::UniqueHandle`. FixIt builds the tests twice, once against each, and passes when yours tells
them apart. As shipped, `MyTest.cpp` checks nothing, so it passes on both:

@output
A test that fails on both is not proof of their bug either: it checks something your class is right not to do.

@hint1
Their four tests never do one thing the editor does when you drop a texture back where it came from. What are `to`
and `from` then, and so what are `slots[to]` and `slots[from]`?

@hint2
When `to == from`, the line is a move assignment from an object to itself. Read their `operator=` with `this` and
`&other` being the same object: what does `Reset()` do to `other.handle_` before it is read?

@answer
```
TEST("assigning a handle to itself keeps it")
{
    int destroyed = 0;
    {
        Handle h(7, CountingDeleter{&destroyed});
        Handle& same = h;            // two names for one object, as slots[to] and slots[from] are when to == from
        h = std::move(same);
        CHECK(h.Get() == 7);         // still owns its handle
        CHECK(destroyed == 0);       // and did not destroy it
    }
    CHECK(destroyed == 1);           // destroyed once, at the end
}
```

On their class, `Reset()` destroys handle 7 and sets `handle_` to 0; since `other` is the same object, `other.handle_`
is now 0 too, so the wrapper "takes" 0 and ends empty, with its texture destroyed. Both `CHECK`s inside fail. On yours,
the same-object check (`if (this != &other)`, Lesson 01, Step 10) skips everything, and all three pass.

Why the reference `same`: real code reaches this line through two names that only sometimes mean one object, as
`slots[to]` and `slots[from]` do. Written as `h = std::move(h)`, MSVC 19.51 compiles it without a word, even at `/W4`.
