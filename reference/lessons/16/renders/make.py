"""Lesson 16's measurement: the CPU's cache line, then atoms.cpp (raw Vulkan, no engine): the validation layer's version,
the GPU's memory types and atom size, and what the layer says about ranges that are not, and are, in whole atoms, and
about one of 0 bytes. (VkResult 0 is VK_SUCCESS: the driver takes a bad range; only the layer objects.) atoms.cpp is
compiled as TestEngine.bat compiles: cl /std:c++20 /EHsc /W3.
    python make.py > make.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import ctypes, os, shutil, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']


def windows_line():
    """The CPU's cache line, as Windows reports it: GetLogicalProcessorInformation, the level-1 data cache."""
    from ctypes import wintypes

    class Cache(ctypes.Structure):     # CACHE_DESCRIPTOR
        _fields_ = [('Level', ctypes.c_ubyte), ('Associativity', ctypes.c_ubyte), ('LineSize', wintypes.WORD),
                    ('Size', wintypes.DWORD), ('Type', ctypes.c_int)]

    class Union(ctypes.Union):        # the struct's union: Cache, or ULONGLONG Reserved[2], its largest member
        _fields_ = [('Cache', Cache), ('Reserved', ctypes.c_ulonglong * 2)]

    class Info(ctypes.Structure):      # SYSTEM_LOGICAL_PROCESSOR_INFORMATION
        _anonymous_ = ('u',)
        _fields_ = [('ProcessorMask', ctypes.c_size_t), ('Relationship', ctypes.c_int), ('u', Union)]

    size = wintypes.DWORD(0)
    ctypes.windll.kernel32.GetLogicalProcessorInformation(None, ctypes.byref(size))
    items = (Info * (size.value // ctypes.sizeof(Info)))()
    assert ctypes.windll.kernel32.GetLogicalProcessorInformation(items, ctypes.byref(size)), 'GetLogicalProcessorInformation'
    # Relationship 2 is RelationCache; Type 2 is CacheData
    return next(i.Cache.LineSize for i in items if i.Relationship == 2 and i.Cache.Level == 1 and i.Cache.Type == 2)


if os.name == 'nt': line, asked = windows_line(), 'GetLogicalProcessorInformation'
else: line, asked = int(Path('/sys/devices/system/cpu/cpu0/cache/index0/coherency_line_size').read_text()), '/sys/devices/system/cpu'
print(f'CPU cache line: {line} bytes ({asked}, level-1 data cache)', flush=True)

W = Path(tempfile.mkdtemp(prefix='make16-'))
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/I', SDK + '\\Include', str(R / 'atoms.cpp'),
                    '/Fe:atoms.exe', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True,
                   text=True, errors='replace')
if r.returncode: print(f'atoms.cpp did not build:\n{r.stdout}'); sys.exit(1)
run = subprocess.run([str(W / 'atoms.exe')], capture_output=True, text=True, errors='replace')
sys.stdout.write(run.stdout); sys.stderr.write(run.stderr)
shutil.rmtree(W, ignore_errors=True)
