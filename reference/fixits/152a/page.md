kind: debug
title: The noise comes out as nothing
whose: a colleague's history

A colleague's `Moments.hpp` keeps one pixel's history as Lesson 152's shader does: a running mean of its estimates, a
running mean of their squares, and the variance worked out from the two. `main.cpp` gives it five estimates for each
of four pixels, a plain average so far, and checks the variance against the one worked out directly. It needs no
engine. Fix `Moments.hpp`; leave `main.cpp` as it is.

@output
The steady pixel is right, 0. The noisy pixel and the one in shadow come out 0 where their estimates plainly scatter,
0.032 and 0.0096; the bright pixel comes out 2.8 where it should be 0.8.

@hint1
Lesson 152, Step 1: the variance is `E[x^2] - E[x]^2`. Which of the two terms has the colleague's `Variance` got
right?

@hint2
`square` is the mean of the squares, `E[x^2]`; the other term must be the square of the mean, `mean x mean`, and the
colleague subtracts the mean itself. For estimates between 0 and 1 a square is smaller than the number, so `square -
mean` is negative and the `max` with 0 hides it as 0: the noise comes out as nothing. Above 1 it is too large: the
bright pixel's mean square is 4.8 and its mean 2, so 4.8 - 2 = 2.8, where 4.8 - 2 x 2 = 0.8. The steady pixel is right
only by luck: 0.09 - 0.3 is negative, and 0 is its true variance.

@answer
```
    float Variance() const { return std::max(square - mean * mean, 0.0f); }
```

All four variances now agree. In Lesson 152's Step 4 the same mistake made the variance 0 wherever a pixel's estimates
were all below 1: the guide refused nearly every tap, and bands C and D came out 0.0426 and 0.0431 off, nearly band A's
0.0438, which has no spatial filter at all.
