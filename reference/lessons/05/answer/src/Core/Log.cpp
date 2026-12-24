#include "Pch.hpp"   // the standard library, for this module (frg/src/Core/Pch.hpp)
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>

//@@ step 18
#ifdef _WIN32
#include <intrin.h>                                  // __debugbreak
extern "C" __declspec(dllimport) int __stdcall IsDebuggerPresent();
#endif
//@@ end

namespace FRG::Core
{
//@@ step 11
namespace
{
// The text, then spaces up to the column's width; a text as wide as the column or wider is kept whole,
// with two spaces after it, so the columns still separate.
std::string Padded(std::string_view text, size_t width)
{
    std::string out(text);
    if (out.size() >= width)
        return out + "  ";
    out.append(width - out.size(), ' ');
    return out;
}
} // namespace

std::string_view NameOf(LogLevel level) noexcept
{
    switch (level)
    {
    case LogLevel::Debug:    return "DEBUG";
    case LogLevel::Info:     return "INFO";
    case LogLevel::Warning:  return "WARNING";
    case LogLevel::Error:    return "ERROR";
    case LogLevel::Critical: return "CRITICAL";
    case LogLevel::Off:      return "OFF";
    }
    return "OFF";
}

std::string FormatLogRecord(const LogRecord& record)
{
    const uint32_t ms = record.millisecondsOfDay;
    char time[16];
    std::snprintf(time, sizeof time, "%02u:%02u:%02u.%03u", ms / 3600000u, ms / 60000u % 60u, ms / 1000u % 60u, ms % 1000u);

    const std::string_view message = record.message;
    const size_t newline = message.find('\n');
    const std::string file = std::filesystem::path(record.file).filename().string();

    std::string out = std::string(time) + "  " + Padded(NameOf(record.level), 9) + Padded(record.category, 18) +
                      Padded(message.substr(0, newline), 60) + file + ":" + std::to_string(record.line);

    // Each later line of the message on a line of its own, under the message's column: 41 characters in.
    if (newline != std::string_view::npos)
    {
        std::string_view rest = message.substr(newline + 1);
        while (true)
        {
            const size_t next = rest.find('\n');
            out += "\n" + std::string(41, ' ') + std::string(rest.substr(0, next));
            if (next == std::string_view::npos)
                break;
            rest = rest.substr(next + 1);
        }
    }
    return out;
}
//@@ end

//@@ step 12
namespace
{
struct LogState
{
    std::mutex mutex;
    LogLevel level = LogLevel::Info;
    std::map<std::string, LogLevel, std::less<>> perCategory;   // std::less<> lets find() take a string_view
    std::vector<std::shared_ptr<LogSink>> sinks;
};

LogState& State()
{
    static LogState state;   // made on first use, from whichever thread logs first; C++ makes that safe
    return state;
}
} // namespace

void Log::SetLevel(LogLevel level) noexcept
{
    std::lock_guard lock(State().mutex);
    State().level = level;
}

void Log::SetLevel(std::string_view category, LogLevel level)
{
    std::lock_guard lock(State().mutex);
    State().perCategory[std::string(category)] = level;
}

LogLevel Log::LevelFor(std::string_view category)
{
    std::lock_guard lock(State().mutex);
    const auto found = State().perCategory.find(category);
    return found != State().perCategory.end() ? found->second : State().level;
}

void Log::AddSink(std::shared_ptr<LogSink> sink)
{
    std::lock_guard lock(State().mutex);
    State().sinks.push_back(std::move(sink));
}

void Log::ClearSinks()
{
    std::lock_guard lock(State().mutex);
    State().sinks.clear();
}

void Log::Dispatch(const LogRecord& record)
{
    std::lock_guard lock(State().mutex);   // one message at a time, so lines from two threads never interleave
    if (State().sinks.empty())
    {
        static ConsoleSink console;          // with no sink added, the console
        console.Write(record);
        return;
    }
    for (const std::shared_ptr<LogSink>& sink : State().sinks)
        sink->Write(record);
}

void Log::Reset()
{
    std::lock_guard lock(State().mutex);
    State().level = LogLevel::Info;
    State().perCategory.clear();
    State().sinks.clear();
}
//@@ end

//@@ step 13
void ConsoleSink::Write(const LogRecord& record)
{
    std::fputs((FormatLogRecord(record) + "\n").c_str(), stderr);
}

struct FileSink::State
{
    std::ofstream out;
};

FileSink::FileSink(const std::filesystem::path& path)
    : state_{std::make_unique<State>()}
{
    state_->out.open(path, std::ios::app);
}

FileSink::~FileSink() = default;

bool FileSink::IsOpen() const noexcept
{
    return state_ && state_->out.is_open();
}

void FileSink::Write(const LogRecord& record)
{
    if (IsOpen())
        state_->out << FormatLogRecord(record) << '\n' << std::flush;
}

void MemorySink::Write(const LogRecord& record)
{
    std::lock_guard lock(mutex_);
    records_.push_back(record);
}

std::vector<LogRecord> MemorySink::Records() const
{
    std::lock_guard lock(mutex_);
    return records_;
}

void MemorySink::Clear()
{
    std::lock_guard lock(mutex_);
    records_.clear();
}
//@@ end

//@@ step 14
namespace
{
uint32_t MillisecondsOfDayNow()
{
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &seconds);
#else
    localtime_r(&seconds, &local);                   // the same call, its arguments the other way round
#endif
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    return uint32_t(((local.tm_hour * 60 + local.tm_min) * 60 + local.tm_sec) * 1000 + ms);
}
} // namespace

