"""Lesson 77: what the machine that ran this page's measurements is: its processor, its cores, and the line its
first-level data cache moves (Windows' GetLogicalProcessorInformation).
    python machine.py > machine.out
Run on Windows 11, the machine of every measurement on the page."""
import ctypes, os, winreg
from ctypes import wintypes


class CACHE_DESCRIPTOR(ctypes.Structure):
    _fields_ = [('Level', ctypes.c_ubyte), ('Associativity', ctypes.c_ubyte), ('LineSize', wintypes.WORD),
                ('Size', wintypes.DWORD), ('Type', ctypes.c_int)]


class INFO(ctypes.Structure):   # SYSTEM_LOGICAL_PROCESSOR_INFORMATION
    class U(ctypes.Union):
        _fields_ = [('Cache', CACHE_DESCRIPTOR), ('Reserved', ctypes.c_ulonglong * 2)]
    _fields_ = [('ProcessorMask', ctypes.c_size_t), ('Relationship', ctypes.c_int), ('u', U)]


size = wintypes.DWORD(0)
ctypes.windll.kernel32.GetLogicalProcessorInformation(None, ctypes.byref(size))
items = (INFO * (size.value // ctypes.sizeof(INFO)))()
if not ctypes.windll.kernel32.GetLogicalProcessorInformation(items, ctypes.byref(size)):
    raise SystemExit('GetLogicalProcessorInformation failed')
cores = sum(1 for i in items if i.Relationship == 0)   # RelationProcessorCore
lines = {i.u.Cache.LineSize for i in items if i.Relationship == 2 and i.u.Cache.Level == 1 and i.u.Cache.Type in (0, 2)}
key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r'HARDWARE\DESCRIPTION\System\CentralProcessor\0')
name = winreg.QueryValueEx(key, 'ProcessorNameString')[0].strip()
print(f'processor: {name}')
print(f'cores: {cores}, logical processors: {os.cpu_count()}')
print(f"the first-level data cache's line: {', '.join(str(n) for n in sorted(lines))} bytes")
