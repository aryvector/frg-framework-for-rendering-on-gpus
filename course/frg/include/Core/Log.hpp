// Lesson 05 — The log: one way to report anything, from anywhere in the engine or an app
//
//   LogInfo() << LogCategory() << "Selected " << name << ", Vulkan " << major << "." << minor << End();
//
//   12:04:31.207  INFO     Device            Selected NVIDIA GeForce RTX 3060, Vulkan 1.3                Device.cpp:142
//
// Every message starts with its level, names its category, streams any mix of values, and ends
// with End(). The file, line and function are captured by LogInfo() itself — std::source_location
// as a default argument — so nobody types them. Whoever logs, the line has the same shape.
//
// A category is declared once, as a function LogCategory() that the code around a message can see.
// A class in a public header writes the pair out: LogCategory() and LogCategory(std::string_view),
// static, in the class. An app's are App's: its name, and the one named. A .cpp file of the engine
// declares the pair with the macro FRG_LOG_CATEGORY_FILE(Name), and a class declared inside a .cpp
// with FRG_LOG_CATEGORY(Name); the macros are in src/Core/Macros.hpp, where no app sees them.
// LogCategory("Other") names one on the spot. Inside a class the class's own LogCategory() hides the
// file's — ordinary C++ name lookup.
//
// Messages go to sinks: the console by default, and any number of your own — a file, a list a test
// can read, the course interface. The messenger's messages come here too (Lesson 10's messenger
// calls LogValidationMessage; nearly all are the validation layer's, though a driver can send its
// own), and each one at error severity is counted on the thread
// that made the Vulkan call, so Lesson 10's FRG_CHECK and Core::Call can fail that call (GPU-assisted validation
// reports from a thread of the layer's own instead: Lesson 37's run counts every thread).
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace FRG::Core
{

/// How serious a message is. Off, as a level setting, hides everything.
enum class LogLevel : uint8_t
{
    Debug,      ///< details, hidden unless asked for
    Info,       ///< one line per meaningful event
    Warning,    ///< a fallback was chosen, or something is near a limit
    Error,      ///< a call failed
    Critical,   ///< a bug: something that must never happen did
    Off,
};

/// @brief   "DEBUG", "INFO", "WARNING", "ERROR", "CRITICAL" or "OFF".
[[nodiscard]] std::string_view NameOf(LogLevel level) noexcept;

/// A category's name, as streamed into a message. Usually made by a LogCategory() in scope (see the top of this
/// file); code with none in scope writes LogCategoryName{"Name"} itself.
struct LogCategoryName final
{
    std::string_view name;
};

/// Streamed last: writes the message.
struct LogEnd final {};
[[nodiscard]] constexpr LogEnd End() noexcept { return {}; }

/// One finished message, as every sink receives it.
struct LogRecord final
{
    LogLevel    level{LogLevel::Info};
    std::string category;              ///< "General" if the message named none
    std::string message;               ///< may hold several lines
    std::string file;                  ///< as the compiler gave it — usually a full path
    uint32_t    line{0u};
    std::string function;
    uint32_t    millisecondsOfDay{0u}; ///< local time since midnight
};

/**
 * @brief   The one line every console and file shows for @p record:
 *          "HH:MM:SS.mmm  LEVEL    Category          message ...  File.cpp:42"
 *          — the time, two spaces, then three columns padded with spaces: the level to 9 characters,
 *          the category to 18, the message's first line to 60. A text as wide as its column or wider
 *          is kept whole and followed by two spaces instead. Then the file's name (not its
 *          directories), a colon and the line. Each further line of the message goes on its own line,
 *          indented 41 spaces — under the message's column.
 */
[[nodiscard]] std::string FormatLogRecord(const LogRecord& record);

/// Where finished messages go.
class LogSink
{
public:
    virtual ~LogSink() = default;
    virtual void Write(const LogRecord& record) = 0;
};

/// Writes each record's formatted line to standard error.
class ConsoleSink final : public LogSink
{
public:
    void Write(const LogRecord& record) override;
};

/// Appends each record's formatted line to a file; opened once, flushed after every line.
class FileSink final : public LogSink
{
public:
    explicit FileSink(const std::filesystem::path& path);
    ~FileSink() override;
    void Write(const LogRecord& record) override;
    [[nodiscard]] bool IsOpen() const noexcept;
private:
    struct State;
    std::unique_ptr<State> state_;
};

/// Keeps every record, for a test — or a window — to read.
class MemorySink final : public LogSink
{
public:
    void Write(const LogRecord& record) override;
    [[nodiscard]] std::vector<LogRecord> Records() const;
    void Clear();
private:
    mutable std::mutex mutex_;
    std::vector<LogRecord> records_;
};

/// The settings every message consults. Safe to call from any thread.
namespace Log
{
    /// The level below which messages are dropped: Info by default.
    void SetLevel(LogLevel level) noexcept;
    /// A level for one category, overriding the default for it.
    void SetLevel(std::string_view category, LogLevel level);
    /// The level in force for @p category.
    [[nodiscard]] LogLevel LevelFor(std::string_view category);
    /// Add a sink. With none added, messages go to a ConsoleSink.
    void AddSink(std::shared_ptr<LogSink> sink);
    /// Remove every sink added — back to the console alone.
    void ClearSinks();
    /// Hand a finished record to every sink, one at a time: two threads never interleave.
    void Dispatch(const LogRecord& record);
    /// Back to Info, no category levels, no sinks — for tests.
    void Reset();
} // namespace Log

/**
 * @brief   One message being written. LogInfo() and its siblings make one; each << appends; End()
 *          writes it. If End() is forgotten, the destructor writes it — at the end of the
 *          statement — so nothing is lost. A message below the level in force for its category
 *          writes nothing.
 */
class LogMessage final
{
public:
    LogMessage(LogLevel level, std::source_location where);
    ~LogMessage();
    LogMessage(const LogMessage&) = delete;
    LogMessage& operator=(const LogMessage&) = delete;

    LogMessage& operator<<(LogCategoryName category);
    LogMessage& operator<<(LogEnd);
    LogMessage& operator<<(std::string_view text);
    LogMessage& operator<<(const char* text);                         ///< nullptr prints "(null)"
    LogMessage& operator<<(const std::string& text) { return *this << std::string_view{text}; }
    LogMessage& operator<<(char c);
    LogMessage& operator<<(bool value);                               ///< "true" or "false"
    LogMessage& operator<<(long long value);
    LogMessage& operator<<(unsigned long long value);
    LogMessage& operator<<(int value)            { return *this << static_cast<long long>(value); }
    LogMessage& operator<<(long value)           { return *this << static_cast<long long>(value); }
    LogMessage& operator<<(unsigned value)       { return *this << static_cast<unsigned long long>(value); }
    LogMessage& operator<<(unsigned long value)  { return *this << static_cast<unsigned long long>(value); }
    LogMessage& operator<<(double value);                             ///< the shortest text that reads back exactly
    LogMessage& operator<<(float value);                              ///< shortest as a float: 0.1f prints "0.1"
    LogMessage& operator<<(const std::filesystem::path& path);        ///< in full, with forward slashes
    LogMessage& operator<<(VkResult value);                           ///< by name: VK_ERROR_DEVICE_LOST
    LogMessage& operator<<(VkFormat value);                           ///< by name; unknown values as VkFormat(1234)
    LogMessage& operator<<(VkPresentModeKHR value);
    LogMessage& operator<<(VkExtent2D extent);                        ///< "1920 x 1080"

    /// Whether this message will be written: its level is at or above its category's.
    [[nodiscard]] bool Enabled() const;

private:
    LogRecord record_;
    bool      categorySet_{false};
    bool      written_{false};
};

[[nodiscard]] LogMessage LogDebug(std::source_location where = std::source_location::current());
[[nodiscard]] LogMessage LogInfo(std::source_location where = std::source_location::current());
[[nodiscard]] LogMessage LogWarning(std::source_location where = std::source_location::current());
[[nodiscard]] LogMessage LogError(std::source_location where = std::source_location::current());
[[nodiscard]] LogMessage LogCritical(std::source_location where = std::source_location::current());

/**
 * @brief   A messenger message (nearly always the validation layer's) — what Lesson 10's messenger calls.
 *          Logs @p message in the category "Validation" at @p level; at LogLevel::Error or above, also counts it on the
 *          calling thread: for the core checks, the thread whose Vulkan call the layer is reporting. GPU-assisted
 *          validation reports from a thread of the layer's own, so an app's run counts every thread (Lesson 107).
 */
void LogValidationMessage(LogLevel level, std::string_view message,
                          std::source_location where = std::source_location::current());

/// @brief   Validation errors counted on this thread so far. Lesson 10 compares it around a call.
[[nodiscard]] uint64_t ValidationErrorsOnThisThread() noexcept;

/// @brief   The text of the last validation error counted on this thread — what Lesson 10's
///          FRG_CHECK and Core::Call quote when they fail a call the layer objected to. Empty before the first.
[[nodiscard]] std::string LastValidationErrorOnThisThread();

//----------------------------------------------------------------------------
// Assertions: a bug, not a failure. A failure (a file missing, a device without a feature) is
// reported and handled - Lesson 10's Result. A bug (a null pointer where one is never allowed, a
// structure added twice) cannot be handled, only fixed: FRG_ASSERT logs it as Critical at its
// own line, and stops there, before the damage travels.
//----------------------------------------------------------------------------

/// What a failed FRG_ASSERT reports.
struct AssertionInfo final
{
    std::string_view     condition;
    std::string          message;
    std::source_location where;
};

/**
 * @brief   Replaces what a failed assertion does after logging it. The default — no handler —
 *          breaks into a debugger if one is attached, then aborts. A handler that returns lets the
 *          program carry on, which is what a test needs; pass nullptr to restore the default.
 */
void SetAssertHandler(std::function<void(const AssertionInfo&)> handler);

/// @brief   What FRG_ASSERT calls when its condition is false: logs Critical, then the handler.
void AssertionFailed(std::string_view condition, std::string_view message,
                     std::source_location where = std::source_location::current());

} // namespace FRG::Core
