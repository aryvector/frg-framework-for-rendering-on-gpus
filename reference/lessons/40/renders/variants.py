# Lesson 40 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at `void main()`.
# This file is the page's NOT_CODE list for frgtools/traces.py 40; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    '#version 450':
        "GLSL: Step 8's declarations, the answer shaders/step-11.frag up to `void main()` (and renders/head.glsl, which "
        "measure40.py draws with), compiled and checked by the simulation (5 of 5), by renders/commands.py (all three "
        "specs) and by turn/variants.py",
    'void main()':
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (5 of 5), by "
        "renders/commands.py (5 of 5, 1 of 1, 1 of 1) and by turn/variants.py with each mistake made in it "
        "(variants.out); measure40.py draws the same lines (make.out)",
    'T, B     =  two directions at right angles to N and to each other':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step9_model and "
        "byhand_step10_questions work it with the page's numbers",
    'shadertool.bat --file yours.frag --check shader-specs/lesson40.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson40-low.spec --verbose':
        "commands for the terminal: renders/commands.py types both lines as printed in a course-shaped folder "
        "(commands.out)",
}
