kind: tests
title: Their tolerance is one percent
whose: a colleague's tests

A colleague's `MyTests.cpp` tests Lesson 53's `MeanOnGpu` against the exact mean of 256 values, with a tolerance of one
percent "so the test is not flaky". It passes. FixIt judges it as `JudgeTests.bat` judged yours: on the correct
`ImageStats` and on one planted bug. It builds on your Lesson 51, so FixIt runs it only once `TestEngine.bat 51` has
passed. Fix `MyTests.cpp`; leave `subject\` and `planted\` as they are.

@output
The test passes on the correct code, and on the planted bug too.

@hint1
Lesson 53, Step 4: what bound does a sum of n floats in order keep to? How large is it for 256 values from 0 to 8,
next to one percent?

@hint2
The bound is (n - 1) × 2u times the mean of |x|, plus the division's 2.5 ULP: about 3.1e-5 of the mean at 256 values
(each add may round either way, so up to 2u, u = 2^-24). One percent is about 325 times that, and the planted bug, a
mean divided by 255 instead of 256, is 0.39 percent off: inside one percent, far outside the bound.

@answer
```
        double exact = 0.0, sizes = 0.0;
        for (float x : values)
        {
            exact += x;
            sizes += std::abs(double(x));
        }
        const double n = double(values.size());
        exact /= n;
        const double u = 0x1p-24;   // a sum in order, each add at most 2u, then the division's 2.5 ULP (Lesson 53, Step 4)
        const double bound = (n - 1.0) * 2.0 * u * sizes / n + 2.5 * 2.0 * u * std::abs(exact);
```

and the check `std::abs(double(*mean) - exact) <= bound`. The bound is not a guess: it is what the shader's arithmetic
can do, so the test is no more flaky than the arithmetic, and the planted bug fails it.
