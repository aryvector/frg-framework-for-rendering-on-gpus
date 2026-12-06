# Lesson 150, App A: a room open at the front, lit by one square lamp under its ceiling, 768 x 256, three panels of
# the same view: the lamp's light alone; plus one bounce with no reuse; plus one bounce reused from last frame and from
# three neighbours. The 16th frame is captured. The expected values are the reference app's on the course's GPU; every
# mistake named was measured (Lesson 150, Step 6).
lesson L150a ReSTIR for indirect light: the room
render size 768 256 compute
args --width 768 --height 256 --frames 16

region 572 5 712 25 spread 0 0.045
title Reuse quiets the ceiling
why The ceiling gets only light that bounced: in the right panel each pixel's bounce is combined with last frame's reservoir and three neighbours', and the ceiling spreads by 0.0334. With no temporal reuse it spreads by 0.1007; with no spatial reuse, 0.0552; with the Jacobian upside down, 0.0511 (measured, Lesson 150, Step 6).
hint Combine the fresh reservoir with last frame's in pass 0, then the pixel's own with 3 neighbours' in pass 1, each neighbour's weight times J.

region 572 5 712 25 mean 0.235 0.26
title Reuse keeps the ceiling's brightness
why Reuse changes which point a pixel keeps and how much W weighs it, not how bright the ceiling is on average: 0.2460. With the combined count not summed it is black, 0.0000; with a bounce that meets no wall not counted, 0.3013; with an offer that adds 1 to the count, 0.1238 (measured, Lesson 150, Step 6).
hint The fresh reservoir counts 1 whatever the bounce met; an offer only adds the weight; a combine adds the other's count after its offer.

region 316 5 456 25 spread 0.12 1
title Without reuse the middle panel stays grainy
why The middle panel is the comparison: one bounce a frame and nothing reused, the ceiling spreads by 0.1718. Shaded with the reused reservoir it spreads by 0.0302 (measured, Lesson 150, Step 6).
hint The middle panel shades the fresh reservoir, the one made from this frame's bounce alone.

region 316 5 456 25 mean 0.15 0.19
title Each of the bounce point's two samples weighed by the balance heuristic
why The light leaving a bounce's point is found twice, from a point on the lamp and from a cosine-weighted direction, and each is weighed by its pdf over the sum of both: the middle panel's ceiling averages 0.1681. With each weighed by the other's share it is 0.0362; with the lamp's pdf per unit of area, not per solid angle, 0.3064 (measured, Lesson 150, Step 6).
hint pdfLamp = d^2 / (cos at the lamp x area), pdfCosine = cos / pi; the lamp's sample is weighed by pdfLamp / (pdfLamp + pdfCosine), the direction's by pdfCosine / (pdfLamp + pdfCosine).

region 727 60 762 200 mean 0.27 0.29
title The bounce point's light is counted once
why The green wall in the right panel is lit by the lamp and by light bounced off the room: 0.2788. With both of the bounce point's samples counted in full, its light is counted twice over, and the wall comes out 0.3005 (measured, Lesson 150, Step 6). The middle panel hardly shows it: there the extra light comes as a few bright specks, each cut to white.
hint Each of the two samples is multiplied by its weight, and the two weights add up to 1.

region 100 215 200 245 mean 0.42 0.47
title The lamp's own light on the floor
why The left panel is the lamp's light alone, Lesson 146's way: 8 points on the lamp, one kept, one shadow ray. The floor in front averages 0.4442. With a point weighed by its target alone, not its target over its pdf, 0.8341; with W the sum over the target alone, without the count, 0.9884 (measured, Lesson 150, Step 6).
hint A point's weight is its target x the lamp's area (its pdf is 1 / area); W = sum / (count x target kept).

region 40 160 58 205 mean 0 0.03
title The box casts its shadow
why Left of the box the floor is hidden from the lamp: 0.0100. With no shadow ray for the point kept, the shadow is gone, 0.2044 (measured, Lesson 150, Step 6).
hint Trace one ray from the floor point towards the point kept, stopping just short of it; the light counts only if it meets nothing.

region 642 60 692 100 mean 0.41 0.45
title A stored reservoir counts at most 20 candidates
why Each frame a reservoir takes in last frame's and three neighbours', so its count can grow fourfold a frame; cut to 20 before it is stored, the back wall in the right panel averages 0.4306. Without the cap it came out 0.5220 (measured, Lesson 150, Step 6).
hint Cut the count to at most 20 after Finalize, before the reservoir is stored in this frame's part.
