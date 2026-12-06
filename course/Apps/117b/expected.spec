# Lesson 117, App B: a city and its drones. The target is 512 x 512 (the default). RunApps runs 12 frames and captures
# the last, frame 11: the drones as frame 11 has them, and frame 10's as a trail. The expected colours are the reference
# app's on the course's GPU.
lesson L117b When build cost dominates: a city and its drones
render size 512 512 compute
shader Shaders/skyline.comp
args --frames 12

requires OpRayQueryProceedKHR
title The shader walks each ray through the top levels
why A ray query does nothing until it is walked: rayQueryProceedEXT is the walk, through a top level and the bottom levels under it. It compiles to OpRayQueryProceedKHR. Measured with no query walked: stage 3 stops here (Lesson 117, Step 6).
hint Start each query with rayQueryInitializeEXT, then call rayQueryProceedEXT until it returns false.

requires OpRayQueryGetIntersectionInstanceCustomIndexKHR
title The shader colours by the instance's custom index
why A tower's colour and a drone's are their records' custom index, which the shader asks of the committed hit with rayQueryGetIntersectionInstanceCustomIndexEXT, compiled to OpRayQueryGetIntersectionInstanceCustomIndexKHR. Measured with the instance's index among the records in its place: stage 3 stops here (Lesson 117, Step 6).
hint rayQueryGetIntersectionInstanceCustomIndexEXT(query, true) is the committed hit's custom index.

pixel 210 203 rgb 171 123 96 tol 6
title A tower takes its colour from its custom index
why This pixel is on the roof of a tower whose record has custom index 2, brick. With the towers' custom index left 0, every tower is the first colour, rgb(186, 180, 162) here (measured, Lesson 117, Step 6).
hint Set each tower's AsInstanceDesc::customIndex to its colour, 0 to 3, from PlanCity.

pixel 252 255 rgb 44 48 46 tol 4
title The street between the towers is open
why This pixel is the ground of a street between two rows of towers. Each tower is the unit cube scaled to its width and height, then stood where it is. Towers never scaled, scaled after they are moved, or with the transform copied row by row: something other than the street is here (measured, Lesson 117, Step 6).
hint translate x scale, read from the right: scale the cube first, then move it; copy the matrix column by column.

pixel 302 292 rgb 218 179 22 tol 8
title A drone is where frame 11 puts it
why This pixel is on the yellow drone, number 3, as frame 11 has it. Its top level is rebuilt every frame from records written for that frame. Built only in Setup, built from records written into the other slot's buffer, or traced with the other slot's set, the drone is elsewhere and this pixel is a tower's wall, rgb(92, 101, 118) (measured, Lesson 117, Step 6).
hint Every frame: write this frame's records into this frame's slot, rebuild its top level, then trace with this slot's set.

pixel 268 296 rgb 140 130 69 tol 8
title The last frame's drone shows as a trail
why This pixel is where drone 3 was in frame 10, laid faintly over the roof behind it. The trail is the other slot's top level, built in the last frame and left as it was. With a ring of one slot, the trail lies under the drone; with slot 0 used for every frame, the trail stays where frame 0 put the drones, since the other slot is never built again. Either way none is here: the wall, rgb(73, 87, 107) (measured, Lesson 117, Step 6).
hint Frame f builds slot SlotFor(f) and traces the other slot as the last frame's: two top levels, never the same one.

pixel 234 295 rgb 186 180 162 tol 6
title Two frames back, nothing is left
why Drone 3 was here in frame 9: two frames back, so neither the drone nor its trail is here now, only a roof. With the frame's records written into the other slot's buffer, the slot built holds the last frame's records, and the other slot, the trail, those of two frames before: that drone shows here as the trail (measured, Lesson 117, Step 6).
hint Write the records into the slot you build: the same SlotFor(f) for both.

pixel 179 123 rgb 120 115 104 tol 6
title A drone behind a tower is hidden by it
why Drone 2 is behind this tower in frame 11. The drones' query reaches only as far as the city's hit: a drone farther away is never committed. With the drones' query reaching as far as the city's, and its hit drawn, the blue drone shows through the tower, rgb(54, 119, 216) (measured, Lesson 117, Step 6).
hint Start the drones' query with the city's hit distance as its greatest distance.
