# Lesson 12 (a shader lesson): its page blocks are GLSL, the output of shadertool and spirv-dis, a formula and shell
# commands, not C++, so none is a TRACE. traces.cpp's byhand_blocks_are_the_files checks that each GLSL block is,
# character for character, part of shaders/step-9.frag, and each output block is in the run that printed it.
# Read by frgtools/traces.py 12.
NOT_CODE = {
    'device              : llvmpipe (LLVM 21.1.7, 256 bits)':
        "output: two lines of shadertool --info, from renders/make.out and checks.out (byhand_blocks_are_the_files)",
    '%30 = OpFOrdLessThan %bool %27 %float_0_5':
        "output: spirv-dis of renders/if.frag, printed by renders/claims.py (claims.out; byhand_blocks_are_the_files)",
    'shadertool.bat --file yours.frag --check shader-specs/lesson12.spec --verbose':
        'a command for the terminal (turn/variants.py and claims.py run the same check through shadertool.bat)',
    'x      = gl_FragCoord.x / width':
        "a formula, not code: worked by byhand_step7_symbols and byhand_step8_questions with GLSL's definitions",
    '#version 450':
        "GLSL: the declarations of shaders/step-9.frag, the answer, run against lesson12.spec by turn/variants.py",
    'void main()':
        "GLSL: main of shaders/step-9.frag, the answer, run against lesson12.spec by turn/variants.py (variants.out)",
}
