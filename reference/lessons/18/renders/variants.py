# Lesson 18 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks each GLSL block, character for character, against the file that ran.
# Read by frgtools/traces.py 18.
NOT_CODE = {
    '#version 450': "GLSL, three blocks: Step 2's is shadertool's own vertex shader (shadertool.cpp, "
                    "default_quad_vert_viewports), which every check of this lesson draws with; Step 9's declarations "
                    "ran with the answer's main in turn/variants.py (14 of 14, 3 of 3); Step 9's answer is "
                    "shaders/step-9.frag, run by the simulation, turn/variants.py and claims.py",
    'viewport i:        corner = (i × W/2, 0),    size = (W/2, H)':
        "a formula in maths notation, not code: traces.cpp byhand_step7_mechanism works it at pixel (200, 100), and "
        "turn/variants.out's probe measured it",
    'shadertool.bat --file yours.frag --check shader-specs/lesson18.spec --verbose':
        "commands for the terminal; claims.py section 2 runs both as printed, with the answer "
        "as yours.frag: 14 of 14 and 3 of 3",
}
