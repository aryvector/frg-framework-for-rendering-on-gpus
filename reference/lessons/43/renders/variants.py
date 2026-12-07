# Lesson 43 (a shader lesson): its page blocks are GLSL, formulas and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at `void main()`.
# This file is the page's NOT_CODE list for frgtools/traces.py 43; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'depth = f / (f - n) - f n / ((f - n) d)        a constant plus a constant over d: a + b / d':
        "a formula, not code: traces.cpp byhand_step1_depth works it at the near and far planes, and measure43.py "
        "computes it in float32 (make.out 1-9)",
    'shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder, and compares "
        "mine.png with the picture the checks read (commands.out)",
    'half    standard where x < 0.5, reversed from x = 0.5 on':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step9_model and "
        "byhand_step10_questions work it with the page's numbers",
    '#version 450':
        "GLSL: Step 11's declarations, the answer shaders/step-11.frag up to `void main()` (and renders/head.glsl, which "
        "measure43.py draws with), compiled and checked by the simulation (6 of 6), by renders/commands.py and by "
        "turn/variants.py",
    'void main()':
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (6 of 6), by "
        "renders/commands.py (6 of 6) and by turn/variants.py with each mistake made in it (variants.out); "
        "measure43.py draws the same lines (make.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson43.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
