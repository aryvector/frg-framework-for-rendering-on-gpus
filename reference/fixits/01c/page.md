kind: debug
title: Ask the cache for rock and it hands back grass
whose: a colleague's code

The material system loads each texture once and shares it: `TextureCache::Load` returns the cached texture when the
same file was loaded before. Three different files go in, and the cache says it holds one texture, and hands back
grass for all three. It compiles without a warning. Find out why, and fix `TextureCache.hpp`.

@output

@hint1
Look at the comparison in `Load`: `cached == fresh`. `GpuTexture` has no `operator==`. So what is being compared?

@hint2
`GpuTexture` converts to `bool` without being asked, because its `operator bool` is not `explicit`. With no
`operator==` for `GpuTexture`, C++ converts both sides to `bool` and compares those: any two textures that exist are
"equal". Lesson 01's Going deeper has the same trap with `handleA == handleB`.

@answer
Two changes. Make the conversion `explicit`, so it only happens where a truth value is asked for (`if (texture)`):

```
explicit operator bool() const { return id_ != 0; }
```

Now `cached == fresh` stops compiling, which is the point: it never meant what it said. Say what you mean instead:

```
if (cached.Id() == fresh.Id())           // loaded before: share it
```

The cache then holds three textures, and grass again comes back as grass. (A `bool operator==(const GpuTexture&) const
= default;` in the class would also be right; the bug was never the comparison, it was the silent conversion.)
