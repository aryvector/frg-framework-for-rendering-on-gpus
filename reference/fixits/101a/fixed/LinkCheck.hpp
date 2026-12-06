// A colleague's check of a pipeline link, for Lesson 101's libraries: a complete pipeline is linked from libraries that
// hold the four parts of a graphics pipeline between them, each part exactly once. Each library is given by the part
// flags it was made with.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace colleague
{

enum Part : uint32_t { VertexInput = 1u, PreRasterization = 2u, FragmentShader = 4u, FragmentOutput = 8u };

// What is wrong with linking `libraries`; empty when nothing.
inline std::vector<std::string> CheckLink(const std::vector<uint32_t>& libraries)
{
    const Part four[4] = {VertexInput, PreRasterization, FragmentShader, FragmentOutput};
    const char* names[4] = {"vertex input", "pre-rasterization", "fragment shader", "fragment output"};
    std::vector<std::string> problems;
    for (int k = 0; k < 4; ++k)
    {
        int holders = 0;
        for (const uint32_t flags : libraries)
            if ((flags & four[k]) != 0u) ++holders;   // a library may hold more than one part
        if (holders == 0) problems.push_back(std::string("no library holds the ") + names[k] + " part");
        if (holders > 1) problems.push_back(std::string("more than one library holds the ") + names[k] + " part");
    }
    return problems;
}

} // namespace colleague
