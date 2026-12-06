# Lesson 70, App A: twin-queue clouds. The target is 512 x 512 (the default); three frames run, and the third, frame 2,
# is captured: its clouds are those of time 0.7 (speed 0.35 a frame). The expected colours are the reference app's on
# the course's GPU.
lesson L70a Async compute and its hazards: twin-queue clouds
render size 512 512 compute
shader Shaders/clouds.comp
args --frames 3

requires OpImageWrite
title The clouds are written as a storage image
why The compute side's one way to give the clouds' image its texels is imageStore, which compiles to OpImageWrite. Without it the image is never written, and the sky reads whatever it held.
hint imageStore(clouds, the texel, vec4 of the density three times and 1). The image is declared at set 0, binding 0, rgba8, writeonly image2D.

pixel 60 480 rgb 25 38 65 tol 2
title The sky reaches the target
why Pixel (60, 480) is the sea, below the horizon, 25, 38, 65. The sky is drawn into an image of the app's own; only the frame's own submission puts it on the target, with a blit. Black means nothing was blitted.
hint In the frame's command buffer: the sky image from COLOR_ATTACHMENT_OPTIMAL to TRANSFER_SRC_OPTIMAL, the target from UNDEFINED to TRANSFER_DST_OPTIMAL, vkCmdBlitImage of the whole image, then the target to FinalLayout().

pixel 60 20 rgb 202 191 194 tol 3
title A cloud covers the top left
why Pixel (60, 20) is under a thick cloud, 202, 191, 194. The cloud reaches the sky only through the clouds' image: the compute side writes it, and the sky samples it where its ray meets the cloud layer. The plain sky's blue here means the sky read no cloud: none was written, or it reads another place.
hint The density is five octaves of value noise, from 4 cells across to 64, each half as strong as the one before, starting at 0.5. The sky samples at d.xz / d.y x 0.45 + (0.3, 0.1), with a sampler that repeats.

pixel 148 60 rgb 62 88 156 tol 3
title The clouds are this frame's
why At frame 2 the clouds are those of time 0.7, and pixel (148, 60) looks through a gap in them at the blue sky, 62, 88, 156. The clouds of time 0, frame 0's, cover it with white. White here means the compute side made the clouds of another time than the frame's.
hint Push the time, speed x frame.Index(), before each frame's dispatch; the noise's third coordinate is the time plus 7 x the octave.
