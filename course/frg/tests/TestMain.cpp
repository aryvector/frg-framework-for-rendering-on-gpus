/**
 * @file    TestMain.cpp
 * @brief   Test entry point and the plain-language reporter.
 * @details doctest's stock output is aimed at people who wrote the test. This
 *          reporter is aimed at people trying to pass it: what broke, why it
 *          matters, what to reconsider. File names, line numbers and expression
 *          internals live behind TestEngine's verbose word (TestEngine 1 verbose).
 */
#define DOCTEST_CONFIG_IMPLEMENT   // main is at the bottom: it can also run each test on its own (RunIsolated)
#include "doctest.h"
#include "../../tools/course/Progress.hpp"   // records each lesson's result for the course pages
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include "TestSupport.hpp"
#include "GpuSupport.hpp"

namespace {
// Unbuffered, before doctest's own main runs: through a pipe (the course helper, an editor task), a run that hangs and is
// then killed would otherwise lose every line it printed - the FAILED line that explains the hang included (found 28 September).
const bool kUnbufferedOutput = [] { std::setvbuf(stdout, nullptr, _IONBF, 0); return true; }();
} // namespace

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

namespace
{

/// The script that runs these tests, as the messages name it.
#ifdef _WIN32
const char* const kTestEngine = "TestEngine.bat";
#else
const char* const kTestEngine = "frg/TestEngine.sh";
#endif

/// Lesson titles, so output says what the lesson is rather than just "L01".
const char* LessonTitle(const std::string& suite)
{
    // Generated from docs/SYLLABUS.md by tools/sync_test_titles.py. Do not edit by hand.
    if (suite == "L01") return "UniqueHandle — owning a Vulkan handle";
    if (suite == "L05") return "The log and the instance";
    if (suite == "L06") return "Device selection and feature chaining";
    if (suite == "L10") return "Errors and the command line";
    if (suite == "L11") return "The memory allocator";
    if (suite == "L15") return "Buffers and staging";
    if (suite == "L16") return "Mapped memory: coherent or not";
    if (suite == "L17") return "SPIR-V reflection";
    if (suite == "L21") return "Shaders and the pipeline builder";
    if (suite == "L22") return "Primitive assembly and topology";
    if (suite == "L23") return "Lines, points and polygon mode";
    if (suite == "L24") return "Clipping, depth clamp and the viewport";
    if (suite == "L25") return "Rasterisation rules, sample locations and depth bias";
    if (suite == "L26") return "Images, samplers and layouts";
    if (suite == "L30") return "Descriptors in practice";
    if (suite == "L31") return "Descriptor writing and update";
    if (suite == "L32") return "Push descriptors, dynamic offsets and descriptor copies";
    if (suite == "L36") return "The swapchain";
    if (suite == "L37") return "Frame pacing and resource rings";
    if (suite == "L41") return "Bindless descriptor indexing";
    if (suite == "L42") return "The bindless table";
    if (suite == "L45") return "Multisampling and resolve";
    if (suite == "L47") return "Pipeline caching";
    if (suite == "L48") return "Image types in use";
    if (suite == "L49") return "Formats and their rules";
    if (suite == "L50") return "Format support: ask before you use";
    if (suite == "L51") return "Compressed formats";
    if (suite == "L52") return "Testing: ask before you test";
    if (suite == "L53") return "Testing: checking results";
    if (suite == "L54") return "Testing: sweeps and edge cases";
    if (suite == "L55") return "Compute pipelines";
    if (suite == "L59") return "Multi-queue submission";
    if (suite == "L60") return "Command pools per thread";
    if (suite == "L61") return "Secondary command buffers and inherited queries";
    if (suite == "L65") return "The render graph, part one";
    if (suite == "L66") return "The render graph, part two";
    if (suite == "L67") return "Render passes and subpasses";
    if (suite == "L69") return "Events and split barriers";
    if (suite == "L72") return "Testing: stress and hazards";
    if (suite == "L73") return "Sparse resources";
    if (suite == "L74") return "The streaming allocator";
    if (suite == "L78") return "Robustness and null descriptors";
    if (suite == "L79") return "External memory and semaphores";
    if (suite == "L80") return "Timestamp queries";
    if (suite == "L81") return "Occlusion and pipeline statistics queries";
    if (suite == "L82") return "Indirect command buffers";
    if (suite == "L84") return "Conditional rendering";
    if (suite == "L87") return "Transform feedback";
    if (suite == "L88") return "The GPU scene representation";
    if (suite == "L89") return "The meshlet pipeline builder";
    if (suite == "L91") return "Meshlet generation and culling";
    if (suite == "L92") return "When mesh shaders lose";
    if (suite == "L93") return "Indirect command generation";
    if (suite == "L94") return "Render target management";
    if (suite == "L98") return "Multi-pass orchestration";
    if (suite == "L99") return "Pipeline variants and permutations";
    if (suite == "L100") return "Dynamic state";
    if (suite == "L101") return "Shader objects and pipeline libraries";
    if (suite == "L104") return "Conservative rasterisation, enabled";
    if (suite == "L106") return "Scene update and dirty tracking";
    if (suite == "L108") return "Device lost, device fault and debug labels";
    if (suite == "L109") return "The validation layer's other tools";
    if (suite == "L110") return "Measuring what the CPU stopped doing";
    if (suite == "L113") return "Testing: from the spec to a test";
    if (suite == "L114") return "Acceleration structure basics";
    if (suite == "L118") return "AS memory management";
    if (suite == "L119") return "The ray tracing pipeline builder";
    if (suite == "L123") return "The shader binding table";
    if (suite == "L124") return "Hit records for a scene";
    if (suite == "L128") return "Hybrid pass orchestration";
    if (suite == "L129") return "Traced shadow integration";
    if (suite == "L133") return "Performance of tracing";
    if (suite == "L134") return "Path tracer scaffolding";
    if (suite == "L138") return "Accumulation buffers";
    if (suite == "L139") return "Random numbers per pixel";
    if (suite == "L144") return "Low-discrepancy sequences";
    if (suite == "L145") return "Reservoir storage";
    if (suite == "L149") return "Reservoir validation";
    if (suite == "L151") return "The denoiser pass";
    return "";
}

/// "Lesson 15 · Buffers and staging": how a suite is headed, in a normal run and an isolated one alike.
std::string SuiteHeading(const std::string& suite)
{
    if (suite == "bonus") return "The harder problems (bonus)";   // "Lesson bonus", until 3 November
    const char* title = LessonTitle(suite);
    std::string number = suite.size() > 1 && suite[0] == 'L' ? suite.substr(1) : suite;
    return (suite == "craft" ? "" : "Lesson ") + number + (*title ? std::string(" \xc2\xb7 ") + title : "");
}

/// Wraps text to a column, indenting continuation lines, so long explanations
/// stay readable in a terminal.
void PrintWrapped(const std::string& text, const char* indent, size_t width)
{
    size_t lineStart = 0;
    while (lineStart < text.size()) {
        size_t take = width;
        if (lineStart + take >= text.size()) {
            std::printf("%s%s\n", indent, text.substr(lineStart).c_str());
            return;
        }
        const size_t space = text.rfind(' ', lineStart + take);
        if (space != std::string::npos && space > lineStart) {
            take = space - lineStart;
        }
        std::printf("%s%s\n", indent, text.substr(lineStart, take).c_str());
        lineStart += take;
        while (lineStart < text.size() && text[lineStart] == ' ') { ++lineStart; }
    }
}

struct Failure
{
    std::string expression;
    std::string values;
    bool        crash{false};   ///< the test crashed: its hint would mislead
    std::string message;        ///< CHECK_MESSAGE's text, or an INFO's: what the check says went wrong
};

struct ListedTest { std::string suite, name; };
/// What --list-test-cases found, filled by PlainReporter::report_query.
std::vector<ListedTest>& ListedTests() { static std::vector<ListedTest> v; return v; }

struct PlainReporter : public doctest::IReporter
{
    const doctest::ContextOptions& options;
    std::string currentSuite;
    std::string currentTest;
    std::vector<Failure> failures;
    int passedCases = 0;
    int totalCases = 0;
    int skippedCases = 0;   ///< GPU tests without a device: counted apart, never as passed
    int failedLesson = 0;   ///< the lesson whose tests failed: 0 none yet, -1 more than one (for the verbose line)
    std::string lastPrintedSuite;

