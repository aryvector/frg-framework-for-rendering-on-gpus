"""Lesson 02 for traces.py: the page's code blocks are GLSL and shell commands, none of them C++ (see traces.cpp)."""
NOT_CODE = {
    '#version 450': 'GLSL, not C++: each block is taken from lesson.md and rendered by renders/claims.py (claims.out, '
                    'section 4), and the answer is turn/fade.frag, run against its spec by turn/variants.py',
    'shadertool.bat --file yours.frag --check shader-specs/lesson02.spec':
        'a Windows command; the outputs of Steps 8 to 10 (sim/step-8.txt to step-10.txt) are its runs, with --verbose',
    'shadertool.bat --file fade.frag --check shader-specs/lesson02-fade.spec --verbose':
        'a Windows command; turn/variants.py runs it without --verbose on the answer and each mistake (variants.out)',
}
