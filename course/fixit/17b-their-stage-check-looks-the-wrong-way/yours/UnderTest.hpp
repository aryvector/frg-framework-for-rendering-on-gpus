#pragma once
#include <Shaders/SpirvReflection.hpp>
inline std::vector<std::string> CheckStages(const FRG::Shaders::ReflectionResult& p, const FRG::Shaders::ReflectionResult& c) { return FRG::Shaders::ValidateStageInterface(p, c); }