    // Per lesson, for the course pages: tallies and each failure with its place.
    struct LessonTally { int passed = 0, failed = 0, noDevice = 0; std::vector<FRG::Course::RecordError> errors; };
    std::map<int, LessonTally> byLesson;
    const char* lastFile = "";
    int lastLine = 0;

    static int LessonOf(const std::string& suite)
    {
        if (suite == "craft" || suite == "bonus") return 0;
        std::string digits;
        for (char ch : suite) if (std::isdigit(static_cast<unsigned char>(ch))) digits += ch;
        return digits.empty() ? 0 : std::atoi(digits.c_str());
    }

    explicit PlainReporter(const doctest::ContextOptions& in) : options(in) {}

    // --list-test-cases: the tests the filters select, in the order they would run. RunIsolated asks for them.
    void report_query(const doctest::QueryData& query) override
    {
        for (unsigned i = 0; i < query.num_data; ++i)
            if (const doctest::TestCaseData* t = query.data[i])
                ListedTests().push_back({t->m_test_suite ? t->m_test_suite : "", t->m_name ? t->m_name : ""});
    }
    void test_run_start() override {}
    void test_case_reenter(const doctest::TestCaseData&) override {}
    void subcase_start(const doctest::SubcaseSignature&) override {}
    void subcase_end() override {}
    void test_case_skipped(const doctest::TestCaseData&) override {}

