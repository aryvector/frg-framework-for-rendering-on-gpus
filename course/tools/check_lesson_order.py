#!/usr/bin/env python3
"""The course taken in order: every lesson's tests must link with only that lesson's functions and earlier ones.

    python tools/check_lesson_order.py

It compiles every test file once with cl (against the empty engine the course ships), then for each engine lesson links
the tests of that lesson and the ones before it, and asks tools/MissingReport --every-lesson where each function it still
needs is written (src/<Module>/X.cpp for X.hpp, or the header itself for templates and constexpr). A function declared in
a header taught by a later lesson is a fault: a learner at this lesson would be told to write something the course has
not taught yet. The lesson that teaches a header is the one whose test file is named after it — Test10Result.cpp teaches
Result.hpp.

Checking only the two ends — an empty engine, and the complete reference engine — missed this twice: lessons 05 and 06
used Lesson 10's FRG_ASSERT, and Lesson 30 taught a function declared in Lesson 42's header. This walks the middle.

It also runs TestEngine.bat 1 on the empty engine and requires a list of Lesson 01's functions only.
"""
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import msvc

ROOT = Path(__file__).resolve().parent.parent
# Functions taught before the lesson their header belongs to, on purpose, with the lesson that teaches them (each page says
# so): Lesson 21's pipeline builder needs Specialization::Info, so Lesson 21 writes that one function of
# PipelineVariants.hpp, and Lesson 99 the rest. Named as MissingReport shows it: no FRG:: or module namespace.
EARLIER = {'Specialization::Info': 21}
FRG = ROOT / 'frg'


def main():
    env = msvc.env()
    if env is None: return 1
    work = Path(tempfile.mkdtemp(prefix='frg-order-'))
    try:
        return walk(env, work)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def walk(env, work):
    tests = sorted((FRG / 'tests').glob('Test*.cpp'))
    define, shaderc_lib = msvc.shaderc()

    def compile_one(f):
        r = subprocess.run([msvc.tool('cl'), *msvc.TEST_FLAGS, *define, *msvc.includes(), '/c', str(f), f'/Fo{work / (f.stem + ".obj")}'],
                           capture_output=True, text=True, errors='replace', env=env)
        return f.name, r.returncode, r.stdout
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        failed = [(n, e) for n, rc, e in pool.map(compile_one, tests) if rc]
    if failed:
        print(f"  lesson order: {len(failed)} test files do not compile against the course's headers, e.g. {failed[0][0]}:")
        print('    ' + '\n    '.join([l for l in failed[0][1].splitlines() if ' error ' in l][:5])); return 1

    report = work / 'MissingReport.exe'
    r = subprocess.run([msvc.tool('cl'), '/nologo', '/std:c++20', '/EHsc', '/O1', str(FRG / 'tools' / 'MissingReport.cpp'), f'/Fe{report}',
                        f'/Fo{work / "MissingReport.obj"}'], capture_output=True, text=True, errors='replace', env=env)
    if r.returncode: print("  lesson order: tools/MissingReport.cpp does not build:\n    " + r.stdout[-400:]); return 1

    teaches = {}
    for f in tests:
        m = re.match(r'Test(\d+)([A-Za-z]+)$', f.stem)
        found = sorted((FRG / 'include').glob(f'*/{m.group(2)}.hpp')) if m else []      # include/<Module>/X.hpp
        if found: teaches.setdefault(f'{found[0].parent.name}/{found[0].name}', int(m.group(1)))
    if len(teaches) < 50:                     # the headers moved and nothing matched: the check would pass on nothing
        print(f"  lesson order: only {len(teaches)} test files matched a header in include/<Module>/"); return 1
    objects = {}
    for f in tests:
        m = re.match(r'Test(\d+)', f.stem)
        if m: objects.setdefault(int(m.group(1)), []).append(str(work / (f.stem + '.obj')))
    base = [str(work / 'TestMain.obj'), str(work / 'TestCraft.obj')]

    def header_of(file):
        """src/Core/Log.cpp -> Core/Log.hpp; Core/Flags.hpp stays; anything else (not placed) -> None."""
        m = re.match(r'src/(\w+/\w+)\.cpp$', file)
        if m: return m.group(1) + '.hpp'
        return file if re.match(r'\w+/\w+\.hpp$', file) else None

    faults, placed = [], set()
    lessons = sorted(objects)
    for n in lessons:
        # The Vulkan library, as TestEngine links it: GPU tests call Vulkan, and without it every vkXxx function would count as
        # a learner's function declared nowhere (found 28 September, when Lesson 05's first GPU tests went in).
        log = work / 'link.log'
        objs = [*base, *[o for k in lessons if k <= n for o in objects[k]]]
        r = subprocess.run([msvc.tool('link'), '/nologo', '/DEBUG:NONE', f'/OUT:{work / "a.exe"}', *objs, msvc.vulkan_lib(), *shaderc_lib] if os.name == 'nt' else
                           ['g++', '-Wl,--no-demangle', '-o', str(work / 'a.out'), *objs, '-lvulkan', '-lshaderc_shared'],
                           capture_output=True, text=True, errors='replace', env=env)
        said = r.stdout if os.name == 'nt' else r.stderr
        if ('unresolved external symbol' if os.name == 'nt' else 'undefined reference') not in said: continue
        log.write_text(said, encoding='utf-8')
        out = subprocess.run([str(report), str(log), str(FRG / 'include'), '0', 'x', '--every-lesson'],
                             capture_output=True, text=True, errors='replace').stdout
        for line in out.splitlines():
            parts = line.split('\t')
            if len(parts) != 3: continue
            file, shown = parts[1], parts[2]
            name = re.sub(r'[(].*', '', shown)
            placed.add(shown)
            h = header_of(file); t = teaches.get(h)
            if h is None: faults.append(f"  lesson {n:02d}: MissingReport cannot say where {shown[:80]} is declared")
            elif t and t > n and EARLIER.get(name, t) > n: faults.append(f"  lesson {n:02d} needs {name} from {h}, which Lesson {t:02d} teaches")

    # The script a learner runs: on the empty engine, lesson 1 asks for lesson 1's functions and nothing later.
    rc, text = msvc.bat(f'"{FRG / "TestEngine.bat"}" 1', FRG, 900)
    first = re.search(r'Not implemented yet: lesson 01 needs (\d+) functions?\.', text)
    if not first: faults.append("  TestEngine.bat 1 on the empty engine did not ask for lesson 01's functions:\n    " + text[-300:].replace('\n', '\n    '))
    elif re.search(r'\.\.\.and \d+ more', text): faults.append("  TestEngine.bat 1 on the empty engine also counts later lessons: it should build lesson 01's tests only")

    print(f"  lesson order: {len(lessons)} lessons walked in order, {len(placed)} functions placed, {len(faults)} faults"
          + (f"; TestEngine.bat 1 asks for lesson 01's {first.group(1)}" if first else ''))
    for f in faults[:20]: print(f)
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())
