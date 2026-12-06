kind: debug
title: Every time the list grows, the textures upload again
whose: a colleague's code

The level loader puts six textures in a `std::vector`. Each one should upload its pixels to the GPU once, and the
loader counts uploads to make sure. `main.cpp` copies one texture on purpose, for the level-select preview, so it
expects seven uploads. With MSVC 19.51 it counts seventeen. Nothing else in `main.cpp` copies a texture, and the move constructor in
`Texture.hpp` is written so that a move uploads nothing. Find where the extra uploads come from and fix `Texture.hpp`
(not `main.cpp`: the loader cannot know how many textures a level has, so it cannot `reserve`).

@output
With MSVC 19.51 (Visual Studio 2026), a `std::vector` that runs out of room grows by half its size, rounded down, and by at least one element (measured: lessons/renders/01/compilers.out).

@hint1
Count where the vector runs out of room as the six textures go in, and what it does with the textures it already
holds each time. Lesson 01, Step 9's Deeper box, "what the vector does with the promise", describes the decision it
makes.

@hint2
When `std::vector` grows it moves its elements only if their move constructor cannot throw, or if they cannot be
copied. `Texture` can be copied, and its move constructor does not say it cannot throw, so every growth copies every
texture, and each copy uploads.

@answer
Mark both moves `noexcept`:

```
Texture(Texture&& other) noexcept
    : name_{std::move(other.name_)}, pixels_{std::move(other.pixels_)}, gpu_{other.gpu_}
{
    other.gpu_ = 0;
}

Texture& operator=(Texture&& other) noexcept
```

The promise is true: moving a `std::string` and a `std::vector` cannot throw, and copying a number cannot either. With
it, the vector moves the textures when it grows, and the count is seven: one per texture, and one for the preview's
copy. The move assignment is not used when the vector grows, but it makes the same promise for the same reason, and
`std::swap` is `noexcept` only when both moves are. Deleting the copy constructor is not the fix: the class copies on
purpose, and `main.cpp`'s preview copy would no longer compile.
