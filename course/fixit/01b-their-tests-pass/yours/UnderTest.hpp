#pragma once
#include <Core/UniqueHandle.hpp>
#include "Deleter.hpp"
using Handle = FRG::Core::UniqueHandle<int, CountingDeleter>;
