// Lesson 05's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 05 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// traces.py links the lesson answer's own .cpp files ahead of the reference engine, so every function here is mine.
#include <Core/Log.hpp>
#include <Core/Macros.hpp>          // frg/src/Core: FRG_LOG_CATEGORY, FRG_LOG_CATEGORY_FILE, FRG_ASSERT
#include <Core/VkNames.hpp>
#include <Devices/ApiVersion.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/Instance.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <compare>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <system_error>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

using namespace FRG::Core;
using namespace FRG::Devices;

//== block categories
FRG_LOG_CATEGORY_FILE(Startup)          // at the top of a .cpp file: this file's category

class Widget final
{
    FRG_LOG_CATEGORY(Widget)            // first in the class: the class's category
public:
    void Speak() const { LogInfo() << LogCategory() << "hello" << End(); }
    void SpeakFor() const { LogInfo() << LogCategory("Assets") << "missing" << End(); }
};
//== end

namespace
{
// The test file's helpers (frg/tests/Test05Log.cpp), copied: standard error captured while write() runs, and a sink
// that notices two threads inside Write at once.
std::string CapturedStderr(const std::function<void()>& write)
{
    const auto path = std::filesystem::temp_directory_path() / "frg-trace-console.txt";
    std::fflush(stderr);
    std::FILE* file = std::fopen(path.string().c_str(), "w");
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

class OverlapSink final : public LogSink
{
public:
    void Write(const LogRecord&) override
    {
        if (inside_.fetch_add(1) != 0) ++overlaps_;
        std::this_thread::sleep_for(std::chrono::microseconds(50));
        inside_.fetch_sub(1);
        ++writes_;
    }
    std::atomic<int> inside_{0}, overlaps_{0}, writes_{0};
};

int LinesIn(const char* path)
{
    std::ifstream in(path);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    return int(std::count(text.begin(), text.end(), '\n'));
}
} // namespace

// ---------------------------------------------------------------- Step 1 and Step 2

TRACE(step1)
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;     // the highest Vulkan this program is written to use
    CHECK(app.apiVersion == VK_MAKE_API_VERSION(0, 1, 3, 0));
}

TRACE(byhand_step2)
{
    // The table of 1.3.275's fields, and its word.
    const ApiVersion v{1u, 3u, 275u};
    CHECK(v.Packed() == 0x00403113u && v.Packed() == 4206867u);
    CHECK((v.Packed() >> 29) == 0u && ((v.Packed() >> 22) & 0x7Fu) == 1u);
    CHECK(((v.Packed() >> 12) & 0x3FFu) == 3u && (v.Packed() & 0xFFFu) == 275u);
    CHECK((1u << 22) == 0x00400000u && (3u << 12) == 0x00003000u && 275u == 0x113u);
    CHECK(VK_MAKE_API_VERSION(0, 1, 3, 275) == 0x00403113u);
    CHECK(VK_MAKE_API_VERSION(1, 1, 3, 0) == 0x20403000u);   // Vulkan SC's variant, 1: the top 3 bits
}

// ---------------------------------------------------------------- Step 4 and Step 5: a message, and categories

TRACE(step4)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    LogWarning() << LogCategory("Memory") << "Heap " << 0 << " is " << 91 << "% full" << End();
    const uint32_t line = __LINE__ - 1;                     //~
    // memory holds one record: level Warning, category "Memory", text "Heap 0 is 91% full",
    // and the file, line and function of the line above
    const auto r = memory->Records();                       //~
    CHECK(r.size() == 1u && r[0].level == LogLevel::Warning && r[0].category == "Memory");
    CHECK(r[0].message == "Heap 0 is 91% full");
    CHECK(r[0].line == line && r[0].file.find("traces.cpp") != std::string::npos && !r[0].function.empty());
    Log::Reset();                                           //~
}

TRACE(step5)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    Widget{}.Speak();                                         // category "Widget": the class's own
    CHECK(memory->Records().back().category == "Widget");
    Widget{}.SpeakFor();                                      // category "Assets": named on the spot
    CHECK(memory->Records().back().category == "Assets");
    LogInfo() << LogCategory() << "from the file" << End();   // category "Startup": the file's
    CHECK(memory->Records().back().category == "Startup");
    LogInfo() << "from nowhere" << End();                     // category "General": none streamed
    CHECK(memory->Records().back().category == "General");
    CHECK(memory->Records().size() == 4u);
    Log::Reset();                                           //~
}

// ---------------------------------------------------------------- Step 8

