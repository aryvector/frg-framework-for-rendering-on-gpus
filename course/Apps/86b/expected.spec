# Lesson 86, App B: the same city, counted. The target is 512 x 512 (the default). Each of the 24 buildings is drawn
# twice inside occlusion queries; frame 1 colours it by the share of its samples frame 0 saw, on the building and on
# its tile of the heat map along the bottom; conditional rendering draws a building and its tile only when a sample of
# it is seen, and blue stripes through the wall when none is. The picture is frame 1, the last of 2. The expected
# colours are the reference app's on the course's GPU.
lesson L86b Hierarchical depth and occlusion: a heat map of what is seen
render size 512 512
args --frames 2

pixel 416 484 rgb 255 242 153 tol 3
title A building in front of the wall is seen whole
why Tile 23 is the sentry box's, which stands in front of the wall: its two queries count the same, 5238 samples seen of 5238, a share of 1, the palest colour of the heat map. Another colour means the two counts differ: the first query's draw must be tested against the depth the wall left, and the sentry box is nearer than the wall.
hint Query 2b around the building drawn with the depth test, LESS, against the occluders' depth; query 2b + 1 around the same draw with no depth test.

pixel 352 388 rgb 164 70 86 tol 3
title A tower's tile shows the share above the wall
why Tile 4 is the tower's right of the gate: 3572 of its 15450 samples are seen, above the wall, a share of 0.231, which the heat map draws between violet and orange. The palest colour means the first count is the second's: the probe was not tested against the wall's depth. Violet means the share was worked out the other way up, or from another building's queries.
hint The share is the count of query 2b over the count of query 2b + 1, both read a frame later.

pixel 416 452 rgb 113 40 118 tol 3
title A tower barely above the wall is seen, faintly
why Tile 17 is the far tower's on the right: 411 of its 7528 samples show above the wall, a share of 0.055, nearly violet. It is seen, so it is drawn, and so is its tile. The board's colour here means a count of 411 was taken for hidden.
hint A building is hidden only when its count is below the threshold, 1 by default: IsVisible, of the count and the threshold.

pixel 352 484 rgb 180 79 76 tol 3
title The palace is counted against the wall alone
why Tile 22 is the palace's, behind every other building. Its probe is tested against the depth the occluders left, the wall and the ground, and no probe writes depth: 17126 of its 59670 samples are seen, a share of 0.287. A colour nearer violet means the buildings in front of it took samples from it: a probe wrote depth, and the answer came to depend on the order of the draws.
hint The two pipelines of the queries write nothing: no depth, no colour.

pixel 388 95 rgb 123 52 65 tol 3
title The tower itself is drawn in its heat
why The tower right of the gate, above the wall: its front face, its tile's colour dimmed by the light on that face. Grey here is the colour of a building no query has answered for: the counts were never read, or frame 1 did not write the colours where the shader reads them.
hint Frame k, from 1, reads the pool before it records anything, works out each building's colour, and writes the boxes again.

pixel 416 420 rgb 18 20 31 tol 3
title A hidden building's tile is not drawn
why Tile 11 is the house's behind the wall, right of the gate: none of its samples is seen, its predicate is 0, and its tile's draw is inside a condition on that predicate, so the GPU skips it and the board shows. A colour here means the tile was drawn: its draw is outside the condition, or the predicate read is another building's.
hint Each tile's draw between the conditional rendering's begin, with that building's predicate, 4 bytes on from the one before, and its end.

pixel 446 250 rgb 76 178 242 tol 3
title A hidden building is drawn as stripes
why Building 11 again, where it stands, at a pixel no other building's outline covers: no sample seen, so the condition turned round runs its stripes, with no depth test, through the wall. The wall's colour here means the stripes' draw was skipped: its condition is not inverted, or the predicate was never written from the query.
hint The stripes' draw inside a condition begun with inverted set; the predicate is the count of query 2b, copied on the GPU after the first rendering has ended.

pixel 390 201 rgb 105 102 90 tol 3
title A building that is seen has no stripes
why The tower right of the gate, below the wall's top: this pixel is the wall's, where one of the tower's stripes would be. The tower is seen above the wall, its predicate is 3572, not 0, and the inverted condition skips its stripes. A stripe here means the stripes are drawn whatever the predicate says.
hint Inverted: the draw runs only when the predicate is 0.

pixel 122 318 rgb 76 178 242 tol 3
title A hall the pyramid kept is hidden, to a query
why Building 1 is the hall App A's pyramid could not prove hidden, and kept: there this pixel is the wall's. It lies under the hall's outline and no other building's. A query counts the samples themselves: none of the hall's 8391 is seen, and here it is striped. The queries hide ten buildings where the pyramid culled six.
hint The hall's first query is round its draw tested against the occluders' depth: it counts 0, the predicate copied from it is 0, and the inverted condition runs the stripes.
