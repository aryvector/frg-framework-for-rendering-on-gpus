# fixit.spec - given. Lesson 38's plane at time 0 with the light at (0, 1, -3), and Lesson 38's constants. The colours
# are the lesson's model, measured on the course's GPU (Lesson 38, Step 7).
lesson L38 The floor shines too much
render size 256 256 time 0.0 geometry plane light 0 1 -3

pixel 126 117 rgb 140 106 96 tol 8
title The glare grows towards a glancing angle
why In the glare, where the light from beyond the plane comes back towards the eye. Schlick's F belongs to the angle at which the light meets the parts of the floor that send it to the eye: the angle between H and V. With dot(N, V), the cosine of the angle between the floor's normal and the eye, F is 0.23 here instead of 0.16, and this pixel is 21 brighter in its channel furthest off.
hint Lesson 38, Step 3: which parts of the floor send the light to the eye, and at what angle does the light meet them?

pixel 142 117 rgb 124 89 79 tol 8
title What the glare sends back, the diffuse does not
why Beside the glare's peak. The split between the lobe and the diffuse is right; the share F that decides it comes from the wrong angle, and the pixel is 18 brighter.
hint The two parts are weighted correctly by F and 1 - F: look at what F is computed from.

pixel 84 117 rgb 86 50 41 tol 8
title The diffuse keeps its colour
why Away from the glare, the diffuse times (1 - F). Here the wrong angle moves this pixel by only 5, within the tolerance.
hint This one passes: it says the weighting itself is right.

requires GLSL.Pow
title The shader uses pow
why The lobe and Schlick's term are both pows. This check cannot tell them apart: it would pass on the lobe's pow alone.
hint pow(max(dot(N, H), 0.0), kShininess) for the lobe, and pow(1.0 - max(dot(H, V), 0.0), 5.0) in Schlick's term.