TRACE(step8)
{
    ApiVersion v{1, 3, 275};                                // v: 1.3.275, its word 0x00403113
    CHECK(v.Major() == 1u && v.Minor() == 3u && v.Patch() == 275u && v.Packed() == 0x00403113u);
    ApiVersion same = ApiVersion::FromPacked(v.Packed());   // same: 1.3.275, the same word
    CHECK(same.Packed() == 0x00403113u && same.Patch() == 275u && same.IsVulkan());
    ApiVersion trimmed = v.WithoutPatch();                  // trimmed: 1.3.0, word 0x00403000
                                                            // v: still 1.3.275
    CHECK(trimmed.Packed() == 0x00403000u && trimmed.Patch() == 0u && v.Packed() == 0x00403113u);
}

TRACE(byhand_step8)
{
    // The table: variant 1 survives WithoutPatch; FromPacked keeps a non-Vulkan word as it is.
    const ApiVersion sc = ApiVersion(1u, 3u, 7u, 1u);
    CHECK(sc.Packed() == 0x20403007u);
    CHECK(sc.WithoutPatch().Packed() == 0x20403000u && !sc.WithoutPatch().IsVulkan());
    WRONG("withoutpatch_drops_variant", sc.WithoutPatch().Packed() == 0x00403000u && sc.WithoutPatch().IsVulkan());
    const ApiVersion raw = ApiVersion::FromPacked(0x20403007u);
    CHECK(raw.Variant() == 1u && raw.Major() == 1u && raw.Minor() == 3u && raw.Patch() == 7u && !raw.IsVulkan());
    // By hand: 1.4.0's word
    CHECK(ApiVersion(1u, 4u).Packed() == 0x00404000u);
}

// ---------------------------------------------------------------- Step 9

TRACE(step9)
{
    bool older = ApiVersion{1, 3} < ApiVersion{1, 4};           // true: 1.3 is older than 1.4
    CHECK(older);
    bool newer = ApiVersion{2, 0} > ApiVersion{1, 9};           // true: 2.0 is newer than 1.9
    CHECK(newer);
    WRONG("compare_minor_first", !newer);
    bool same = ApiVersion{1, 3, 275} == ApiVersion{1, 3, 0};   // true: the same Vulkan, 1.3
    CHECK(same);
    WRONG("equal_packed", !same);
}

TRACE(byhand_step9)
{
    CHECK((!(ApiVersion{1u, 3u, 275u} > ApiVersion{1u, 3u, 0u})));
    WRONG("compare_packed", (ApiVersion{1u, 3u, 275u} > ApiVersion{1u, 3u, 0u}));
    CHECK((std::is_eq(ApiVersion{1u, 3u, 275u} <=> ApiVersion{1u, 3u, 0u})));
    WRONG("equal_packed", (std::is_eq(ApiVersion{1u, 3u, 275u} <=> ApiVersion{1u, 3u, 0u})));   // <=> still says equivalent
    CHECK((!(ApiVersion(1u, 3u, 0u, 1u) > ApiVersion{1u, 4u})));
    WRONG("compare_packed", (ApiVersion(1u, 3u, 0u, 1u) > ApiVersion{1u, 4u}));          // 0x20403000 > 0x00404000
    CHECK((ApiVersion{1u, 3u, 7u} < ApiVersion{1u, 4u, 0u}));
}

// ---------------------------------------------------------------- Step 10

TRACE(step10)
{
    ExtensionPlan plan = PlanExtensions({"A", "B", "C"},     // available: what the loader lists
                                        {"B", "X"},          // required
                                        {"C", "Y"});         // optional
    // plan.enable:           B, C
    // plan.missingRequired:  X
    // plan.missingOptional:  Y
    // plan.Ok():             false, because a required name is missing
    using V = std::vector<std::string>;                     //~
    CHECK((plan.enable == V{"B", "C"} && plan.missingRequired == V{"X"} && plan.missingOptional == V{"Y"}));
    CHECK(!plan.Ok());
}

