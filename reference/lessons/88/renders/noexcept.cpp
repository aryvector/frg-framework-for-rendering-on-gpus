// Lesson 88, Step 8: a definition whose exception specification differs from its declaration's.
#include <cstddef>
std::size_t Count(std::size_t bytes) noexcept;
std::size_t Count(std::size_t bytes) { return bytes; }
