# Lesson 97, App A: a tray of gems deferred two ways. The target is 512 x 512 (the default); each pipeline's targets
# are 256 x 256, 4 samples a pixel. The left column, x 0 to 255, is the G-buffer's; the right, x 256 to 511, the
# visibility buffer's. In each column, y 0 to 255 is the tray lit from what the first pass stored, and y 256 to 511 is
# what it stored (sample 0's normal, or sample 0's id, as a colour) with the bar of its bytes a pixel at y 480 to 495.
# Target pixel (x, y) of a column shows the targets' texel (x mod 256, y mod 256). The expected colours are the
# reference app's on the course's GPU.
lesson L97a Bandwidth compared with a G-buffer: a tray of gems, deferred two ways
render size 512 512

pixel 34 163 rgb 16 42 117 tol 2
title The G-buffer's normal keeps its sign
why This facet of the blue gem faces left, up and towards the camera: its normal's x is below 0. Lit from that normal it is 16 42 117. A normal target that cannot hold a negative number (RGBA8 UNORM stores -0.5 as 0) turns the facet towards the light, and it is drawn far brighter.
hint The normal's components run from -1 to 1. Which of your two G-buffer formats keeps a negative number as it is?

pixel 215 174 rgb 91 230 237 tol 2
title The lighting reads the albedo and the normal from their own targets
why The turquoise gem's table. gbuffer.frag writes the albedo to location 0 and the normal to location 1, the order of the first pass's two colour attachments, and lighting.frag reads the albedo at binding 0 and the normal at binding 1. With the two the other way round the table is lit as if its colour were its normal: blue.
hint Follow one facet's albedo: gbuffer.frag's output location, the attachment with that index, the image, the binding it is written to, the name lighting.frag reads there.

pixel 290 163 rgb 16 42 117 tol 2
title The resolve finds the triangle's own facet
why The same facet of the blue gem, through the visibility buffer: the id at this pixel, less the 1 the first pass added, is the triangle's place in the facets. Read at the id itself, the table gives the next triangle's facet, which here faces another way: nearly black.
hint vis.frag wrote the triangle's number plus 1. What must resolve.frag take off before it looks the facet up?

pixel 471 174 rgb 91 230 237 tol 2
title An id is the triangle's number plus 1
why The turquoise gem's table again, through the visibility buffer. The resolve takes 1 off every id. If the first pass wrote the number as it is, the resolve lands one triangle early: here on a facet that faces away from the light.
hint gl_PrimitiveID counts the draw's triangles from 0, and 0 is kept for "nothing here".

pixel 2 2 rgb 9 5 18 tol 1
title Where no gem is, the G-buffer's column is velvet
why No triangle covers this pixel: every sample of the normal target still holds the 0 it was cleared to. A normal shorter than 0.5 means nothing was drawn, and the pixel is the velvet, (0.035, 0.020, 0.070). Lit all the same, a normal of 0 has no direction to light: GLSL leaves normalize of a zero vector undefined, and on the course's GPU the pixel comes out black.
hint Before lighting a sample, look at how long its normal is.

pixel 258 2 rgb 9 5 18 tol 1
title Where no gem is, the visibility buffer's column is velvet
why No triangle covers this pixel: every sample's id is the 0 it was cleared to, and the resolve draws the velvet. Without the test it looks up facet 0 - 1, far outside the buffer; what such a read returns is not defined, and on the course's GPU it came out black.
hint An id of 0 is "nothing here": test for it before taking the 1 off.

pixel 193 183 rgb 53 158 164 tol 8
title Every sample is lit, then the lit colours are averaged
why This pixel lies across an edge of the turquoise gem: two of its four samples are on the bright table, two on a dark facet below it. Lighting each sample and averaging gives the mean of the two lit colours, 53 158 164. Averaging the two normals first and lighting once gives a third surface's colour, darker (25 135 144 on the course's GPU); lighting one sample alone gives one side's colour, no blend at all.
hint The loop runs over the samples; what it adds up is colours that have already been lit.

pixel 449 183 rgb 54 158 164 tol 8
title The resolve lights every sample's triangle
why The same pixel through the visibility buffer: its four samples hold two different ids. Each sample's triangle is looked up and lit, and the four colours averaged: the same blend as the G-buffer's. Sample 0 alone gives the table's colour, 91 230 237, and the edge is as jagged as with one sample a pixel.
hint texelFetch of a multisampled target takes the sample's number as its third argument.

