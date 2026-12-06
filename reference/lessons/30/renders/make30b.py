"""Lesson 30, Step 18's two counts, on the course's machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), the
Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
    python make30b.py <your course folder> > make30b.out      (in a shell where cl runs: a VS Developer prompt)
measure30b.cpp, built and run as make.py builds and runs measure30.cpp: what the course's GPU does for an allocator that
asks the driver instead of counting. The compiler's own line comes last.
It reads the maintainer's reference engine, not in your copy, so it does not ship (renders/.noship); make30b.out ships."""
import sys
from pathlib import Path
from make import measure, compiler

measure(Path(sys.argv[1]), 'measure30b.cpp')
compiler()
