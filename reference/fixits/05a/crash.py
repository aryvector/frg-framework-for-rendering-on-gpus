#!/usr/bin/env python3
"""Fixit 05a, page.md's last paragraph: a test that reads plan.missingOptional[0] instead of comparing the whole vector,
run through FixIt.bat exactly as the learner runs it. Prints FixIt.bat's output and its exit code.
Machine: Windows 11, MSVC 19.51 (Visual Studio 2026 Build Tools), FixIt.bat's own cl flags (/Zi, no /MDd: the release
library, with no checks on vector indexing). Maintainer only (it uses the bundle's reference engine as "your" engine).
    python3 reference/fixits/05a/crash.py course > reference/fixits/05a/crash.out
Run it through heavy.py. A copy of the course's FixIt parts is made in a temporary folder, as verify_fixits.py makes one;
nothing is written into the course."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C, BUNDLE = Path(sys.argv[1]).resolve(), Path(__file__).resolve().parents[2]
W = Path(tempfile.mkdtemp(prefix='crash05a-', dir=SCRATCH_DIR))
course = W / 'course'
F = next((C / 'originals' / 'fixit').glob('05a-*'))
shutil.copytree(C / 'frg' / 'src', course / 'frg' / 'src', ignore=shutil.ignore_patterns('*.cpp'))   # your engine: the reference's
shutil.copy(C / 'FixIt.bat', course / 'FixIt.bat')
shutil.copytree(C / 'tools' / 'fixit', course / 'tools' / 'fixit')
shutil.copytree(F, course / 'originals' / 'fixit' / F.name)   # FixIt.bat copies it to fixit/ (MyCopies.ps1)
(course / 'tools' / 'course').mkdir(parents=True)
shutil.copy(C / 'tools' / 'course' / 'MyCopies.ps1', course / 'tools' / 'course' / 'MyCopies.ps1')
shutil.copy(C / 'frg' / 'FindCompiler.bat', course / 'frg' / 'FindCompiler.bat')
shutil.copytree(C / 'frg' / 'third_party', course / 'frg' / 'third_party')
shutil.copytree(C / 'frg' / 'include', course / 'frg' / 'include')
shutil.copytree(BUNDLE / 'engine_reference' / 'include', course / 'frg' / 'include', dirs_exist_ok=True)
shutil.copy(BUNDLE / 'engine_reference' / 'refimpl.cpp', course / 'frg' / 'src' / 'Reference.cpp')
progress = W / 'progress' / 'results'; progress.mkdir(parents=True)
(progress / 'engine-05.json').write_text('{"kind":"engine","lesson":5,"status":"pass"}')

(course / 'originals' / 'fixit' / F.name / 'MyTest.cpp').write_text('''#include "Check.hpp"
#include "UnderTest.hpp"

TEST("a missing optional extension does not stop the start")
{
    const std::vector<std::string> laptop = {"VK_KHR_surface", "VK_KHR_win32_surface"};
    const ExtensionPlan plan = PlanExtensions(laptop,
                                              {"VK_KHR_surface", "VK_KHR_win32_surface"},
                                              {"VK_EXT_swapchain_colorspace"});
    CHECK(plan.Ok());
    CHECK(plan.missingRequired.empty());
    CHECK(plan.missingOptional[0] == "VK_EXT_swapchain_colorspace");   // element 0 of an empty vector on their code
}
''')
r = subprocess.run(['cmd', '/c', str(course / 'FixIt.bat'), '05a'], cwd=course, capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
print((r.stdout + r.stderr).replace('\r\n', '\n').rstrip())
print(f'FixIt.bat exit code: {r.returncode}')
shutil.rmtree(W, ignore_errors=True)
