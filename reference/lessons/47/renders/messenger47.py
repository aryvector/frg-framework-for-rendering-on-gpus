"""Lesson 47, Step 7: messenger47.cpp, built with cl and run against the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357), on Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device here.
    python messenger47.py > messenger47.out      (in a shell where cl runs: a VS Developer prompt)
Plain Vulkan, no FRG: vkCreatePipelineCache with EXTERNALLY_SYNCHRONIZED on a device without pipelineCreationCacheControl,
once under a messenger that returns VK_FALSE and once under one that returns VK_TRUE."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
W = tempfile.mkdtemp(prefix='messenger47-')
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']   # TestEngine.bat's
r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', os.path.join(HERE, 'messenger47.cpp'), '/Fe:' + W + '\\m.exe',
                    '/Fo:' + W + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    print('messenger47 did not build:'); print('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)); sys.exit(1)
sys.stdout.write(subprocess.run([W + '\\m.exe'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                                errors='replace').stdout)
print('== built with: ' + subprocess.run(['cl'], capture_output=True, text=True).stderr.splitlines()[0])
shutil.rmtree(W, ignore_errors=True)
