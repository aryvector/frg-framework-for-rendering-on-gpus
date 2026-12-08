"""Lesson 66, Step 7: what TestEngine.bat 66 prints when StageAccessFor has no `return` after its switch. One run of
mutations.py's machinery (beside this file), with one change to the reference engine: StageAccessFor's `return {};`
after the switch taken out. Prints mutations.py's verdict line, then everything TestEngine.bat printed.
    python noreturn.py COURSE > noreturn.out      (maintainer's: reads the bundle's engine_reference; does not ship)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), through TestEngine.bat as the learner runs it."""
import tempfile
from pathlib import Path
R = Path(__file__).resolve().parent
src = (R / 'mutations.py').read_text(encoding='utf-8')
a = src.index('M = [\n'); b = src.index('for name, a, b in M: assert')
src = src[:a] + ("M = [('7 no return after the switch', '        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};\\n    }\\n    return {};\\n}\\n"
                 "bool NeedsBarrier', '        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};\\n    }\\n}\\nbool NeedsBarrier')]\n") + src[b:]
KEEP = Path(tempfile.mkdtemp(prefix='noreturn66-'))
src = src.replace("JOBS = [", f"KEEP = Path(r'{KEEP}')\nJOBS = [", 1)
src = src.replace("if k == 1:\n    v, p, f, _ = run(REF)", "if False:\n    v, p, f, _ = run(REF)", 1)
assert 'if False:' in src and str(KEEP) in src
exec(compile(src, 'mutations.py, one change', 'exec'))
print('== what TestEngine.bat 66 printed')
for f in sorted(KEEP.glob('*.txt')):
    print(f.read_text(encoding='utf-8').rstrip())
