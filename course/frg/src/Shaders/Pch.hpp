/**
 * @file    Pch.hpp
 * @brief   The standard library headers the Shaders module's .cpp files use: each of them starts with
 *          #include "Pch.hpp", then the engine headers it needs. A header of the engine includes only what its
 *          own declarations need; what an implementation needs comes from here.
 * @details One file per module, so a build can precompile it (CMake's target_precompile_headers, MSVC's /Yu).
 *          Add to it what your own code in Shaders/ needs.
 */
#pragma once

#include "../Core/Macros.hpp"   // the engine's macros: never seen by an app

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
