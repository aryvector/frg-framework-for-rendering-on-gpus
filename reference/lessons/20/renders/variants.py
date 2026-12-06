# Lesson 20 (a shader lesson): its page blocks are GLSL, commands and a formula, not C++, so none is a TRACE.
# traces.cpp's byhand_blocks_are_the_files checks each GLSL block against the file it is (renders/branch.frag,
# shaders/step-10.frag) or the part turn/variants.py ran (the given declarations), and each command against claims.py,
# which types it into a command prompt as printed. Read by frgtools/traces.py 20.
NOT_CODE = {
    'set VK_LOADER_DRIVERS_SELECT=*lvp*':
        'commands for a command prompt; renders/claims.py section 2 types them as printed',
    'shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose':
        'a command for a command prompt; renders/claims.py section 5 types it as printed',
    'shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose':
        'a command for a command prompt; renders/claims.py section 5 types it as printed',
    "uv      the pixel's centre over the picture's size (W, H)     0 to 1 across (uv.x) and down (uv.y)":
        "a formula, not code: worked by byhand_step8_and_questions from the task's definitions",
    '#version 450':
        'GLSL: the given declarations (run by turn/variants.py with the answer main) and the answer\'s two shaders, '
        'renders/branch.frag and shaders/step-10.frag (byhand_blocks_are_the_files)',
}
