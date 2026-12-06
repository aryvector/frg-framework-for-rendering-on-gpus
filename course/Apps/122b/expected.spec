# Lesson 122, App B: hills, lakes and broken cloud. The picture is 640 x 360 (the args line). The camera stands above
# the near hill, looking along -z; the sun is low on the left, a little beyond the hills; the cloud layer is at height
# 10. The expected colours are the reference app's on the course's GPU, stored as the sRGB curve encodes the light.
lesson L122b Intersection shaders: hills under broken cloud
render size 640 360
shader Shaders/terrain.rint
methods rint
args --width 640 --height 360

requires OpReportIntersectionKHR
title The ground's intersection shader reports what it found
why The march finds where the ray first goes under the ground, but nothing is hit until reportIntersectionEXT hands that distance on. Without the call no ray ever meets the ground.
hint reportIntersectionEXT(t, 0u) once the point is found and the normal written.

pixel 300 15 rgb 146 175 221 tol 4
title The sky through a gap in the clouds
why The cloud layer is one plane; the gaps are the any-hit shader's: it ignores every candidate where the cloud is thin, and the ray goes on to the sky. That needs the layer's geometry not opaque, the camera's ray not opaque, an any hit in the cloud's hit group, and ignoreIntersectionEXT, not terminateRayEXT.
hint The cloud's geometry without VK_GEOMETRY_OPAQUE_BIT_KHR; gl_RayFlagsNoneEXT; ignore where Thickness is below kCover.

pixel 440 20 rgb 231 234 240 tol 4
title A cloud
why Where the cloud is thick, the any hit keeps the candidate, and the closest-hit shader colours it by the hit kind the cloud's intersection shader reported, 1: a cloud, not ground.
hint reportIntersectionEXT(t, 1u) in cloud.rint; the closest hit tells the two apart by gl_HitKindEXT.

pixel 560 290 rgb 108 141 94 tol 4
title The ground in the sun
why Nothing stands between this point and the sun, neither a hill nor a cloud: its shadow ray goes on through the gap, meets nothing, and the shadow miss shader sets the payload to 1. A shadow ray traced opaque never sees the gaps.
hint The shadow ray: gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT, miss index 1, payload location 1; shadow.rmiss writes 1.0.

pixel 560 220 rgb 91 104 121 tol 4
title Under a cloud: its shadow
why A cloud stands between this point and the sun. The shadow ray's any hit keeps the candidate there, the ray ends with no miss shader run, and the 0 set before the trace stays: sky light only.
hint sunSeen = 0.0 before the shadow ray.

pixel 350 300 rgb 81 106 128 tol 4
title A lake
why The lakes are the ground at its lowest, height -1.2. A tile's box must reach down to them: a ray that never enters a box is never handed to the intersection shader, and goes on to the sky.
hint Each box from just below the lakes, kWater - 0.05, to just above the tile's highest point.

pixel 236 102 rgb 167 178 191 tol 4
title A summit
why A box must hold the whole of its tile's ground: one only as high as the tile's corners cuts the hills off where they rise above it, and the sky shows instead.
hint The box's top: the highest of 33 x 33 samples of the tile, plus kMargin.

pixel 114 138 rgb 125 142 139 tol 4
title A far hill, behind the near ones
why The march starts where the ray enters the box, not at the camera: from the camera, its 96 steps run out before it reaches a far box, and the far hills come out full of holes.
hint enter = the largest of the three slabs' entries and gl_RayTminEXT.

pixel 296 231 rgb 103 129 103 tol 4
title Sunlit ground, not shadowed by itself
why The shadow ray starts on the ground: from the point itself, its own march finds the ground at once, and the slope in the sun comes out speckled with shadow. Lifted a little along the normal, it starts above it.
hint The shadow ray's origin: point + normal x kLift.
