# Lesson 38 (a shader lesson): its page blocks are GLSL, formulas and a shell command, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at `void main()`.
# This file is the page's NOT_CODE list for frgtools/traces.py 38; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s':
        "maths notation, not code: Lesson 35's model as its Step 7 writes it (traces.cpp checks the two lines are "
        "there); measure38.py draws it as \"Lesson 35\" (make.out)",
    'F = F0 + (1 − F0) × (1 − cos θ)⁵':
        "maths notation, not code: measure38.py works it at each angle (make.out lines 1-3), and traces.cpp "
        "byhand_step2_schlick works the same row again",
    '#version 450':
        "GLSL: Step 8's declarations, the answer shaders/step-11.frag up to `void main()` (and renders/head.glsl), "
        "compiled and checked by the simulation (4 of 4), by renders/commands.py and by turn/variants.py",
    'F       =  F0 + (1 − F0) × (1 − max(0, H · V))⁵':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step9_model and "
        "byhand_step10_questions work it with the page's numbers",
    'void main()':
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (4 of 4), by "
        "renders/commands.py (4 of 4) and by turn/variants.py with each mistake made in it (variants.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson38.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
