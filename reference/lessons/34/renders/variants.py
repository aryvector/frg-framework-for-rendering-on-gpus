# Lesson 34 (a shader lesson): its page blocks are GLSL, two formulas and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-12.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at its kSteps line.
# This file is the page's NOT_CODE list for frgtools/traces.py 34; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'along = Vt.xy / max(Vt.z, 0.05) × kScale':
        "maths notation, not code: the answer's main computes it (its `along` line), and traces.cpp byhand_step5_one "
        "works it with the page's numbers",
    'V       = camera − point, made unit length':
        "maths notation, not code: each line is a line of the answer's main, which traces.cpp byhand_step10_whole "
        "finds in shaders/step-12.frag",
    '#version 450':
        "GLSL: Step 12's declarations, the answer shaders/step-12.frag up to its kSteps line (renders/head.glsl, which "
        "measure34.py compiles into every render), checked by the simulation (10 of 10), by renders/commands.py (all "
        "three specs) and by turn/variants.py",
    'const int kSteps = 32;       // how many heights the ray is tested at, from 1 down to 0':
        "GLSL: Step 12's answer, the rest of shaders/step-12.frag, checked by the simulation (10 of 10), by "
        "renders/commands.py (10 of 10, 2 of 2, 1 of 1) and by turn/variants.py with each mistake made in it "
        "(variants.out); its frame is renders/frame.glsl, which measure34.py draws (make.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson34.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson34-plane.spec --verbose':
        "commands for the terminal: renders/commands.py types both lines as printed in a course-shaped folder "
        "(commands.out)",
}
