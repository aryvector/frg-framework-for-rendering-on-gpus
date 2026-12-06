# Lesson 85, App A: an asteroid belt. The target is 512 x 512 (the default). The scene is the 480 rows from the top; the
# tally is the 32 rows under it: a bar from (0, 488), 16 pixels high, one pixel long for each rock the culling kept. The
# picture is frame 1, the second of 2: the count must start again from 0 every frame. Seed 85: 236 of 512 rocks kept.
# The expected colours are the reference app's on the course's GPU.
lesson L85a Compute frustum culling: an asteroid belt
render size 512 512 compute
shader Shaders/cull.comp
args --frames 2

requires OpAtomicIAdd
title Each kept rock takes its slot atomically
why The 512 invocations run at the same time, and every one that keeps its rock adds to the same count. atomicAdd reads the count, adds one and writes it as one step, and returns the count before: a slot no other rock gets. A read and then a write lets two invocations read the same count: one command is lost, and the count is one short. atomicAdd compiles to OpAtomicIAdd.
hint uint slot = atomicAdd(drawCount, 1u); the count before the add is this rock's place among the commands.

pixel 102 88 rgb 196 106 74 tol 8
title The rock drifting past the lens is drawn
why Rock 0 is 1.45 from the eye and 0.14 in radius: all of it is nearer than the near plane, 2 away. With depth clamp on, the rasteriser does not clip at the near plane: the rock is drawn, at depth 0. The colour of space here means it was clipped away, because the pipeline does not clamp depth, or culled, because the culling tests a near plane that the rasteriser no longer has.
hint SetDepthClamp(true) on the rocks' pipeline, with the device's depthClamp feature; and five planes in the culling, not six: no near plane.

pixel 215 74 rgb 59 89 109 tol 8
title A rock across the near plane is drawn whole
why Rock 1's centre is on the near plane. Without depth clamp its nearer part is clipped away, and this pixel, at its middle, is the colour of space. With depth clamp it is drawn whole. The same pixel fails when a block is drawn with another mesh's vertices or indices: rock 1 is a block.
hint Depth clamp is a setting of the pipeline, and a feature the device must be asked for.

pixel 358 465 rgb 92 105 114 tol 8
title A rock half below the picture is still drawn
why Rock 400's centre is 14 rows below the scene's last row, outside the bottom plane, and its sphere is 57 pixels in radius: its top is in the picture, where this pixel is. A test of the centre alone culls it. The sphere is culled only when its centre is more than its radius outside a plane.
hint Culled when dot(plane.xyz, centre) + plane.w is less than minus the radius, not less than 0.

pixel 262 428 rgb 176 154 126 tol 8
title Each command draws its own rock
why Rock 476 is a boulder near the bottom of the picture. Its command's first instance is its number, 476, and the vertex shader reads the table of rocks at gl_InstanceIndex. A command that carries its slot instead draws whichever rock has that number, somewhere else, and this pixel is the colour of space.
hint The command's last value, firstInstance, is the rock's number, gl_GlobalInvocationID.x, not the slot atomicAdd returned.

pixel 112 284 rgb 140 122 100 tol 8
title A block is drawn from the block's place in the pool
why Rock 314 is a block: the pool's second mesh. Its command names that mesh by three numbers: 36 indices, starting where the block's indices start in the index buffer, each added to where the block's vertices start in the vertex buffer. With a first index or a vertex offset of 0 it is drawn from the boulder's data, and this pixel is the colour of space.
hint Command(shape.indexCount, 1u, shape.firstIndex, shape.vertexOffset, rock), with shapes[rock.shape] read from the buffer the app filled as it built the pool.

pixel 46 256 rgb 104 96 86 tol 8
title The picture has the viewport's shape
why Rock 284 is near the left edge. The scene is drawn through a viewport 512 pixels wide and 480 high, so the projection's aspect is 512 / 480. With the target's own aspect, 1, everything is drawn wider and this rock is pushed off to the left; through the whole target's viewport everything is drawn taller, and it moves down. Either way this pixel is the colour of space.
hint The viewport and the scissor of the scene: 512 x 480 from (0, 0). The aspect given to Common::Perspective: 512.f / 480.f.

pixel 324 198 rgb 75 55 35 tol 10
title The planet hides the rocks behind it
why This pixel is on the planet, where a rock of the belt's far side would be drawn. The depth test keeps the nearer of the two, the planet, whatever the order of the draws: and the rocks' order is the order in which the invocations took their slots, which nothing fixes. A rock's colour here means there is no depth test, or no planet: the planet's own draw has a first instance other than 512, and draws the planet's mesh as some rock.
hint SetDepthTest(true, VK_COMPARE_OP_LESS) and SetDepthWrite(true), a D32_SFLOAT depth buffer cleared to 1; the planet is object 512.

pixel 235 496 rgb 255 176 0 tol 3
title The tally counts all 236 rocks
why The bar is one pixel long for each rock the culling kept, and this is its 236th pixel. The strip's colour here means fewer were kept: a rock that is partly in the picture was culled, or some rocks were never tested.
hint The sphere, not the centre; five planes, each divided by the length of its normal; 512 rocks in 8 groups of 64.

pixel 236 496 rgb 32 36 44 tol 3
title The tally counts no more than 236
why This is where a 237th rock would be. This is the second frame: a count that is not set back to 0 before each dispatch is twice as long. It is also too long when a culled rock still takes a slot, when a plane is left out, and when nothing is culled at all.
hint Each frame, before the dispatch: vkCmdFillBuffer of the count's 4 bytes with 0. In the shader: return before atomicAdd for a rock that is culled.
