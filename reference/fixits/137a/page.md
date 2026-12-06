kind: debug
title: The glossy floor is 1.6% too bright
whose: a colleague's lobe

A colleague's `Lobe.hpp` is a CPU copy of Lesson 137's lobe sampling: a glossy floor under the sky of radiance
cos(theta), each direction drawn from the lobe, `cos(theta) = u^(1 / (n + 1))`, each sample `f x L_i x cos(theta) /
pdf`. Its draws are evenly spaced instead of random, so the answer is the same every run. `main.cpp` asks for three
floors, exponents 1, 8 and 64, and passes when each is within 0.0005 of `rho (n + 2) / (n + 3)`. It needs no engine.
Fix `Lobe.hpp`; leave `main.cpp` as it is.

@output
Exponent 64 comes out 1.6% too bright, exponent 8 12.5%, exponent 1 twice the answer.

@hint1
Lesson 137, Step 4: which mistake made the lobe half 0.2509, a little too bright?

@hint2
The error is (n + 1) / n: 65 / 64, 9 / 8, 2 / 1. The pdf must add up to 1 over the hemisphere, and the integral of
`cos(theta)^n` over it is `2 pi / (n + 1)`, so the pdf is `(n + 1) / (2 pi) x cos(theta)^n`. With n, every sample is
divided by a pdf too small by n / (n + 1).

@answer
```
inline double LobePdf(double n, double cosTheta) { return (n + 1.0) / (2.0 * kPi) * std::pow(cosTheta, n); }
```

All three floors now come out exact to four places.
