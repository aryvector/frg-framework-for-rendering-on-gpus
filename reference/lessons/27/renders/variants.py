# Lesson 27 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is, character for character, the answer file
# shaders/step-12.frag that ran (the simulation in sim/, renders/measure27.py, renders/claims.py, turn/variants.py).
# This file is the page's NOT_CODE list for frgtools/traces.py 27; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    '#version 450':
        "GLSL: Step 9's declarations, the start of the answer shaders/step-12.frag up to its first comment, compiled and "
        "drawn by the simulation, measure27.py and turn/variants.py",
    'uv      = v_uv × 3 − 1 − u_time                the coordinate (Step 9)':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step10_wrap and byhand_step11 "
        "work it at the pixels the page names",
    '// i mod n, from 0 to n - 1 for any i. Every % is on uint: GLSL leaves % undefined when an operand is negative.':
        "GLSL: the rest of the answer shaders/step-12.frag (Repeat, MirroredRepeat, main), checked by the simulation "
        "(16 of 16), by turn/variants.py with each mistake made in it (variants.out), and by measure27.py (make.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson27.spec --verbose':
        "commands for the terminal (the simulation and turn/variants.py run the same checks through shadertool.bat on "
        "the answer)",
}
