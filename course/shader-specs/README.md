# shader-specs/

One `.spec` per shader lesson. The lesson states the requirement in prose; the
spec states it in a form that can be checked. A spec draws one mesh, so a lesson
whose mistakes show only on another mesh has a second spec for it:
`lesson33-sphere.spec` checks Lesson 33's frame on the sphere.

```
shadertool.bat --file myshader.frag --check shader-specs/lesson04.spec
```

The first line names the lesson: `lesson L04 Colour from maths`. A run of that spec prints "Lesson 04 · Colour from
maths" and records the result as Lesson 04's (`progress/results/shader-04.json`). A Your-turn spec (`lesson04-ring.spec`)
starts `lesson T04 ...` instead: it prints the same heading and records nothing, so practising never changes the
lesson's own result. A lesson's second spec (`lesson33-sphere.spec`) starts `lesson T33` as well: the record is the
main spec's alone, and the lesson is done when both pass.

Two kinds of assertion, because output alone is not enough. A lighting exercise
can be passed with a lookup table, and a branch-free exercise can be passed by
accident, so the spec judges the method as well as the picture.

**Image assertions** run on a headless render at a fixed time, so results are
reproducible.

| Keyword | Meaning |
|---|---|
| `pixel X Y rgb R G B tol N` | That pixel is that colour, within tolerance |
| `monotonic ROW CHANNEL increasing` | The channel never dips (by more than 1) along that row; add `rise N` and it must also climb by at least N levels from the first column to the last |
| `mean LOW HIGH` | Average brightness falls in the range |
| `symmetric x` or `symmetric y` | The image mirrors about the axis |
| `region X0 Y0 X1 Y1 mean LOW HIGH` | The mean brightness of the rectangle (X1 and Y1 not included) falls in the range |
| `region X0 Y0 X1 Y1 spread LOW HIGH` | The standard deviation of the rectangle's brightness falls in the range: 0 means every pixel there is the same |

Render options on the `render` line: `size W H`, `time T`, `geometry quad|sphere|sphere-low|cube|plane` (sphere-low: 6 rings and 12 sectors), `viewports N`, `subgroups` (accepted, and changes nothing: measured 11 November, Lesson 19's answer passes the same 7 of 7 without it),
`texture FILE`, `filter linear|nearest`, `nomips`, `address U V` (repeat, mirror, clamp, border or mirrorclamp),
`magfilter F`, `minfilter F`, `mipfilter F` (one filter each) and `anisotropy N` (1 or more).

**Method assertions** run on the compiled SPIR-V and need no GPU at all, so they
still work over SSH or in CI.

| Keyword | Meaning |
|---|---|
| `requires OpDot` | The opcode appears at least once |
| `forbids OpBranchConditional` | The opcode does not appear. The opcode names it knows are the table at the top of `shadertool/src/ShaderCheck.cpp` (`OpSMod`, `OpUMod`, `OpSelect` and others); any other name is refused as unknown |
| `requires GLSL.Normalize` | That GLSL.std.450 function is called at least once (every such function compiles to the same opcode, `OpExtInst`, so the opcode alone cannot name one) |
| `requires BuiltIn.ViewportIndex` | The module declares that built-in, which the compiler does only when the shader uses it. The names it knows are in `BuiltInTable`, in `shadertool/src/ShaderCheck.cpp` (`BuiltIn.SubgroupSize`, `BuiltIn.FragCoord` and others) |

Each assertion carries `title`, `why` and `hint` lines. Only the title prints on
success; the rest appear when it fails.

## Writing your own

Worth doing. Take a shader you already have, work out what would have to be true
of its output, and write it down. Turning "it looks right" into something a
machine can check is most of what test engineering is.
