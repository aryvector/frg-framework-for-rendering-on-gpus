// childprobe.hpp: a probe in a child process: a crash or a hang in the probe becomes one printed line, and the program
// goes on to its next probe.
//
// How it works. The child is this same program started again (CreateProcessA: the same executable, the same command
// line, the same standard output and error) with the environment variable CHILDPROBE set to the probe's number. The
// child runs main from its start with its output thrown away, passes over every probe before its own without running
// their bodies, turns its output back on at its probe, starts a watchdog of `seconds`, runs the body, and ends with
// _exit(0). The parent waits for it and reads its exit code: the watchdog's code means it hung; an exception code
// (0xC.......) means it crashed; anything else is the code the child exited with.
// Not _spawnve: given an environment, the UCRT's block can crash the program (Lessons 10 and 15); CreateProcessA
// with no block passes this process's own environment on.
//
// What the program must keep: the code it runs outside the probes takes the same path every run (a probe the run
// again never reaches, or meets in another place, is reported, never passed over in silence; Case's title must be the
// same in every run). Builds with cl /W4 and TestEngine.bat's flags (/std:c++20 or /std:c++17).
#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX                  // windows.h's min and max macros would break std::min, std::max
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#undef near                       // minwindef.h makes these two empty; the programs use them as names
#undef far

#include <fcntl.h>
#include <io.h>
#include <share.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <typeinfo>

namespace childprobe
{
constexpr unsigned long kHung = 0x48554E47ul;    // "HUNG": the exit code the watchdog ends the child with
constexpr unsigned long kMissed = 0x4D495353ul;  // "MISS": the child ended without reaching its probe

// How a child ended.
struct Ended
{
    bool hung = false;       // still running when its time was up
    bool crashed = false;    // ended by an exception; code is the exception's code (0xC0000005, an access violation)
    bool missed = false;     // run again, the program never reached this probe, or could not be started again
    unsigned long code = 0;  // the exit code, or the exception's code (missed: kMissed, or CreateProcessA's error)
};

namespace detail
{
struct State
{
    int target = 0;       // in a child: the number of the probe it runs (1, 2, ...); 0 in the parent
    size_t kind = 0;      // in a child: its probe's body type and title, hashed (another probe there is a miss)
    int count = 0;        // probes met so far
    bool started = false; // in a child: its probe has begun
    int out = -1, err = -1;

