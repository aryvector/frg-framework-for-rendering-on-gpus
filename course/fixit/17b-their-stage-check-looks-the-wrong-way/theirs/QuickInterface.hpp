// QuickInterface.hpp - a colleague's version of ValidateStageInterface from Lesson 17, with the same arguments.
// It passes all of its tests (TheirTests.cpp). It still has a bug.
#pragma once
#include <Shaders/SpirvReflection.hpp>
#include <string>
#include <vector>

inline std::vector<std::string> QuickInterface(const FRG::Shaders::ReflectionResult& producer, const FRG::Shaders::ReflectionResult& consumer)
{
    std::vector<std::string> problems;
    for (const FRG::Shaders::ReflectedIoVariable& output : producer.outputs)
    {
        const FRG::Shaders::ReflectedIoVariable* input = nullptr;
        for (const FRG::Shaders::ReflectedIoVariable& i : consumer.inputs)
            if (i.location == output.location) input = &i;
        if (input == nullptr)
            problems.push_back("location " + std::to_string(output.location) + ": nothing reads this output");
        else if (input->componentCount != output.componentCount)
            problems.push_back("location " + std::to_string(output.location) + ": the widths differ");
    }
    return problems;
}
