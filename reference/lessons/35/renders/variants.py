# Lesson 35 (a shader lesson): its page blocks are GLSL, a formula and a shell command, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two Step 12 blocks are, character for character, the answer
# file shaders/step-12.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at
# `void main()`, and that Step 1's two lines are Lesson 09's answer. This file is the page's NOT_CODE list for
# frgtools/traces.py 35; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'float specular = pow(max(0.0, dot(N, H)), 32.0);':
        "GLSL: two lines of Lesson 09's answer, shaders/step-9.frag of Lesson 09 (its comments and indent left out), "
        "which Lesson 09's simulation ran; traces.cpp byhand_blocks_are_the_files finds both lines in that file",
    'f      = albedo / π  +  kSpecular × (s + 8) / (8π) × max(0, N · H)^s':
        "maths notation, not code: the answer's main computes it (byhand_blocks_are_the_files finds each piece in "
        "shaders/step-12.frag), and byhand_step11_questions works it with the page's numbers",
    '#version 450':
        "GLSL: Step 12's declarations, the answer shaders/step-12.frag up to `void main()` and renders/head.glsl, "
        "compiled and checked by the simulation (4 of 4), by renders/commands.py and by turn/variants.py",
    'void main()':
        "GLSL: Step 12's answer, the rest of shaders/step-12.frag, checked by the simulation (4 of 4), by "
        "renders/commands.py (4 of 4) and by turn/variants.py with each mistake made in it (variants.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson35.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