    void test_case_start(const doctest::TestCaseData& data) override
    {
        currentSuite = data.m_test_suite ? data.m_test_suite : "";
        currentTest  = data.m_name ? data.m_name : "";
        FRG::Test::CurrentTitle() = currentTest;
        failures.clear();
        ++totalCases;

        if (currentSuite != lastPrintedSuite) {
            lastPrintedSuite = currentSuite;
            std::printf("\n%s\n\n", SuiteHeading(currentSuite).c_str());
        }
    }

    void test_case_exception(const doctest::TestCaseException& e) override
    {
        Failure f;
        // doctest catches a crash as well as an exception: an access violation, say, which it reports here and then ends
        // the run (doctest.h, handleException: std::exit). A crash is not a failed check (found 28 September, when a
        // crash came out as an ordinary failure, with a hint that could only mislead).
        f.crash = e.is_crash;
        f.expression = e.is_crash ? "the test crashed" : "the test threw an exception";
        f.values = e.error_string.c_str();
        failures.push_back(f);
        // Named at once: this line is how RunOne tells a crashed test from a failed one, as both end with exit code 1.
        if (e.is_crash) { std::printf("\n  CRASHED  %s\n           %s\n", currentTest.c_str(), f.values.c_str()); std::fflush(stdout); }
    }

    void log_assert(const doctest::AssertData& data) override
    {
        if (!data.m_failed) {
            return;
        }
        Failure f;
        f.expression = data.m_expr ? data.m_expr : "";
        f.values = data.m_decomp.c_str();
        // CHECK_MESSAGE and INFO reach a reporter as active contexts, not as part of the assertion: read them, or a
        // check's own explanation is never shown (found 28 September — every CHECK_MESSAGE until then was silent).
        const int contexts = doctest::IReporter::get_num_active_contexts();
        const doctest::IContextScope* const* context = doctest::IReporter::get_active_contexts();
        for (int i = 0; i < contexts; ++i) {
            std::ostringstream text;
            context[i]->stringify(&text);
            if (!text.str().empty()) f.message += (f.message.empty() ? "" : "; ") + text.str();
        }
        failures.push_back(f);
        lastFile = data.m_file ? data.m_file : "";
        lastLine = data.m_line;
    }

    // FAIL, FAIL_CHECK (and MESSAGE, WARN) reach a reporter here, not in log_assert: a FAIL is a failed check like any
    // other, or a test whose only failure is a FAIL is counted as passing (found 8 November, measured).
    void log_message(const doctest::MessageData& data) override
    {
        if ((data.m_severity & (doctest::assertType::is_check | doctest::assertType::is_require)) == 0) return;
        Failure f;
        f.expression = (data.m_severity & doctest::assertType::is_require) ? "FAIL" : "FAIL_CHECK";
        f.message = data.m_string.c_str();
        failures.push_back(f);
        lastFile = data.m_file ? data.m_file : "";
        lastLine = data.m_line;
    }

