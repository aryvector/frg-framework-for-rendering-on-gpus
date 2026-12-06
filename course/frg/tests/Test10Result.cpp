/**
 * @file    Test10Result.cpp
 * @brief   Lesson 10. A value or an error, never both.
 */
#include "TestSupport.hpp"
#include <Core/Result.hpp>
#include <memory>

#include <string>
#include <type_traits>
#include <utility>

using namespace FRG::Core;

namespace
{
/// Stands in for Device, Buffer and every other move-only resource type.
struct MoveOnly
{
    int value{0};
    MoveOnly() = default;
    explicit MoveOnly(int v) : value{v} {}
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&&) noexcept = default;
    MoveOnly& operator=(MoveOnly&&) noexcept = default;
};
} // namespace


FRG_LOG_CATEGORY_FILE(ErrorTests)

namespace
{
// Stand-ins for Vulkan calls, so FRG_CHECK can be tested without a device.
VkResult Succeeds() { return VK_SUCCESS; }
VkResult Incomplete() { return VK_INCOMPLETE; }
VkResult OutOfMemory() { return VK_ERROR_OUT_OF_DEVICE_MEMORY; }
VkResult SucceedsButLayerObjects() { FRG::Core::LogValidationMessage(FRG::Core::LogLevel::Error, "VUID-vkCmdDraw-None-08600: no pipeline bound"); return VK_SUCCESS; }

uint32_t g_checkLine = 0;
FRG::Core::Result<int> CheckThen(VkResult (*call)()) { g_checkLine = __LINE__; FRG_CHECK(call()); return 7; }
uint32_t g_callLine = 0;
FRG::Core::Result<void> CallThen(VkResult (*call)()) { g_callLine = __LINE__; return FRG::Core::Call("call()", [&] { return call(); }); }

FRG::Core::Result<int> ReadNumber(bool ok) { if (!ok) return FRG::Core::Error{FRG::Core::ErrorCode::FileNotFound, "numbers.txt"}; return 41; }
uint32_t g_tryLine = 0;
FRG::Core::Result<int> AddOne(bool ok) { g_tryLine = __LINE__; FRG_TRY(const int n, ReadNumber(ok)); return n + 1; }
FRG::Core::Result<void> Step(bool ok) { if (!ok) return FRG::Core::Error{FRG::Core::ErrorCode::InvalidArgument, "bad step"}; return {}; }
FRG::Core::Result<void> TwoSteps(bool ok) { FRG_TRY_VOID(Step(true)); FRG_TRY_VOID(Step(ok)); return {}; }

struct QuietLog final
{
    std::shared_ptr<FRG::Core::MemorySink> sink = std::make_shared<FRG::Core::MemorySink>();
    QuietLog() { FRG::Core::Log::Reset(); FRG::Core::Log::AddSink(sink); }
    ~QuietLog() { FRG::Core::Log::Reset(); }
};
} // namespace

