# Lesson 40 — the same model and surroundings on shadertool's low-poly sphere (6 rings, 12 sectors), as Lesson 09 draws
# it for the same reason: between its vertices the blended normal is up to 6.5 per cent short. Measured on the course's
# software GPU (Lesson 40's turn/variants.out): a correct shader built round another frame, with its slices started at
# 0 or with its colour stored rounded either way stays within 2 levels of the colour below, and with its sample moved
# a quarter or a sixteenth of a pixel (dFdxFine and dFdyFine times the offset, to first order), within 1.
lesson T40 Image-based lighting, on the low-poly sphere
render size 256 256 time 0.0 geometry sphere-low cubemap env_px.png,env_nx.png,env_py.png,env_ny.png,env_pz.png,env_nz.png

pixel 81 159 rgb 61 45 43 tol 8
title On the low-poly sphere, the mirror and F follow the normalised normal
why Low on the left of the sphere, between vertices: reflect bounces the eye's ray about N and F takes N.V, and both assume N is unit length. With the blended normal used as it is, this pixel is (95, 92, 109), 66 off.
hint The rasteriser blends the three corners' normals, and a blend of unit vectors pointing different ways is shorter than 1 (Lesson 09, Step 4). What does reflect assume about the normal it is given?