    void test_case_end(const doctest::CurrentTestCaseStats&) override
    {
        if (failures.empty() && FRG::Test::Skipped().count(currentTest)) {   // skipped: neither passed nor failed
            ++skippedCases;
            // Skipped for want of any device (no reason given, GpuSupport.hpp): the lesson's GPU work never ran, so the
            // lesson is not recorded as passed. A test skipped for something one GPU lacks keeps its reason, and no say.
            if (const int lesson = LessonOf(currentSuite); lesson > 0 && !FRG::Test::SkipReasons().count(currentTest)) {
                LessonTally& t = byLesson[lesson];
                ++t.noDevice;
                t.errors.push_back({currentTest, "skipped, no Vulkan device", "", 0});
            }
            return;
        }
        if (const int lesson = LessonOf(currentSuite); lesson > 0) {
            LessonTally& t = byLesson[lesson];
            if (failures.empty()) {
                ++t.passed;
            } else {
                ++t.failed;
                std::string detail;
                for (const Failure& f : failures)
                    detail += f.expression + (f.values.empty() || f.values == f.expression ? "" : "  got: " + f.values)
                              + (f.message.empty() ? "" : "  - " + f.message) + "\n";
                std::error_code ec;
                t.errors.push_back({currentTest, detail,
                                    std::filesystem::absolute(lastFile, ec).generic_string(), lastLine});
            }
        }
        if (failures.empty()) {
            ++passedCases;
            return;
        }

        std::printf("  FAILED   %s\n", currentTest.c_str());
        if (const int lesson = LessonOf(currentSuite); lesson > 0)
            failedLesson = (failedLesson == 0 || failedLesson == lesson) ? lesson : -1;
        for (const Failure& f : failures) {
            if (!f.values.empty() && f.values != f.expression) {
                std::printf("           %s\n", f.expression.c_str());
                std::printf("             got: %s\n", f.values.c_str());
            } else {
                std::printf("           %s\n", f.expression.c_str());
            }
            if (!f.message.empty()) PrintWrapped(f.message, "             ", 66);
        }

        if (std::any_of(failures.begin(), failures.end(), [](const Failure& f) { return f.crash; })) {
            const int lesson = LessonOf(currentSuite);
            const std::string again = std::string(kTestEngine) + " " + std::to_string(lesson) + " sanitize";
            std::printf("\n           A crash is not a failed check\n");
            // An integer division by zero stops at the line that divides: the memory advice below would mislead (23-REVIEW S2).
            if (std::any_of(failures.begin(), failures.end(),
                            [](const Failure& f) { return f.crash && (f.values.find("Divide by zero") != std::string::npos || f.values.find("SIGFPE") != std::string::npos); })) {
                PrintWrapped("This one is an integer division by zero. The program stopped at the line that divides, so the "
                             "mistake is there, or in the code that reached it with a divisor of 0.", "             ", 66);
                std::printf("\n");
                return;
            }
            PrintWrapped("It usually means memory was written where it should not have been, and the crash came later, "
                         "somewhere unrelated to the mistake - so this test's hint would mislead. Run the same lesson under "
                         "AddressSanitizer to find the line:", "             ", 66);
            std::printf("                 %s\n\n", again.c_str());
            return;
        }
        const auto it = FRG::Test::MetaRegistry().find(currentTest);
        if (it != FRG::Test::MetaRegistry().end()) {
            if (!it->second.why.empty()) {
                std::printf("\n           Why this matters\n");
                PrintWrapped(it->second.why, "             ", 66);
            }
            if (!it->second.hint.empty()) {
                std::printf("\n           Hint\n");
                PrintWrapped(it->second.hint, "             ", 66);
            }
        }
        std::printf("\n");
    }

