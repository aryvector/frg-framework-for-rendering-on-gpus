// MyTest.cpp - yours. Write one test that FAILS on QuickInterface and PASSES on your FRG::Shaders::ValidateStageInterface.
#include "Check.hpp"
#include "UnderTest.hpp"

using FRG::Shaders::ReflectedIoVariable;
using FRG::Shaders::ReflectionResult;

TEST("my test")
{
    ReflectionResult vertex, fragment;
    // ...
    CHECK(CheckStages(vertex, fragment).empty());
}