    State()
    {
        char v[48] = {};
        if (GetEnvironmentVariableA("CHILDPROBE", v, DWORD(sizeof v)) == 0) return;
        _putenv_s("CHILDPROBE", "");   // "" removes it: a program the probe starts is not a child of ours
        char* rest = nullptr;
        target = int(std::strtol(v, &rest, 10));
        if (target <= 0 || *rest != ':') { target = 0; return; }
        kind = size_t(std::strtoull(rest + 1, nullptr, 10));
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // a crash ends the child, with no dialog box
        std::fflush(stdout);
        std::fflush(stderr);
        out = _dup(1);
        err = _dup(2);
        int nul = -1;
        if (_sopen_s(&nul, "NUL", _O_WRONLY, _SH_DENYNO, 0) == 0)
        {
            _dup2(nul, 1);   // also sets the process's standard handle, which DLLs loaded later start from
            _dup2(nul, 2);
            _close(nul);
        }
        std::atexit(&State::Missed);
    }
    static void Missed();
};
inline State g_state;   // made before main runs: a child's output is off before main prints anything
inline void State::Missed()
{
    if (!g_state.started) _exit(int(kMissed));
}

inline void (*g_report)(unsigned long, const void*) = nullptr;
inline LONG WINAPI Filter(EXCEPTION_POINTERS* p)
{
    if (g_report) g_report(p->ExceptionRecord->ExceptionCode, p->ExceptionRecord->ExceptionAddress);
    std::fflush(stdout);
    return EXCEPTION_CONTINUE_SEARCH;   // then the process ends with the exception's code, as without the filter
}
} // namespace detail

// In a child process run by Run (true), or in the program as it was started (false).
inline bool InChild() { return detail::g_state.target != 0; }

// Runs body in a child process, which has `seconds` to finish once body starts (0: no limit), and says how it ended.
// Only the child runs body: nothing body changes reaches this process. title (Case passes its own) is
// part of the probe's name, so that the turns of one loop, which share a lambda, are told apart.
template <typename Body>
Ended Run(Body&& body, unsigned seconds, const char* title = "")
{
    detail::State& s = detail::g_state;
    const int index = ++s.count;
    // Each lambda has a type of its own, the same in every run of this program: with the number and the title, it
    // names the probe.
    const size_t kind = std::hash<std::string>{}(std::string(typeid(Body).name()) + '\n' + title);
    if (s.target != 0)   // the child
    {
        if (index != s.target) return Ended{};
        if (kind != s.kind) _exit(int(kMissed));   // another probe at this number: the run took another path
        std::fflush(stdout);
        std::fflush(stderr);
        if (s.out >= 0) _dup2(s.out, 1);
        if (s.err >= 0) _dup2(s.err, 2);
        s.started = true;
        if (seconds > 0u)
            std::thread([seconds] {
                Sleep(DWORD(seconds) * 1000ul);
                TerminateProcess(GetCurrentProcess(), UINT(kHung));
            }).detach();
        body();
        std::fflush(stdout);
        std::fflush(stderr);
        _exit(0);
    }
    std::fflush(stdout);   // the parent
    std::fflush(stderr);
    Ended e;
    char self[2 * MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, DWORD(sizeof self));
    std::string line = GetCommandLineA();
    STARTUPINFOA si{};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    for (HANDLE h : {si.hStdInput, si.hStdOutput, si.hStdError})
        if (h && h != INVALID_HANDLE_VALUE) SetHandleInformation(h, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
    PROCESS_INFORMATION pi{};
    _putenv_s("CHILDPROBE", (std::to_string(index) + ":" + std::to_string(kind)).c_str());
    const BOOL made = CreateProcessA(self, line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi);
    const DWORD why = GetLastError();
    _putenv_s("CHILDPROBE", "");
    if (!made)
    {
        std::fprintf(stderr, "childprobe: CreateProcessA failed, error %lu\n", why);
        e.missed = true;
        e.code = why;
        return e;
    }
    // The child's own watchdog keeps the time from where body starts; this one only stops a child that never gets
    // there (main's run up to the probe is the program's own and has no limit of its own): 300 s more.
    const DWORD wait = seconds > 0u ? DWORD(seconds) * 1000ul + 300000ul : INFINITE;
    if (WaitForSingleObject(pi.hProcess, wait) == WAIT_TIMEOUT)
    {
        TerminateProcess(pi.hProcess, UINT(kHung));
        WaitForSingleObject(pi.hProcess, INFINITE);
    }
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    e.code = code;
    if (code == kHung) e.hung = true;
    else if (code == kMissed) e.missed = true;
    else if ((code & 0xF0000000ul) == 0xC0000000ul || code == 0x80000003ul) e.crashed = true;
    return e;
}

// The words for how it ended, after "the process ".
inline std::string How(const Ended& e)
{
    if (e.hung) return "still had not finished after the time it was given: it hung";
    if (e.missed && e.code != kMissed)   // Run could not start the child; code is CreateProcessA's error
        return "was never started: CreateProcessA failed with error " + std::to_string(e.code) + " (childprobe.hpp)";
    if (e.missed) return "never ran the probe: run again, the program did not reach it (childprobe.hpp)";
    if (!e.crashed) return "exited with code " + std::to_string(int(e.code));
    char hex[16];
    std::snprintf(hex, sizeof hex, "0x%08lX", e.code);
    std::string s = std::string("crashed with exception ") + hex;
    switch (e.code)
    {
        case 0xC0000005ul: return s + " (an access violation)";
        case 0xC0000094ul: return s + " (an integer divided by zero)";
        case 0xC00000FDul: return s + " (a stack overflow)";
        case 0xC0000374ul: return s + " (heap corruption)";
        case 0xC0000409ul: return s + " (a fast fail: how abort(), and a C++ exception nobody catches, end a program)";
        case 0xC000001Dul: return s + " (an illegal instruction)";
        case 0x80000003ul: return s + " (a breakpoint)";
        default: return s;
    }
}

// The render programs' Case: prints title, runs body in a child with `seconds` to finish, and says how it ended if not
// normally (a hang or a crash; an exit code is not printed).
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const Ended e = Run(body, seconds, title);
    if (e.hung || e.crashed || e.missed) std::printf("    the process %s\n", How(e).c_str());
}

// In a child, before body: report(code, address) is called when an exception will end it; the process still ends with
// the exception's code afterwards.
inline void OnCrash(void (*report)(unsigned long code, const void* address))
{
    detail::g_report = report;
    SetUnhandledExceptionFilter(&detail::Filter);
}

// The file name of the module (the program or a DLL: vulkan_lvp.dll) an address is in; "" when in none.
inline std::string ModuleOf(const void* address)
{
    HMODULE m = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCSTR>(address), &m))
        return "";
    char path[2 * MAX_PATH] = {};
    GetModuleFileNameA(m, path, DWORD(sizeof path));
    const char* slash = std::strrchr(path, '\\');
    return slash ? slash + 1 : path;
}

