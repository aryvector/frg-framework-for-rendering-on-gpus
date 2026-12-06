// Check.hpp - the tools team's checking macro. Header-only.
#pragma once

// Calls something that returns a status code; a negative code is a failure, returned from the function at once.
// do { ... } while (false) makes the macro one statement, so an else after it belongs to the caller's if.
#define CHECK(call)                                  \
    do {                                             \
        if (const int status_ = (call); status_ < 0) \
            return status_;                          \
    } while (false)
