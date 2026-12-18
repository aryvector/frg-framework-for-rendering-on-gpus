"""Lesson 124, Step 5: what the plan's check, ValidateHitPlan, says of the three plans measured there. No GPU is used.
    python step5check.py <your course folder> > step5check.out      (in a shell where cl runs: a VS Developer prompt)
Needs the lesson's answer file (lessons/124/answer/src/RayTracing/HitRecordPlan.cpp: not in your copy).
Builds step5check.cpp and the answer's HitRecordPlan.cpp with cl, TestEngine.bat's flags and /W4, against the course's
frg/include, frg/src/RayTracing/Pch.hpp and the Vulkan SDK's headers, and runs it. cl's messages, if any, go to the
errors. Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools)."""
import os, shutil, subprocess, sys, tempfile

C = os.path.abspath(sys.argv[1])
D = os.path.dirname(os.path.abspath(__file__))
A = os.path.join(D, '..', 'answer', 'src', 'RayTracing', 'HitRecordPlan.cpp')
B = tempfile.mkdtemp(prefix='s5-')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W4', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
r = subprocess.run(['cl', *FLAGS, '/I', os.environ['VULKAN_SDK'] + '\\Include', '/I', os.path.join(C, 'frg', 'include'),
                    '/I', os.path.join(C, 'frg', 'src', 'RayTracing'), os.path.join(D, 'step5check.cpp'), A,
                    '/Fe:' + os.path.join(B, 's5.exe'), '/Fo:' + B + os.sep], capture_output=True, text=True, errors='replace')
said = [l for l in r.stdout.splitlines()
        if l.strip() and l.strip().lower() not in ('step5check.cpp', 'hitrecordplan.cpp', 'generating code...')]
if said: sys.stderr.write('\n'.join(said) + '\n')
if r.returncode: sys.exit(1)
p = subprocess.run([os.path.join(B, 's5.exe')], capture_output=True, text=True)
sys.stdout.reconfigure(newline='\n')                 # \n, not \r\n
sys.stdout.write(p.stdout)
shutil.rmtree(B, ignore_errors=True)
sys.exit(p.returncode)
