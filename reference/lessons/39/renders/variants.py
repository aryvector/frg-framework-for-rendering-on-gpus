# Lesson 39 (a shader lesson): its page blocks are GLSL, formulas and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the Step 8 and Step 11 blocks are, character for character, the
# answer file shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at
# `void main()`, and that each formula is the answer's lines. This file is the page's NOT_CODE list for
# frgtools/traces.py 39; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'a = roughness²':
        "maths notation, not code: GGX's D; the answer's lines compute it (byhand_blocks_are_the_files), "
        "byhand_step2_distribution and byhand_step10_questions work it with the page's numbers",
    'k = (roughness + 1)² / 8':
        "maths notation, not code: Karis's k and Schlick's G1; the answer's line computes it, "
        "byhand_step10_questions works it",
    '#version 450':
        "GLSL: Step 8's declarations, the answer shaders/step-11.frag up to `void main()` and renders/head.glsl, "
        "compiled and checked by the simulation (6 of 6), by renders/commands.py and by turn/variants.py",
    'a       =  roughness²':
        "maths notation, not code: Step 9's model whole; byhand_blocks_are_the_files finds each row in "
        "shaders/step-11.frag",
    'void main()':
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (6 of 6), by "
        "renders/commands.py (6 of 6 and 1 of 1) and by turn/variants.py with each mistake made in it (variants.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson39.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson39-low.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
