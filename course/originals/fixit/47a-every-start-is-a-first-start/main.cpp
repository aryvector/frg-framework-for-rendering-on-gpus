// fixit 47a - "A stale cache file is removed before the engine sees it." Run it, read what it reports, and fix
// CacheFile.hpp; leave main.cpp as it is.
// main.cpp starts your Lesson 47 engine twice over one cache file, as a program run twice would: each start loads the
// cache with LoadCache, and the first shutdown saves it with SaveToFile. It passes when the file the first shutdown saved is
// still there after the second start's LoadCache, the second start loads it (its Info line, and no Warning), and the
// validation layer reports nothing.
#include "CacheFile.hpp"
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>

namespace
{
// What the engine logged about the cache: its Info and Warning lines, as the log would show them.
void ShowLog(const FRG::Core::MemorySink& sink)
{
    for (const FRG::Core::LogRecord& r : sink.Records())
        if (r.level == FRG::Core::LogLevel::Info || r.level == FRG::Core::LogLevel::Warning)
            std::printf("  the engine: %s %s\n", r.level == FRG::Core::LogLevel::Info ? "Info   " : "Warning", r.message.c_str());
}
}

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 47a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    const std::filesystem::path file = std::filesystem::temp_directory_path() / "fixit47a.cache";
    std::filesystem::remove(file);
    auto sink = std::make_shared<FRG::Core::MemorySink>();
    FRG::Core::Log::AddSink(sink);
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();

    std::printf("-- the first start, and its shutdown\n");
    {
        auto cache = LoadCache(*device, file);
        if (!cache) { std::printf("LoadCache failed at the first start\n"); return 1; }
        if (!cache->SaveToFile(file)) { std::printf("SaveToFile failed\n"); return 1; }
    }
    ShowLog(*sink);
    const bool savedFirst = std::filesystem::exists(file);
    std::printf("after the first shutdown, the file is there: %s\n", savedFirst ? "yes" : "no");

    std::printf("-- the second start\n");
    sink->Clear();
    bool kept = false;
    {
        auto cache = LoadCache(*device, file);
        if (!cache) { std::printf("LoadCache failed at the second start\n"); return 1; }
        kept = std::filesystem::exists(file);
    }
    ShowLog(*sink);
    const auto records = sink->Records();
    const bool loaded = std::any_of(records.begin(), records.end(), [](const FRG::Core::LogRecord& r) {
        return r.level == FRG::Core::LogLevel::Info && r.message.rfind("Pipeline cache loaded: ", 0) == 0; });
    const auto warnings = std::count_if(records.begin(), records.end(), [](const FRG::Core::LogRecord& r) {
        return r.level == FRG::Core::LogLevel::Warning; });
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    FRG::Core::Log::ClearSinks();
    std::filesystem::remove(file);

    std::printf("after the second start's LoadCache, the file is still there: %s\n", kept ? "yes" : "no");
    std::printf("the second start loaded the saved cache (an Info line \"Pipeline cache loaded\"): %s\n", loaded ? "yes" : "no");
    std::printf("warnings at the second start: %lld\n", static_cast<long long>(warnings));
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = savedFirst && kept && loaded && warnings == 0 && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
