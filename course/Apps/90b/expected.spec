# Lesson 90, App B: a meadow in the wind. The target is 512 x 512 (the default); the picture is frame 10, the last of
# 11, one second after frame 0. The field is 320 x 256 plots of half a metre, numbered row by row from the north; the
# camera stands at the middle of the south edge and looks north. The map in the top left corner shows every second plot
# each way, one pixel each, from (16, 16): plot (column, row) is the pixel (16 + column / 2, 16 + row / 2). The expected
# colours and ranges are the reference app's on the course's GPU.
lesson L90b Mesh and task shaders: a meadow in the wind
render size 512 512
shader Shaders/meadow.mesh
methods mesh
args --frames 11

requires OpSetMeshOutputsEXT
title The mesh shader says how many vertices and triangles it makes
why A mesh workgroup's output is whatever it declares with SetMeshOutputsEXT, which compiles to OpSetMeshOutputsEXT: so many vertices, so many triangles, then their positions and their vertex numbers. A mesh shader that never calls it makes nothing, whatever it writes afterwards.
hint SetMeshOutputsEXT, once, before the first vertex is written, with the vertices and the triangles this workgroup makes: the blades' share, the ground's and the map cell's.

pixel 96 143 rgb 255 237 102 tol 2
title The plot at the camera's feet has the finest level of detail
why This is the map's pixel for plot (160, 254), under two metres from the camera: level 0, rgb(255, 237, 102). It is also plot number 81 440, and the app trusts one axis of a launch with 65 535 task workgroups at most: the launch has two rows of 40 960, and this plot is in the second. A task shader that takes gl_WorkGroupID.x alone as its plot's number never reaches it.
hint The plot's number is the workgroup's place in the launch on both axes: x, plus y times the width of a row. Level 0 is for a plot whose middle is under 8 m from the camera, over the ground.

pixel 96 127 rgb 115 217 89 tol 2
title A plot 18 metres away has the second level
why Plot (160, 222): its middle is 17.75 m from the camera, between 8 and 24, so level 1, rgb(115, 217, 89): half the blades, each of two pieces. If this pixel has level 0's colour, the task shader does not use the distance.
hint The level from the distance: under 8 m, 0; under 24 m, 1; under 56 m, 2; else 3.

pixel 96 105 rgb 36 128 66 tol 2
title A plot 40 metres away has the third level
why Plot (160, 178): 39.75 m, between 24 and 56, so level 2, rgb(36, 128, 66): a quarter of the blades, each one triangle.
hint The same ladder of distances: 8, 24, 56.

pixel 96 55 rgb 26 56 51 tol 2
title Past 56 metres a plot is its ground alone
why Plot (160, 78): 89.75 m away. No blade this far is as wide as a pixel, so the plot is level 3, rgb(26, 56, 51): one mesh workgroup, which makes the square of ground and no grass.
hint Level 3 launches one mesh workgroup, and that workgroup makes 0 blades.

pixel 26 136 rgb 158 199 235 tol 2
title A plot outside the view launches nothing
why Plot (20, 240) is 70 m to the west of the camera, far outside the picture. Its task workgroup launches no mesh workgroup, so nothing draws its pixel of the map, and the sky shows: rgb(158, 199, 235). Lit, the task shader is making plots nobody can see.
hint A plot whose sphere does not reach into the view launches 0 mesh workgroups.

region 0 416 512 512 spread 0.03 0.20
title The near meadow is made of blades
why The bottom fifth of the picture is the grass nearest the camera: dark roots and light tips side by side, so its pixels scatter (0.107 here; 0.057 in still air). The ground alone is one flat colour and scatters by 0.0002.
hint Each mesh workgroup makes 16 blades: for each, 2 vertices a piece and one at the tip, the colour from kRoot at the ground to the tip's.

region 0 464 512 512 mean 0.27 0.38
title The nearest plots have all their blades, bent by the wind
why The nearest plots are level 0: four mesh workgroups, 64 blades, which hide most of the dark ground, and the gust lights their tips: a mean of 0.323 here. One workgroup a plot whatever its level leaves the ground showing between 16 blades, and still air leaves the tips dark.
hint The task shader launches 4, 2 or 1 mesh workgroups for levels 0, 1 and 2; workgroup g makes blades 16 g to 16 g + 15.

region 64 272 256 320 mean 0.40 0.52
title By frame 10 the gust has crossed to the left of the meadow
why The gust is a wave that travels with the wind, half a wave a second, and frame 10 is one second after frame 0: where this part of the meadow was calm and dark at frame 0 (a mean of 0.30), it is bent and lit now (0.46). The time comes from the uniform buffer, which the app writes every frame: written once, in Setup, the shader sees time 0 for ever.
hint Each frame, before recording, the frame's time goes into the block and the whole block into the buffer again. In the shader the gust is a wave of the blade's place along the wind, and the time, times pi, comes off its angle.
