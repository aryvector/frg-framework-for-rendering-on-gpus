// Lesson 74, Step 7: a definition without the noexcept its declaration has. Built by probes.sh; it must not compile.
bool F(int) noexcept;
bool F(int) { return true; }