TRACE(byhand_step10)
{
    using V = std::vector<std::string>;
    // The table's rows.
    const auto all = PlanExtensions({}, {"A", "B", "C"}, {});
    CHECK((all.missingRequired == V({"A", "B", "C"}) && !all.Ok() && all.enable.empty()));
    WRONG("plan_stops_at_first", (all.missingRequired == V{"A"}));
    const auto opt = PlanExtensions({}, {}, {"D"});
    CHECK((opt.Ok() && opt.enable.empty() && opt.missingOptional == V{"D"}));
    const auto twice = PlanExtensions({"A"}, {"A", "A"}, {"A"});
    CHECK((twice.enable == V{"A"} && twice.missingRequired.empty() && twice.missingOptional.empty() && twice.Ok()));
    const auto missing = PlanExtensions({}, {"X", "X"}, {"X"});
    CHECK((missing.missingRequired == V{"X"} && missing.missingOptional.empty() && !missing.Ok()));
    WRONG("plan_optional_ignores_required", (missing.missingRequired == V{"X"} && missing.missingOptional == V{"X"}));
    const auto order = PlanExtensions({"C", "B", "A", "D"}, {"B", "A"}, {"D", "C"});
    CHECK((order.enable == V({"B", "A", "D", "C"})));
    WRONG("plan_sorted", (order.enable == V({"A", "B", "C", "D"})));
    const auto cased = PlanExtensions({"VK_KHR_surface"}, {"vk_khr_surface"}, {});
    CHECK((!cased.Ok() && cased.missingRequired == V{"vk_khr_surface"} && cased.enable.empty()));
    WRONG("plan_optional_first", (order.enable == V({"D", "C", "B", "A"})));
    WRONG("plan_optional_first", (missing.missingRequired == V{"X"} && missing.missingOptional == V{"X"} && !missing.Ok()));
    // Step 3's table
    const auto three = PlanExtensions({"VK_KHR_surface"}, {"VK_KHR_surface", "VK_KHR_win32_surface"}, {"VK_EXT_debug_utils"});
    CHECK((three.enable == V{"VK_KHR_surface"} && three.missingRequired == V{"VK_KHR_win32_surface"}));
    CHECK((three.missingOptional == V{"VK_EXT_debug_utils"} && !three.Ok()));
    const auto layers = PlanLayers({"VK_LAYER_KHRONOS_validation"}, {}, {"VK_LAYER_KHRONOS_validation"});
    CHECK((layers.Ok() && layers.enable == V{"VK_LAYER_KHRONOS_validation"}));
}

// ---------------------------------------------------------------- Step 11

TRACE(step11)
{
    LogRecord r;                                       // a record made by hand, as the tests make them
    r.level = LogLevel::Info;
    r.category = "Device";
    r.message = "Selected GPU 0";
    r.file = "C:\\Users\\you\\frg\\src\\Devices\\Device.cpp";
    r.line = 142;
    r.millisecondsOfDay = 43471207;                    // 12:04:31.207, in milliseconds since midnight
    CHECK(r.millisecondsOfDay == ((12u * 60u + 4u) * 60u + 31u) * 1000u + 207u);
    std::string line = FormatLogRecord(r);             // the line, in the table below
    CHECK(line.size() == 115u);
    CHECK(line.substr(0, 12) == "12:04:31.207" && line.substr(12, 2) == "  ");
    CHECK(line.substr(14, 9) == "INFO     " && line.substr(23, 18) == "Device            ");
    CHECK(line.substr(41, 60) == "Selected GPU 0" + std::string(46, ' ') && line.substr(101) == "Device.cpp:142");
    WRONG("file_cut_at_slash", line.substr(101) == "C:\\Users\\you\\frg\\src\\Devices\\Device.cpp:142");
}

TRACE(byhand_step11)
{
    LogRecord r;
    r.level = LogLevel::Info; r.category = "PipelineCacheStore"; r.message = "Selected GPU 0";
    r.file = "C:\\Users\\you\\frg\\src\\Devices\\Device.cpp"; r.line = 142; r.millisecondsOfDay = 43471207;
    CHECK(std::string("PipelineCacheStore").size() == 18u);
    CHECK(FormatLogRecord(r).find("PipelineCacheStore  Selected GPU 0") != std::string::npos);
    WRONG("pad_gt", FormatLogRecord(r).find("PipelineCacheStoreSelected GPU 0") != std::string::npos);
    r.category = "AccelerationStructureBuilder";       // 28: wider than its column
    CHECK(FormatLogRecord(r).find("AccelerationStructureBuilder  Selected GPU 0") != std::string::npos);
    r.category = "Device"; r.message = "building the shadow pipeline\n<- loading shadow.frag";
    const std::string two = FormatLogRecord(r);
    const auto nl = two.find('\n');
    CHECK(nl != std::string::npos && two.substr(0, nl).find("Device.cpp:142") != std::string::npos);
    CHECK(two.substr(nl + 1) == std::string(41, ' ') + "<- loading shadow.frag");
    CHECK(12 + 2 + 9 + 18 == 41);
    r.message = "x"; r.millisecondsOfDay = 5;
    CHECK(FormatLogRecord(r).substr(0, 12) == "00:00:00.005");
    r.millisecondsOfDay = 86399999;
    CHECK(FormatLogRecord(r).substr(0, 12) == "23:59:59.999");
    CHECK(NameOf(LogLevel::Critical) == "CRITICAL" && NameOf(LogLevel::Warning) == "WARNING");
    CHECK(NameOf(LogLevel::Debug) == "DEBUG" && NameOf(LogLevel::Info) == "INFO" && NameOf(LogLevel::Error) == "ERROR");
    CHECK(NameOf(LogLevel::Off) == "OFF");
    r.level = LogLevel::Info; r.millisecondsOfDay = 43471207; r.message = std::string(60, 'm');
    CHECK(FormatLogRecord(r).find("Device            " + std::string(60, 'm') + "  Device.cpp:142") != std::string::npos);
    r.level = LogLevel::Critical;
    CHECK(FormatLogRecord(r).substr(14, 9) == "CRITICAL ");
    CHECK(FormatLogRecord(r).back() != '\n');
}

