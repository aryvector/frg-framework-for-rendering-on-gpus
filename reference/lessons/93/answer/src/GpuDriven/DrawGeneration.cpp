#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuDriven/Pch.hpp)
#include <GpuDriven/DrawGeneration.hpp>



namespace FRG::GpuDriven
{

//@@ step 8
GeneratedDraws GenerateInstancedDraws(const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject,
                                      const std::vector<MeshRange>& meshes, EmptyMeshes mode)
{
    for (const uint32_t object : visibleObjects)   // every visible object must have a mesh, before anything is counted
        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};
    // 1. count: the visible objects of each mesh
    std::vector<uint32_t> count(meshes.size(), 0u);
    for (const uint32_t object : visibleObjects) ++count[meshOfObject[object]];
    // 2. prefix sum, exclusive: each mesh's range starts after the counts before it
    std::vector<uint32_t> first(meshes.size(), 0u);
    uint32_t total = 0u;
    for (size_t m = 0; m < meshes.size(); ++m)
    {
        first[m] = total;   // before adding this mesh's own count
        total += count[m];
    }
    GeneratedDraws draws;
    for (size_t m = 0; m < meshes.size(); ++m)
    {
        if (mode == EmptyMeshes::Compact && count[m] == 0u) continue;
        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, first[m]});
    }
    // 3. place: each object into the next slot of its mesh's range, in the order given
    draws.instances.assign(total, 0u);
    std::vector<uint32_t> cursor = first;
    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]++] = object;
    return draws;
}
//@@ end

//@@ step 9
namespace
{
std::string Slots(const char* one, uint64_t a, uint64_t b)   // "instance 4" or "instances 0 to 9"
{
    return a == b ? std::string(one) + " " + std::to_string(a) : std::string(one) + "s " + std::to_string(a) + " to " + std::to_string(b);
}
} // namespace

std::vector<std::string> ValidateGeneratedDraws(const GeneratedDraws& draws, const std::vector<uint32_t>& visibleObjects,
                                                const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes)
{
    std::vector<std::string> problems;
    std::vector<int64_t> owner(draws.instances.size(), -1);   // the command whose range holds each slot
    for (size_t c = 0; c < draws.commands.size(); ++c)
    {
        const VkDrawIndirectCommand& cmd = draws.commands[c];
        const std::string name = "command " + std::to_string(c);
        size_t mesh = meshes.size();
        for (size_t m = 0; m < meshes.size() && mesh == meshes.size(); ++m)
            if (meshes[m].firstVertex == cmd.firstVertex && meshes[m].vertexCount == cmd.vertexCount) mesh = m;
        if (mesh == meshes.size())
        {
            problems.push_back(name + ": " + std::to_string(cmd.vertexCount) + " vertices from " + std::to_string(cmd.firstVertex) +
                               " are no mesh's");
            continue;
        }
        const uint64_t begin = cmd.firstInstance, end = uint64_t(cmd.firstInstance) + cmd.instanceCount;
        if (end > draws.instances.size())
        {
            problems.push_back(name + ": " + Slots("instance", begin, end - 1u) + ", past the list's " +
                               std::to_string(draws.instances.size()));
            continue;
        }
        for (uint64_t s = begin; s < end; ++s)
        {
            const std::string slot = "instance " + std::to_string(s);
            if (owner[s] >= 0)
                problems.push_back(slot + ": in command " + std::to_string(owner[s]) + "'s range and command " + std::to_string(c) + "'s");
            else
                owner[s] = int64_t(c);
            const uint32_t object = draws.instances[s];
            if (object >= meshOfObject.size())
                problems.push_back(slot + ": object " + std::to_string(object) + ", past the " + std::to_string(meshOfObject.size()) +
                                   " objects");
            else if (meshOfObject[object] != mesh)
                problems.push_back(slot + ": object " + std::to_string(object) + " is mesh " + std::to_string(meshOfObject[object]) +
                                   "'s, in " + name + "'s range");
        }
    }
    for (size_t s = 0; s < owner.size(); ++s)   // each run of slots in no range, once
    {
        if (owner[s] >= 0) continue;
        size_t e = s;
        while (e + 1u < owner.size() && owner[e + 1u] < 0) ++e;
        problems.push_back(Slots("instance", s, e) + ": in no command's range");
        s = e;
    }
    std::map<uint32_t, int64_t> times;   // by object: in the list, less visible
    for (const uint32_t object : draws.instances) ++times[object];
    for (const uint32_t object : visibleObjects) --times[object];
    for (const auto& [object, extra] : times)
    {
        const bool visible = std::find(visibleObjects.begin(), visibleObjects.end(), object) != visibleObjects.end();
        const std::string name = "object " + std::to_string(object);
        if (!visible && extra > 0) problems.push_back(name + ": in the list, not visible");
        else if (visible && extra < 0) problems.push_back(name + ": visible, not in the list");
        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");
    }
    return problems;
}
//@@ end

//@@ step 10
std::vector<std::string> CompareGeneratedDraws(const GeneratedDraws& expected, const GeneratedDraws& actual)
{
    std::vector<std::string> problems;
    if (expected.commands.size() != actual.commands.size())
        problems.push_back("the GPU wrote " + std::to_string(actual.commands.size()) + " commands, the reference " +
                           std::to_string(expected.commands.size()));
    const size_t both = std::min(expected.commands.size(), actual.commands.size());
    for (size_t c = 0; c < both; ++c)
    {
        const VkDrawIndirectCommand& e = expected.commands[c];
        const VkDrawIndirectCommand& a = actual.commands[c];
        const std::string name = "command " + std::to_string(c);
        const std::pair<const char*, std::pair<uint32_t, uint32_t>> fields[4] = {{"vertexCount", {a.vertexCount, e.vertexCount}},
                                                                                 {"instanceCount", {a.instanceCount, e.instanceCount}},
                                                                                 {"firstVertex", {a.firstVertex, e.firstVertex}},
                                                                                 {"firstInstance", {a.firstInstance, e.firstInstance}}};
        bool same = true;
        for (const auto& [field, values] : fields)
            if (values.first != values.second)
            {
                problems.push_back(name + ": " + field + " " + std::to_string(values.first) + ", the reference " + std::to_string(values.second));
                same = false;
            }
        if (!same) continue;   // already reported: its objects would say the same again, or add nothing
        const uint64_t end = uint64_t(e.firstInstance) + e.instanceCount;
        bool inside = true;
        for (const auto& [draws, whose] : {std::pair{&actual, "the GPU's"}, std::pair{&expected, "the reference's"}})
            if (end > draws->instances.size())
            {
                problems.push_back(name + ": instances " + std::to_string(e.firstInstance) + " to " + std::to_string(end - 1u) +
                                   ", past " + whose + " list of " + std::to_string(draws->instances.size()));
                inside = false;
            }
        if (!inside) continue;
        std::map<uint32_t, int64_t> times;   // by object: the GPU's range, less the reference's
        for (uint64_t s = e.firstInstance; s < end; ++s)
        {
            ++times[actual.instances[s]];
            --times[expected.instances[s]];
        }
        for (const auto& [object, extra] : times)
            for (int64_t k = 0; k < (extra < 0 ? -extra : extra); ++k)
                problems.push_back(name + ": object " + std::to_string(object) +
                                   (extra > 0 ? " in the GPU's range, not the reference's" : " in the reference's range, not the GPU's"));
    }
    return problems;
}
//@@ end

} // namespace FRG::GpuDriven
