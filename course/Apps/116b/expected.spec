# Lesson 116, App B: a compacted asteroid belt. The target is 512 x 512 (the default). The eye is at (0, 1.7, 5.6) and
# looks at the moon; the bars are over the bottom left. The expected colours are the reference app's on the course's
# GPU, where a compacted structure is exactly as large as it was built (the bars' checks hold while a
# compacted size is between 3 and 108 hundredths of the size as built: checked on this GPU only).
lesson L116b Build, update, compaction: a compacted asteroid belt
render size 512 512 compute
shader Shaders/asteroids.comp

requires OpRayQueryGetIntersectionPrimitiveIndexKHR
title The shader asks which triangle the ray struck
why The normal is the struck triangle's own: its three corners are found by its primitive index, three indices from the start of the rock's index buffer, read by address. It compiles to OpRayQueryGetIntersectionPrimitiveIndexKHR. A normal guessed from the hit point's direction from the rock's centre never asks for it: measured so, stage 3 stops here (Lesson 116, Step 6).
hint Ask the committed intersection for its primitive index; the triangle's indices start at three times it.

pixel 232 291 rgb 185 173 142 tol 8
title The moon is lit face by face, by its own triangles
why This pixel is on one face of the moon, which is rock 2's mesh, nine tenths as large. Its normal comes from that face's three corners, read through rock 2's buffer addresses in the push constants. Read through rock 0's addresses, with the points read as std430's 16-byte vec3s in place of the 12 bytes the CPU wrote, or with the first index taken at the primitive index instead of three times it, the corners are other points and this face's shade is wrong (all measured, Lesson 116, Step 6).
hint The points' block is declared scalar: a vec3 there is 12 bytes, as glm::vec3 is on the CPU. The moon's custom index is 3, its mesh rock 2's.

pixel 373 466 rgb 157 142 127 tol 8
title A rock of the first kind, at the front of the belt
why This pixel is on a face of a rock of kind 0, the coarsest mesh, grey-brown, near the front of the belt. Its place comes from the belt's draws in the README's order, its colour from its custom index, its shade from its own triangle's corners: with the points read as std430, or the first index not three times the primitive index, this pixel came out nearly black (measured, Lesson 116, Step 6).
hint Rock i of the belt is kind i % 3: its custom index and its bottom level both.

pixel 359 399 rgb 175 102 73 tol 8
title A rock of the second kind, lit by its own corners
why This pixel is on a face of a rock of kind 1, red-brown. Its corners are read through rock 1's addresses: through rock 0's, the shade is another point's, and this pixel came out dark (measured, Lesson 116, Step 6).
hint Push each rock's two addresses at its own place in the push constants: points[k] and indices[k] for rock k.

pixel 160 485 rgb 255 148 31 tol 3
title The compacted size of all three was asked for, and came back
why This pixel is at the foot of the fourth orange bar: the three compacted sizes added up, as a share of the three sizes as built. It is orange whenever that share is more than 3 hundredths: on the course's GPU the share is 1, and a compacted structure is expected to be far more than 3 hundredths of the one it was copied from (the specification does not promise it; only the course's GPU was measured). With the shares never put in the push constants, every share is 0, no orange bar is drawn and this pixel is the panel's colour (measured, Lesson 116, Step 6).
hint The bars are the push constants' kept: compacted bytes divided by built bytes, for rocks 0, 1, 2 and all three.

pixel 80 380 rgb 13 13 20 tol 3
title Rock 1's share is its own compacted size over its own built size
why This pixel is in the second pair's orange column, 108 pixels above the base, 8 above the top of the grey bar of the size as built: a compacted structure is expected to be no larger than the one it was copied from (on the course's GPU it is exactly as large; the specification does not promise it), so rock 1's share is at most 1 and its orange bar does not reach here. With every share divided by rock 0's built size, rock 1's share was 4.5 and its bar reached it (measured, Lesson 116, Step 6).
hint For rock k: compactedBytes_[k] over rocks_[k].built.bytes, each from the same rock.