// ---------------------------------------------------------------- Step 12

TRACE(step12)
{
    LogRecord record;                              // an empty record, to hand on
    Log::Reset();                                  // default Info, no category levels, no sinks
    CHECK(Log::LevelFor("Device") == LogLevel::Info && Log::LevelFor("Memory") == LogLevel::Info);
    Log::SetLevel(LogLevel::Warning);              // default Warning
    Log::SetLevel("Memory", LogLevel::Debug);      // Memory's own level: Debug
    LogLevel forMemory = Log::LevelFor("Memory");  // Debug: Memory has its own
    LogLevel forDevice = Log::LevelFor("Device");  // Warning: Device has none, so the default
    CHECK(forMemory == LogLevel::Debug && forDevice == LogLevel::Warning);
    auto memory = std::make_shared<MemorySink>();
    Log::AddSink(memory);                          // sinks: memory
    Log::Dispatch(record);                         // memory holds 1 record
    CHECK(memory->Records().size() == 1u);
    Log::Reset();                                  // default Info again, no category levels, no sinks
    CHECK(Log::LevelFor("Memory") == LogLevel::Info);
    Log::Dispatch(record);                         //~
    CHECK(memory->Records().size() == 1u);         // Reset removed memory: it got nothing more
    WRONG("reset_keeps_sinks", memory->Records().size() == 2u);
    Log::Reset();                                  //~
}

TRACE(byhand_step12)
{
    // With no sink, the console: the formatted line and one newline, on standard error.
    Log::Reset();
    LogRecord record; record.category = "General"; record.message = "to the console alone";
    record.file = "x.cpp";
    const std::string console = CapturedStderr([&] { Log::Dispatch(record); });
    CHECK(console == FormatLogRecord(record) + "\n");
    // Two sinks each receive the message; after ClearSinks, the console has it, with one newline.
    auto a = std::make_shared<MemorySink>(), b = std::make_shared<MemorySink>();
    Log::AddSink(a);
    Log::AddSink(b);
    LogInfo() << "both" << End();
    CHECK(a->Records().size() == 1u && b->Records().size() == 1u);
    Log::ClearSinks();
    const std::string alone = CapturedStderr([] { LogInfo() << "to the console alone" << End(); });
    CHECK(alone.find("  INFO     General           to the console alone") != std::string::npos);
    CHECK(std::count(alone.begin(), alone.end(), '\n') == 1 && a->Records().size() == 1u);
    // Eight threads of 250 messages through a sink that notices two threads inside it (the test's).
    auto overlap = std::make_shared<OverlapSink>();
    Log::AddSink(overlap);
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([] { for (int i = 0; i < 250; ++i) LogInfo() << "m " << i << End(); });
    for (auto& th : threads) th.join();
    CHECK(overlap->writes_.load() == 2000 && overlap->overlaps_.load() == 0);
    WRONG("dispatch_no_lock", overlap->writes_.load() == 2000 && overlap->overlaps_.load() > 0);
    Log::Reset();
}

// ---------------------------------------------------------------- Step 13

