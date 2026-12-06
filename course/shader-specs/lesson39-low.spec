# Lesson 39 — the same model on shadertool's low-poly sphere (6 rings, 12 sectors), the light at (4, 2, 0), as Lesson 09
# draws it for the same reason: between its vertices the blended normal is up to 6.5 per cent short, and a lobe as
# narrow as GGX's at roughness 0.4 shows it. Measured on the course's software GPU (Lesson 39's turn/variants.out);
# a correct shader moved by a quarter of a pixel, or its colour stored rounded either way, stays within 2 levels of
# the colour below.
lesson T39 A microfacet BRDF, on the low-poly sphere
render size 256 256 time 0.0 geometry sphere-low light 4 2 0

pixel 170 107 rgb 141 119 114 tol 8
title On the low-poly sphere, the highlight is where the facets put it
why At the top of the highlight on a sphere of few triangles: the normal blended between two vertices is shorter than 1, and the highlight, built from N.H and from the cosines in G and in the division, comes out far too dark there without normalising it: (58, 38, 32), 83 off.
hint The rasteriser blends the three corners' normals, and a blend of unit vectors pointing different ways is shorter than 1 (Lesson 09, Step 4). What must every direction be before its dot products are cosines?
