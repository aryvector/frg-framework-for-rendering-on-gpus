"""Lesson 75 (the old app): its shader with its reference declared const, compiled as shadertool compiles it.
    python const.py > const.txt
Run with the Vulkan SDK 1.4.357's glslangValidator."""
import os, subprocess
from pathlib import Path
D = Path(__file__).resolve().parent
r = subprocess.run([str(Path(os.environ['VULKAN_SDK']) / 'Bin' / 'glslangValidator'), '-V', '--target-env', 'vulkan1.3',
                    str(D / 'const.comp'), '-o', os.devnull], capture_output=True, text=True)
print((r.stdout + r.stderr).replace(str(D) + os.sep, '').rstrip())
