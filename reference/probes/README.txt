Standalone Vulkan probes that measured claims the lessons make about validation.
  probe.cpp  upload + read in one command buffer: ok | noorder | nobarrier | unwritten  [core]
             (Lessons 26 and 31)
  swap.cpp   headless surface: what maxImageCount reports, and the naive clamp  [naive]
             (Lesson 36)
  depth.cpp  depth test on with no depth format (Lesson 21)
  big.comp   a 64 x 32 workgroup, over a 1024 limit (Lesson 55; run with shadertool --compute)
  v0.vert + f1.frag  a location written that is not the one read (Lesson 3)
Build: with cl, the Vulkan SDK's headers and vulkan-1.lib, as meshlaunch/ProbeMeshLaunch.bat builds its probe; compile shaders with glslangValidator -V.
