# Lesson 62, App A: subgroup sparkle. The sky: 8 x 7 tiles of 64 x 64 pixels, each 8 x 8 cells of 8 x 8 pixels; the legend is the last 64 rows. Tile (3, 2) has its corner at (192, 128); its brightest star, 0.803, is in its cell (7, 5).
lesson L62a Subgroups as a technique: subgroup sparkle
render size 512 512 compute
shader Shaders/sparkle.comp

requires OpGroupNonUniformFMax
title Each subgroup finds its brightest in one operation
why subgroupMax gives every lane of a subgroup the largest of their values, and compiles to OpGroupNonUniformFMax for a float: one operation, where Lesson 58's tree takes six rounds and six barriers for 64 values.
hint The extension GL_KHR_shader_subgroup_arithmetic, required; then subgroupMax of the lane's brightness, where every lane of the subgroup reaches it, before any if.

requires OpGroupNonUniformElect
title One lane of each subgroup writes its subgroup's brightest
why Every lane of a subgroup holds the same maximum, but only one of them may write it into shared memory: two lanes writing one place with nothing ordering the writes is a data race, even when they write the same value (Lesson 62, Step 6). subgroupElect picks one lane, and compiles to OpGroupNonUniformElect.
hint if (subgroupElect()), then the subgroup's maximum into maxima at gl_SubgroupID.

requires OpGroupNonUniformAny
title The subgroups vote
why subgroupAny asks every lane of a subgroup one question and gives all of them the answer: is the tile's brightest star in this subgroup? It compiles to OpGroupNonUniformAny, from GL_KHR_shader_subgroup_vote.
hint The extension GL_KHR_shader_subgroup_vote, required; then subgroupAny of "my brightness is the tile's brightest", where every lane reaches it.

requires OpControlBarrier
title Shared memory is read after a barrier
why Each subgroup's maximum is written by one lane and read by every lane of the tile, and each round of the tree reads what the round before wrote: a barrier between the writes and the reads, reached by every lane of the group.
hint barrier() after the if that writes the maxima, before the loop that reads them; and at the end of every round of the tree, outside its if.

pixel 251 171 rgb 255 255 255 tol 0
title The brightest star of a tile sparkles
why This is the middle of cell (7, 5) of tile (3, 2), where the tile's brightest star is, 0.803: white where a lane's brightness equals the tile's brightest. The tile's brightest is the largest of all 64 values, whatever the size of the subgroups, so this pixel is white on every GPU.
hint Each subgroup's subgroupMax, one lane of each into shared memory, a barrier, then the largest of the gl_NumSubgroups maxima. A lane sparkles when its brightness equals that exactly.

pixel 243 179 rgb 139 161 227 tol 3
title Only the brightest star of a tile sparkles
why This is the middle of cell (6, 6) of tile (3, 2), the tile's second brightest star, 0.754, and the brightest of its row of cells: a plain star. White means each lane was compared with its own subgroup's brightest, not the tile's: on this GPU a row of 8 cells is a subgroup, so every row's brightest sparkled.
hint Compare with the tile's brightest, the one read from all the subgroups' maxima after the barrier.

pixel 193 137 rgb 22 37 90 tol 2
title The tile glows with its brightest star
why Every cell of a tile is lit by the tile's brightest: the night, 0.02, 0.03, 0.08, plus the glow, 0.10, 0.18, 0.42, times the brightest squared; here 0.803 in tile (3, 2), at a cell of its row 1. Darker means the tile's brightest came from fewer than all its subgroups: its own subgroup's alone (0.349 for row 1), or a count of subgroups written in.
hint Read every subgroup's maximum, gl_NumSubgroups of them, after the barrier: never a count worked out from a size.

pixel 241 175 rgb 242 179 51 tol 2
title The subgroup that holds the brightest star is underlined
why The bottom row of pixels of each cell of the subgroup that voted yes is gold. This is cell (6, 5) of tile (3, 2), beside the brightest star's: on a GPU whose subgroups are 2 lanes wide or more (8 here), the two are in one subgroup, places 46 and 47 of the tile. Not gold means the vote was not taken by the whole subgroup: inside an if, only the lanes that reach it vote.
hint subgroupAny of the comparison, where every lane of the subgroup reaches it; then gold in the cell's last row of pixels when the answer is yes.

region 0 0 512 1 mean 0 0.01
title The tree agrees with the subgroups, along the top
why Each tile also finds its brightest Lesson 58's way, a tree over its 64 values in shared memory, and draws its edge red when the two answers differ, black when they agree. This is the top edge of the top row of tiles, all eight: black, so every one agreed.
hint Lesson 58's tree with max in place of the sum: strides 32, 16, 8, 4, 2, 1; the lanes below the stride keep the larger of their entry and the one a stride further on; a barrier at the end of every round, outside the if.

region 0 0 1 448 mean 0 0.01
title The tree agrees with the subgroups, down the left
why The left edge of the left column of tiles, all seven: black where the tree's brightest equals the subgroups', red where it does not.
hint The tree reads what the round before wrote: a barrier in every round. The first stride is half the group, 32.

pixel 300 455 rgb 15 61 26 tol 1
title The shader's subgroups are a size the device said it may use
why The legend is green when gl_SubgroupSize lies between the minSubgroupSize and maxSubgroupSize the app read from the device and pushed to the shader (8 and 8 here), red when it does not. Both stay 0, and the legend red, when VkPhysicalDeviceSubgroupSizeControlProperties is not in the chain the device fills.
hint Chain VkPhysicalDeviceSubgroupProperties and VkPhysicalDeviceSubgroupSizeControlProperties behind VkPhysicalDeviceProperties2 (LinkExtensionStructs), call vkGetPhysicalDeviceProperties2, and push the two sizes.
