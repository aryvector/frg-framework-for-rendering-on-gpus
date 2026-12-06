// TheirTests.cpp - the colleague's tests. All of them pass.
#include "Check.hpp"
#include "UnderTest.hpp"

using FRG::Shaders::ReflectedIoVariable;
using FRG::Shaders::ReflectionResult;

TEST("matching outputs and inputs agree")
{
    ReflectionResult vertex, fragment;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{1u, 2u, "uv"}};
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{1u, 2u, "uv"}};
    CHECK(CheckStages(vertex, fragment).empty());
}
TEST("a width mismatch is reported")
{
    ReflectionResult vertex, fragment;
    vertex.outputs = {ReflectedIoVariable{0u, 3u, "normal"}};
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "normal"}};
    CHECK(!CheckStages(vertex, fragment).empty());
}
TEST("the report names the location")
{
    ReflectionResult vertex, fragment;
    vertex.outputs = {ReflectedIoVariable{7u, 3u, "normal"}};
    fragment.inputs = {ReflectedIoVariable{7u, 4u, "normal"}};
    const auto problems = CheckStages(vertex, fragment);
    CHECK(!problems.empty() && problems[0].find("location 7") != std::string::npos);
}
