# Lesson 121, App B: a golf ball on the green. The picture is 640 x 480 (the args line). The ball, a sphere of 224
# triangles, radius 1, stands at (0, 1, -4.5); the sun is to the left, above and behind the camera, and the ball's
# shadow falls to the right of it, away from the camera. The expected colours are the reference app's on the course's
# GPU, stored as the sRGB curve encodes the light.
lesson L121b Closest hit and any hit: a golf ball on the green
render size 640 480
shader Shaders/surface.rchit
methods rchit
args --width 640 --height 480

requires BuiltIn.PrimitiveId
title The closest hit finds the triangle it hit
why A closest-hit shader is handed which triangle of the geometry the ray hit, gl_PrimitiveID, and the weights of its corners, not the corners themselves: their indices are 3 gl_PrimitiveID, 3 gl_PrimitiveID + 1 and + 2 of the index buffer.
hint indices[3u x uint(gl_PrimitiveID) + k] for corner k, then 8 floats of that vertex.

requires GLSL.Cross
title The tangent frame's B is square to N and T
why The normal map's y is along B, which must be at right angles to both N and T: cross(N, T), or its opposite, as the frame's handedness says (Lesson 33).
hint B = cross(N, T), turned round where it points against the way v grows (dP/dv).

pixel 248 332 rgb 182 185 185 tol 4
title Between the dimples, the ball is round, not cut into faces
why Here the ray hits the middle of a triangle, between dimples. Its three corners' normals blended by the hit's weights turn smoothly from triangle to triangle; the triangle's own flat normal, from the cross product of its edges, is the same over the whole face, and this pixel comes out darker.
hint n = normalize(normal0 x (1 - bary.x - bary.y) + normal1 x bary.x + normal2 x bary.y).

pixel 284 300 rgb 196 198 196 tol 4
title Each corner's normal has its own weight
why bary.x and bary.y are the weights of the triangle's corners 1 and 2; corner 0's is what is left. Given to the wrong corners, the normals and the texture coordinates are blended wrongly, and the ball's light and its dimples break up along the triangles.
hint w = (1 - bary.x - bary.y, bary.x, bary.y), for corners 0, 1 and 2.

pixel 332 280 rgb 191 193 192 tol 4
title The normal is turned into the world
why The ball's vertices are in its own space, and its instance is tipped 30 degrees and turned 20: a normal used as the vertex buffer gives it points the wrong way in the world, and the ball is lit from the wrong side.
hint mat3(gl_ObjectToWorldEXT) turns the normal and the two edge directions into the world.

pixel 317 277 rgb 152 157 162 tol 4
title A dimple's upper wall, turned from the sun
why The sun is above and to the left: in a cup, the upper and left walls face down and right, away from it. Only a tangent frame that follows the surface, with B the way v grows, tilts the map's normal that way.
hint shading = normalize(T x m.x + B x m.y + N x m.z), where m is the dimple's normal in tangent space.

pixel 317 302 rgb 221 220 216 tol 4
title The same dimple's lower wall, facing the sun
why The lower wall of the cup faces up, towards the sun, and is the brightest part of the dimple. With B the wrong way, or the map's normal used as if it were in the world, the two walls swap or both go flat.
hint The frame: T is dP/du made square to N; B is cross(N, T), turned round where it points against dP/dv.

pixel 208 336 rgb 113 123 134 tol 4
title A dimple low on the ball, its wall turned right away from the sun
why In this dimple, on the ball's lower left, the wall tilts so far from the sun that only the sky lights it: kBallColour times kSkyLight. Each of T, B and the map's x and y must be the right one: with B the wrong way, the map's y the other way, or u and v swapped in the frame, the tilt points elsewhere and the wall catches the sun.
hint T from dP/du, B from cross(N, T) turned the way dP/dv points; the map's x along T and its y along B.

pixel 268 400 rgb 45 81 40 tol 3
title The ball's shadow on the green
why This point of the green has the ball between it and the sun: its shadow ray meets the ball, no miss shader runs, and the 0 the closest-hit shader set before tracing stays.
hint sunSeen = 0.0 before the shadow ray; the shadow ray skips closest-hit shaders, and its miss shader is the second record of the miss region, miss index 1.

pixel 40 440 rgb 81 133 59 tol 3
title The green in the sun
why Nothing stands between this point and the sun: the shadow ray meets nothing, the shadow miss shader sets the payload to 1, and the green gets the sun's light.
hint The shadow ray: miss index 1, payload location 1, and shadow.rmiss writes 1.0 into it.
