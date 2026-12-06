# Lesson 08 (a shader lesson): its page blocks are GLSL and shell commands, not C++, so none is a TRACE. Each is
# rendered or run by the lesson's own scripts, and traces.cpp's byhand_blocks_are_the_files checks that each GLSL block
# is, character for character, the file those scripts used. Read by frgtools/traces.py 08.
NOT_CODE = {
    '// inst.vert': 'GLSL: renders/inst.vert, rendered by renders/make.py (make.out: the greys of both pictures)',
    '// face.frag': 'GLSL: renders/face.frag, rendered by renders/make.py (make.out: the centre pixels of both pictures)',
    'shadertool.bat --file yours.frag --geometry cube --time 1.9635 --headless --out cube.png --size 256 256':
        'a command for the terminal (claims.py section 6 runs both lines as typed, on Windows, with the answer as yours.frag)',
    'shadertool.bat --file yours.frag --check shader-specs/lesson08.spec --verbose':
        'a command for the terminal (claims.py section 6 runs it as typed, on Windows)',
    'shadertool.bat --file yours.frag --geometry cube':
        'a command for the terminal that opens a window and waits; not run by the scripts',
    'shadertool.bat --file ball.frag --check shader-specs/lesson08-ball.spec --verbose':
        'a command for the terminal (claims.py section 6 runs both lines as typed, on Windows, with turn/ball.frag)',
    '#version 450': "GLSL: Step 10's answer, turn/ball.frag, run against lesson08-ball.spec by turn/variants.py (variants.out)",
}
