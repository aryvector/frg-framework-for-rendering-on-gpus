# Lesson 85, App B: a forest and its map. The target is 512 x 512 (the default). The picture is frame 2, the third of 3:
# autumn. The map is the 200 x 200 pixels from (304, 8): the forest's 300 x 300 units from above, a tree a dot of radius
# 5.5, about 7 pixels across; the camera stands at (404, 155) on it and looks up the picture. Seed 85: 142 of 512 trees
# kept. The expected colours are the reference app's on the course's GPU.
lesson L85b Compute frustum culling: a forest and its map
render size 512 512 compute
shader Shaders/cull.comp
args --frames 3

requires OpAtomicIAdd
title Each kept tree takes its slot atomically
why The 512 invocations run at the same time, and every one that keeps its tree adds to the same count. atomicAdd reads the count, adds one and writes it as one step, and returns the count before: a slot no other tree gets. atomicAdd compiles to OpAtomicIAdd.
hint uint slot = atomicAdd(drawCount, 1u); the count before the add is this tree's place among the commands.

pixel 428 54 rgb 240 100 42 tol 3
title A tree the camera sees is in colour on the map
why Tree 356, a maple, stands well inside the camera's wedge. The culling keeps it, so its command is among those the map draws again over the grey dots: its dot is autumn's maple. Grey here means its command was not drawn on the map, or lost to its own grey copy: the two are at the same depth, and only GREATER_OR_EQUAL lets the second through.
hint The map's third draw is the picture's vkCmdDrawIndexedIndirectCount again, after the grey trees; the depth test is VK_COMPARE_OP_GREATER_OR_EQUAL.

pixel 369 185 rgb 140 140 140 tol 3
title A tree behind the camera is grey on the map
why Tree 184 stands behind the camera. The culling leaves it out: no command draws it, and its dot stays in the culled material. Colour here means it was kept: nothing is culled, or the map's coloured trees are drawn by the CPU's own draw of all 512.
hint The coloured dots come from the commands the culling shader wrote, and from nowhere else.

pixel 392 134 rgb 240 100 42 tol 3
title A tree whose sphere reaches into the wedge is kept
why Tree 289's middle is outside the camera's left plane, in the dark part of the map, but by less than its bounding sphere's radius: part of it may be in the picture, so it must be drawn. A test of the middle alone culls it, and its dot is grey.
hint Culled when dot(plane.xyz, centre) + plane.w is less than minus the radius, not less than 0. The radius is 0.6 of the tree's height.

pixel 440 50 rgb 168 144 80 tol 3
title The map's ground is bright where the camera sees
why This point of the ground is inside all six planes of the camera's volume: the map's fragment shader leaves it as it is. Dark here means the planes the fragment shader reads are not the camera's, or the test is the wrong way round.
hint inside when dot(plane.xyz, world) + plane.w >= 0.0 for every one of the six planes.

pixel 348 144 rgb 92 79 44 tol 3
title The map's ground is dark where the camera does not see
why This point of the ground is to the camera's left, outside its left plane: the fragment shader multiplies its colour by 0.55. Bright here means the map's ground is drawn without the planes' test.
hint The land's draw on the map pushes wedge = 1; the trees' draws push 0.

pixel 270 335 rgb 197 157 41 tol 8
title The birches have turned gold
why This is a birch's crown, in the third frame: autumn. Its colours come from the table of materials, at the slot the allocator gave autumn's birch. While this frame is drawn, the app is already writing winter's colours: into other rows, because a slot given back is not handed out again while a frame may read it. Winter's grey here means the new colours were written over a row this frame reads; green, or black, that autumn's colours never reached the row its slot names; another material's colour, that the shader takes a slot's number for granted.
hint The allocator is made for 1 frame in flight; a new material's colours go into the row Acquire returned, and nowhere else.

pixel 155 320 rgb 159 52 29 tol 8
title The maples have turned red
why A maple's crown, in autumn. With the course's reference allocator, autumn's birch and maple are in each other's spring slots: a shader that assumes a slot's number draws this crown in another material's colours.
hint The vertex shader reads the slot for its use from the push constants: draw.slots[use].

pixel 385 345 rgb 31 75 43 tol 8
title A pine near the camera hides what is behind it
why This pine stands near the camera, in front of other trees, the ground and the mountains. With depth reversed, the nearer surface has the greater depth: the buffer is cleared to 0, the far plane, and a fragment is kept when its depth is greater than or equal to what is there. Another colour here means a farther surface won the pixel, or nothing was drawn at all: the buffer was cleared to 1, or the test was left as LESS.
hint Depth cleared to 0, the test VK_COMPARE_OP_GREATER_OR_EQUAL, and the projection given the far plane first.

pixel 200 440 rgb 129 111 59 tol 3
title The ground has turned with the season
why The ground's material changes once before this frame, from summer to autumn, and autumn's is in a slot that was never used before. Green here means the ground still reads its old slot; white, that winter's ground, written while this frame was drawn, went into the row this frame reads.
hint A material that changes gives its slot back and takes a new one; one whose two colours are the same as the season before's keeps its slot.

pixel 56 104 rgb 180 182 183 tol 6
title A mountain's snow is in front of its rock
why The snow is a triangle 0.03 in front of the mountain's rock, more than 400 from the camera, with the near plane at 0.1; the rock is drawn after it. In a 32-bit float buffer, standard depth gives the two the same depth there, and the rock, drawn last, takes the pixel. Reversed depth, 1 at the near plane and 0 at the far one, tells them apart, in a float buffer; in a 16-bit or a 24-bit one it does not. The rock's colour here means depth is not reversed, or was reversed after the projection, or the buffer is not D32_SFLOAT.
hint Common::Perspective(fov, aspect, kFar, kNear): the far plane where the near one goes. A D32_SFLOAT buffer, cleared to 0.
