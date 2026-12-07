# Lesson 46 (a shader lesson): its page blocks are maths notation, GLSL and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, renders/measure46.py, turn/variants.py),
# split at its first comment, and the byhand_ traces work every formula with the page's numbers.
# This file is the page's NOT_CODE list for frgtools/traces.py 46; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder and compares "
        "mine.png with the checks' own picture (commands.out: 0 pixels differ)",
    'encode(l) = 12.92 × l                       for light l up to 0.0031308':
        "maths notation, not code: measure46.py's enc and dec compute it (make.out 1-18), and traces.cpp Enc and Dec "
        "work every number of Steps 1-5, 9 and 10 from it",
    'band 0   encode(x): light from 0 to 1, as numbers':
        "maths notation, not code: the answer's main draws it, and traces.cpp byhand_step9_model works the check "
        "pixels from it and finds the spec's colours",
    '#version 450':
        "GLSL: Step 11's declarations, the answer shaders/step-11.frag up to its first comment (and renders/head.glsl, "
        "which measure46.py draws with), compiled and checked by the simulation (8 of 8), by renders/commands.py and by "
        "turn/variants.py",
    '// Light to the sRGB encoding, which a page assumes for a PNG without colour chunks:':
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (8 of 8), by "
        "renders/commands.py (8 of 8) and by turn/variants.py with each mistake made in it (variants.out); "
        "measure46.py draws the same file (make.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson46.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
