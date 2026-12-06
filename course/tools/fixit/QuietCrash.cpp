// QuietCrash.cpp - compiled into every fixit by FixIt.bat; nothing to change here.
// On Windows a program that crashes normally opens a "has stopped working" window and waits for someone to close it,
// which would stop FixIt in the middle. This turns that off before main runs, so a crash just ends the program, and
// FixIt reports it. Elsewhere it does nothing.
#ifdef _WIN32
#include <stdlib.h>
#include <windows.h>

namespace
{
const bool kQuiet = [] {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#ifdef _MSC_VER
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    return true;
}();
} // namespace
#endif
