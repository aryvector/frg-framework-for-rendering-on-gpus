# winport: childprobe.hpp, the Windows stand-in for fork(), alarm() and waitpid() in the render programs

96 render programs in Lessons 59-154 (`lessons/NN/renders/*.cpp`) run each probe in a `fork()`ed child under
`alarm()`, so that a crash or a hang becomes one printed line. cl cannot build them (`sys/wait.h`, `unistd.h`), so
sh2py.py marks their scripts NEEDS-PORT. `childprobe.hpp` gives them the same behaviour on Windows. The child is the
same program started again with CreateProcessA, with the environment variable `CHILDPROBE=<probe number>:<hash of the body's type and the title>`.
That child runs main with its output off, and passes over the probes before its own. At its own probe, it turns
output on, starts a watchdog of `seconds`, runs the body and calls `_exit(0)`. The header's first comment says more.

| file | what |
|---|---|
| childprobe.hpp | the header. Its writer copies it into the lesson's `renders/`, beside the program. |
| selftest.cpp, selftest.py | the self-check: `python3 selftest.py [--header PATH]` builds selftest.cpp with cl `/W4` and TestEngine.bat's flags (/std:c++20 and /std:c++17), runs it with output to pipes and to files, and compares every line. |

## The standard edit (85 of the 96 programs need nothing more)

1. Delete `#include <sys/wait.h>` and `#include <unistd.h>`. Add `#include "childprobe.hpp"` after the first include.
2. Delete the program's own `Case` (the 20 lines from `// Runs body in a child process...` to its closing `}`) and
   put `using childprobe::Case;` in its place. The signature is the same: `Case(title, body, seconds = 10u)`.
3. Copy `childprobe.hpp` into `renders/`. sh2py.py then reports the script as `converted ... READY: measureNN.cpp
   ported (childprobe.hpp beside it)`. It keeps saying NEEDS-PORT while the header is missing or a call to fork,
   waitpid, alarm, sigaction, dladdr, backtrace or popen is left in the code.

`setenv` and `unsetenv` (98, 109, 131) come with the header. `near` and `far` stay usable as names, because the header
undefines windows.h's empty macros. `min` and `max` are not defined (NOMINMAX).

## What changes in the output

| Linux printed | Windows prints |
|---|---|
| `the process still had not finished after the time it was given: it hung` | the same |
| `the process was killed by signal 11` | `the process crashed with exception 0xC0000005 (an access violation)` |
| signal 8, an integer divided by zero | `... 0xC0000094 (an integer divided by zero)` |
| signal 6, abort() or an uncaught C++ exception | `... 0xC0000409 (a fast fail: how abort(), and a C++ exception nobody catches, end a program)` |
| (nothing: a normal exit's code is not printed) | the same |

A page that quotes "killed by signal 11" must quote the Windows line instead. A probe that the program, run again, does
not reach prints `the process never ran the probe: run again, the program did not reach it (childprobe.hpp)`. Every
probe after it then prints the same line. That line is a port fault, never a measurement (see the rules below). When
CreateProcessA cannot start the program again, the probe prints `the process was never started: CreateProcessA failed
with error N (childprobe.hpp)`, N being Windows' error code (2: the program's file is not there), and standard error
gets `childprobe: CreateProcessA failed, error N`.

## Rules a program must keep

- **Code outside the probes must take the same path in every run.** The child counts probes from main's start, and it
  checks the lambda's type and the title, so a different path is reported and not run as the wrong probe. The turns of
  one loop share a lambda, and their titles tell them apart. A shift stays silent only between probes with the same
  lambda and the same title (with `Run` called without a title: the same lambda). Code between probes must not
  branch on an earlier probe's result in a way that skips a probe. In the child, every earlier probe returns
  `Ended{}`: exit code 0, not hung, not crashed.