TEST_SUITE("L10")
{

FRG_TEST("A Result holding a value reports that it has one",
         "Every fallible call in FRG returns one of these, so the first thing "
         "every caller does is ask this question.",
         "The variant already knows which alternative it holds. Ask it.")
{
    Result<int> result{42};
    CHECK(result.HasValue());
    CHECK(static_cast<bool>(result));
    CHECK(result.Value() == 42);
}

FRG_TEST("A Result holding an error reports that it does not",
         "Failure is an ordinary outcome here, not an exception. The caller "
         "branches on it like any other value.",
         "Constructing from an Error must select the other alternative.")
{
    Result<int> result{Error{ErrorCode::OutOfMemory, "no memory left"}};
    CHECK_FALSE(result.HasValue());
    CHECK_FALSE(static_cast<bool>(result));
    CHECK(result.GetError().Code() == ErrorCode::OutOfMemory);
}

FRG_TEST("An error carries context, not just a code",
         "A code lets the program branch. The detail lets the human diagnose. "
         "A code alone produces 'operation failed', which helps nobody.",
         "Keep both and make ToString put them together readably.")
{
    const Error error{ErrorCode::ExtensionMissing, "VK_KHR_swapchain"};
    CHECK(error.Code() == ErrorCode::ExtensionMissing);
    CHECK(error.Detail() == "VK_KHR_swapchain");
    const std::string text = error.ToString();
    CHECK(text.find("VK_KHR_swapchain") != std::string::npos);
    CHECK_FALSE(text.empty());
}

FRG_TEST("A value can be moved out without copying",
         "Results carry Devices and Buffers, which are move-only. If Value "
         "only returned a reference, none of them could be got out at all.",
         "Two overloads: one on lvalues, one on rvalues. The rvalue one hands "
         "back an rvalue reference so std::move at the call site works.")
{
    Result<std::string> result{std::string(200u, 'x')};
    REQUIRE(result.HasValue());
    const std::string taken = std::move(result).Value();
    CHECK(taken.size() == 200u);
}

FRG_TEST("A move-only type survives a round trip through Result",
         "This is the whole reason Result exists in this shape. Instance, "
         "Device and Buffer are all non-copyable, and Create returns them.",
         "If this fails to compile, something in your implementation copies "
         "where it should move.")
{
    static_assert(!std::is_copy_constructible_v<MoveOnly>);

    Result<MoveOnly> result{MoveOnly{7}};
    REQUIRE(result.HasValue());
    const MoveOnly taken = std::move(result).Value();
    CHECK(taken.value == 7);
}

FRG_TEST("ValueOr returns the fallback when there is no value",
         "Useful when a failure has an obvious default and the caller does not "
         "care why it failed.",
         "One line. Note that taking the fallback by value means a caller can "
         "pass a temporary without it dangling.")
{
    const Result<int> ok{5};
    const Result<int> bad{Error{ErrorCode::NotSupported, "nope"}};
    CHECK(ok.ValueOr(99) == 5);
    CHECK(bad.ValueOr(99) == 99);
}

FRG_TEST("Result<void> reports success with no value attached",
         "Plenty of operations either work or explain why not, without "
         "producing anything. WaitIdle and Reset are both like this.",
         "The specialisation holds only an Error. Success is the state where "
         "that error's code is None.")
{
    const Result<void> ok;
    CHECK(ok.HasValue());
    CHECK(static_cast<bool>(ok));

    const Result<void> bad{Error{ErrorCode::DeviceLostDuringWait, "device lost"}};
    CHECK_FALSE(bad.HasValue());
    CHECK(bad.GetError().Code() == ErrorCode::DeviceLostDuringWait);
}

FRG_TEST("Fail builds a failed Result without naming the type twice",
         "Without it every failure site reads Result<Buffer>{Error{...}}, "
         "which is noisy enough that people stop adding detail to errors.",
         "A one-line function template. The point is the ergonomics, not the "
         "implementation.")
{
    const Result<int> failed = Fail<int>(ErrorCode::InvalidArgument, "size was zero");
    CHECK_FALSE(failed.HasValue());
    CHECK(failed.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(failed.GetError().Detail() == "size was zero");
}

FRG_TEST("A Result is no larger than it needs to be",
         "These are returned from every call in the library. An implementation "
         "that allocates, or that stores the value and the error side by side, "
         "makes every call more expensive than it should be.",
         "A variant stores one alternative at a time. If this fails, check "
         "that you used one rather than two members.")
{
    FRG_ADVISE(sizeof(Result<int>) <= sizeof(Error) + sizeof(int) + sizeof(void*),
               "Result<int> is larger than an Error plus an int plus a word. "
               "That suggests the value and the error are stored side by side "
               "rather than as alternatives.");
    CHECK(sizeof(Result<int>) > 0u);
}


FRG_TEST("An error records where it was made",
         "The file and line come from a default argument, like the log's: whoever makes an error, it knows "
         "its place without being told.",
         "Error's constructors take std::source_location where = std::source_location::current().")
{
    const uint32_t line = __LINE__; const Error e{ErrorCode::FileNotFound, "shaders/shadow.frag"};
    CHECK(e.Where().line() == line);
    CHECK(std::string(e.Where().file_name()).find("Test10Result.cpp") != std::string::npos);
    CHECK(e.Vk() == VK_SUCCESS);
    const Error vk{ErrorCode::VulkanCallFailed, "vkCreateBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY};
    CHECK(vk.Vk() == VK_ERROR_OUT_OF_DEVICE_MEMORY);
}

FRG_TEST("Context tells the story outermost first",
         "An error passing up adds what each caller was attempting. The report starts with the outermost — "
         "what you asked for — and ends with the error itself, every step with its place.",
         "Frames are added innermost first; ToString walks them backwards, then the error.")
{
    const uint32_t l0 = __LINE__; Error e{ErrorCode::FileNotFound, "shaders/shadow.frag"};
    const uint32_t l1 = __LINE__; e.Context("loading shaders/shadow.frag");
    const uint32_t l2 = __LINE__; e.Context("compiling the shadow material");
    const uint32_t l3 = __LINE__; e.Context("building the shadow pipeline");
    REQUIRE(e.Frames().size() == 3u);                   // three, so the order of the middle ones shows
    CHECK(e.Frames()[0].what == "loading shaders/shadow.frag");
    const auto at = [](uint32_t l) { return "  (Test10Result.cpp:" + std::to_string(l) + ")"; };
    CHECK(e.ToString() == "building the shadow pipeline" + at(l3) + "\n<- compiling the shadow material" + at(l2)
                          + "\n<- loading shaders/shadow.frag" + at(l1) + "\n<- FileNotFound: shaders/shadow.frag" + at(l0));
}

FRG_TEST("An error with no context, and a Vulkan one, read on one line",
         "The code by name, the detail, the VkResult by name for a failed call, and where.",
         "NameOf(ErrorCode); NameOf(VkResult) from VkNames.hpp; the file's name without directories.")
{
    const uint32_t l = __LINE__; const Error e{ErrorCode::VulkanCallFailed, "vkCreateBuffer(...)", VK_ERROR_OUT_OF_DEVICE_MEMORY};
    CHECK(e.ToString() == "VulkanCallFailed: vkCreateBuffer(...) -> VK_ERROR_OUT_OF_DEVICE_MEMORY  (Test10Result.cpp:" + std::to_string(l) + ")");
}

FRG_TEST("An error streams into the log whole",
         "LogError() << LogCategory() << error << End(): the whole chain, under the log line's own place.",
         "operator<< writes error.ToString() into the message.")
{
    QuietLog q;
    Error e{ErrorCode::FileNotFound, "a.frag"}; e.Context("loading a.frag");
    LogError() << LogCategory("Demo") << e << End();
    const auto r = q.sink->Records();
    REQUIRE(r.size() == 1u);
    CHECK(r[0].message == e.ToString());
    CHECK(r[0].message.find("\n<- FileNotFound: a.frag") != std::string::npos);
}

FRG_TEST("FRG_CHECK lets a successful call through — positive results included",
         "Negative VkResults are errors. VK_INCOMPLETE and VK_SUBOPTIMAL_KHR are positive: the call worked "
         "and has something to say. Failing on them would fail every enumeration with a short array.",
         "Fail only when the result is below zero.")
{
    CHECK(CheckThen(Succeeds).Value() == 7);
    CHECK(CheckThen(Incomplete).Value() == 7);
}

FRG_TEST("FRG_CHECK turns a failed call into an error naming the call and its result",
         "The error says which call, what it returned, and where it was made — the line of the FRG_CHECK.",
         "Error{VulkanCallFailed, #call, the result}: the constructor's default argument records the macro's line.")
{
    const auto r = CheckThen(OutOfMemory);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::VulkanCallFailed);
    CHECK(r.GetError().Vk() == VK_ERROR_OUT_OF_DEVICE_MEMORY);
    CHECK(r.GetError().Detail() == "call()");
    CHECK(r.GetError().Where().line() == g_checkLine);
}

FRG_TEST("FRG_CHECK fails a call the validation layer objected to, though it returned VK_SUCCESS",
         "With validation on, the layer's error during the call makes the call fail — at the call that "
         "caused it, not three calls later when something breaks.",
         "Compare ValidationErrorsOnThisThread() before and after; quote LastValidationErrorOnThisThread().")
{
    QuietLog q;
    const auto r = CheckThen(SucceedsButLayerObjects);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::ValidationFailed);
    CHECK(r.GetError().Detail().find("VUID-vkCmdDraw-None-08600") != std::string::npos);
    CHECK(CheckThen(Succeeds).HasValue());                      // the next clean call is not blamed
}

FRG_TEST("Core::Call does what FRG_CHECK does, for code that cannot use a macro",
         "An app never sees the engine's macros, so it calls Vulkan through Core::Call: the same errors, the "
         "same rule for positive results, the same check of the validation layer during the call.",
         "Count the layer's errors before calling the lambda, and after; a negative result is VulkanCallFailed "
         "with the name; the error records the place Call was written.")
{
    QuietLog q;
    CHECK(CallThen(Succeeds).HasValue());
    CHECK(CallThen(Incomplete).HasValue());                     // positive: not a failure
    const auto failed = CallThen(OutOfMemory);
    REQUIRE_FALSE(failed.HasValue());
    CHECK(failed.GetError().Code() == ErrorCode::VulkanCallFailed);
    CHECK(failed.GetError().Vk() == VK_ERROR_OUT_OF_DEVICE_MEMORY);
    CHECK(failed.GetError().Detail() == "call()");
    CHECK(failed.GetError().Where().line() == g_callLine);
    const auto objected = CallThen(SucceedsButLayerObjects);
    REQUIRE_FALSE(objected.HasValue());
    CHECK(objected.GetError().Code() == ErrorCode::ValidationFailed);
    CHECK(objected.GetError().Detail().find("VUID-vkCmdDraw-None-08600") != std::string::npos);
    CHECK(CallThen(Succeeds).HasValue());                       // the next clean call is not blamed
    CHECK(q.sink->Records().size() == 1u);                      // the layer's message only: Call itself logs nothing
}

FRG_TEST("FRG_TRY hands on the value, or the error with where it passed",
         "On success the declaration gets the value; on failure the error returns from the enclosing "
         "function with a frame naming the expression and the line of the FRG_TRY.",
         "auto tmp = (expression); if (!tmp) return std::move(tmp).GetError().Context(#expression); declaration = std::move(tmp).Value()")
{
    CHECK(AddOne(true).Value() == 42);
    const auto r = AddOne(false);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::FileNotFound);
    REQUIRE(r.GetError().Frames().size() == 1u);
    CHECK(r.GetError().Frames()[0].what == "ReadNumber(ok)");
    CHECK(r.GetError().Frames()[0].where.line() == g_tryLine);
}

