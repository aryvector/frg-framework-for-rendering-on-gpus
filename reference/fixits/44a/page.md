kind: debug
title: The panel is darker than designed
whose: a colleague's shader

A colleague's `ui.frag` puts a menu over a sky, the way a renderer puts a user interface over a game: the menu, a white
panel at alpha 0.6 with an opaque orange button on it, is drawn with over into a transparent layer of its own, and the
layer then goes over the sky with "the usual alpha blend, the UI's colour by its alpha": `mix(scene, ui.rgb, ui.a)`.
The white panel should be a light wash over the sky; it comes out a dull grey-blue. The checks draw the picture 256 by
256 and expect, at three pixels, the colours of the menu put over the sky correctly. Fix `ui.frag`.

@output
One check fails: on the panel the pixel is 112 133 173 where 173 194 235 is expected, 0.6 of white and 0.4 of the sky
51 102 204. The button and the sky outside the menu pass.

@hint1
Lesson 44, Steps 4 and 5: what does a layer drawn with over hold, and which blend mode puts it over the scene?

@hint2
`mix(scene, ui.rgb, ui.a)` is `ui.rgb × ui.a + scene × (1 - ui.a)`, Lesson 21's `AlphaBlend`. It expects straight
colour, but the layer holds premultiplied colour: on the panel `ui.rgb` is already 0.6, white times its alpha, and
`mix` multiplies it by 0.6 again, 0.36 of white where 0.6 belongs. The button passes because its alpha is 1, and
multiplying by 1 twice changes nothing.

@answer
```
    vec4 scene = kSky;
    out_color = vec4(Over(ui, scene).rgb, 1.0);
```

The layer goes over the scene as it is, with the same premultiplied over that drew it: Lesson 21's
`PremultipliedAlpha` in a renderer. Lesson 44, Step 4 worked out the same mistake in numbers: 32 48 96 where
32 64 128 belongs.
