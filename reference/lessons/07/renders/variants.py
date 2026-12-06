# Lesson 07 (a shader lesson): its page blocks are GLSL and shell commands, not C++, so none is a TRACE. Each is
# rendered or run by the lesson's own scripts, and traces.cpp's byhand_blocks_are_the_files checks that each GLSL block
# is, character for character, the file those scripts used. Read by frgtools/traces.py 07.
NOT_CODE = {
    '// road.vert': 'GLSL: renders/road.vert, rendered by renders/make.py (make.out) and claims.py (claims.out)',
    '// checks.frag': 'GLSL: renders/checks.frag, rendered by renders/make.py (make.out) and claims.py (claims.out)',
    'shadertool.bat --file lessons/renders/07/checks.frag --vert lessons/renders/07/road.vert --geometry plane --headless --out road.png --size 256 256':
        'a Windows command; claims.py section 5 runs it as typed, in a copy of the course folder (claims.out)',
    '// how much v_uv.y changes from one pixel to the one below': "GLSL: the body of renders/rate.frag, rendered by make.py",
    'shadertool.bat --file yours.frag --check shader-specs/lesson07.spec --verbose': 'a Windows command; renders/stepchecks.py runs it as typed on shaders/step-9 to 11 (stepchecks.out: text the same as sim/step-N.txt)',
    '#version 450': "GLSL: Step 13's answer, turn/grid.frag, run against lesson07-grid.spec by turn/variants.py (variants.out)",
    'shadertool.bat --file grid.frag --vert lessons/renders/07/road.vert --check shader-specs/lesson07-grid.spec --verbose':
        'a Windows command; turn/variants.py runs the same check without --verbose (variants.out), and renders/gridcmd.py as typed (gridcmd.out: 11 of 11)',
}
