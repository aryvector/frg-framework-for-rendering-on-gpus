"""Lesson 75: what buffer_reference_align = 16 tells the driver. Each finished shader that reads through a reference is
compiled (the SDK's glslangValidator, Vulkan 1.3 SPIR-V, as shadertool targets it) and disassembled (spirv-dis);
printed: every load or store through a reference, with the access chain before it, whose member index says which field
it is (Node: 0 next, 1 orbit, 2 size, 3 phase, 4 speed, 5 colour). "Aligned N" is the compiler's word to the driver
that the address is a multiple of N.
    python aligned.py > aligned.out 2>&1
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator and spirv-dis. It reads the answer's shaders, not in
your copy, so it does not ship (renders/.noship); aligned.out ships."""
import os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
BIN = Path(os.environ['VULKAN_SDK']) / 'Bin'
with tempfile.TemporaryDirectory() as w:
    w = Path(w)
    for x in 'ab':
        subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / x),
                        str(w / x)], stdout=subprocess.DEVNULL, check=True)
    print(subprocess.run([str(BIN / 'glslangValidator'), '--version'], capture_output=True,
                         text=True).stdout.splitlines()[0])
    for s in ['a/Source/Shaders/orrery.vert', 'a/Source/Shaders/trail.vert', 'a/Source/Shaders/orrery.frag',
              'b/Source/Shaders/soup.comp', 'b/Source/Shaders/soup.vert']:
        print('==== ' + Path(s).name)
        spv = w / 'out.spv'
        if subprocess.run([str(BIN / 'glslangValidator'), '-V', '--target-env', 'vulkan1.3', str(w / s), '-o',
                           str(spv)], capture_output=True).returncode:
            print('did not compile'); continue
        lines = subprocess.run([str(BIN / 'spirv-dis'), str(spv)], capture_output=True, text=True).stdout.splitlines()
        for i, l in enumerate(lines):
            if 'Aligned' in l:
                if i and 'Aligned' not in lines[i - 1]: print(lines[i - 1].strip())
                print(l.strip())