    void test_run_end(const doctest::TestRunStats&) override
    {
        const auto& notes = FRG::Test::Advisories();
        if (!notes.empty()) {
            std::printf("\nAdvisories  (these do not fail the run)\n\n");
            for (const std::string& n : notes) {
                PrintWrapped(n, "  ", 70);
                std::printf("\n");
            }
        }

        RecordLessons();
        if (totalCases == 0) {
            // An empty run is not a pass. It used to print "0 of 0 passing" and succeed: eleven
            // lessons named their suite "Lesson NN" where TestEngine filters on "LNN", and ran nothing.
            std::printf("\n  No tests ran. If you asked for one lesson, either it has no tests yet, or its\n"
                        "  tests are not in a suite named for it — TEST_SUITE(\"L\" and its number) — so nothing was checked.\n\n");
            std::fflush(stdout);
            std::exit(2);
        }
        // A crash ends the run here (doctest.h, reportFatal), and the tests after the crashed one never start: count them, from the list
        // main() made before running, or "20 of 21" in a lesson of 23 hides two tests (found 3 November).
        const int selected = static_cast<int>(ListedTests().size());
        const int notRun = selected > totalCases ? selected - totalCases : 0;
        const int ran = totalCases - skippedCases;
        std::printf("\n  %d of %d passing.", passedCases, ran + notRun);
        if (notRun > 0)
            std::printf("   %d not run: the run stopped at the crash.", notRun);
        if (skippedCases > 0 && !FRG::Test::SkipReasons().empty()) {
            // Skipped on a GPU that lacks something: say what, test by test.
            std::set<std::string> seen;                          // each reason once, however many tests share it
            std::string why;
            for (const auto& [title, reason] : FRG::Test::SkipReasons())
                if (seen.insert(reason).second)
                    why += (why.empty() ? "" : "; ") + reason;
            std::printf("   %d GPU test%s skipped: %s.", skippedCases, skippedCases == 1 ? "" : "s", why.c_str());
        } else if (skippedCases > 0)
            std::printf("   %d GPU test%s skipped: no Vulkan device%s.", skippedCases, skippedCases == 1 ? "" : "s",
                        std::getenv("FRG_TEST_NO_GPU") ? " (FRG_TEST_NO_GPU is set)" : " - install a driver, or the SDK's lavapipe, to run them");
        if (passedCases != ran + notRun) {
            // The word TestEngine takes is "verbose" after the lesson number, not "--verbose": TestEngine ignored that
            // one, so a learner who followed this line got the same output again (found 7 November, Lesson 01 review).
            const char* engine = kTestEngine;
            if (failedLesson > 0)
                std::printf("\n  For file, line and expression detail:  %s %d verbose", engine, failedLesson);
            else
                std::printf("\n  For file, line and expression detail:  %s N verbose  (N: the lesson)", engine);
        }
        std::printf("\n\n");
    }

