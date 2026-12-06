# Lesson 19 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is, character for character, the file that was
# compiled and run against the lesson's two specs (turn/variants.py, variants.out), and each command names a real spec.
# Read by frgtools/traces.py 19.
NOT_CODE = {
    'shadertool.bat --file yours.frag --check shader-specs/lesson19.spec --verbose':
        'a command for the terminal (turn/variants.py and make.py run the same check through shadertool.bat)',
    'shadertool.bat --file yours.frag --check shader-specs/lesson19-narrow.spec --verbose':
        'a command for the terminal (turn/variants.py and make.py run the same check through shadertool.bat)',
    'x      = gl_FragCoord.x / W                  this pixel\'s own value; W = pc.u_resolution.x, 320 in the checks':
        "a formula, not code: byhand_step8_reduction checks each line against the expressions of shaders/step-10.frag, "
        "and byhand_step9_questions works it with numbers",
    '#version 450':
        "GLSL: Step 10's starting declarations (run with the answer's main as turn/variants/"
        "the_given_declarations_with_the_answer_main.frag) and the held answer, shaders/step-10.frag, both run against "
        "lesson19.spec and lesson19-narrow.spec by turn/variants.py (variants.out; byhand_blocks_are_the_files)",
}
