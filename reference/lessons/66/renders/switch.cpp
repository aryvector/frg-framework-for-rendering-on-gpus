enum class U { A, B, C };
int F(U u) noexcept;
int F(U u) noexcept { switch (u) { case U::A: return 1; case U::B: return 2; } return 0; }