LogMessage::LogMessage(LogLevel level, std::source_location where)
{
    record_.level = level;
    record_.file = where.file_name();
    record_.line = where.line();
    record_.function = where.function_name();
    record_.millisecondsOfDay = MillisecondsOfDayNow();
}

LogMessage::~LogMessage()
{
    try
    {
        *this << End();      // a message nobody ended is written now
    }
    catch (...)
    {
    }
}

bool LogMessage::Enabled() const
{
    const LogLevel needed = Log::LevelFor(categorySet_ ? std::string_view(record_.category) : std::string_view("General"));
    return record_.level != LogLevel::Off && needed != LogLevel::Off && record_.level >= needed;
}

LogMessage& LogMessage::operator<<(LogCategoryName category)
{
    record_.category = std::string(category.name);
    categorySet_ = true;
    return *this;
}

LogMessage& LogMessage::operator<<(LogEnd)
{
    if (written_)
        return *this;
    written_ = true;
    if (!categorySet_)
    {
        record_.category = "General";
        categorySet_ = true;
    }
    if (Enabled())
        Log::Dispatch(record_);
    return *this;
}
//@@ end

//@@ step 15
LogMessage& LogMessage::operator<<(std::string_view text)
{
    record_.message.append(text);
    return *this;
}

LogMessage& LogMessage::operator<<(const char* text)
{
    return *this << std::string_view(text ? text : "(null)");
}

LogMessage& LogMessage::operator<<(char c)
{
    record_.message.push_back(c);
    return *this;
}

LogMessage& LogMessage::operator<<(bool value)
{
    return *this << std::string_view(value ? "true" : "false");
}

LogMessage& LogMessage::operator<<(long long value)
{
    char text[32];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;
    record_.message.append(text, end);
    return *this;
}

LogMessage& LogMessage::operator<<(unsigned long long value)
{
    char text[32];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;
    record_.message.append(text, end);
    return *this;
}

LogMessage& LogMessage::operator<<(double value)
{
    char text[64];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;   // the shortest text that reads back exactly
    record_.message.append(text, end);
    return *this;
}

LogMessage& LogMessage::operator<<(float value)
{
    char text[64];
    const auto end = std::to_chars(text, text + sizeof text, value).ptr;   // shortest as a float: 0.1f is "0.1"
    record_.message.append(text, end);
    return *this;
}