FRG_TEST("FRG_TRY_VOID stops at the first failed step",
         "The same for a Result<void>: nothing to declare, the error returned with its frame.",
         "if (auto tmp = (expression); !tmp) return ...")
{
    CHECK(TwoSteps(true).HasValue());
    const auto r = TwoSteps(false);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Detail() == "bad step");
    CHECK(r.GetError().Frames().at(0).what == "Step(ok)");
}

namespace
{
/// A step that says only yes or no, and counts how often it ran.
struct Counted final
{
    int  runs{0};
    bool answer{true};
    Result<void> Run() { ++runs; return answer ? Ok() : Result<void>{Error{ErrorCode::NotSupported, "no"}}; }
};

Result<void> ThreeSteps(Counted& a, Counted& b, Counted& c)
{
    return a.Run() && b.Run() && c.Run();
}

/// Records every log line a test makes, and puts the defaults back after it.
struct Listen final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Listen() { Log::Reset(); Log::AddSink(sink); }
    ~Listen() { Log::Reset(); }
};
} // namespace

FRG_TEST("Steps joined with && stop at the first that fails",
         "return CreateDevice() && CreateBuffers() && CreatePipeline(); runs the steps in order and stops at the "
         "first failure: a later step must not run on the ruins of an earlier one.",
         "Result<void> takes a bool: true is success, false an Error with the code StepFailed.")
{
    Counted a, b, c;
    CHECK(ThreeSteps(a, b, c).HasValue());
    CHECK((a.runs == 1 && b.runs == 1 && c.runs == 1));
    b.answer = false;
    const Result<void> r = ThreeSteps(a, b, c);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::StepFailed);
    CHECK(r.GetError().Detail() == "an earlier step failed: its error was logged where it happened");
    CHECK((a.runs == 2 && b.runs == 2 && c.runs == 1));    // c never ran the second time
    CHECK(NameOf(ErrorCode::StepFailed) == "StepFailed");
}

