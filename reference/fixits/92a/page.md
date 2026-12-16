kind: debug
title: 256 cubes fill every lane
whose: a colleague's scene report

A colleague's `CutReport.hpp` says how full a scene's mesh workgroups are, "over the whole scene, not mesh by mesh".
For a scene of 256 small cubes, each a mesh of its own, it says every lane does work. `main.cpp` cuts one cube, asks
your Lesson 92 `ComputeMeshletStats` how full its workgroup of 32 is, and asks `SceneLaneUse` the same of one cube and
of 256. It passes when all three agree. It builds on your Lesson 92, so FixIt runs it only once `TestEngine.bat 92` has
passed. Fix `CutReport.hpp`; leave `main.cpp` as it is.

@output
One cube: 75 per cent from both. 256 of the same cube: 100 per cent from `SceneLaneUse`.

@hint1
Lesson 92, Step 8: the lanes are counted a meshlet at a time. In `SceneLaneUse`, where does one meshlet's last pass end?

@hint2
Each meshlet is a workgroup of its own. A cube's 24 vertices take one pass of 32, and 8 lanes wait; the next cube is
another workgroup, with its own pass. Summing every cube's vertices first and rounding once packs the next cube's
vertices into those 8 lanes, which no GPU does: 6144 vertices round to 192 passes exactly, every lane full.

@answer
```
    if (threadsPerGroup == 0u) return 0.0f;
    uint64_t vertices = 0u, lanes = 0u;
    for (const FRG::MeshShading::MeshletBuild& build : scene)
        for (const FRG::MeshShading::Meshlet& m : build.meshlets)
        {
            vertices += m.vertexCount;
            // each meshlet is a workgroup of its own: its passes are its own, the last one part empty
            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;
        }
    return lanes == 0u ? 0.0f : float(vertices) / float(lanes);
```

The passes rounded up meshlet by meshlet, then summed. A scene of many meshes is then exactly as full as its meshes
are, and a report of it no longer hides the cost Lesson 92, Step 5 measured.
