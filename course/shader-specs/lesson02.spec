# Lesson 02 — What a shader actually is
lesson L02 What a shader actually is
render size 256 256 time 0.0 geometry quad

pixel 128 128 rgb 255 128 0 tol 4
title The screen is filled with the requested orange
why A fragment shader runs once per pixel and its job is to output a colour. If the centre pixel is not the colour you asked for, either your output is not reaching the image or the value you wrote is not the colour you meant.
hint The picture stores each channel from 0.0 to 1.0, not 0 to 255. Work out what 128 out of 255 is as a fraction.

pixel 4 4 rgb 255 128 0 tol 4
title Every pixel gets the same colour, including the corners
why The shader runs independently for every pixel. A constant output must therefore be constant everywhere, and a corner that differs means something in your shader depends on position when it should not.
hint If the corners differ, you are using gl_FragCoord somewhere you did not intend.

mean 0.45 0.55
title Overall brightness matches a flat fill
why A uniform fill of this colour averages a hair over half of full white — (255 + 128 + 0) / 3 = 127.7 of 255, or 0.501. A very different average means the fill is not uniform.
hint Check you are writing to all three colour channels and not leaving one at zero.

forbids OpBranchConditional
title The shader contains no branch
why A constant colour needs no decision. This check exists so that you notice, from the very first shader, that the compiler records exactly what you wrote.
hint You almost certainly have no branch. If this fails, look for an if you added out of habit: a clamp does not make one, and neither does a ternary that picks between two plain values.