    /// Your code for a lesson: the headers whose design-discussion link names it
    /// (frg/include/<Module>/<Name>.hpp), the matching frg/src/<Module>/<Name>.cpp, and any
    /// source file that includes one of them (#include <Module/Name.hpp>).
    static std::vector<std::string> CodeFor(int lesson)
    {
        namespace fs = std::filesystem;
        std::vector<std::string> out;
        const fs::path root = FRG::Course::CourseRoot();
        if (root.empty()) return out;
        char tag[32]; std::snprintf(tag, sizeof tag, "lessons/%02d-", lesson);
        std::error_code ec;
        const fs::path include = root / "frg" / "include", src = root / "frg" / "src";
        std::vector<std::string> headers;   // "Module/Name.hpp", as an #include names it
        for (auto it = fs::recursive_directory_iterator(include, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            if (it->path().extension() == ".hpp" && FRG::Course::ReadFile(it->path(), 4096).find(tag) != std::string::npos) {
                out.push_back(it->path().string());
                headers.push_back(it->path().lexically_relative(include).generic_string());
            }
        if (headers.empty()) return out;
        ec.clear();
        for (auto it = fs::recursive_directory_iterator(src, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (it->path().extension() != ".cpp") continue;
            const std::string rel = fs::path(it->path().lexically_relative(src)).replace_extension(".hpp").generic_string();
            const std::string text = FRG::Course::ReadFile(it->path());
            for (const std::string& h : headers)
                if (rel == h || text.find(h) != std::string::npos) { out.push_back(it->path().string()); break; }
        }
        return out;
    }

    void RecordLessons()
    {
        for (auto& [lesson, t] : byLesson) {
            FRG::Course::Record r;
            r.kind = "engine"; r.lesson = lesson; r.pass = t.failed == 0 && t.noDevice == 0;
            r.passed = t.passed; r.failed = t.failed; r.errors = t.errors; r.files = CodeFor(lesson);
            FRG::Course::WriteRecord(r);
        }
    }
};

DOCTEST_REGISTER_REPORTER("plain", 1, PlainReporter);

} // namespace

// ------------------------------------------------------------------------------------------------ each test on its own
// TestEngine builds the tests with stand-ins for the functions not written yet (tools/MissingReport.cpp, --stubs) and
// runs them with --frg-isolate. Each test then runs in a process of its own: one that needs a missing function reaches
// its stand-in, which prints "FRG_WAITING_FOR <function>" and ends that process; every other test runs as normal. So a
// lesson's tests turn green one by one as its functions are written, instead of all waiting for the last of them.
// A process each, because a stand-in cannot return or throw: it takes the place of functions declared noexcept,
// destructors among them, and an exception through one of those ends the program.

#include <filesystem>
#include <fstream>
#ifdef _WIN32
#include <io.h>
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{

struct Outcome
{
    enum class Kind { Passed, Waiting, Skipped, Failed, Crashed } kind{Kind::Failed};
    std::string detail;   ///< what it waits for, or the test's own report of its failure
    int code{0};          ///< the process's exit code
};

std::string Quoted(const std::string& arg)
{
    return "\"" + arg + "\"";                     // no argument here contains a quote
}

void SetVariable(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value && *value) setenv(name, value, 1);
    else unsetenv(name);
#endif
}

/// Runs one test - the k-th the filters select - in a process of its own, and reads how it ended.
Outcome RunOne(const std::string& self, const std::vector<std::string>& args, unsigned k, const std::filesystem::path& out)
{
    std::string command = Quoted(self);
    for (const std::string& a : args) command += " " + Quoted(a);
    command += " " + Quoted("-f=" + std::to_string(k)) + " " + Quoted("-l=" + std::to_string(k)) + " " + Quoted("--frg-out=" + out.string());
#ifdef _WIN32
    command = "\"" + command + "\"";              // cmd /c drops the outer quotes and keeps the inner ones
    std::fflush(stdout);
    const int code = std::system(command.c_str());
#else
    std::fflush(stdout);
    const int status = std::system(command.c_str());
    // A signal that ended the test, as a negative number: the shell reports it as 128 and the signal.
    const int exited = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
    const int code = exited > 128 ? 128 - exited : exited;
#endif
    std::string text;
    { std::ifstream in(out, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); text = ss.str(); }
    std::error_code ec;
    std::filesystem::remove(out, ec);

    Outcome o;
    if (const size_t at = text.find("\nFRG_WAITING_FOR "); at != std::string::npos) {
        const size_t from = at + 17, to = text.find('\n', from);
        o.kind = Outcome::Kind::Waiting;
        o.detail = text.substr(from, to == std::string::npos ? std::string::npos : to - from);
        if (!o.detail.empty() && o.detail.back() == '\r') o.detail.pop_back();
        return o;
    }
    // The test's own report: from its FAILED or CRASHED line to the run's summary. With neither (a crash the test framework
    // could not catch), nothing of the child's is shown but its last lines, which may say what it was doing.
    std::string body;
    const size_t f = text.find("\n  FAILED"), c = text.find("\n  CRASHED");
    if (f != std::string::npos || c != std::string::npos) {
        body = text.substr((f != std::string::npos ? f : c) + 1);   // the FAILED block, which carries the advice, when there is one
        if (const size_t end = body.find("\n  0 of "); end != std::string::npos) body = body.substr(0, end);
        std::erase(body, '\r');                   // read in binary, printed in text mode: a kept \r would print as \r\r\n
    } else {
        std::vector<std::string> lines; std::istringstream in(text);
        for (std::string line; std::getline(in, line);) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty() && line.rfind("Lesson ", 0) != 0 && line.find(" of ") == std::string::npos) lines.push_back(line);
        }
        for (size_t i = lines.size() > 8 ? lines.size() - 8 : 0; i < lines.size(); ++i) body += "           " + lines[i] + "\n";
    }
    while (!body.empty() && (body.back() == '\n' || body.back() == '\r')) body.pop_back();
    o.detail = body;
    const bool exception = code < 0;              // 0xC0000005 and the like, or a signal: an exception nothing caught
    if (exception || c != std::string::npos) { o.kind = Outcome::Kind::Crashed; o.code = code; return o; }
    if (code == 0 && text.find("  1 of 1 passing.") != std::string::npos) { o.kind = Outcome::Kind::Passed; return o; }
    if (const size_t at = text.find("GPU test skipped: "); code == 0 && at != std::string::npos) {
        o.kind = Outcome::Kind::Skipped;
        const size_t from = at + std::strlen("GPU test skipped: ");
        o.detail = text.substr(from, text.find_first_of(".\r\n", from) - from);   // "no Vulkan device", or what the GPU lacks
        for (const char* tail : {" - ", " ("})                    // "no Vulkan device - install a driver ...": the reason only
            if (const size_t cut = o.detail.find(tail); cut != std::string::npos) o.detail.resize(cut);
        return o;
    }
    o.kind = Outcome::Kind::Failed; o.code = code;
    return o;
}

/// The lines printed for a test that failed or crashed: its own report when it made one, else a line naming it.
std::string Report(const std::string& name, const Outcome& o)
{
    const bool crashed = o.kind == Outcome::Kind::Crashed;
    std::string how;
#ifdef _WIN32
    if (crashed && o.code < 0) { char hex[16]; std::snprintf(hex, sizeof hex, "0x%08X", static_cast<unsigned>(o.code)); how = std::string("   (exception ") + hex + ")"; }
#else
    if (crashed && o.code < 0) how = std::string("   (") + strsignal(-o.code) + ")";
#endif
    std::string d = o.detail;
    if (d.rfind("  FAILED   ", 0) == 0 || d.rfind("  CRASHED  ", 0) == 0) {
        if (crashed) d.replace(0, 11, "  CRASHED  ");
        const size_t eol = d.find('\n');
        return d.insert(eol == std::string::npos ? d.size() : eol, how);
    }
    std::string head = (crashed ? "  CRASHED  " : "  FAILED   ") + name + how;
    if (!crashed && o.code != 0 && o.code != 1) head += "   (exit code " + std::to_string(o.code) + ")";
    return d.empty() ? head : head + "\n" + d;
}


/// --frg-isolate: list the tests the filters select, run each in a process of its own, and report them together.
int RunIsolated(const std::string& self, const std::vector<std::string>& args)
{
    {
        std::vector<std::string> list = args;
        list.push_back("--list-test-cases");
        std::vector<const char*> argv{self.c_str()};
        for (const std::string& a : list) argv.push_back(a.c_str());
        doctest::Context context;
        context.applyCommandLine(static_cast<int>(argv.size()), argv.data());
        context.setOption("reporters", "plain");
        context.run();
    }
    const std::vector<ListedTest> tests = ListedTests();
    std::vector<std::string> childArgs;           // the children always use the plain reporter: its lines are what is read
    for (const std::string& a : args) if (a.rfind("-r=", 0) != 0 && a.rfind("--reporters=", 0) != 0) childArgs.push_back(a);
    childArgs.push_back("-r=plain");
    if (tests.empty()) {
        std::printf("\n  No tests ran. If you asked for one lesson, either it has no tests yet, or its\n"
                    "  tests are not in a suite named for it.\n\n");
        return 2;
    }

    // The children record nothing: their results are not a lesson's. This process records the lesson as a whole.
    const char* noRecord = std::getenv("FRG_NO_RECORD");
    const std::string keptNoRecord = noRecord ? noRecord : "";
    SetVariable("FRG_NO_RECORD", "1");

    std::error_code ec;
    const std::filesystem::path dir = std::filesystem::temp_directory_path(ec);
    std::map<std::string, std::vector<std::pair<std::string, Outcome>>> bySuite;
    std::vector<std::string> suiteOrder;
    for (unsigned k = 1; k <= tests.size(); ++k) {
        const ListedTest& t = tests[k - 1];
        if (!bySuite.count(t.suite)) suiteOrder.push_back(t.suite);
#ifdef _WIN32
        const int pid = _getpid();
#else
        const int pid = getpid();
#endif
        const std::filesystem::path out = dir / ("frg-test-" + std::to_string(pid) + "-" + std::to_string(k) + ".txt");
        bySuite[t.suite].push_back({t.name, RunOne(self, childArgs, k, out)});
    }
    SetVariable("FRG_NO_RECORD", noRecord ? keptNoRecord.c_str() : nullptr);

    int passed = 0, waiting = 0, skipped = 0, failed = 0, crashed = 0, total = 0;
    for (const std::string& suite : suiteOrder) {
        std::printf("\n%s\n\n", SuiteHeading(suite).c_str());
        PlainReporter::LessonTally tally;
        for (const auto& [name, o] : bySuite[suite]) {
            ++total;
            switch (o.kind) {
            case Outcome::Kind::Passed:  ++passed;  std::printf("  ok        %s\n", name.c_str()); ++tally.passed; break;
            case Outcome::Kind::Skipped: ++skipped; std::printf("  skipped   %s   (%s)\n", name.c_str(), o.detail.c_str()); break;
            case Outcome::Kind::Waiting:
                ++waiting; ++tally.failed;
                std::printf("  waiting   %s\n            for %s\n", name.c_str(), o.detail.c_str());
                tally.errors.push_back({name, "waiting for " + o.detail, "", 0});
                break;
            case Outcome::Kind::Failed:
            case Outcome::Kind::Crashed:
                ++(o.kind == Outcome::Kind::Crashed ? crashed : failed); ++tally.failed;
                std::printf("%s\n", Report(name, o).c_str());
                tally.errors.push_back({name, Report(name, o), "", 0});
                break;
            }
        }
        if (const int lesson = PlainReporter::LessonOf(suite); lesson > 0) {
            FRG::Course::Record r;
            r.kind = "engine"; r.lesson = lesson; r.pass = false;
            r.passed = tally.passed; r.failed = tally.failed; r.errors = tally.errors; r.files = PlainReporter::CodeFor(lesson);
            FRG::Course::WriteRecord(r);
        }
    }
    const int ran = total - skipped;
    std::printf("\n  %d of %d passing.", passed, ran);
    if (waiting > 0) std::printf("  %d waiting for functions not written yet.", waiting);
    if (failed > 0) std::printf("  %d failed.", failed);
    if (crashed > 0) std::printf("  %d crashed.", crashed);
    if (skipped > 0) {
        bool noDevice = true;                     // every skip for want of a device, or some for what a GPU lacks
        for (const auto& [suite, outcomes] : bySuite)
            for (const auto& [name, o] : outcomes)
                if (o.kind == Outcome::Kind::Skipped && o.detail != "no Vulkan device") noDevice = false;
        std::printf("  %d GPU test%s skipped: %s.", skipped, skipped == 1 ? "" : "s", noDevice ? "no Vulkan device" : "the reason is beside each");
    }
    std::printf("\n\n");
    return passed == ran ? 0 : 1;
}

} // namespace

