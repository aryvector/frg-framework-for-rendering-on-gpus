# fixit.spec - given. Lesson 43's picture, 512 by 256, near 0.1 and far 1000. The colours are the lesson's, measured on
# the course's GPU (Lesson 43, Step 7).
lesson L43 Reverse-Z in one line
render size 512 256 time 0.0 geometry quad

pixel 244 216 rgb 0 0 0 tol 8
title Far away, standard depth cannot tell them apart
why The left half is standard depth, and far away a separation of about 1e-7 is too small for it.
hint This one passes: the left half is right.

pixel 456 180 rgb 255 255 255 tol 8
title Reversed, a separation of 1e-6 is told apart
why Reversed depth puts the far plane at 0, where floats are close together, and tells these two surfaces apart, by at least 10 float steps. 1 - z, taken after standard depth was rounded near 1, cannot.
hint Lesson 43, Step 5: where must the small numbers come from?

pixel 40 60 rgb 255 255 255 tol 8
title Near, and far apart, both tell them apart
why Near the camera and with a separation of about 0.2 per cent, any depth mapping gives two different values.
hint This one passes.

requires OpFDiv
title Depth comes from a division
why Perspective depth is a constant plus a constant over the distance.
hint This one passes.
