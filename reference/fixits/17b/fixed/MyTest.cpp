#include "Check.hpp"
#include "UnderTest.hpp"

using FRG::Shaders::ReflectedIoVariable;
using FRG::Shaders::ReflectionResult;

TEST("an input nothing writes is reported, and an output nothing reads is not")
{
    ReflectionResult vertex, fragment;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{3u, 4u, "spare"}};
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{1u, 2u, "uv"}};
    const auto problems = CheckStages(vertex, fragment);
    CHECK(problems.size() == 1u);                                              // uv, and only uv
    CHECK(!problems.empty() && problems[0].find("location 1") != std::string::npos);
}