#if defined(_WIN32)
// kernel32's code-page functions, declared here rather than through <windows.h> and its macros (as shadertool does).
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int codePage);
extern "C" __declspec(dllimport) unsigned int __stdcall GetConsoleOutputCP(void);
#endif

int main(int argc, char** argv)
{
#if defined(_WIN32)
    // The output is UTF-8 (the "·" in "Lesson 24 · title"); a new console reads it in its own code page and showed "┬╖"
    // (24-WRITER, 4 December). 65001 is CP_UTF8; the console gets its own code page back when the tests end.
    // 0: the process has no console. A run ended from outside (taskkill) skips the restore; the console keeps 65001.
    static const unsigned int consoleCodePage = GetConsoleOutputCP();
    if (consoleCodePage != 0 && consoleCodePage != 65001u && SetConsoleOutputCP(65001u))
        std::atexit([] { SetConsoleOutputCP(consoleCodePage); });
#endif
    bool isolate = false;
    std::string out;
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--frg-isolate") isolate = true;
        else if (a.rfind("--frg-out=", 0) == 0) out = a.substr(10);
        else args.push_back(a);
    }
    if (!out.empty()) {                            // a child of RunIsolated: everything it prints goes to its file
        if (std::freopen(out.c_str(), "w", stdout)) {
#ifdef _WIN32
            _dup2(_fileno(stdout), _fileno(stderr));
#else
            dup2(fileno(stdout), fileno(stderr));
#endif
            std::setvbuf(stdout, nullptr, _IONBF, 0);
        }
    }
    if (isolate) return RunIsolated(argv[0], args);

    {   // the tests the filters select, counted first, so a run a crash ends can say how many never ran
        std::vector<const char*> list{argv[0]};
        for (const std::string& a : args) list.push_back(a.c_str());
        list.push_back("--list-test-cases");
        doctest::Context lister;
        lister.applyCommandLine(static_cast<int>(list.size()), list.data());
        lister.setOption("reporters", "plain");
        lister.run();
    }
    std::vector<const char*> pass{argv[0]};
    for (const std::string& a : args) pass.push_back(a.c_str());
    doctest::Context context;
    context.applyCommandLine(static_cast<int>(pass.size()), pass.data());
    return context.run();
}