FRG_TEST("Only a bool becomes a Result<void>",
         "If a pointer converted, `return buffer;` would compile and mean \"not null\" — a bug no one would see.",
         "a plain Result(bool) constructor, and a deleted template constructor that every other type matches better.")
{
    CHECK(std::is_convertible_v<bool, Result<void>>);
    CHECK_FALSE(std::is_convertible_v<int*, Result<void>>);
    CHECK_FALSE(std::is_convertible_v<int, Result<void>>);
    CHECK_FALSE(std::is_convertible_v<double, Result<void>>);
    const Result<void> yes = true;
    CHECK(yes.HasValue());
    const Result<void> no = false;
    CHECK(no.GetError().Where().line() != 0u);             // the line that made the false into a Result
}

FRG_TEST("MoveInto moves the value out, or hands the error back untouched",
         "Setup keeps what it makes in members: `return Buffer::Create(...).MoveInto(vertices_);` is one line per "
         "thing made, and a failure goes up as it was.",
         "On success, move-assign the value and return Ok(); on failure, return the error and leave the destination.")
{
    MoveOnly kept{1};
    CHECK(Result<MoveOnly>{MoveOnly{42}}.MoveInto(kept).HasValue());
    CHECK(kept.value == 42);
    Error e{ErrorCode::FileNotFound, "shaders/shadow.frag"};
    e.Context("loading shaders");
    const Result<void> r = Result<MoveOnly>{e}.MoveInto(kept);
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::FileNotFound);
    CHECK(r.GetError().Detail() == "shaders/shadow.frag");
    CHECK(r.GetError().Frames().size() == 1u);
    CHECK(kept.value == 42);                               // untouched
}