// Meminfo("MemTotal") and Meminfo("MemAvailable"), in bytes: Windows' total and available physical memory
// (GlobalMemoryStatusEx: available = free, zeroed and standby pages). Any other key: 0.
inline uint64_t Meminfo(const char* key)
{
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof m;
    if (!GlobalMemoryStatusEx(&m)) return 0u;
    if (std::strcmp(key, "MemTotal") == 0) return m.ullTotalPhys;
    if (std::strcmp(key, "MemAvailable") == 0) return m.ullAvailPhys;
    return 0u;
}
} // namespace childprobe

// setenv and unsetenv, built on the UCRT's _putenv_s (the UCRT has neither). shortcut: Windows cannot hold an empty
// variable, so setenv(n, "", 1) removes n; a program that needs an empty value must say so itself.
inline int setenv(const char* name, const char* value, int overwrite)
{
    if (!overwrite && GetEnvironmentVariableA(name, nullptr, 0) > 0) return 0;
    return _putenv_s(name, value) == 0 ? 0 : -1;
}
inline int unsetenv(const char* name) { return _putenv_s(name, "") == 0 ? 0 : -1; }
#else   // Linux: the same probe with posix_spawn. A crash is a signal here, not an exception code.

#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <thread>
#include <typeinfo>
#include <vector>

namespace childprobe
{
constexpr unsigned long kHung = SIGUSR1;     // the signal the watchdog ends the child with
constexpr unsigned long kMissed = SIGUSR2;   // the child ended without reaching its probe

// How a child ended.
struct Ended
{
    bool hung = false;       // still running when its time was up
    bool crashed = false;    // ended by a signal; code is the signal's number (11, a segmentation fault)
    bool missed = false;     // run again, the program never reached this probe, or could not be started again
    unsigned long code = 0;  // the exit code, or the signal's number (missed: kMissed, or posix_spawn's error)
};

namespace detail
{
[[noreturn]] inline void End(unsigned long signal)
{
    kill(getpid(), int(signal));
    for (;;) pause();
}

struct State
{
    int target = 0;       // in a child: the number of the probe it runs (1, 2, ...); 0 in the parent
    size_t kind = 0;      // in a child: its probe's body type and title, hashed (another probe there is a miss)
    int count = 0;        // probes met so far
    bool started = false; // in a child: its probe has begun
    int out = -1, err = -1;

