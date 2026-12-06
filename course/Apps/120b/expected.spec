# Lesson 120, App B: a ring of eight pillars on a chequered floor, seen from its middle, the camera turned 20 degrees
# to the right (the args line). The picture is 768 x 384: the left half, 384 x 384, is the pinhole's view, 70 degrees
# across; the right half the fisheye's, a circle of radius 192 centred on (576, 192), 200 degrees across. The expected
# colours are the reference app's on the course's GPU.
lesson L120b Ray generation and miss: a pinhole and a fisheye
render size 768 384
shader Shaders/lens.rgen
methods rgen
args --width 768 --height 384 --yaw 20

requires GLSL.Sin
title The fisheye's ray leans out by the sine of its angle
why An equidistant fisheye turns each ray from the view's centre by an angle in proportion to how far its pixel is from the circle's centre: the ray's part across the view is the sine of that angle.
hint direction = cos(theta) forward + sin(theta) (the unit vector towards the pixel, in right and up).

requires GLSL.Cos
title and keeps the cosine of it forward
why The ray's part along the view's centre is the cosine of its angle: at 90 degrees it is 0, a ray straight out to the side; past 90, the ray looks behind the camera.
hint theta = r times fisheyeHalf, with r the pixel's distance from the circle's centre, 0 to 1.

pixel 92 200 rgb 226 110 177 tol 4
title The pinhole sees the pillar ahead, 20 degrees to the left
why The camera is turned 20 degrees to the right by --yaw 20, which reaches the shader only through the uniform block: the pillar straight ahead of the ring is then 20 degrees to the left of the view's centre, at x 92. It is custom index 8.
hint The block's forward and right come from the yaw; the shader reads them at set 0, binding 2.

pixel 320 200 rgb 150 98 219 tol 4
title The pinhole sees the next pillar, 25 degrees to the right, in its own colour
why The second pillar stored is 45 degrees to the right of the ring's front, 25 degrees right of the view's centre. Its colour comes from its custom index, 7, not from where it is stored: it is instance 2 of the top level.
hint gl_InstanceCustomIndexEXT, not gl_InstanceID.

pixel 230 370 rgb 216 217 207 tol 4
title The floor near the camera's feet
why The ray through this pixel goes down 33 degrees from the eye, 1.5 above the floor, and meets a light square: the eye's height and the camera's turn are both the block's.
hint The block in std140: each vec3 on 16 bytes, the float after it in its last 4.

pixel 710 192 rgb 75 120 230 tol 4
title The fisheye sees 70 degrees to the right, where the pinhole cannot
why This pixel is 0.70 of the radius from the circle's centre, so its ray is 70 degrees right of the view's centre: the pillar 90 degrees right of the ring's front, custom index 6.
hint theta = r times half of 200 degrees, in radians.

pixel 451 192 rgb 226 77 79 tol 4
title and 65 degrees to the left
why 0.65 of the radius to the left: 65 degrees left of the centre, the pillar 45 degrees left of the ring's front, custom index 1.
hint The unit vector towards the pixel: q / r, its y turned up.

pixel 576 350 rgb 71 76 84 tol 4
title Below the fisheye's centre, the floor
why This pixel is 0.83 of the radius below the circle's centre: its ray points 82 degrees down from the view's centre, at the floor, 1.5 below the eye, and meets a dark square. Launch y runs down the picture and the world's up runs up: a fisheye that does not turn y over looks 82 degrees up here, into the sky.
hint The direction across is around.x right - around.y up: the same minus as the pinhole's.

pixel 767 0 rgb 0 0 0 tol 0
title Outside the fisheye's circle, no ray
why A pixel farther than the radius from the circle's centre has no direction in an equidistant fisheye: the shader stores black there and traces nothing.
hint r > 1: store (0, 0, 0, 1) and return before traceRayEXT.
