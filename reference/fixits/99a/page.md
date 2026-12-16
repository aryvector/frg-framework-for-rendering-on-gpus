kind: debug
title: The contradiction gets a pipeline
whose: a colleague's variant list

A colleague's `Variants.hpp` lists the pipelines to build "as the engine's `VariantsToBuild` does, with each key made
canonical first, so that the check sees the key that is built". A material that asks for a contradiction gets a
pipeline. `main.cpp` describes three features, rain, wet, which only matters with rain, and dry, which excludes wet, and
one material that asks for wet and dry; it asks the colleague's `Variants` and your Lesson 99 `VariantsToBuild` what to
build. It passes when they agree. It builds on your Lesson 99, so FixIt runs it only once `TestEngine.bat 99` has
passed. Fix `Variants.hpp`; leave `main.cpp` as it is.

@output
The material is invalid: dry and wet cannot both be on. The colleague builds a pipeline for dry; `VariantsToBuild` builds
nothing.

@hint1
Lesson 99, Step 7: which comes first in `VariantsToBuild`, the check of the key or its canonical form?

@hint2
Wet only matters with rain, and rain is off, so the canonical form clears wet. What is left, dry alone, breaks no rule:
the check passes a key the material never asked for, and the contradiction is built as dry. Check the key the material
asks for; only a valid key is made canonical.

@answer
```
    for (const uint32_t key : used)
        if (FRG::Shaders::IsValidKey(features, key)) build.push_back(FRG::Shaders::Canonical(features, key));
```

The check first, on the key asked for. An invalid material then gets no pipeline, and `ExplainInvalid` says why.
