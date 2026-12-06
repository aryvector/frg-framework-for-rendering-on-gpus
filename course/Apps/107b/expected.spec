# Lesson 107, App B: fireflies. The target is 512 x 512 (the default); pixel (x, y) has its centre at (x + 0.5, y +
# 0.5). Seed 110, the default: 48 fireflies, three of them exactly on a pixel's centre, numbers 17, 42 and 47, at
# pixels (155, 232), (331, 320) and (231, 476). A marker is a frame of 17 x 17 pixels, 2 thick, rgb(255, 43, 214),
# around a reported pixel. The picture is frame 1, the second of 2: its markers are what the shader printed in frame 0.
# The expected colours are the reference app's on the course's GPU.
lesson L107b Debugging work the CPU never issued: fireflies
render size 512 512
shader Shaders/meadow.frag
args --frames 2

requires OpConvertUToPtr
title The shader reads the fireflies through the buffer's address
why The fireflies are in no descriptor set: the shader is pushed the buffer's address, a 64-bit number, and makes it a reference to the buffer's contents. That conversion compiles to OpConvertUToPtr.
hint Fireflies(push.fireflies): the block's name, used like a function, makes the address a reference.

pixel 155 224 rgb 255 43 214 tol 3
title The shader's printf is on: firefly 17's hot pixel is marked
why Firefly 17 sits exactly on the centre of pixel (155, 232): there the shader divides by a squared distance of 0, and its sum is no number. Nothing on the CPU knows; the shader says so itself with debugPrintfEXT, and the app marks the pixel it was told of. No marker here: the layer's debug printf was not on when the instance was made, the shader does not print, or the app does not hear it.
hint The layer reads VK_KHRONOS_VALIDATION_ENABLES when the instance is made: set it to VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT before CreateDevice. The shader prints only where its sum went wrong.

pixel 331 312 rgb 255 43 214 tol 3
title The app's messenger hears the layer's information: firefly 42's is marked
why The layer hands what a shader printed to messengers that ask for the information severity. The framework's own asks for warnings and errors only, so the app makes a second one, and reads the pixel out of each line it is given.
hint A messenger of your own on the framework's instance: severity INFO, type VALIDATION, your callback, and the app as its user data.

pixel 231 468 rgb 255 43 214 tol 3
title The last firefly is read too: firefly 47's is marked
why Firefly 47 is the last of the 48, 1504 bytes into the buffer. It is reached only if every firefly takes 32 bytes on both sides, in the app's struct and in the shader's, and the count pushed is 48.
hint std430 puts a vec3 on a multiple of 16 bytes and rounds the struct up to one: 32 bytes, the colour at byte 16.

pixel 151 228 rgb 140 182 184 tol 4
title A marker is a frame around the pixel, not a patch over it
why Inside the frame the meadow must still show: the marker says where to look, and what is there is what you look at.
hint Four thin rectangles, the top and bottom 17 wide and 2 high, the sides 2 wide and 13 high.

pixel 32 79 rgb 59 95 99 tol 4
title A firefly beside a pixel's centre is not reported
why Firefly 27 is at (32.5, 87.0): on a pixel's centre across, between two pixels down. The nearest pixels divide by 0.25, a large light and still a number. A marker here means the shader printed for what did not go wrong.
hint Print where the light added is infinite or not a number, not where it is merely bright.

pixel 485 447 rgb 140 162 100 tol 4
title The first firefly is where the address points
why Firefly 0 is at (481.75, 447.0), green-yellow, power 30. Its light four pixels to the right is this colour only if the address pushed is the buffer's, the push block is laid out as the shader reads it, and the time pushed is the frame's index.
hint The push block: the address at byte 0 (8 bytes), the count at 8, the time at 12, the guard at 16.

pixel 97 74 rgb 175 146 85 tol 4
title The forty-second firefly keeps its colour
why Firefly 41 is at (93.75, 74.25), amber, power 40. A struct of 28 bytes on the CPU against the shader's 32 puts every firefly after the first a little further out of step: by the forty-second, 164 bytes.
hint The app's Firefly: position, power, phase, colour, and four bytes unused. sizeof must be 32.