TRACE(step13_file)
{
    std::filesystem::remove("run.log");           // run.log does not exist yet
    CHECK(!std::filesystem::exists("run.log"));
    LogRecord record;                              // a record to write
    record.message = "written";
    {
        FileSink file{"run.log"};                  // run.log opened for appending; file.IsOpen() is true
        CHECK(file.IsOpen());
        file.Write(record);                        // run.log: 1 line, on disk already
        CHECK(LinesIn("run.log") == 1);
        WRONG("file_no_flush", LinesIn("run.log") == 0);
    }                                              // file's scope ends: run.log is closed
    FileSink again{"run.log"};
    again.Write(record);                           // run.log: 2 lines: added to, not wiped
    CHECK(LinesIn("run.log") == 2);
    WRONG("file_truncates", LinesIn("run.log") == 1);
    FileSink nowhere{"/no/such/folder/run.log"};   // nowhere.IsOpen() is false
    CHECK(!nowhere.IsOpen());
    nowhere.Write(record);                         // writes nothing, and is no error
    CHECK(LinesIn("run.log") == 2 && !std::filesystem::exists("/no/such/folder/run.log"));
}

TRACE(step13_memory)
{
    LogRecord record;                   // a record to keep
    MemorySink sink;
    sink.Write(record);                 // sink.Records(): 1 record
    CHECK(sink.Records().size() == 1u);
    sink.Write(record);                 // sink.Records(): 2 records
    CHECK(sink.Records().size() == 2u);
    sink.Clear();                       // sink.Records(): empty
    CHECK(sink.Records().empty());
}

TRACE(byhand_step13)
{
    // ConsoleSink: the formatted line and one newline, on standard error.
    LogRecord record; record.message = "on the console"; record.file = "x.cpp";
    const std::string text = CapturedStderr([&] { ConsoleSink console; console.Write(record); });
    CHECK(text == FormatLogRecord(record) + "\n" && std::count(text.begin(), text.end(), '\n') == 1);
    // Clear empties that sink, and only that one.
    MemorySink one, two;
    one.Write(record);
    two.Write(record);
    one.Clear();
    CHECK(one.Records().empty() && two.Records().size() == 1u);
}

// ---------------------------------------------------------------- Step 14

TRACE(step14)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    LogInfo() << "twice" << End() << End();     // memory: "twice", once
    CHECK(memory->Records().size() == 1u && memory->Records()[0].message == "twice");
    WRONG("end_twice", memory->Records().size() == 3u && memory->Records()[0].message == "twice" && memory->Records()[1].message == "twice" && memory->Records()[2].message == "twice");
    LogInfo() << "forgotten";                   // memory: "forgotten" too: the destructor wrote it at the ;
    CHECK(memory->Records().size() == 2u && memory->Records()[1].message == "forgotten");
    WRONG("destructor_no_end", memory->Records().size() == 1u);
    LogDebug() << "hidden" << End();            // nothing new: Debug is below Info, the level in force
    CHECK(memory->Records().size() == 2u);
    LogInfo() << "shown" << End();              // memory: "shown": Info is at the level in force
    CHECK(memory->Records().size() == 3u && memory->Records()[2].message == "shown");
    WRONG("enabled_gt", memory->Records().empty());
    Log::Reset();                                           //~
}

TRACE(step14_end)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    Log::SetLevel("Memory", LogLevel::Debug);
    LogDebug() << LogCategory("Memory") << "shown" << End();   // memory: "shown", category "Memory"
    CHECK(memory->Records().size() == 1u && memory->Records()[0].category == "Memory");
    WRONG("enabled_general_only", memory->Records().empty());
    LogDebug() << "hidden" << End();                           // nothing: General is still at Info
    CHECK(memory->Records().size() == 1u);
    Log::Reset();                                           //~
}

TRACE(byhand_step14)
{
    Log::Reset();
    auto memory = std::make_shared<MemorySink>();
    Log::AddSink(memory);
    LogError() << "e" << End();
    LogCritical() << "c" << End();
    CHECK(memory->Records().size() == 2u && memory->Records()[0].level == LogLevel::Error);
    CHECK(memory->Records()[1].level == LogLevel::Critical);
    Log::SetLevel(LogLevel::Warning);
    LogInfo() << "dropped" << End();
    LogError() << "kept" << End();
    CHECK(memory->Records().size() == 3u && memory->Records()[2].message == "kept");
    LogInfo() << LogCategory("Memory") << "x" << End();      // Memory has no level of its own: the default, Warning
    CHECK(memory->Records().size() == 3u);
    Log::Reset();
}

// Going deeper: LogDebug().Enabled() makes a message just to ask, and asks about General.
TRACE(byhand_deeper_enabled)
{
    Log::Reset();
    auto memory = std::make_shared<MemorySink>();
    Log::AddSink(memory);
    const bool atInfo = LogDebug().Enabled();
    CHECK(!atInfo && memory->Records().empty());                     // not enabled: nothing written
    Log::SetLevel("Memory", LogLevel::Debug);
    const bool forMemory = LogDebug().Enabled();
    CHECK(!forMemory && memory->Records().empty());                  // Memory is at Debug, but it asked General
    Log::SetLevel(LogLevel::Debug);
    const bool atDebug = LogDebug().Enabled();
    CHECK(atDebug && memory->Records().size() == 1u);                // enabled: an empty line is written
    CHECK(memory->Records()[0].message.empty() && memory->Records()[0].category == "General");
    Log::Reset();
}

