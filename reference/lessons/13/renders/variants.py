# Lesson 13 (a shader lesson): its page blocks are GLSL, two formulas, two lines of machine code and shell commands,
# not C++, so none is a TRACE. traces.cpp's byhand_blocks_are_the_files checks each GLSL block, character for
# character, against the file that ran, and the machine code against make.out; its other traces work every formula.
# Read by frgtools/traces.py 13.
NOT_CODE = {
    'registers      = the VGPRs a lane uses, rounded up to a multiple of 8':
        "a formula in words (Step 3, AMD's rule): traces.cpp byhand_step1_to_4_occupancy works it for the table, "
        "Step 4 and question 6",
    'float Wave(vec2 p, float k) { return 0.5 + 0.5 * sin(p.x * (3.0 + k) + p.y * (5.0 - 0.25 * k) + k); }':
        "GLSL: renders/live4.frag from its Wave line to the end, which make.py compiled and counted (make.out)",
    'for (int i = 0; i < 32; ++i) { float w = Wave(p, float(i)); s += w * w; }   // 32 sines, one sum live':
        "GLSL: one line of renders/ctl32.frag, which make.py compiled and counted (make.out)",
    '460:\tvmovdqa\t%ymm0, 2432(%rsp)':
        "x86 machine code lavapipe printed for live32.frag: the two lines make.out quotes",
    'uv     = gl_FragCoord.xy / resolution':
        "a formula in maths notation, not code: traces.cpp byhand_step7_formula works it at the spec's six pixels",
    '#version 450': "GLSL: the declarations of the answer shaders/step-9.frag, which the simulation (sim/), "
                    "checks.py (checks.out) and turn/variants.py (variants.out) ran",
    'shadertool.bat --file yours.frag --check shader-specs/lesson13.spec --verbose':
        "a command for the terminal: checks.py runs it with the answer, 8 of 8 passing (checks.out)",
    'void main()': "GLSL: the main of the answer shaders/step-9.frag, checked by the simulation (sim/) and, with each "
                   "mistake made in it, by turn/variants.py (variants.out)",
}
