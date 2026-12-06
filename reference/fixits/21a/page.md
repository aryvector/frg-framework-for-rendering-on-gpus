kind: debug
title: The glass comes out opaque
whose: a colleague's code

A colleague's table of pipelines, `MaterialPipelines` in `MaterialPipelines.hpp`, builds each pipeline once and hands
it to every material that needs the same one. It finds "the same one" by a key, `KeyOf`, which mixes the state their
comment says tells materials apart. `main.cpp` describes four materials with your `GraphicsPipelineBuilder`: stone and
brick are the same pipeline, glass is blended, leaves draw both faces. It asks the table which pipeline each gets. It
builds on your Lesson 21, so FixIt runs it only once `TestEngine.bat 21` has passed. Fix `MaterialPipelines.hpp`; leave
`main.cpp` as it is.

@output
Glass is handed stone's pipeline, which does not blend: in a frame, the window would be drawn as a solid pane. Nothing
reports it. The table did exactly what it was told; the key is what is wrong.

@hint1
Lesson 21, Step 22 says what happens when a field is left out of a hash. Compare what `KeyOf` mixes with what
`main.cpp`'s four descriptions differ in.

@hint2
`KeyOf` mixes the shaders' files, the cull mode and the depth test. Glass differs from stone only in its colour
attachment's blend state, which `KeyOf` never looks at, so the two keys are equal and the table shares one pipeline.
Adding the blend fields would fix these four materials and leave the next difference (a sample count, a write mask)
to fail the same way. The builder already has a key made of every field.

@answer
```
inline uint64_t KeyOf(const FRG::Pipelines::GraphicsPipelineBuilder& builder)
{
    return builder.Hash();                                      // every field of the description, mixed
}
```

`Hash` (Lesson 21, Step 22) mixes every field of the description, the blend state among them, and sorts what may be
added in any order, so stone and brick still share while glass and leaves get their own. A key made of the fields that
matter today is a key that is wrong the day another field starts to matter.

A 64-bit hash can still, very rarely, give two different descriptions one value. This table trusts the hash alone,
which is enough here; a table that must never hand out the wrong pipeline would also compare the two descriptions
whenever it finds a match (Lesson 21, Step 6).
