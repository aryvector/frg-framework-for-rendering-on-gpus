// main.cpp - given. An upload that goes through a staging buffer, or writes mapped memory directly.
#include "Check.hpp"

#include <cstdio>
#include <string>

static std::string g_calls;                    // which calls ran, in order
static bool g_stagingFails = false;            // the third run makes the staging copy fail

static int CopyThroughStaging() { g_calls += "staging "; return g_stagingFails ? -1 : 0; }
static int WriteMapped()        { g_calls += "mapped "; return 0; }
static int MarkResident()       { g_calls += "resident "; return 0; }

static int Upload(bool useStaging)
{
    if (useStaging)
        CHECK(CopyThroughStaging());
    else
        CHECK(WriteMapped());
    CHECK(MarkResident());                     // only once the data is there
    return 0;
}

static bool Expect(const char* label, bool useStaging, bool stagingFails, int wantStatus, const char* wantCalls)
{
    g_calls.clear();
    g_stagingFails = stagingFails;
    const int status = Upload(useStaging);
    std::printf("%-24s returned %2d, ran: %-24s expected %2d, %s\n", label, status, g_calls.c_str(), wantStatus,
                wantCalls);
    return status == wantStatus && g_calls == wantCalls;
}

int main()
{
    bool ok = true;
    ok &= Expect("staging on", true, false, 0, "staging resident ");
    ok &= Expect("staging off", false, false, 0, "mapped resident ");
    ok &= Expect("staging on, copy fails", true, true, -1, "staging ");
    std::printf(ok ? "PASS\n" : "FAIL: each upload must run the one way it was asked for, and stop at a failure\n");
    return ok ? 0 : 1;
}
