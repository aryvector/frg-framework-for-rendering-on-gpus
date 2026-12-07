kind: debug
title: The fade is dark, and so are its ends
whose: a colleague's shader

A colleague's `fade.frag` fades across the picture from the designer's sunset orange to their sky blue, and follows
Lesson 46: "a fade mixes light, not numbers", so it decodes the two colours and mixes them. The designer says the middle
is too dark, and that the ends are not their colours either. The checks draw the fade 256 by 64 and expect, at three
pixels near the left end, in the middle and near the right end, the fade mixed as light and stored correctly. Fix
`fade.frag`.

@output
All three checks fail: near the left end 253 67 10 where 254 140 56 is expected, in the middle 131 55 93 where 190 128
163 is, near the right end 11 44 175 where 58 115 216 is.

@hint1
Lesson 46, Steps 1 and 9: the colours were decoded into light. What does `shadertool`'s `_UNORM` image do with the
light written into it?

@hint2
The mix is light, and an `_UNORM` image stores the number written as it is: the middle's green is light 0.217, and
written out as the number 0.217, stored 55, it is shown as 0.038 of the light. Even at the ends, where the mix is
almost one colour alone, the colour went through `Decode` and never came back: the designer's 0.55 green is written as
its light, 0.263, stored 67. The mix needs encoding once more on the way out.

@answer
```
    out_color = vec4(Encode(light), 1.0);                       // the image is _UNORM: the number for that light
```

Decode, mix, encode: the two colours become light, the light is mixed, and the mix becomes a number again. Lesson 46,
Steps 9 and 11 are the same three steps.

`pow(light, vec3(1.0 / 2.2))` in place of `Encode` passes these three checks too: on this fade, drawn by `shadertool`
and compared over the whole picture, it is never more than 3 of 255 from the curve, inside the checks' tolerance of 4.
It is still the shortcut, not the curve: Lesson 46, Step 2, shows it 8 above at light 1/255, far darker than anything
in this fade, whose darkest channel is the number 0.2, light 0.033.
