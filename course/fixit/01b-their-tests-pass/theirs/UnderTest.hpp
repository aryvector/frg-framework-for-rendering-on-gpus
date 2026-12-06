#pragma once
#include "ScopedHandle.hpp"
#include "Deleter.hpp"
using Handle = ScopedHandle<CountingDeleter>;
