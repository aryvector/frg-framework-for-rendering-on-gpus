kind: debug
title: The right crosshair has lost its line
whose: a colleague's shader

A colleague's split-screen shader draws a white crosshair at the centre of each of two viewports, side by side, as in
Lesson 18. They placed it with `gl_FragCoord`, minus each viewport's corner, which Lesson 18, Step 4 says works if the
shader knows where the viewports are. The left crosshair is right. The right one has its crossing line and no upright
line. The fixit's spec checks both lines of both crosshairs, and that the rest of each viewport keeps its colour. Fix
`crosshair.frag`, still with `gl_FragCoord`.

@output
One check fails: pixel (240, 40), on the right crosshair's upright line, is blue, the viewport's colour. The check of
its crossing line, at (300, 100), passes: that line is there.

@hint1
Work out `local.x` by hand for a pixel on the right viewport's upright line: the pixel at x = 240, at 320 by 200,
whose `gl_FragCoord.x` is 240.5, its centre. Then
work out where `corner` says the right viewport starts, and compare it with where it does start (Lesson 18, Step 2's
figure).

@hint2
The right viewport starts at x = 160, half the framebuffer's width. `corner` puts it at `1 * pc.u_resolution.x`, 320,
so `local.x` is 240.5 - 320 = -79.5 there, and never comes near the centre, 80: no upright line. The crossing line only
tests `local.y`, which is right in both viewports, so it is drawn. A viewport here is half the framebuffer wide.

@answer
```
    vec2 corner = vec2(float(gl_ViewportIndex) * pc.u_resolution.x * 0.5, 0.0);   // where this viewport starts
```

Viewport `i` starts at `i` times a viewport's width, and with two side by side that width is half the framebuffer's.
`centre` was already right, a quarter of the framebuffer's width, the middle of a viewport. Measured with `v_uv`
instead (Lesson 18, Step 4), the shader would not need to know where any viewport starts.
