/**
 * @file    Pch.hpp
 * @brief   The standard library headers the Resources module's .cpp files use: each of them starts with
 *          #include "Pch.hpp", then the engine headers it needs. A header of the engine includes only what its
 *          own declarations need; what an implementation needs comes from here.
 * @details One file per module, so a build can precompile it (CMake's target_precompile_headers, MSVC's /Yu).
 *          Add to it what your own code in Resources/ needs.
 */
#pragma once

#include "../Core/Macros.hpp"   // the engine's macros: never seen by an app

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>
