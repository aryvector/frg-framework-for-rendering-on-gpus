# Lesson 28 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is, character for character, a file that ran:
# the floor's shader is renders/floor.frag (measure28.py), and the declarations of Step 10 and the main of Step 13 are
# the answer shaders/step-13.frag (the simulation, turn/variants.py). This file is the page's NOT_CODE list for
# frgtools/traces.py 28; turn/variants.py is the answer's mistakes.
NOT_CODE = {
    '#version 450':
        "GLSL: the floor's renders/floor.frag whole (Step 7's box, rendered by measure28.py), and the "
        "declarations of the answer shaders/step-13.frag (Step 10), both checked by byhand_blocks_are_the_files",
    'shadertool.bat --file lessons/renders/28/floor.frag --headless --out floor.png --size 256 256 --texture shader-specs/checks.png --filter nearest --no-mips':
        "commands for the terminal; measure28.py runs the same five samplers' options on floor.frag (make.out lines "
        "14-20, each option list printed beside its row), then reads the five lines from the page and types them and compares "
        "each picture (make.out's last section)",
    'u = s × w,          v = t × h':
        "maths notation, not code: the answer's main computes it, and traces.cpp works it at every pixel the page names "
        "(byhand_step11_formula, byhand_step12_questions)",
    'void main()':
        "GLSL: the main of the answer shaders/step-13.frag, checked by the simulation (sim/) and, with each mistake made "
        "in it, by turn/variants.py (variants.out)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson28.spec --verbose':
        "commands for the terminal; turn/variants.py runs both specs through shadertool.bat on the answer: 13 of 13 and "
        "1 of 1 (variants.out)",
}