- **A title must be the same in every run.** A title built from what changes between runs (a time, an address, a
  probe's result) makes every run of that probe report "never ran the probe". In the 96 programs every title is
  a string literal (some chosen by a loop's variable) or an entry of the program's own constant table (scanned in
  reports/prep/TF-D.md).
- **main's own work runs again for every probe.** Work outside the probes is repeated once per probe. Programs that
  create their Vulkan objects inside the bodies (nearly all of them) lose nothing. One that does heavy work in main
  between probes pays for it once per probe.
- **The deadline counts the body only, as alarm() did.** The parent also gives up 300 s after `seconds`, in case the
  run up to the probe itself hangs.
- **Output before the probe.** In the child, stdout and stderr go to NUL until its probe. A DLL that writes through
  its own copy of the C runtime, such as the loader or a layer loaded before the probe, can still be heard there. It
  was not seen in the 6 sample runs: their stderr (words.out) has no extra line.

## Programs that need a hand edit (11 of 96, plus 72's nullcb.cpp and 122's popen)

Write the program's own variant like this. `Run(body, seconds, title = "")` returns `childprobe::Ended {hung, crashed,
missed, code}`, and `How(e)` gives the words that follow "the process ". Pass the title, so that a shift between turns
of one loop is reported:

```cpp
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const childprobe::Ended e = childprobe::Run([&] { /* what the forked child did before body */ body(); }, seconds, title);
    if (e.hung || e.crashed || e.missed) std::printf("    the process %s\n", childprobe::How(e).c_str());
}
```

| Linux | childprobe |
|---|---|
| `WIFSIGNALED(s) && WTERMSIG(s) == SIGALRM` | `e.hung` |
| `WIFSIGNALED(s)`, any other signal | `e.crashed`; `e.code` is the exception's code |
| `WIFEXITED(s) && WEXITSTATUS(s) != 0` | `!e.hung && !e.crashed && !e.missed && e.code != 0` (treat `e.missed` as a failure too) |
| data sent back through a `pipe()` | the child's exit code: `_exit(int(n))`, read as `e.code` (below 0xC0000000) |

| program | edit |
|---|---|
| 91, 92, 128 | Their own Case with extra lines (91 and 92 print the exit code; 128 marks stderr): the form above. |
| 109 | Its Case clears `g_seen` and prints "the layer: nothing" in the child. Put both inside the lambda. Its "was killed by signal %d" line becomes `How(e)`. |
| 84 | `if (fork() == 0) { Versions(); ... } wait(nullptr);` becomes `childprobe::Run([] { Versions(); }, 0u);`. Its Case keeps its `CASE=n` filter (getenv works). |
| 130 | Its five-run loop becomes `Run(..., 60u)`. "hung" is `e.hung`, "killed by signal" is `How(e)`, and "finished, exit code %d" is `e.code`. |
| 60 | Its five-run loop sends the count and the flag through a pipe. Send them as the exit code instead (`count * 2 + flag`): done and run in prep/G (see reports/prep/G.md). |
| 74 | Its `Meminfo` read /proc/meminfo. Replace it with `using childprobe::Meminfo;`: GlobalMemoryStatusEx's total and available physical memory, done and run in prep/G. Its comments still name /proc/meminfo (page text: the writer's). |
| 87, 89 | Their SIGSEGV handlers become `childprobe::OnCrash(report)` in the child (inside the lambda), with `childprobe::ModuleOf(address)` for the module name (selftest case 8). 87's call chain (backtrace, dladdr) needs `CaptureStackBackTrace` plus `ModuleOf`, which was not built here. Their lines name the signal ("signal 11 inside ..."); on Windows they get the exception code. |
| 79 | It passes an opaque fd (VK_KHR_external_memory_fd) to a forked child. Windows needs VK_KHR_external_memory_win32 handles and DuplicateHandle. That is a lesson decision, not a header edit; check first whether lavapipe here offers it. |
| 122 | `popen("\"prog\" ... 2>/dev/null")` becomes `_popen` with `2>NUL`, with the quoting cmd needs. This is not a fork pattern. |
| 72 nullcb.cpp | It includes only `unistd.h`, for `write` in a SIGSEGV handler. Done 12 Dec: the handler and its headers were dropped. The loader 1.4.357 prints its error and ends the program first (exit 0xC0000409), so the handler never ran; nullcb.py prints the exit code. |

## Proof (reports/prep/G.md, reports/prep/TF-D.md)

- selftest.py passes, and 5 planted faults each make it fail. Its case 17 (a loop's turns, shifted) fails with the
  title left out of the probe's name, and its case 18 (the program's file renamed) fails without the CreateProcessA
  words.
- 59, 60, 72, 74, 75 and 81 were ported on copies, built with cl and run. Their outputs were compared with the Linux
  .out files.
- All 96 programs were checked with `cl /Zs /W4` after the standard edit. 85 build, and the header adds no
  diagnostic in any of the 96.
