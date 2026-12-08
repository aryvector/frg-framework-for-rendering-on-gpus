# Lesson 68: the page blocks that are not run, and what cl says. Read by frgtools/traces.py 68. The lesson's answer is
# two apps, so its mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no
# wrong version of the engine is described, so there are no variants here.

NOT_CODE = {
    'RunApps.bat 68': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

# What cl says, with TestEngine.bat's flags (/W3), as traces.py compiles each snippet.
COMPILES = [
    # Step 16's By hand: the C++ Stroke without its two unused floats is 40 bytes, and the answer's static_assert stops
    # the build (the answer's own line, Painter.cpp)
    ('stroke_without_pad',
     '#include <glm/glm.hpp>\n'
     'struct Stroke { glm::vec2 from; glm::vec2 to; glm::vec4 colour; float bend; float width; };\n'
     'static_assert(sizeof(Stroke) == 48u, "Stroke must be the shader\'s 48-byte std430 struct");\n',
     'error', 'error C2338: static assertion failed: \'Stroke must be the shader\'s 48-byte std430 struct\''),
    # the same struct with them: 48 bytes, the build goes on
    ('stroke_with_pad',
     '#include <glm/glm.hpp>\n'
     'struct Stroke { glm::vec2 from; glm::vec2 to; glm::vec4 colour; float bend; float width; float unused[2]; };\n'
     'static_assert(sizeof(Stroke) == 48u, "Stroke must be the shader\'s 48-byte std430 struct");\n'
     'struct Vertex { glm::vec2 position; glm::vec2 brush; glm::vec4 colour; };\n'
     'static_assert(sizeof(Vertex) == 32u, "Vertex must be the shader\'s 32-byte std430 struct");\n',
     'ok', ''),
]
