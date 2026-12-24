// Lesson 05 — The log
#include "TestSupport.hpp"
#include <Core/Log.hpp>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

using namespace FRG::Core;

FRG_LOG_CATEGORY_FILE(LogTests)

namespace
{
/// Every test starts from the defaults, with a MemorySink to read, and leaves the defaults behind.
struct Capture final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Capture() { Log::Reset(); Log::AddSink(sink); }
    ~Capture() { Log::Reset(); }
    [[nodiscard]] std::vector<LogRecord> Records() const { return sink->Records(); }
};

class Widget final
{
    FRG_LOG_CATEGORY(Widget)
public:
    void Speak() const { LogInfo() << LogCategory() << "hello" << End(); }
    void SpeakFor() const { LogInfo() << LogCategory("Assets") << "missing" << End(); }
};

LogRecord Sample(std::string message, std::string category = "Device")
{
    LogRecord r; r.level = LogLevel::Info; r.category = std::move(category); r.message = std::move(message);
    r.file = "/home/you/frg/src/Devices/Device.cpp"; r.line = 142u; r.function = "FRG::Devices::Device::Create";
    r.millisecondsOfDay = ((12u * 60u + 4u) * 60u + 31u) * 1000u + 207u;          // 12:04:31.207
    return r;
}

/// What @p write sends to standard error: the stream is pointed at a file while it runs, then put back.
std::string CapturedStderr(const std::function<void()>& write)
{
    const auto path = std::filesystem::temp_directory_path() / "frg-console-test.txt";
    std::fflush(stderr);
    std::FILE* file = std::fopen(path.string().c_str(), "w");
    if (!file) return "(could not open " + path.string() + ")";
#ifdef _WIN32
    const int saved = _dup(_fileno(stderr));
    _dup2(_fileno(file), _fileno(stderr));
#else
    const int saved = dup(fileno(stderr));
    dup2(fileno(file), fileno(stderr));
#endif
    write();
    std::fflush(stderr);
#ifdef _WIN32
    _dup2(saved, _fileno(stderr));
    _close(saved);
#else
    dup2(saved, fileno(stderr));
    close(saved);
#endif
    std::fclose(file);
    std::ifstream in(path);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    in.close();
    std::filesystem::remove(path);
    return text;
}

/// A sink that notices two threads inside Write at once, which Log::Dispatch's mutex must prevent.
/// (MemorySink cannot show it: it has a mutex of its own.)
class OverlapSink final : public LogSink
{
public:
    void Write(const LogRecord&) override
    {
        if (inside_.fetch_add(1) != 0) ++overlaps_;
        std::this_thread::sleep_for(std::chrono::microseconds(50));   // long enough for another thread to arrive
        inside_.fetch_sub(1);
        ++writes_;
    }
    [[nodiscard]] int Overlaps() const { return overlaps_.load(); }
    [[nodiscard]] int Writes() const { return writes_.load(); }
private:
    std::atomic<int> inside_{0}, overlaps_{0}, writes_{0};
};
} // namespace

