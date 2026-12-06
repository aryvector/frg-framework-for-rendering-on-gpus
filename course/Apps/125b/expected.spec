# Lesson 125, App B: five balls on a polished floor of black and white tiles. The picture is 640 x 400 (the args line).
# The red ball at the left, the gold one in front, the green one far behind, the blue one at the right and the small
# white one at the lower right; the floor mirrors them and the sky, more as it is seen at a slant. The expected colours
# are the reference app's on the course's GPU, stored as they are (the target is UNORM).
lesson L125b Ray queries from a fragment shader: balls on a polished floor
render size 640 400
shader Shaders/floor.frag
args --width 640 --height 400

requires OpRayQueryProceedKHR
title It asks a ray query what the floor mirrors
why The floor's fragment shader finds what it mirrors itself, with a ray query along the reflected direction: rayQueryProceedEXT runs the traversal, and nothing is found until it does.
hint rayQueryInitializeEXT from the fragment's world position along reflect(-V, n), then rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title It reads the ball's colour from the instance hit
why Each ball's instance carries its colour in its custom index, 0xRRGGBB. The ray query says which instance it committed, and the shader reads the colour there: nothing else tells the floor which ball it mirrors.
hint rayQueryGetIntersectionInstanceCustomIndexEXT(q, true), then the three bytes: red the highest.

pixel 212 294 rgb 44 27 27 tol 6
title The red ball, mirrored in a black tile
why The ray leaves the floor along the eye's ray mirrored about the normal, meets the red ball, and brings back its colour, lit as the ball itself is lit, a share of it by Schlick's term. The ray the wrong way, the colour's bytes read in the wrong order, or the ball's normal not from its centre, and this reflection is another colour.
hint reflect(-V, n), V from the point to the eye; the colour (c >> 16) & 0xFF red, (c >> 8) & 0xFF green, c & 0xFF blue; the normal from the ball's centre, the fourth column of its object-to-world matrix.

pixel 299 236 rgb 25 51 31 tol 6
title The green ball, far behind, mirrored too
why The green ball stands far behind the tiles that mirror it: a reflection ray with a short tmax ends before it reaches the ball, and the sky shows instead (measured with a tmax of 2).
hint The reflection ray's tmax: 100, past everything in the scene.

pixel 60 207 rgb 65 74 89 tol 6
title A far black tile mirrors the sky
why Seen at a slant, a polished floor mirrors much more than seen from above: Schlick's term rises from 0.04 square on towards 1 at a glancing angle. Without it, or with the angle to the sun in place of the angle to the eye, the far tiles stay as dark as the near ones.
hint F = F0 + (1 - F0)(1 - n · V)^5, with V towards the eye and n the floor's mapped normal.

pixel 298 252 rgb 159 163 168 tol 6
title A white tile gives up the light it mirrors
why What a surface mirrors is taken from what it scatters: the tile's own colour is multiplied by 1 - F. Added on top, the far white tiles shine brighter than white.
hint The floor's colour: its own colour lit, times (1 - F), plus what it mirrors, times F.

pixel 265 273 rgb 184 200 220 tol 6
title A tile's far bevel mirrors the horizon
why The far edge of each tile leans away from the eye, past the eye's line of sight: Schlick's cosine is kept at 0, so F is 1 and the bevel is all mirror, and the mirrored ray points below the horizon, where the sky has the horizon's colour. Its normal comes from the normal map, turned into the world by the tile's frame: T where u grows, B where v grows, N up.
hint B = cross(N, T), turned round when it does not point the way v grows (Lesson 33); n = normalize(mat3(T, B, N) times the map's normal).

pixel 586 270 rgb 14 16 22 tol 6
title A tile's near bevel faces the eye, dark
why The near edge of each tile leans towards the eye: seen less at a slant than the flat tile, it mirrors less, and the black tile shows. With B the wrong way round, or the bevels leaning in, the near and far edges change places.
hint The map leans each bevel out towards the tile's edge; B by the frame's handedness.

pixel 199 299 rgb 70 75 83 tol 6
title A side bevel, along the tile, leaning sideways
why The bevels along the tile's sides lean towards u, along T. With T and B swapped, they lean towards the eye and away, and the sides mirror what the near and far edges should.
hint The frame's columns in order: mat3(T, B, N), the map's x along T, its y along B, its z along N.
