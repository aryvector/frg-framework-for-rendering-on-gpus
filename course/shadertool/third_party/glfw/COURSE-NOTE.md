# GLFW 3.4, bundled

The source of GLFW 3.4 (https://www.glfw.org), under its zlib licence — see LICENSE.md.
Trimmed to what the library needs: no documentation, examples or tests.

shadertool uses an installed GLFW when CMake finds one, and builds this copy otherwise.
Windows has no system GLFW, so this is what makes shadertool build there.
