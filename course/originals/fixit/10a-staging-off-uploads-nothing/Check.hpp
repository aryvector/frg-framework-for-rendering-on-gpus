// Check.hpp - the tools team's checking macro. Header-only.
#pragma once

// Calls something that returns a status code; a negative code is a failure, returned from the function at once.
#define CHECK(call)                \
    if (const int status_ = (call); status_ < 0) \
        return status_