FRG_TEST("Ok is success, and Failed logs its error once",
         "Failed is for a failure your own code finds: it is logged where it is found, so even an && chain that "
         "keeps only true or false has said what went wrong.",
         "Make the Error, stream it into LogError(where) with the category Failed, return it.")
{
    Listen listen;
    CHECK(Ok().HasValue());
    CHECK(listen.sink->Records().empty());
    const Result<void> r = Failed(ErrorCode::NotSupported, "this GPU has no mesh shaders");
    REQUIRE_FALSE(r.HasValue());
    CHECK(r.GetError().Code() == ErrorCode::NotSupported);
    CHECK(r.GetError().Detail() == "this GPU has no mesh shaders");
    CHECK(r.GetError().Frames().empty());
    const auto records = listen.sink->Records();
    REQUIRE(records.size() == 1u);
    CHECK(records[0].level == LogLevel::Error);
    CHECK(records[0].category == "Failed");
    CHECK(records[0].message == r.GetError().ToString());
    CHECK(records[0].line == r.GetError().Where().line());
}

FRG_TEST("Error codes have names",
         "The first word of every error line: FileNotFound, VulkanCallFailed, ValidationFailed.",
         "A switch, one case per code.")
{
    CHECK(NameOf(ErrorCode::FileNotFound) == "FileNotFound");
    CHECK(NameOf(ErrorCode::ValidationFailed) == "ValidationFailed");
    CHECK(NameOf(ErrorCode::VulkanCallFailed) == "VulkanCallFailed");
}

FRG_TEST("A Result reads like a pointer to its value",
         "result->Member() and *result, as std::optional and std::expected allow — so code that checked the "
         "Result reads its value without spelling Value() every time.",
         "operator-> returns the address of what Value() returns; operator* returns what it returns.")
{
    Result<std::string> r{std::string("frame.png")};
    CHECK(r->size() == 9u);
    CHECK(*r == "frame.png");
    const Result<std::string>& c = r;
    CHECK(c->substr(0, 5) == "frame");
    const std::string moved = *std::move(r);
    CHECK(moved == "frame.png");
}

} // TEST_SUITE
