kind: debug
title: Three lobe samples and one light
whose: a colleague's MIS estimate

A colleague's `Mis.hpp` is Lesson 141's MIS on the CPU, with a different budget: each estimate draws three directions
from the lobe and one from the light, and weighs every one with the balance heuristic. `main.cpp` averages 100,000
estimates under each of Lesson 141's two lights and compares each with the exact value; it passes when both are within
1%. It needs no engine. Fix `Mis.hpp`; leave `main.cpp` as it is.

@output
Under the small sun the estimate is 3.86% too bright; under the large light it is almost three times the answer, 1.4632
against 0.5.

@hint1
Lesson 141, Step 2: with one sample from each strategy, the lobe's sample counts `p_lobe / (p_lobe + p_light)` of what it
alone would. What do three lobe samples count for, together?

@hint2
Each lobe sample averages the integral of `g x p_lobe / (p_lobe + p_light)`, the lobe's share, and there are three of
them: the estimate is the exact value plus the lobe's share twice over. Worked out from the run's
output: under the small sun 0.4698 against 0.4523, so the lobe's share is about (0.4698 - 0.4523) / 2 = 0.009; under
the large light 1.4632 against 0.5, a share of about (1.4632 - 0.5) / 2 = 0.48. With more samples from one
strategy, its pdf counts that many times in the denominator: `3 x p_lobe + 1 x p_light`. Then the three lobe samples
together count `3 p_lobe / (3 p_lobe + p_light)`, the light's sample `p_light / (3 p_lobe + p_light)`, and the shares
add up to 1 again.

@answer
```
        sum += G(k, mu) / (kLobeSamples * PdfLobe(k, mu) + kLightSamples * PdfLight(k, mu));   // each pdf times its count
```

Both lights now come out within 0.2%: 0.4530 and 0.5001.
