# Lesson 33 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-12.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at `void main()`.
# This file is the page's NOT_CODE list for frgtools/traces.py 33; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    '#version 450':
        "GLSL: Step 12's declarations, the answer shaders/step-12.frag up to `void main()`, compiled and checked by the "
        "simulation (7 of 7), by renders/commands.py (both specs) and by turn/variants.py",
    'void main()':
        "GLSL: Step 12's answer, the rest of shaders/step-12.frag, checked by the simulation (7 of 7), by "
        "renders/commands.py (7 of 7 and 5 of 5) and by turn/variants.py with each mistake made in it (variants.out); "
        "its frame is renders/tbn.glsl, which measure33.py draws (make.out)",
    'det    = du/dx × dv/dy  −  dv/dx × du/dy':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step10_formula and "
        "byhand_step11_questions work it with the page's numbers",
    'shadertool.bat --file yours.frag --check shader-specs/lesson33.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson33-sphere.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
    'shadertool.bat --file yours.frag --geometry sphere-low --texture shader-specs/normalmap.png --headless --out low.png --size 256 256':
        "commands for the terminal: renders/commands.py types both lines as printed in a course-shaped folder, and "
        "compares sphere.png with Step 7's first sphere (commands.out)",
}