// ---------------------------------------------------------------- Step 15

TRACE(step15)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    LogInfo() << -42 << ' ' << 18446744073709551615ull << ' ' << 0.1 << ' ' << 3.0 << End();
    // text: "-42 18446744073709551615 0.1 3"
    CHECK(memory->Records().back().message == "-42 18446744073709551615 0.1 3");
    WRONG("double_to_string", memory->Records().back().message == "-42 18446744073709551615 0.100000 3.000000");
    LogInfo() << 0.1f << ' ' << true << ' ' << false << End();      // text: "0.1 true false"
    CHECK(memory->Records().back().message == "0.1 true false");
    WRONG("float_as_double", memory->Records().back().message == "0.10000000149011612 true false");
    const char* nothing = nullptr;
    LogInfo() << "name: " << nothing << End();                      // text: "name: (null)"
    CHECK(memory->Records().back().message == "name: (null)");
    LogInfo() << (std::filesystem::path("apps") / "demo" / "lit.frag") << End();   // text: "apps/demo/lit.frag"
    CHECK(memory->Records().back().message == "apps/demo/lit.frag");
    WRONG("path_native_string", memory->Records().back().message == "apps\\demo\\lit.frag");
    Log::Reset();                                           //~
}

// ---------------------------------------------------------------- Step 16

TRACE(step16)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    LogInfo() << VK_ERROR_DEVICE_LOST << End();         // text: "VK_ERROR_DEVICE_LOST"
    CHECK(memory->Records().back().message == "VK_ERROR_DEVICE_LOST");
    LogInfo() << VK_FORMAT_B8G8R8A8_SRGB << End();      // text: "VK_FORMAT_B8G8R8A8_SRGB"
    CHECK(memory->Records().back().message == "VK_FORMAT_B8G8R8A8_SRGB");
    LogInfo() << VK_PRESENT_MODE_FIFO_KHR << End();     // text: "VK_PRESENT_MODE_FIFO_KHR"
    CHECK(memory->Records().back().message == "VK_PRESENT_MODE_FIFO_KHR");
    LogInfo() << VkFormat(123456) << End();             // text: "VkFormat(123456)": the table has no name for it
    CHECK(NameOf(VkFormat(123456)).empty() && memory->Records().back().message == "VkFormat(123456)");
    WRONG("vkformat_number_only", memory->Records().back().message == "123456");
    LogInfo() << VkExtent2D{1920, 1080} << End();       // text: "1920 x 1080"
    CHECK(memory->Records().back().message == "1920 x 1080");
    Log::Reset();                                           //~
}

// The overload a stream picks for an enum: a small stand-in with the two overloads that matter.
struct Pick
{
    int chosen = 0;
    Pick& operator<<(long long) { chosen = 1; return *this; }
    Pick& operator<<(VkFormat) { chosen = 2; return *this; }
};

TRACE(byhand_step16)
{
    Pick p;
    p << VkFormat(123456);
    CHECK(p.chosen == 2);                                   // the enum's own overload: calling it from itself recurses
    p << static_cast<long long>(VkFormat(123456));
    CHECK(p.chosen == 1);                                   // the cast picks the integer one
}

// ---------------------------------------------------------------- Step 17

TRACE(step17)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    uint64_t before = ValidationErrorsOnThisThread();             // this thread's count so far
    LogValidationMessage(LogLevel::Warning, "a warning");         // logged; the count is still before
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("warnings_counted", ValidationErrorsOnThisThread() == before + 1u);
    LogValidationMessage(LogLevel::Error, "VUID-x: an error");    // logged; the count is before + 1
    CHECK(ValidationErrorsOnThisThread() == before + 1u);
    LogValidationMessage(LogLevel::Warning, "a later warning");   // logged; the count is still before + 1
    CHECK(ValidationErrorsOnThisThread() == before + 1u);
    std::string last = LastValidationErrorOnThisThread();         // "VUID-x: an error": the error, not the warning
    CHECK(last == "VUID-x: an error");
    LogLevel level = LogLevelFor(MessageSeverity::Verbose);       // Debug
    CHECK(level == LogLevel::Debug);
    const auto r = memory->Records();                       //~
    CHECK(r.size() == 3u && r[1].category == "Validation" && r[1].level == LogLevel::Error && r[1].message == "VUID-x: an error");
    Log::Reset();                                           //~
}