TEST_SUITE("L05") {

FRG_TEST("A message reaches the sinks with its level, category and text",
         "LogInfo() starts a message, << appends, End() writes it: one record, whole.",
         "End() builds the record and hands it to Log::Dispatch.")
{
    Capture c;
    LogWarning() << LogCategory("Memory") << "Heap " << 0 << " is " << 91 << "% full" << End();
    const auto r = c.Records();
    REQUIRE(r.size() == 1u);
    CHECK(r[0].level == LogLevel::Warning);
    CHECK(r[0].category == "Memory");
    CHECK(r[0].message == "Heap 0 is 91% full");
    LogCritical() << "and the most severe" << End();          // each of the five ways in makes its own level
    LogError() << "e" << End();
    const auto all = c.Records();
    REQUIRE(all.size() == 3u);
    CHECK(all[1].level == LogLevel::Critical);
    CHECK(all[2].level == LogLevel::Error);
}

FRG_TEST("Where a message was written is captured without being typed",
         "std::source_location as a default argument: the call site's file, line and function.",
         "Store where.file_name(), where.line() and where.function_name() in the record.")
{
    Capture c;
    const uint32_t line = __LINE__; LogInfo() << "here" << End();
    const auto r = c.Records();
    REQUIRE(r.size() == 1u);
    CHECK(r[0].line == line);
    CHECK(r[0].file.find("Test05Log.cpp") != std::string::npos);
    CHECK_FALSE(r[0].function.empty());
}

FRG_TEST("A class names its category once, in its declaration",
         "FRG_LOG_CATEGORY(Widget) at the top of the class: every member's LogCategory() says Widget, "
         "and LogCategory(\"Assets\") names another on the spot.",
         "The macro declares two static LogCategory functions in the class.")
{
    Capture c;
    Widget{}.Speak(); Widget{}.SpeakFor();
    const auto r = c.Records();
    REQUIRE(r.size() == 2u);
    CHECK(r[0].category == "Widget");
    CHECK(r[1].category == "Assets");
}

FRG_TEST("Outside a class, the file's category applies; with none named, General",
         "FRG_LOG_CATEGORY_FILE(LogTests) at the top of this file. A message that streams no category "
         "still says where it belongs.",
         "An unset category is \"General\".")
{
    Capture c;
    LogInfo() << LogCategory() << "from the file" << End();
    LogInfo() << "from nowhere" << End();
    const auto r = c.Records();
    REQUIRE(r.size() == 2u);
    CHECK(r[0].category == "LogTests");
    CHECK(r[1].category == "General");
}

FRG_TEST("Any string type streams",
         "String literals, const char*, char*, std::string, std::string_view and single characters — and a "
         "null pointer prints rather than crashes.",
         "One overload for string_view does most of it; const char* checks for null.")
{
    Capture c;
    std::string s = "string"; char buffer[] = "char*"; const char* nothing = nullptr;
    LogInfo() << "literal " << std::string_view{"view"} << ' ' << s << ' ' << buffer << ' ' << nothing << End();
    CHECK(c.Records().at(0).message == "literal view string char* (null)");
}

FRG_TEST("Numbers and booleans stream as they read",
         "Integers of every width, doubles as the shortest text that reads back exactly, floats as the "
         "shortest that reads back as a float — 0.1f is 0.1, not 0.10000000149011612.",
         "std::to_chars, with a float overload of its own.")
{
    Capture c;
    LogInfo() << -42 << ' ' << 18446744073709551615ull << ' ' << size_t{7} << ' ' << 0.1 << ' ' << 0.1f << ' '
              << 3.0 << ' ' << true << ' ' << false << End();
    CHECK(c.Records().at(0).message == "-42 18446744073709551615 7 0.1 0.1 3 true false");
}

FRG_TEST("A path streams in full, with forward slashes",
         "Shader and asset files appear with their whole path, the same on every platform.",
         "path.generic_string().")
{
    Capture c;
    LogInfo() << (std::filesystem::path("apps") / "demo" / "shaders" / "lit.frag") << End();
    CHECK(c.Records().at(0).message == "apps/demo/shaders/lit.frag");
}

FRG_TEST("Vulkan values stream by name",
         "VkResult, VkFormat and VkPresentModeKHR by their names; a value the table does not know as its "
         "number; an extent as width x height.",
         "NameOf from VkNames.hpp; if it is empty, the type and the number.")
{
    Capture c;
    LogInfo() << VK_ERROR_DEVICE_LOST << ' ' << VK_FORMAT_B8G8R8A8_SRGB << ' ' << VK_PRESENT_MODE_FIFO_KHR << ' '
              << VkFormat(123456) << ' ' << VkExtent2D{1920u, 1080u} << End();
    CHECK(c.Records().at(0).message == "VK_ERROR_DEVICE_LOST VK_FORMAT_B8G8R8A8_SRGB VK_PRESENT_MODE_FIFO_KHR "
                                       "VkFormat(123456) 1920 x 1080");
}

FRG_TEST("End writes once; a forgotten End still writes",
         "A second End() must not write the message again; a message whose End() was forgotten is written "
         "when the statement ends, not lost.",
         "Remember that it was written; the destructor writes if it was not.")
{
    Capture c;
    LogInfo() << "twice" << End() << End();
    LogInfo() << "forgotten";
    const auto r = c.Records();
    REQUIRE(r.size() == 2u);
    CHECK(r[0].message == "twice");
    CHECK(r[1].message == "forgotten");
}

FRG_TEST("Messages below the level in force are dropped",
         "Info by default: Debug is hidden. SetLevel(Warning) hides Info too; a category can be given its own "
         "level, which wins for it.",
         "Compare the message's level with LevelFor(its category) when it is written.")
{
    Capture c;
    LogDebug() << "hidden" << End();
    LogInfo() << "shown" << End();
    Log::SetLevel(LogLevel::Warning);
    LogInfo() << "hidden now" << End();
    Log::SetLevel("Memory", LogLevel::Debug);
    LogDebug() << LogCategory("Memory") << "shown for Memory" << End();
    LogError() << "an error" << End();
    const auto r = c.Records();
    REQUIRE(r.size() == 3u);
    CHECK(r[0].message == "shown");
    CHECK(r[1].message == "shown for Memory");
    CHECK(r[2].message == "an error");
    CHECK(Log::LevelFor("Memory") == LogLevel::Debug);
    CHECK(Log::LevelFor("Device") == LogLevel::Warning);
}

FRG_TEST("Every line has the same shape",
         "Time, the level padded to 9, the category to 18, the message to 60, then the file's name and line: "
         "whoever logged it, the columns line up.",
         "Pad with spaces; the file's name without its directories.")
{
    CHECK(FormatLogRecord(Sample("Selected NVIDIA GeForce RTX 3060, Vulkan 1.3")) ==
          "12:04:31.207  INFO     Device            Selected NVIDIA GeForce RTX 3060, Vulkan 1.3                Device.cpp:142");
    LogRecord w = Sample("x"); w.level = LogLevel::Critical;
    CHECK(FormatLogRecord(w).substr(14, 9) == "CRITICAL ");
}

FRG_TEST("A long category and a long message keep their words, and still separate",
         "Padding never cuts: a category of 18 or more characters, or a message of 60 or more, is followed by "
         "two spaces instead.",
         "If the text is at least as wide as its column, append two spaces.")
{
    const std::string cat = "AccelerationStructureBuilder";
    const std::string line = FormatLogRecord(Sample(std::string(70, 'm'), cat));
    CHECK(line.find(cat + "  " + std::string(70, 'm') + "  Device.cpp:142") != std::string::npos);
    const std::string exact = "PipelineCacheStore";                  // exactly 18: as wide as its column
    const std::string full = FormatLogRecord(Sample(std::string(60, 'm'), exact));   // a message exactly 60 wide
    CHECK(full.find(exact + "  " + std::string(60, 'm') + "  Device.cpp:142") != std::string::npos);
}

FRG_TEST("A message of several lines keeps its later lines under the first",
         "An error chain is several lines; each continues at the message's column, and the location stays on "
         "the first.",
         "Indent each further line by 41 spaces: 12 of time, 2, 9 of level, 18 of category.")
{
    const std::string out = FormatLogRecord(Sample("building the shadow pipeline\n<- loading shadow.frag"));
    const auto nl = out.find('\n');
    REQUIRE(nl != std::string::npos);
    CHECK(out.substr(0, nl).find("Device.cpp:142") != std::string::npos);
    CHECK(out.substr(nl + 1) == std::string(41, ' ') + "<- loading shadow.frag");
}

FRG_TEST("Every sink receives every message; clearing leaves the console",
         "A file and a window can both log at once. With no sink left, a message still shows: on the "
         "console, which is standard error, apart from a program's own output.",
         "Dispatch to each sink added; ClearSinks empties the list; with the list empty, a ConsoleSink "
         "writes the formatted line and a newline to stderr.")
{
    Log::Reset();
    auto a = std::make_shared<MemorySink>(), b = std::make_shared<MemorySink>();
    Log::AddSink(a); Log::AddSink(b);
    LogInfo() << "both" << End();
    CHECK(a->Records().size() == 1u);
    CHECK(b->Records().size() == 1u);
    Log::ClearSinks();
    const std::string console = CapturedStderr([] { LogInfo() << "to the console alone" << End(); });
    CHECK(console.find("  INFO     General           to the console alone") != std::string::npos);
    CHECK(std::count(console.begin(), console.end(), '\n') == 1);
    CHECK(a->Records().size() == 1u);
    a->Clear();                                       // a sink's own list can be emptied, as tests do between checks
    CHECK(a->Records().empty());
    CHECK(b->Records().size() == 1u);
    Log::Reset();
}

FRG_TEST("A file sink writes the formatted lines",
         "One formatted line per message, flushed as it is written — so a crash does not lose the last lines — "
         "and added to what the file already holds, so a second run does not wipe the first run's log.",
         "Open once, for appending; write FormatLogRecord and a newline; flush.")
{
    Log::Reset();
    const auto path = std::filesystem::temp_directory_path() / "frg-log-test.txt";
    std::filesystem::remove(path);
    const auto contents = [&path] {
        std::ifstream in(path);
        return std::string((std::istreambuf_iterator<char>(in)), {});
    };
    {
        auto file = std::make_shared<FileSink>(path);
        REQUIRE(file->IsOpen());
        Log::AddSink(file);
        LogError() << LogCategory("Files") << "written" << End();
        const std::string text = contents();             // read while the sink still has the file open: flushed?
        CHECK(text.find("ERROR    Files") != std::string::npos);
        CHECK(text.find("written") != std::string::npos);
        CHECK((!text.empty() && text.back() == '\n'));
        Log::Reset();
    }
    {
        Log::AddSink(std::make_shared<FileSink>(path));  // a second sink on the same file: appended, not wiped
        LogError() << LogCategory("Files") << "appended" << End();
        Log::Reset();
    }
    const std::string both = contents();
    CHECK(both.find("written") != std::string::npos);
    CHECK(both.find("appended") != std::string::npos);
    CHECK(std::count(both.begin(), both.end(), '\n') == 2);
    std::filesystem::remove(path);
    CHECK_FALSE(FileSink(std::filesystem::path("/no/such/directory/log.txt")).IsOpen());
}

FRG_TEST("Messages from many threads arrive whole",
         "Eight threads logging at once: every message arrives, none interleaved with another, and no sink "
         "is ever written by two threads at once — a console or a file sink has no lock of its own.",
         "Dispatch holds a mutex while it writes to the sinks.")
{
    Capture c;
    auto overlap = std::make_shared<OverlapSink>();
    Log::AddSink(overlap);
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([t] { for (int i = 0; i < 250; ++i) LogInfo() << "thread " << t << " message " << i << End(); });
    for (auto& th : threads) th.join();
    const auto r = c.Records();
    CHECK(r.size() == 2000u);
    int wellFormed = 0;
    for (const auto& rec : r) if (rec.message.rfind("thread ", 0) == 0 && rec.message.find(" message ") != std::string::npos) ++wellFormed;
    CHECK(wellFormed == 2000);
    CHECK(overlap->Writes() == 2000);
    CHECK(overlap->Overlaps() == 0);
}

FRG_TEST("Validation messages are logged, and errors counted on their thread",
         "The messenger's messages appear as category Validation. An error-severity one is counted on the "
         "thread that made the Vulkan call, so that call can fail (Lesson 10) — warnings are not counted, and "
         "another thread's count does not move.",
         "A thread_local counter, incremented at LogLevel::Error and above.")
{
    Capture c;
    const uint64_t before = ValidationErrorsOnThisThread();
    LogValidationMessage(LogLevel::Warning, "a warning");
    LogValidationMessage(LogLevel::Error, "VUID-something: an error");
    CHECK(ValidationErrorsOnThisThread() == before + 1u);
    CHECK(LastValidationErrorOnThisThread() == "VUID-something: an error");      // the error, not the later warning
    LogValidationMessage(LogLevel::Warning, "a later warning");
    CHECK(LastValidationErrorOnThisThread() == "VUID-something: an error");
    LogValidationMessage(LogLevel::Critical, "VUID-other: worse than an error");   // Error or above: Critical counts too
    CHECK(ValidationErrorsOnThisThread() == before + 2u);
    CHECK(LastValidationErrorOnThisThread() == "VUID-other: worse than an error");
    uint64_t otherBefore = 0, otherAfter = 0;
    std::thread([&] { otherBefore = ValidationErrorsOnThisThread(); LogValidationMessage(LogLevel::Error, "x");
                      otherAfter = ValidationErrorsOnThisThread(); }).join();
    CHECK(otherAfter == otherBefore + 1u);
    CHECK(ValidationErrorsOnThisThread() == before + 2u);
    const auto r = c.Records();
    REQUIRE(r.size() == 5u);                               // a warning, an error, a later warning, a critical one, the other thread's error
    CHECK(r[1].category == "Validation");
    CHECK(r[1].level == LogLevel::Error);
}

FRG_TEST("Level names read as the columns show them",
         "DEBUG, INFO, WARNING, ERROR, CRITICAL — the words every line's second column uses.",
         "A switch.")
{
    CHECK(NameOf(LogLevel::Debug) == "DEBUG");
    CHECK(NameOf(LogLevel::Warning) == "WARNING");
    CHECK(NameOf(LogLevel::Critical) == "CRITICAL");
}


FRG_TEST("A failed assertion is logged as critical, with its condition, and reaches the handler",
         "A bug is not a failure to handle: it is reported at the exact place, and — by default — stops there. "
         "A test installs a handler that returns, so it can look. A handler may install another handler, or "
         "assert again, so it must be called with no lock held.",
         "LogCritical at where, category Assert; then a copy of the handler, taken under the lock and called "
         "after it is released.")
{
    Capture q;
    AssertionInfo seen{}; int calls = 0;
    SetAssertHandler([&](const AssertionInfo& info) { seen = info; ++calls; });
    const int index = 9, count = 4;
    FRG_ASSERT(index < 16, "never shown");
    CHECK(calls == 0);
    const uint32_t line = __LINE__; FRG_ASSERT(index < count, "bindless index past the end");
    SetAssertHandler(nullptr);
    REQUIRE(calls == 1);
    CHECK(seen.condition == "index < count");
    CHECK(seen.message == "bindless index past the end");
    CHECK(seen.where.line() == line);
    const auto r = q.sink->Records();
    REQUIRE(r.size() == 1u);
    CHECK(r[0].level == LogLevel::Critical);
    CHECK(r[0].category == "Assert");
    CHECK(r[0].message.find("index < count") != std::string::npos);

    // A handler that installs another handler runs while AssertionFailed holds its lock, and locks that std::mutex
    // again: undefined. MSVC's throws, and TestEngine reports CRASHED; a mutex that waits fails this after 10 seconds.
    auto finished = std::make_shared<std::promise<int>>();
    std::future<int> result = finished->get_future();
    std::thread([finished] {
        int wanted = 9, size = 4;
        auto calls = std::make_shared<int>(0);
        SetAssertHandler([calls](const AssertionInfo&) {
            ++*calls;
            SetAssertHandler([calls](const AssertionInfo&) { *calls += 10; });
        });
        FRG_ASSERT(wanted < size, "the first handler replaces itself");
        FRG_ASSERT(wanted < size, "the second handler sees this one");
        finished->set_value(*calls);
    }).detach();
    REQUIRE(result.wait_for(std::chrono::seconds(10)) == std::future_status::ready);
    CHECK(result.get() == 11);
    SetAssertHandler(nullptr);
}

#ifdef _WIN32   // elsewhere std::filesystem splits a path at / only, and the compiler gives no other
FRG_TEST("A Windows path keeps only the file's name",
         "std::source_location gives a path with backslashes on Windows: the line still ends with the file's name "
         "and line, not the whole path.",
         "std::filesystem::path(record.file).filename(): it splits at \\ as well as /.")
{
    LogRecord r = Sample("Selected GPU 0");
    r.file = "C:\\Users\\you\\frg\\src\\Devices\\Device.cpp";
    const std::string line = FormatLogRecord(r);
    REQUIRE(line.size() >= 15u);
    CHECK(line.substr(line.size() - 15) == " Device.cpp:142");
    CHECK(line.find("Users") == std::string::npos);
}
#endif

} // TEST_SUITE