LogMessage& LogMessage::operator<<(const std::filesystem::path& path)
{
    return *this << path.generic_string();   // in full, with forward slashes on every system
}
//@@ end

//@@ step 16
LogMessage& LogMessage::operator<<(VkResult value)
{
    const std::string_view name = NameOf(value);
    return name.empty() ? (*this << "VkResult(" << static_cast<long long>(value) << ')') : (*this << name);
}

LogMessage& LogMessage::operator<<(VkFormat value)
{
    const std::string_view name = NameOf(value);
    return name.empty() ? (*this << "VkFormat(" << static_cast<long long>(value) << ')') : (*this << name);
}

LogMessage& LogMessage::operator<<(VkPresentModeKHR value)
{
    const std::string_view name = NameOf(value);
    return name.empty() ? (*this << "VkPresentModeKHR(" << static_cast<long long>(value) << ')') : (*this << name);
}

LogMessage& LogMessage::operator<<(VkExtent2D extent)
{
    return *this << extent.width << " x " << extent.height;
}
//@@ end

//@@ step 14
LogMessage LogDebug(std::source_location where)    { return LogMessage(LogLevel::Debug, where); }
LogMessage LogInfo(std::source_location where)     { return LogMessage(LogLevel::Info, where); }
LogMessage LogWarning(std::source_location where)  { return LogMessage(LogLevel::Warning, where); }
LogMessage LogError(std::source_location where)    { return LogMessage(LogLevel::Error, where); }
LogMessage LogCritical(std::source_location where) { return LogMessage(LogLevel::Critical, where); }
//@@ end

//@@ step 17
namespace
{
thread_local uint64_t    t_validationErrors = 0;   // one count per thread: a test sees only its own thread's errors
thread_local std::string t_lastValidationError;
} // namespace

void LogValidationMessage(LogLevel level, std::string_view message, std::source_location where)
{
    LogMessage(level, where) << LogCategoryName{"Validation"} << message << End();
    if (level >= LogLevel::Error && level != LogLevel::Off)
    {
        ++t_validationErrors;
        t_lastValidationError = std::string(message);
    }
}

uint64_t ValidationErrorsOnThisThread() noexcept
{
    return t_validationErrors;
}

std::string LastValidationErrorOnThisThread()
{
    return t_lastValidationError;
}
//@@ end

//@@ step 18
namespace
{
std::mutex g_assertMutex;
std::function<void(const AssertionInfo&)> g_assertHandler;

bool DebuggerAttached()
{
#ifdef _WIN32
    return IsDebuggerPresent() != 0;
#else
    std::ifstream status("/proc/self/status");       // its TracerPid line: the debugger's process, or 0
    for (std::string line; std::getline(status, line);)
        if (line.starts_with("TracerPid:")) return std::atoi(line.c_str() + 10) != 0;
    return false;
#endif
}
} // namespace

void SetAssertHandler(std::function<void(const AssertionInfo&)> handler)
{
    std::lock_guard lock(g_assertMutex);
    g_assertHandler = std::move(handler);
}

void AssertionFailed(std::string_view condition, std::string_view message, std::source_location where)
{
    {
        LogMessage line(LogLevel::Critical, where);
        line << LogCategoryName{"Assert"} << "Assertion failed: " << condition;
        if (!message.empty())
            line << " — " << message;
        line << End();
    }
    std::function<void(const AssertionInfo&)> handler;
    {
        std::lock_guard lock(g_assertMutex);
        handler = g_assertHandler;          // a copy, called outside the lock: a handler may log, or assert again
    }
    if (handler)
    {
        handler(AssertionInfo{condition, std::string(message), where});
        return;
    }
    if (DebuggerAttached())
#ifdef _WIN32
        __debugbreak();
#else
        std::raise(SIGTRAP);
#endif
    std::abort();
}
//@@ end
} // namespace FRG::Core