TRACE(step17_thread)
{
    uint64_t mine = ValidationErrorsOnThisThread();     // this thread's count
    uint64_t theirs = 0;
    std::thread([&theirs] {
        LogValidationMessage(LogLevel::Error, "VUID-y: another thread's error");
        theirs = ValidationErrorsOnThisThread();
    }).join();                                         // theirs: 1, that thread's own count
    CHECK(theirs == 1u);
    uint64_t now = ValidationErrorsOnThisThread();     // now: the same as before the thread ran
    CHECK(now == mine);
    WRONG("count_shared", now == mine + 1u);
}

//== block thread_local_calls
thread_local int calls = 0;   // one per thread: a thread that adds to it sees only its own
//== end

TRACE(byhand_step17)
{
    calls = 5;
    int other = -1;
    std::thread([&other] { ++calls; other = calls; }).join();
    CHECK(other == 1 && calls == 5);
    CHECK(LogLevelFor(MessageSeverity::Info) == LogLevel::Info && LogLevelFor(MessageSeverity::Warning) == LogLevel::Warning);
    CHECK(LogLevelFor(MessageSeverity::Error) == LogLevel::Error);
    const uint64_t before = ValidationErrorsOnThisThread();
    LogValidationMessage(LogLevel::Critical, "VUID-z: worse than an error");
    CHECK(ValidationErrorsOnThisThread() == before + 1u && LastValidationErrorOnThisThread() == "VUID-z: worse than an error");
    Log::Reset();
}

// ---------------------------------------------------------------- Step 18

TRACE(step18)
{
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    AssertionInfo seen{};                                   // what the handler is given, once it is called
    SetAssertHandler([&seen](const AssertionInfo& info) { seen = info; });   // keeps it, and returns
    int index = 9, count = 4;
    FRG_ASSERT(index < count, "bindless index past the end");
    const uint32_t line = __LINE__ - 1;                     //~
    // memory: one record, Critical, category "Assert",
    //         "Assertion failed: index < count — bindless index past the end"
    // seen:   condition "index < count", message "bindless index past the end", this line
    const auto r = memory->Records();                       //~
    CHECK(r.size() == 1u && r[0].level == LogLevel::Critical && r[0].category == "Assert");
    CHECK(r[0].message == "Assertion failed: index < count — bindless index past the end" && r[0].line == line);
    CHECK(seen.condition == "index < count" && seen.message == "bindless index past the end" && seen.where.line() == line);
    SetAssertHandler(nullptr);                              // the default again: stop the program
    Log::Reset();                                           //~
}

TRACE(byhand_step18)
{
    // A condition that holds calls nothing.
    int calls = 0;
    SetAssertHandler([&calls](const AssertionInfo&) { ++calls; });
    int index = 9;
    FRG_ASSERT(index < 16, "never shown");
    CHECK(calls == 0);
    SetAssertHandler(nullptr);
    Log::Reset();
}

// ---------------------------------------------------------------- Step 19

TRACE(step19)
{
    InstanceBuilder builder;
    builder.SetApplicationName("frginfo")                     // applicationName: "frginfo"
           .SetApplicationVersion(1, 2, 3)                    // applicationVersion: 1.2.3, packed
           .AddRequiredExtension("VK_KHR_surface")            // requiredExtensions: VK_KHR_surface
           .AddOptionalExtension("VK_EXT_debug_utils")        // optionalExtensions: VK_EXT_debug_utils
           .AddFlags(VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR)   // flags: that bit, 0x1
           .AddFlags(0x80000000u);                            // flags: 0x80000001, both bits
    const InstanceDesc& desc = builder.Desc();                // what the setters built
    using V = std::vector<std::string>;                     //~
    CHECK(desc.applicationName == "frginfo" && desc.applicationVersion == VK_MAKE_API_VERSION(0, 1, 2, 3));
    CHECK((desc.requiredExtensions == V{"VK_KHR_surface"} && desc.optionalExtensions == V{"VK_EXT_debug_utils"}));
    CHECK(VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR == 0x1u && desc.flags == 0x80000001u);
    WRONG("addflags_replaces", desc.flags == 0x80000000u);
}

TRACE(byhand_step19)
{
    CHECK(VK_MAKE_API_VERSION(0, 1, 2, 3) == 0x00402003u);
    const InstanceDesc plain;
    InstanceBuilder b;
    const InstanceDesc& d = b.SetEngineName("frg-test").Desc();
    CHECK(d.engineName == "frg-test" && d.applicationName == plain.applicationName);
}