pixel 322 450 rgb 161 5 8 tol 1
title An id is never averaged
why The lower half shows what is stored. This pixel lies across the edge between two triangles; its samples hold two ids. Shown is sample 0's id, as its own colour, 161 5 8: one of the two triangles that are there. The mean of the ids is the number of some other triangle, and gives its colour.
hint An id is a name, not an amount. Which one sample's id do you show?

pixel 144 426 rgb 156 20 189 tol 2
title Under the G-buffer's column: its normals
why The lower half of the left column shows sample 0's normal as a colour, each component moved from -1..1 to 0..1. This pixel is on a lower facet of the diamond, whose normal is about (0.22, -0.84, 0.48): it faces down and towards the camera, and is shown as 156 20 189. With the two outputs of gbuffer.frag the other way round the diamond's albedo is shown here instead, a pale grey.
hint colour = normal x 0.5 + 0.5, where the normal is at least 0.5 long.

pixel 476 342 rgb 133 0 21 tol 1
title Under the visibility buffer's column: its ids, a colour each
why The lower half of the right column shows sample 0's id through IdColour, the README's function: the id multiplied by 2654435761, and three bytes of the product. The triangle at this pixel gives 133 0 21. An id that is the triangle's number without the 1 gives the colour of the id before it.
hint IdColour takes the id as the first pass wrote it: the number plus 1, not the facet's place.

pixel 190 488 rgb 250 204 76 tol 2
title The G-buffer's bar counts 12 bytes a sample, four times
why The bar is 4 pixels a byte: 12 bytes a sample (the albedo's 4 and the normal's 8) are 48 pixels, and 4 samples reach x = 8 + 192. This pixel is in the fourth sample's part. A normal of 4 bytes ends the bar at 8 + 128; one sample's bytes alone end it at 8 + 48.
hint bytesPerSample is the sum of the two formats' bytes a texel; samples is the count the targets were made with.

pixel 204 488 rgb 26 26 36 tol 2
title The G-buffer's bar stops at 48 bytes
why Past x = 8 + 192 the bar is over and the track shows, 26 26 36. Counted are the targets the two pipelines differ in; the depth target is the same for both and is left out. With its 4 bytes a sample counted in, the bar fills the whole track.
hint Which targets does the G-buffer have that the visibility buffer has not?

pixel 320 488 rgb 89 217 242 tol 2
title The visibility buffer's bar counts 4 bytes a sample, four times
why One id of 4 bytes a sample is 16 pixels, and 4 samples reach x = 264 + 64. This pixel is in the fourth sample's part. With one sample's bytes alone the bar ends at 264 + 16.
hint A multisampled target stores every sample: its bytes a pixel are its bytes a texel times the sample count.

pixel 332 488 rgb 26 26 36 tol 2
title The visibility buffer's bar stops at 16 bytes
why Past x = 264 + 64 the track shows: the visibility buffer is a third of the G-buffer, 16 bytes a pixel against 48. Counted as the G-buffer is, 12 bytes a sample, the bar runs on to 264 + 192.
hint The right column's bytes are the id target's alone.

pixel 130 50 rgb 155 98 19 tol 2
title The targets are half the output's size
why Each column is 256 pixels wide and shows its targets texel for pixel, so the targets are 256 x 256 for a 512 x 512 output: half its width and half its height. This pixel is on the amber gem. With targets the output's whole size, the tray is drawn twice as large, and the left column's draw, as wide as its targets, covers the whole picture with it: no lower half, no bars, and velvet here.
hint ResolveExtent of a size relative to the output, and the scale that makes two columns of the width.

pixel 171 104 rgb 165 179 194 tol 2
title The nearer gem hides the farther, in the G-buffer
why Here the red gem's edge lies behind the diamond. The first pass tests depth, so the diamond's facet, nearer, is what the pixel keeps: 165 179 194. Without the test the pixel keeps whichever triangle was drawn last, the red gem's.
hint The gems are drawn in the README's order, not from the back: the depth test, LESS, with depth writes on.

pixel 427 104 rgb 165 179 194 tol 2
title The nearer gem hides the farther, in the visibility buffer
why The same pixel through the visibility buffer: the id it keeps must be the nearest triangle's, the diamond's. Both first passes test depth alike.
hint Both first passes share one depth target, cleared by each.
