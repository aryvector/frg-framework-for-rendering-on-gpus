# Lesson 44 (a shader lesson): its page blocks are maths notation, GLSL and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that the two GLSL blocks are, character for character, the answer file
# shaders/step-11.frag that ran (the simulation in sim/, renders/commands.py, turn/variants.py), split at its first
# comment, and the byhand_ traces work every formula with the page's numbers.
# This file is the page's NOT_CODE list for frgtools/traces.py 44; turn/variants.py is the answer's measured mistakes.
NOT_CODE = {
    'straight:        rgb = src.rgb × src.a + dst.rgb × (1 - src.a)':
        "maths notation, not code: measure44.py computes both forms (make.out 1-11), and traces.cpp "
        "byhand_step2_over and byhand_step4_layer work them with the page's numbers",
    'rgb = (src.rgb × src.a + dst.rgb × dst.a × (1 - src.a)) / a        with the new alpha a = src.a + dst.a × (1 - src.a)':
        "maths notation, not code: traces.cpp byhand_step4_layer works it for the green and blue layer (0 85 170, as "
        "turn/pixels.out prints) and checks it is over when dst is opaque",
    'shadertool.bat --file yours.frag --headless --size 512 256 --out mine.png':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder and compares "
        "mine.png with the checks' own picture (commands.out)",
    'over(src, dst)  = src + dst × (1 - src.a)    premultiplied, all four channels':
        "maths notation, not code: the answer's main computes it, and traces.cpp byhand_step9_model draws the five "
        "check pixels from it and finds make.out's colours",
    '#version 450':
        "GLSL: Step 11's declarations, the answer shaders/step-11.frag up to its first comment (and renders/head.glsl, "
        "which measure44.py draws with), compiled and checked by the simulation (6 of 6), by renders/commands.py and by "
        "turn/variants.py",
    "// Porter and Duff's over, premultiplied: src in front of dst.":
        "GLSL: Step 11's answer, the rest of shaders/step-11.frag, checked by the simulation (6 of 6), by "
        "renders/commands.py (6 of 6) and by turn/variants.py with each mistake made in it (variants.out); "
        "measure44.py draws the same lines (make.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson44.spec --verbose':
        "a command for the terminal: renders/commands.py types it as printed in a course-shaped folder (commands.out)",
}