// ---------------------------------------------------------------- Step 20

TRACE(step20)
{
    int bugs = 0;
    SetAssertHandler([&bugs](const AssertionInfo&) { ++bugs; });   // counts the bugs reported, and returns
    Log::Reset();                                           //~
    auto memory = std::make_shared<MemorySink>();           //~
    Log::AddSink(memory);                                   //~
    VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
    VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
    InstanceBuilder builder;
    builder.AddExtensionStruct(&features);     // extensionStructs: &features
    builder.AddExtensionStruct(&settings);     // extensionStructs: &features, &settings     bugs 0
    CHECK((builder.Desc().extensionStructs == std::vector<void*>({&features, &settings}) && bugs == 0));
    SetAssertHandler(nullptr);                              //~
    Log::Reset();                                           //~
}

TRACE(byhand_step20)
{
    std::vector<AssertionInfo> fired;
    SetAssertHandler([&fired](const AssertionInfo& info) { fired.push_back(info); });
    Log::Reset();
    auto memory = std::make_shared<MemorySink>();
    Log::AddSink(memory);
    VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT}, more{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
    VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
    InstanceBuilder builder;
    builder.AddExtensionStruct(&features).AddExtensionStruct(&settings);
    // the table's rows, one after another
    builder.AddExtensionStruct(&features);
    CHECK(fired.size() == 1u && fired[0].condition == "unique sType" && fired[0].message == "the same structure was added twice");
    builder.AddExtensionStruct(&more);
    CHECK(fired.size() == 2u && fired[1].condition == "unique sType" &&
          fired[1].message == "a structure of type VK_STRUCTURE_TYPE 1000247000 is already in the chain, and Vulkan allows that type only once");
    CHECK(int(VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT) == 1000247000);
    builder.AddExtensionStruct(nullptr);
    CHECK(fired.size() == 3u && fired[2].condition == "structure != nullptr" &&
          fired[2].message == "AddExtensionStruct was given a null structure");
    CHECK((builder.Desc().extensionStructs == std::vector<void*>({&features, &settings})));
    CHECK(memory->Records().size() == 3u && memory->Records()[0].level == LogLevel::Critical);
    // Two messenger create infos: a type that may repeat. The same one a third time: refused.
    VkDebugUtilsMessengerCreateInfoEXT a{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    VkDebugUtilsMessengerCreateInfoEXT b{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    InstanceBuilder two;
    two.AddExtensionStruct(&a).AddExtensionStruct(&b);
    CHECK(MayRepeatInChain(VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT));
    CHECK(!MayRepeatInChain(VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT));
    CHECK((two.Desc().extensionStructs == std::vector<void*>({&a, &b}) && fired.size() == 3u));
    two.AddExtensionStruct(&a);
    CHECK((two.Desc().extensionStructs == std::vector<void*>({&a, &b}) && fired.size() == 4u));
    WRONG("chain_same_pointer_allowed", (two.Desc().extensionStructs == std::vector<void*>({&a, &b, &a})));
    SetAssertHandler(nullptr);
    Log::Reset();
}

// Last, because with another standard library the wrong version's thread may never let go of the handler's mutex, and
// a later SetAssertHandler would wait for ever.
TRACE(byhand_step18_lock)
{
    // A handler that installs another handler, on a thread of its own, as the test runs it. The catch is the trace's
    // own (the test has none): MSVC's std::mutex, locked again by the thread that holds it, throws std::system_error.
    auto finished = std::make_shared<std::promise<std::string>>();
    std::future<std::string> result = finished->get_future();
    std::thread([finished] {
        int wanted = 9, size = 4;
        auto n = std::make_shared<int>(0);
        try
        {
            SetAssertHandler([n](const AssertionInfo&) {
                ++*n;
                SetAssertHandler([n](const AssertionInfo&) { *n += 10; });
            });
            FRG_ASSERT(wanted < size, "the first handler replaces itself");
            FRG_ASSERT(wanted < size, "the second handler sees this one");
            finished->set_value(std::to_string(*n));
        }
        catch (const std::system_error& e)
        {
            finished->set_value(std::string("system_error: ") + e.what());
        }
    }).detach();
    const bool done = result.wait_for(std::chrono::seconds(3)) == std::future_status::ready;
    const std::string got = done ? result.get() : "no answer after 3 seconds";
    CHECK(got == "11");
    WRONG("assert_under_lock", got.rfind("system_error: resource deadlock would occur", 0) == 0);
    if (got == "11") SetAssertHandler(nullptr);
}
