# Lesson 14 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is, character for character, a file that ran:
# the colleague's shader is renders/slow.frag (make.py, recheck.py, claims.py, turn/variants.py), and the declarations
# and main of Step 10 are the answer shaders/step-10.frag (the simulation, recheck.py, claims.py, turn/variants.py).
# This file is the page's NOT_CODE list for frgtools/traces.py 14; turn/variants.py is the answer's mistakes.
NOT_CODE = {
    'shadertool.bat --file yours.frag --headless --size 1024 1024 --frames 20 --bench':
        "a command for the terminal (claims.py runs it through cmd with the answer as yours.frag, and make.py the "
        "same flags on each shader, make.out)",
    '#version 450':
        "GLSL: the colleague's renders/slow.frag whole (Step 7), and the declarations of the answer shaders/step-10.frag "
        "(Step 10), both rendered and checked by make.py, recheck.py, claims.py and turn/variants.py",
    'shadertool.bat --file lessons/renders/14/slow.frag --headless --size 1024 1024 --frames 20 --bench':
        "a command for the terminal (claims.py runs it through cmd from a folder laid out as the course's)",
    'shadertool.bat --file lessons/renders/14/slow.frag --check shader-specs/lesson14.spec --verbose':
        "a command for the terminal (claims.py runs it through cmd: 9 of 10 passing, the floor check failing)",
    'g        = uv × 8 - 0.5                     the pixel, in grid units':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step8_symbols works its table "
        "at pixel (42, 12)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson14.spec --verbose':
        "a command for the terminal (claims.py runs it through cmd with the answer: 10 of 10 passing); Step 11's "
        "second line is the --bench command above",
    'void main()':
        "GLSL: the main of the answer shaders/step-10.frag, checked by the simulation (sim/) and, with each mistake "
        "made in it, by turn/variants.py (variants.out)",
}
