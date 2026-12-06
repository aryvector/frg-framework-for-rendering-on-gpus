# Lesson 29 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is, character for character, the answer file
# shaders/step-12.frag that ran (the simulation in sim/, turn/variants.py, renders/claims.py), split before its main.
# This file is the page's NOT_CODE list for frgtools/traces.py 29; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    '#version 450':
        "GLSL: Step 9's given lines, shaders/step-12.frag up to its main (the declarations and FloorUv), compiled and drawn "
        "by the simulation, turn/variants.py and renders/claims.py; FloorUv is also renders/floor.glsl, which measure29.py "
        "draws with",
    'x = uv × (w, h)                 the position, in texels of level 0':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step10_level and byhand_step11 "
        "work it at the pixels the page names",
    'void main()':
        "GLSL: the rest of the answer shaders/step-12.frag, checked by the simulation (16 of 16), by claims.py (16 of 16 "
        "and 1 of 1, with and without the push-constant block), and by turn/variants.py with each mistake made in it",
    'shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose':
        "commands for the terminal (claims.py types them into a command prompt as printed, and the simulation and "
        "turn/variants.py run the same checks through shadertool.bat on the answer)",
}