    State()
    {
        const char* v = std::getenv("CHILDPROBE");
        if (!v) return;
        const std::string value = v;
        unsetenv("CHILDPROBE");   // a program the probe starts is not a child of ours
        char* rest = nullptr;
        target = int(std::strtol(value.c_str(), &rest, 10));
        if (target <= 0 || *rest != ':') { target = 0; return; }
        kind = size_t(std::strtoull(rest + 1, nullptr, 10));
        prctl(PR_SET_DUMPABLE, 0);   // a crash ends the child, with no core dump
        std::fflush(stdout);
        std::fflush(stderr);
        out = dup(1);
        err = dup(2);
        const int nul = open("/dev/null", O_WRONLY);
        if (nul >= 0)
        {
            dup2(nul, 1);
            dup2(nul, 2);
            close(nul);
        }
        std::atexit(&State::Missed);
    }
    static void Missed();
};
inline State g_state;   // made before main runs: a child's output is off before main prints anything
inline void State::Missed()
{
    if (!g_state.started) End(kMissed);
}

inline void (*g_report)(unsigned long, const void*) = nullptr;
inline void Handler(int signal, siginfo_t*, void* context)
{
    // the instruction it stopped at, as the Windows filter reports it
    const auto* c = static_cast<const ucontext_t*>(context);
#if defined(__x86_64__)
    const void* at = reinterpret_cast<const void*>(c->uc_mcontext.gregs[REG_RIP]);
#else
    const void* at = reinterpret_cast<const void*>(c->uc_mcontext.pc);
#endif
    if (g_report) g_report((unsigned long)signal, at);
    std::fflush(stdout);
    ::signal(signal, SIG_DFL);   // then the process ends with the signal, as without the handler
    raise(signal);
}
} // namespace detail

// In a child process run by Run (true), or in the program as it was started (false).
inline bool InChild() { return detail::g_state.target != 0; }

// Runs body in a child process, which has `seconds` to finish once body starts (0: no limit), and says how it ended.
// Only the child runs body: nothing body changes reaches this process. title (Case passes its own) is
// part of the probe's name, so that the turns of one loop, which share a lambda, are told apart.
template <typename Body>
Ended Run(Body&& body, unsigned seconds, const char* title = "")
{
    detail::State& s = detail::g_state;
    const int index = ++s.count;
    // Each lambda has a type of its own, the same in every run of this program: with the number and the title, it
    // names the probe.
    const size_t kind = std::hash<std::string>{}(std::string(typeid(Body).name()) + '\n' + title);
    if (s.target != 0)   // the child
    {
        if (index != s.target) return Ended{};
        if (kind != s.kind) detail::End(kMissed);   // another probe at this number: the run took another path
        std::fflush(stdout);
        std::fflush(stderr);
        if (s.out >= 0) dup2(s.out, 1);
        if (s.err >= 0) dup2(s.err, 2);
        s.started = true;
        if (seconds > 0u) std::thread([seconds] { sleep(seconds); detail::End(kHung); }).detach();
        body();
        std::fflush(stdout);
        std::fflush(stderr);
        _exit(0);
    }
    std::fflush(stdout);   // the parent
    std::fflush(stderr);
    Ended e;
    std::ifstream f("/proc/self/cmdline", std::ios::binary);
    std::string line((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    std::vector<char*> args;
    for (size_t i = 0; i < line.size(); i += std::strlen(&line[i]) + 1) args.push_back(&line[i]);
    args.push_back(nullptr);
    setenv("CHILDPROBE", (std::to_string(index) + ":" + std::to_string(kind)).c_str(), 1);
    pid_t pid = 0;
    const int why = posix_spawn(&pid, "/proc/self/exe", nullptr, nullptr, args.data(), environ);
    unsetenv("CHILDPROBE");
    if (why != 0)
    {
        std::fprintf(stderr, "childprobe: posix_spawn failed, error %d\n", why);
        e.missed = true;
        e.code = (unsigned long)why;
        return e;
    }
    // The child's own watchdog keeps the time from where body starts; this one only stops a child that never gets
    // there (main's run up to the probe is the program's own and has no limit of its own): 300 s more.
    int status = 0;
    for (unsigned long waited = 0; waitpid(pid, &status, seconds > 0u ? WNOHANG : 0) == 0; ++waited)
    {
        if (waited > (seconds + 300ul) * 1000ul) kill(pid, int(kHung));
        usleep(1000);
    }
    if (WIFEXITED(status)) { e.code = (unsigned long)WEXITSTATUS(status); return e; }
    e.code = (unsigned long)WTERMSIG(status);
    if (e.code == kHung) e.hung = true;
    else if (e.code == kMissed) e.missed = true;
    else e.crashed = true;
    return e;
}

// The words for how it ended, after "the process ".
inline std::string How(const Ended& e)
{
    if (e.hung) return "still had not finished after the time it was given: it hung";
    if (e.missed && e.code != kMissed)   // Run could not start the child; code is posix_spawn's error
        return "was never started: posix_spawn failed with error " + std::to_string(e.code) + " (childprobe.hpp)";
    if (e.missed) return "never ran the probe: run again, the program did not reach it (childprobe.hpp)";
    if (!e.crashed) return "exited with code " + std::to_string(int(e.code));
    const std::string s = "crashed with signal " + std::to_string(e.code);
    switch (e.code)
    {
        case SIGSEGV: return s + " (SIGSEGV, a segmentation fault)";
        case SIGFPE: return s + " (SIGFPE, an integer divided by zero)";
        case SIGABRT: return s + " (SIGABRT: how abort(), and a C++ exception nobody catches, end a program)";
        case SIGILL: return s + " (SIGILL, an illegal instruction)";
        case SIGTRAP: return s + " (SIGTRAP, a breakpoint)";
        case SIGBUS: return s + " (SIGBUS, a bus error)";
        default: return s;
    }
}

// The render programs' Case: prints title, runs body in a child with `seconds` to finish, and says how it ended if not
// normally (a hang or a crash; an exit code is not printed).
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const Ended e = Run(body, seconds, title);
    if (e.hung || e.crashed || e.missed) std::printf("    the process %s\n", How(e).c_str());
}

// In a child, before body: report(signal, address) is called when a signal will end it; the process still ends with
// that signal afterwards.
inline void OnCrash(void (*report)(unsigned long code, const void* address))
{
    detail::g_report = report;
    static char stack[65536];   // a stack of its own: a stack overflow leaves none
    stack_t own{};
    own.ss_sp = stack;
    own.ss_size = sizeof stack;
    sigaltstack(&own, nullptr);
    struct sigaction a{};
    a.sa_sigaction = &detail::Handler;
    a.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
    for (int signal : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT}) sigaction(signal, &a, nullptr);
}

// The file name of the module (the program or a library: libvulkan_lvp.so) an address is in; "" when in none.
inline std::string ModuleOf(const void* address)
{
    Dl_info info{};
    if (!dladdr(address, &info) || !info.dli_fname) return "";
    const char* slash = std::strrchr(info.dli_fname, '/');
    return slash ? slash + 1 : info.dli_fname;
}

// Meminfo("MemTotal") and Meminfo("MemAvailable"), in bytes, from /proc/meminfo. Any other key: 0.
inline uint64_t Meminfo(const char* key)
{
    if (std::strcmp(key, "MemTotal") != 0 && std::strcmp(key, "MemAvailable") != 0) return 0u;
    std::ifstream f("/proc/meminfo");
    std::string name;
    for (uint64_t value = 0; f >> name >> value; f.ignore(64, '\n'))
        if (name == std::string(key) + ':') return value * 1024u;
    return 0u;
}
} // namespace childprobe
#endif
