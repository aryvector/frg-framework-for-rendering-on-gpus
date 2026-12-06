# fixit.spec - given. The triangle's material is its first vertex's, 5: orange everywhere it covers.
lesson L03 A material nobody chose
render size 64 64 time 0.0 geometry quad

pixel 6 6 rgb 255 128 0 tol 6
title Near the first vertex, the brick's orange
why The first vertex says material 5.

pixel 52 6 rgb 255 128 0 tol 6
title Near the second vertex, still orange
why One triangle, one material: the first vertex's.

pixel 6 52 rgb 255 128 0 tol 6
title Near the third vertex, still orange
why One triangle, one material: the first vertex's.

pixel 22 22 rgb 255 128 0 tol 6
title In the middle, still orange
why No pixel of this triangle may show a material between 5 and 7.
