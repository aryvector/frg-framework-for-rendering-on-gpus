# Lesson 09 (a shader lesson): its page blocks are GLSL, a formula and shell commands, not C++, so none is a TRACE.
# Each GLSL block is part of the answer shaders/step-9.frag (traces.cpp's byhand_blocks_are_the_files checks that,
# character for character), which the simulation, make.py, claims.py and turn/variants.py rendered and checked.
# Read by frgtools/traces.py 09.
NOT_CODE = {
    '#version 450': "GLSL: the declarations of the answer shaders/step-9.frag, rendered by make.py (make.out), "
                    "claims.py (claims.out) and turn/variants.py (variants.out)",
    'shadertool.bat --file yours.frag --geometry sphere-low --headless --size 256 256 --out mine.png':
        'a command for the terminal (claims.py section 5 runs it as typed on Windows, with the answer as yours.frag)',
    'colour = (ambient + max(0, N · L)) × material  +  pow(max(0, N · H), 32)':
        "a formula in maths notation, not code: the answer's main computes it, and traces.cpp byhand_step7_formula works "
        "it at the lit side's pixel",
    'shadertool.bat --file yours.frag --check shader-specs/lesson09.spec --verbose':
        'a command for the terminal (claims.py section 5 runs it as typed on Windows: 10 of 10 passing)',
    'void main()': "GLSL: the main of the answer shaders/step-9.frag, checked by the simulation (sim/) and, with each "
                   "mistake made in it, by turn/variants.py (variants.out)",
}
