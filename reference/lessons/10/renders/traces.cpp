// Lesson 10's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 10 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// Result's templates come from the answer (answer/include/Core/Result.hpp); the lesson's .cpp files are the answer's
// own (answer/src, linked by traces.py ahead of the reference engine, which gives what earlier lessons wrote). The GPU traces run on this machine's lavapipe
// (llvmpipe, a software GPU, Vulkan 1.4.318) with validation layer 1.4.357, through FRG's own messenger.
#include <Core/Arguments.hpp>
#include <Core/Log.hpp>
#include <Core/Macros.hpp>          // frg/src/Core: FRG_CHECK, FRG_TRY, FRG_TRY_VOID
#include <Core/Result.hpp>
#include <Devices/ApiVersion.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/DeviceFunctions.hpp>
#include <Devices/Extensions.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/Instance.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>                // CreateProcessA: Step 20's empty variable, in a child process
#endif

using namespace FRG::Core;
using namespace FRG::Devices;

FRG_LOG_CATEGORY_FILE(Traces)

namespace
{
// Every record the log writes while a trace runs goes here instead of the console (the tests do the same).
std::shared_ptr<MemorySink> g_memory;
void Listen() { Log::Reset(); g_memory = std::make_shared<MemorySink>(); Log::AddSink(g_memory); }
std::vector<LogRecord> Logged() { return g_memory->Records(); }
size_t Count(LogLevel level)
{
    const auto r = Logged();
    return static_cast<size_t>(std::count_if(r.begin(), r.end(), [&](const LogRecord& x) { return x.level == level; }));
}
bool Has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
// A page trace calls the wrong version too, and some wrong versions throw: the wrong versions are judged by the
// By-hand traces' WRONG lines alone, so a page trace returns at once in their builds.
#define PAGE_TRACE if (*::trace::Variant()) return

// As the tests set a variable (frg/tests/Test10Arguments.cpp): null unsets it. On Windows "" unsets it too:
// _putenv_s cannot leave a variable set but empty, so that case runs in a child process (EmptyInChild, below).
void SetVariable(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value) setenv(name, value, 1); else unsetenv(name);
#endif
}

} // namespace

#ifdef _WIN32
// Step 20's row "FRG_TEST_FRAMES= (set, but empty)": a parent can hand a child a variable that is set but empty, and
// the child's getenv gives "". So this program starts itself again with FRG_TEST_FRAMES= and FRG_TRACE_EMPTY_CHILD=1;
// this trace, registered first, sees the second and exits: 0 when the empty variable was there and Parse gave
// frames 1, 2 when Parse gave anything else, 3 when the variable did not arrive set and empty.
TRACE(byhand_step20_child)
{
    if (!std::getenv("FRG_TRACE_EMPTY_CHILD")) return;
    const char* v = std::getenv("FRG_TEST_FRAMES");
    if (v == nullptr || *v != '\0') std::exit(3);
    const auto env = Arguments("t", "").AddOption("frames", "Frames", 1).SetEnvironment("FRG_TEST_FRAMES");
    auto parsed = env.Parse(std::vector<std::string>{});
    std::exit(parsed.HasValue() && parsed->Get<int>("frames") == 1 ? 0 : 2);
}
// Not _spawnve: when this process's environment has no "=C:" drive entry (Python and MSYS start it without one), the
// UCRT's _spawnve reads past the end of the block it builds and crashes about one run in two (0xC0000005 in
// construct_environment_block, 3 December 2026: maintainer/tools/flake10env.py). CreateProcessA takes the block as written.
static int EmptyInChild()
{
    char* self = nullptr;
    _get_pgmptr(&self);
    std::string block;                  // NAME=value\0 ... \0
    for (char** e = _environ; *e; ++e)
        if (std::strncmp(*e, "FRG_TEST_FRAMES=", 16) != 0 && std::strncmp(*e, "TRACE_VARIANT=", 14) != 0) { block += *e; block += '\0'; }
    block += "FRG_TEST_FRAMES="; block += '\0';
    block += "FRG_TRACE_EMPTY_CHILD=1"; block += '\0';
    block += '\0';
    std::string line = std::string("\"") + self + "\"";
    STARTUPINFOA si{}; si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(self, line.data(), nullptr, nullptr, FALSE, 0, block.data(), nullptr, &si, &pi)) return -1;
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return static_cast<int>(code);
}
#endif

// The tests' MoveOnly (frg/tests/Test10Result.cpp), as it is: it stands in for Device and Buffer.
//== block moveonly
struct MoveOnly                                     // a number that can be moved, never copied
{
    int value{0};
    MoveOnly() = default;
    explicit MoveOnly(int v) : value{v} {}
    MoveOnly(const MoveOnly&) = delete;             // no copies
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&&) noexcept = default;        // moves are allowed
    MoveOnly& operator=(MoveOnly&&) noexcept = default;
};
//== end

// The line of this file on which a text first appears (the traces.cpp that was compiled: __FILE__).
static uint32_t LineOf(const std::string& text)
{
    std::ifstream in(__FILE__);
    std::string line;
    for (uint32_t n = 1; std::getline(in, line); ++n) if (line == text) return n;
    return 0u;
}

// ------------------------------------------------------------------------------------------------ Step 1
static bool g_instanceOk = true, g_deviceOk = false, g_swapchainRan = false;
static bool CreateInstance() { return g_instanceOk; }
static bool PickDevice() { return g_deviceOk; }
static bool CreateSwapchain() { g_swapchainRan = true; return true; }
//== block initrenderer
bool InitRenderer()
{
    if (!CreateInstance())  return false;
    if (!PickDevice())      return false;
    if (!CreateSwapchain()) return false;
    return true;
}
//== end

TRACE(byhand_step1)
{
    // "When something fails, the caller learns false, and nothing else."
    CHECK(InitRenderer() == false && !g_swapchainRan);
    g_deviceOk = true;
    CHECK(InitRenderer() == true && g_swapchainRan);
}

// ------------------------------------------------------------------------------------------------ Step 2
TRACE(step2)
{
    PAGE_TRACE;                                     //~
    Result<int> ok{42};                     // holds the int 42
    CHECK(ok.HasValue() && ok.Value() == 42);
    Result<int> bad{Error{ErrorCode::OutOfMemory, "no memory left"}};
                                            // holds the Error, and no int at all
    CHECK(!bad.HasValue() && bad.GetError().Code() == ErrorCode::OutOfMemory);
}

TRACE(byhand_step2)
{
    // the table of sizes, on this machine (MSVC 19.51, x64)
    CHECK(sizeof(std::string) == 32u);
    CHECK(sizeof(Error) == 96u);
    CHECK(sizeof(Result<std::string>) == 104u);
    CHECK(sizeof(std::variant<std::string, Error>) == sizeof(Result<std::string>));
    struct SideBySide { std::string value; Error error; };
    CHECK(sizeof(SideBySide) == 128u);
    // a Result<void> is the Error alone
    CHECK(sizeof(Result<void>) == sizeof(Error));
}

// ------------------------------------------------------------------------------------------------ Step 3
//== block box
struct Box
{
    const char* Which() &       { return "&"; }
    const char* Which() const & { return "const &"; }
    const char* Which() &&      { return "&&"; }
};
//== end

TRACE(step3)
{
    PAGE_TRACE;                                     //~
    Box b;
    const Box& c = b;
    std::string first = b.Which();              // "&": b is a named object
    CHECK(first == "&");
    std::string second = c.Which();             // "const &": c is a const reference
    CHECK(second == "const &");
    std::string third = std::move(b).Which();   // "&&": b is marked as given away
    CHECK(third == "&&");
    std::string fourth = Box{}.Which();         // "&&": a temporary is being given away too
    CHECK(fourth == "&&");
}

// ------------------------------------------------------------------------------------------------ Step 5
TRACE(byhand_step5)
{
    CHECK(VK_SUCCESS == 0);
    CHECK(VK_INCOMPLETE == 5);
    CHECK(VK_SUBOPTIMAL_KHR == 1000001003);
    CHECK(VK_ERROR_OUT_OF_DEVICE_MEMORY == -2);
    CHECK(VK_ERROR_DEVICE_LOST == -4);
    CHECK(VK_ERROR_VALIDATION_FAILED_EXT == -1000011001);
}

// ------------------------------------------------------------------------------------------------ Step 6
static int g_fakeCalls = 0;
static Result<std::string> ReadTextImpl(const std::filesystem::path& path)
{
    std::ifstream in(path);
    if (!in) return Error{ErrorCode::FileNotFound, path.generic_string()};
    std::stringstream s; s << in.rdbuf(); return s.str();
}
//== block linesin
// FileNotFound if the file is not there
Result<std::string> ReadText(const std::filesystem::path& path);
// InvalidArgument if the text is empty
Result<int> CountLines(const std::string& text);

Result<int> LinesIn(const std::filesystem::path& path)
{
    // on failure: returned, with the frame "ReadText(path)"
    FRG_TRY(auto text, ReadText(path));
    FRG_TRY(const int lines, CountLines(text));
    return lines;
}
//== end
Result<std::string> ReadText(const std::filesystem::path& path) { return ReadTextImpl(path); }
Result<int> CountLines(const std::string& text)
{
    if (text.empty()) return Error{ErrorCode::InvalidArgument, "the text is empty"};
    return static_cast<int>(std::count(text.begin(), text.end(), '\n'));
}

TRACE(byhand_step6)
{
    const Result<int> missing = LinesIn("no/such/file.txt");
    CHECK(!missing.HasValue());
    CHECK(missing.GetError().Code() == ErrorCode::FileNotFound);
    CHECK(missing.GetError().Detail() == "no/such/file.txt");
    CHECK(missing.GetError().Frames().size() == 1u && missing.GetError().Frames()[0].what == "ReadText(path)");
    // "the errors they make record the macro's line": the frame's line is the FRG_TRY's
    CHECK(missing.GetError().Frames()[0].where.line() == LineOf("    FRG_TRY(auto text, ReadText(path));"));
    const auto path = std::filesystem::temp_directory_path() / "frg-trace-three-lines.txt";
    { std::ofstream out(path); out << "a\nb\nc\n"; }
    CHECK(LinesIn(path).Value() == 3);
    { std::ofstream out(path); }
    const Result<int> empty = LinesIn(path);
    CHECK(empty.GetError().Code() == ErrorCode::InvalidArgument && empty.GetError().Frames()[0].what == "CountLines(text)");
    std::filesystem::remove(path);
}

static VkResult FakeCreatePool(VkQueryPool* pool) { ++g_fakeCalls; *pool = VK_NULL_HANDLE; return VK_ERROR_OUT_OF_DEVICE_MEMORY; }
//== block makepool
Result<void> MakePool(VkQueryPool& pool)
{
    if (Result<void> made = Call("vkCreateQueryPool", [&] { return FakeCreatePool(&pool); }); !made)
        return made;
    return Ok();
}
//== end

TRACE(byhand_step6_call)
{
    Listen();
    VkQueryPool pool = VK_NULL_HANDLE;
    const Result<void> r = MakePool(pool);
    CHECK(!r.HasValue() && r.GetError().Code() == ErrorCode::VulkanCallFailed);
    CHECK(r.GetError().Vk() == VK_ERROR_OUT_OF_DEVICE_MEMORY && r.GetError().Detail() == "vkCreateQueryPool");
    CHECK(Logged().empty());            // Call logs nothing
}

// ------------------------------------------------------------------------------------------------ Step 7
namespace { std::vector<std::string> g_bugs; }
TRACE(step7)
{
    PAGE_TRACE;                                                         //~
    g_bugs.clear();                                                     //~
    SetAssertHandler([](const AssertionInfo& a) { g_bugs.push_back(a.message); });   //~
    Listen();                                                           //~
    Result<std::string> text = ReadText("no/such/file.txt");   // a failure: an Error, handed back
    CHECK(!text && text.GetError().Code() == ErrorCode::FileNotFound && Logged().empty());
    std::vector<int> v(3);
    FRG_ASSERT(5u < v.size(), "index 5 of a vector of 3");     // a bug: logged as Critical, and the
                                                               // program stops (a test's handler
                                                               // records it and returns instead)
    CHECK(g_bugs.size() == 1u && g_bugs[0] == "index 5 of a vector of 3" && Count(LogLevel::Critical) == 1u);
    SetAssertHandler(nullptr);                                          //~
}

// ------------------------------------------------------------------------------------------------ Step 12
TRACE(step12)
{
    PAGE_TRACE;                                     //~
    Result<int> ok{42};
    Result<int> bad{Error{ErrorCode::OutOfMemory, "no memory left"}};
    bool a = ok.HasValue();             // true
    CHECK(a);
    bool b = bad.HasValue();            // false
    CHECK(!b);
    bool c = static_cast<bool>(ok);     // true: always the same answer as HasValue()
    CHECK(c);

    Result<void> done;                  // made with nothing: its error's code is None
    Result<void> lost{Error{ErrorCode::DeviceLostDuringWait, "device lost"}};
    bool d = done.HasValue();           // true
    CHECK(d);
    bool e = lost.HasValue();           // false
    CHECK(!e);
}

TRACE(byhand_step12)
{
    const Result<void> none{Error{ErrorCode::None, "all is well"}};
    CHECK(none.HasValue());
    const Result<void> empty{Error{ErrorCode::FileNotFound, ""}};
    CHECK(!empty.HasValue());
    const Result<int> zero{0};
    CHECK(zero.HasValue() && static_cast<bool>(zero));
}

// ------------------------------------------------------------------------------------------------ Step 13
TRACE(step13)
{
    PAGE_TRACE;                                     //~
    Result<std::string> r{std::string("frame.png")};
    std::string& v = r.Value();                 // a reference to the string inside r
    CHECK(&v == &r.Value());
    v += "!";                                   // r now holds "frame.png!"
    CHECK(r.Value() == "frame.png!");
    const Result<std::string>& c = r;
    const std::string& w = c.Value();           // the const & version: the same string, to read
    CHECK(&w == &v);

    Result<MoveOnly> m{MoveOnly{7}};
    MoveOnly taken = std::move(m).Value();      // the && version: taken.value is 7
    CHECK(taken.value == 7);
                                                // (MoveOnly cannot be copied, so it moved)

    Result<int> bad{Error{ErrorCode::FileNotFound, "a.frag"}};
    const Error& e = bad.GetError();            // e.Code() is FileNotFound, e.Detail() "a.frag"
    CHECK(e.Code() == ErrorCode::FileNotFound && e.Detail() == "a.frag");
}

TRACE(byhand_step13)
{
    // Value() on a Result that holds an Error: std::get throws std::bad_variant_access
    Result<int> bad{Error{ErrorCode::FileNotFound, "a.frag"}};
    bool threw = false;
    try { (void)bad.Value(); } catch (const std::bad_variant_access&) { threw = true; }
    CHECK(threw);
    // the reminder: std::get by position
    { const std::variant<int, double> v{1.5}; CHECK(std::get<1>(v) == 1.5); }
    // GetError() on one that holds a value throws the same
    Result<int> ok{1};
    threw = false;
    try { (void)ok.GetError(); } catch (const std::bad_variant_access&) { threw = true; }
    CHECK(threw);
    // the && GetError moves the error out: the frames go with it
    Error withFrame{ErrorCode::FileNotFound, "a.frag"};
    withFrame.Context("loading a.frag");
    Result<int> f{withFrame};
    Error moved = std::move(f).GetError();
    CHECK(moved.Frames().size() == 1u);
}

// ------------------------------------------------------------------------------------------------ Step 14
TRACE(step14)
{
    PAGE_TRACE;                                     //~
    Result<std::string> r{std::string("frame.png")};
    size_t n = r->size();                   // 9: the arrow reaches the string's members
    CHECK(n == 9u);
    std::string copy = *r;                  // "frame.png": a copy; r still holds its string
    CHECK(copy == "frame.png" && r.Value() == "frame.png");
    std::string moved = *std::move(r);      // "frame.png": moved out of r
    CHECK(moved == "frame.png");

    const Result<int> ok{5};
    const Result<int> bad{Error{ErrorCode::NotSupported, "nope"}};
    int a = ok.ValueOr(99);                 // 5
    CHECK(a == 5);
    int b = bad.ValueOr(99);                // 99: no value, so the fallback
    CHECK(b == 99);
}

TRACE(byhand_step14)
{
    // A ValueOr that reads Value() without asking HasValue() first: bad.ValueOr(99) throws instead of giving 99
    const Result<int> bad{Error{ErrorCode::NotSupported, "nope"}};
    bool threw = false;
    int got = 0;
    try { got = bad.ValueOr(99); } catch (const std::bad_variant_access&) { threw = true; }
    CHECK(!threw && got == 99);
    WRONG("valueor_no_question", threw);
    // inside a member function, *this is a named object: a plain call picks the & version; std::move(*this) the && one
    struct Probe
    {
        std::string Which() & { return "&"; }
        std::string Which() && { return "&&"; }
        std::string Plain() && { return Which(); }
        std::string Moved() && { return std::move(*this).Which(); }
    };
    CHECK(Probe{}.Plain() == "&" && Probe{}.Moved() == "&&");
    // the arrow on a const Result reads a const string
    const Result<std::string> c{std::string("frame.png")};
    CHECK(c->substr(0, 5) == "frame");
    static_assert(std::is_same_v<decltype(c.operator->()), const std::string*>);
}

// ------------------------------------------------------------------------------------------------ Step 15
TRACE(step15)
{
    PAGE_TRACE;                                     //~
    const uint32_t A = __LINE__ + 1;                //~
    Error e{ErrorCode::FileNotFound, "a.frag"};     // made on line A
    const uint32_t B = __LINE__ + 1;                //~
    e.Context("loading a.frag");                    // a frame, added on line B
    const uint32_t C = __LINE__ + 1;                //~
    e.Context("building the material");             // a frame, added on line C
    CHECK(e.Frames().size() == 2u && e.Frames()[0].what == "loading a.frag");
    std::string text = e.ToString();                // three lines: see the table below
    const auto at = [](uint32_t l) { return "  (traces.cpp:" + std::to_string(l) + ")"; };   //~
    CHECK(text == "building the material" + at(C) + "\n<- loading a.frag" + at(B) + "\n<- FileNotFound: a.frag" + at(A));
}

TRACE(byhand_step15)
{
    const auto at = [](uint32_t l) { return "  (traces.cpp:" + std::to_string(l) + ")"; };
    // no frames: one line
    const uint32_t D = __LINE__ + 1;
    const Error plain{ErrorCode::FileNotFound, "a.frag"};
    CHECK(plain.ToString() == "FileNotFound: a.frag" + at(D));
    // a Vulkan error
    const uint32_t E = __LINE__ + 1;
    const Error vk{ErrorCode::VulkanCallFailed, "vkCreateBuffer(...)", VK_ERROR_OUT_OF_DEVICE_MEMORY};
    CHECK(vk.ToString() == "VulkanCallFailed: vkCreateBuffer(...) -> VK_ERROR_OUT_OF_DEVICE_MEMORY" + at(E));
    // a VkResult with no name
    const uint32_t F = __LINE__ + 1;
    const Error odd{ErrorCode::VulkanCallFailed, "vkSomething", static_cast<VkResult>(-12345)};
    CHECK(odd.ToString() == "VulkanCallFailed: vkSomething -> VkResult(-12345)" + at(F));
    // names
    CHECK(NameOf(ErrorCode::FileNotFound) == "FileNotFound");
    CHECK(NameOf(ErrorCode::StepFailed) == "StepFailed");
    CHECK(NameOf(ErrorCode::None) == "None");
    CHECK(NameOf(static_cast<ErrorCode>(99)) == "Unknown");
    // four frames: the last added comes first, the first added comes last but one
    Error four{ErrorCode::FileNotFound, "x"};
    four.Context("1"); four.Context("2"); four.Context("3"); four.Context("4");
    const std::string t = four.ToString();
    CHECK(t.rfind("4  (", 0) == 0 && t.find("\n<- 3  (") < t.find("\n<- 2  (") && t.find("\n<- 2  (") < t.find("\n<- 1  ("));
    // Context returns the error, so it can sit inside a return
    Error& same = four.Context("5");
    CHECK(&same == &four);
}

// ------------------------------------------------------------------------------------------------ Step 16
TRACE(step16)
{
    PAGE_TRACE;                                     //~
    Listen();                                           //~
    Error e{ErrorCode::FileNotFound, "a.frag"};
    e.Context("loading a.frag");
    LogError() << LogCategory("Demo") << e << End();    // one record: Error, Demo, text e.ToString()
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Error && Logged()[0].category == "Demo");
    CHECK(Logged()[0].message == e.ToString());
    LogError() << e << End();                           // straight into the temporary: the && overload
    CHECK(Logged().size() == 2u && Logged()[1].message == e.ToString());
}

// ------------------------------------------------------------------------------------------------ Step 35
//== block steps
int ran = 0;                                                    // how many steps ran
Result<void> Good() { ++ran; return Ok(); }                     // a step that works
Result<void> Bad()  { ++ran; return Failed(ErrorCode::NotSupported, "no mesh shaders"); }
                                                                // a step that fails, and logs why
//== end

TRACE(step35)
{
    PAGE_TRACE;                                     //~
    Listen();                                       //~
    Result<void> r = Good() && Bad() && Good();     // ran is 2: the third step never ran
    CHECK(ran == 2);
                                                    // r: StepFailed, "an earlier step failed:
                                                    //    its error was logged where it happened"
    CHECK(!r.HasValue() && r.GetError().Code() == ErrorCode::StepFailed);
    CHECK(r.GetError().Detail() == "an earlier step failed: its error was logged where it happened");
                                                    // the log: one Error record, category Failed,
                                                    //    "NotSupported: no mesh shaders  (...)"
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Error && Logged()[0].category == "Failed");
    CHECK(Logged()[0].message.rfind("NotSupported: no mesh shaders  (", 0) == 0);
}

TRACE(byhand_step35)
{
    Listen();
    ran = 0;
    const Result<void> all = Good() && Good() && Good();
    CHECK(all.HasValue() && ran == 3);
    ran = 0;
    const Result<void> first = Bad() && Good();
    CHECK(!first.HasValue() && ran == 1);
    // Ok() logs nothing
    Listen();
    CHECK(Ok().HasValue() && Logged().empty());
    // Failed: the error has the code, the detail, the place given, and no frames; one record whose text is ToString()
    const Result<void> f = Failed(ErrorCode::NotSupported, "this GPU has no mesh shaders");
    CHECK(f.GetError().Frames().empty() && Logged().size() == 1u && Logged()[0].message == f.GetError().ToString());
    CHECK(Logged()[0].line == f.GetError().Where().line());
    // the false turned into a Result records a line
    const Result<void> no = false;
    CHECK(no.GetError().Where().line() != 0u);
    const Result<void> yes = true;
    CHECK(yes.HasValue());
}

TRACE(step35_moveinto)
{
    PAGE_TRACE;                                     //~
    MoveOnly kept{1};
    Result<void> a = Result<MoveOnly>{MoveOnly{42}}.MoveInto(kept);     // success: kept.value is 42
    CHECK(a.HasValue() && kept.value == 42);

    Error e{ErrorCode::FileNotFound, "shaders/shadow.frag"};
    e.Context("loading shaders");
    Result<void> b = Result<MoveOnly>{e}.MoveInto(kept);                // b: that error, its frame too
    CHECK(!b.HasValue() && b.GetError().Code() == ErrorCode::FileNotFound && b.GetError().Frames().size() == 1u);
                                                                        // kept.value is still 42
    CHECK(kept.value == 42);
}

TRACE(byhand_step35_moveinto)
{
    // A MoveInto that move-assigns before asking: on failure, it ends the program (std::get throws)
    MoveOnly kept{1};
    bool threw = false;
    Result<void> r = Ok();
    try { r = Result<MoveOnly>{Error{ErrorCode::FileNotFound, "x"}}.MoveInto(kept); } catch (const std::bad_variant_access&) { threw = true; }
    CHECK(!threw && !r.HasValue() && kept.value == 1);
    WRONG("moveinto_assign_first", threw);
}

// ------------------------------------------------------------------------------------------------ Step 8
TRACE(step8)
{
    PAGE_TRACE;                                     //~
    Listen();                                       //~
    const char* argv[] = {"shadows", "--frames", "3", "--own"};   //~
    const int argc = 4;                             //~
    const auto args = Arguments("shadows", "Traced shadows, from lesson 129")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
        .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
        .AddFlag("own", "Plan from this GPU's own measurements")
        .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none")
        .ParseOrExit(argc, argv);

    const int frames = args.Get<int>("frames");
    CHECK(frames == 3 && args.Get<bool>("own"));
}

// ------------------------------------------------------------------------------------------------ Step 17
namespace
{
// Every assertion a trace makes is kept here (a handler that records and returns, as the tests' does).
std::vector<std::string> g_asserted;
void CatchAssertions() { g_asserted.clear(); SetAssertHandler([](const AssertionInfo& a) { g_asserted.push_back(a.message); }); }
void StopCatching() { SetAssertHandler(nullptr); }
bool HelpHas(const Arguments& a, const std::string& s) { return a.Help().find(s) != std::string::npos; }
} // namespace

TRACE(step17)
{
    PAGE_TRACE;                                                         //~
    Listen();                                                           //~
    Arguments args("shadows", "Traced shadows");                        // no options yet
    CHECK(HelpHas(args, "Options:\n  -h, --help"));
    args.AddOption("frames", "How many frames", 1)                      // frames: Int32, default "1"
        .SetRange(1, 1000);                                             // frames: and its range, 1 to 1000
    CHECK(HelpHas(args, "      --frames <number>  How many frames, 1 to 1000 (default: 1)"));
    args.AddOption("out", "Where to write it", std::filesystem::path("frame.png"));
                                                                        // out: Path, default "frame.png"
    CHECK(HelpHas(args, "--out <path>") && HelpHas(args, "Where to write it (default: frame.png)"));
    args.AddFlag("own", "Plan from this GPU");                          // own: Flag, default "false"
    CHECK(HelpHas(args, "      --own ") && !args.Parse(std::vector<std::string>{}).Value().Get<bool>("own"));
    args.SetShortName('o');                                             // own is -o: it was declared last
    CHECK(HelpHas(args, "  -o, --own") && args.Parse(std::vector<std::string>{"-o"}).Value().Get<bool>("own"));
}

TRACE(byhand_step17)
{
    Listen();
    // the type comes from the default's C++ type, and the default is kept as text
    const auto t = Arguments("t", "")
        .AddOption("i", "", 1).AddOption("big", "", int64_t{0}).AddOption("u", "", uint32_t{0}).AddOption("uu", "", uint64_t{0})
        .AddOption("f", "", 0.1f).AddOption("d", "", 0.1).AddOption("b", "", false).AddOption("p", "", std::filesystem::path("a/b.png"))
        .AddOption("s", "", "anyone").AddOption("s2", "", std::string("anyone")).AddOption("seed", "", ArgumentType::UInt32);
    CHECK(HelpHas(t, "--d <number>") && HelpHas(t, "(default: 0.1)") && !HelpHas(t, "0.100000"));
    CHECK(std::to_string(0.1) == "0.100000");
    CHECK(HelpHas(t, "--b <true|false>   (default: false)") && HelpHas(t, "--p <path>         (default: a/b.png)"));
    CHECK(HelpHas(t, "--s <text>         (default: anyone)") && HelpHas(t, "--s2 <text>        (default: anyone)"));
    CHECK(HelpHas(t, "--big <number>     (default: 0)") && HelpHas(t, "--f <number>       (default: 0.1)"));
    CatchAssertions();
    const auto r = t.Parse(std::vector<std::string>{});
    (void)r->Get<int>("i"); (void)r->Get<int64_t>("big"); (void)r->Get<uint32_t>("u"); (void)r->Get<uint64_t>("uu");
    (void)r->Get<float>("f"); (void)r->Get<double>("d"); (void)r->Get<bool>("b"); (void)r->Get<std::filesystem::path>("p");
    (void)r->Get<std::string>("s"); (void)r->Get<std::string>("s2");
    CHECK(g_asserted.empty());
    CHECK(r->Get<double>("d") == 0.1 && r->Get<float>("f") == 0.1f && r->Get<std::string>("s") == "anyone");
    CHECK(!r->Has("seed"));
    // a programmer's mistakes: each is an assertion, and the builder carries on
    CatchAssertions();
    (void)Arguments("t", "").AddFlag("x", "").AddFlag("x", "");
    (void)Arguments("t", "").AddOption("p", "", std::filesystem::path("a")).SetRange(0, 1);
    (void)Arguments("t", "").SetRequired();
    (void)Arguments("t", "").AddOption("frames", "", 5000).SetRange(1, 1000);
    (void)Arguments("t", "").AddFlag("help", "");
    (void)Arguments("t", "").AddFlag("a", "").SetShortName('h');
    (void)Arguments("t", "").AddFlag("a", "").SetShortName('a').AddFlag("b", "").SetShortName('a');
    (void)Arguments("t", "").AddChoice("mode", "", {"fast", "slow"}, "medium");
    CHECK(g_asserted.size() == 8u);
    CHECK(g_asserted[0] == "option x declared twice");
    CHECK(g_asserted[1] == "SetRange on p, which is not a number");
    CHECK(g_asserted[2] == "SetRequired called before any option was declared");
    CHECK(g_asserted[3] == "the default 5000 of frames is outside its range, 1 to 1000");
    CHECK(g_asserted[4] == "option help is reserved for the help");
    CHECK(g_asserted[5] == "short name -h is reserved for the help");
    CHECK(g_asserted[6] == "short name -a declared twice");
    CHECK(g_asserted[7] == "the default medium of mode is not one of its choices");
    // the second x was not added: the help has one --x
    CatchAssertions();
    const auto twice = Arguments("t", "").AddFlag("x", "first").AddFlag("x", "second");
    CHECK(HelpHas(twice, "first") && !HelpHas(twice, "second"));
    // SetRequired clears the default: the option must be given
    const auto req = Arguments("t", "").AddOption("n", "", 1).SetRequired();
    CHECK(req.Parse(std::vector<std::string>{}).GetError().Detail() == "--n is required");
    StopCatching();
}

// ------------------------------------------------------------------------------------------------ Step 18
//== block reason
// The detail of the error a parse fails with, or "(it parsed)"
std::string Reason(const Arguments& args, std::vector<std::string> words)
{
    const Result<ParsedArguments> parsed = args.Parse(words);
    return parsed ? "(it parsed)" : parsed.GetError().Detail();
}
//== end

TRACE(step17_setters)
{
    PAGE_TRACE;                                                         //~
    Listen();                                                           //~
    Arguments args("t", "");
    args.AddOption("level", "How much to log", 2)       // level: Int32, default "2"
        .SetEnvironment("T_LEVEL")                      // and the variable T_LEVEL to fall back on
        .SetValueName("n");                             // and the help's word, <n>
    CHECK(HelpHas(args, "--level <n>  How much to log (default: 2) (or $T_LEVEL)"));
    args.AddOption("seed", "A random seed", 1)          // seed: Int32, default "1"
        .SetRequired();                                 // seed: required, its default dropped
    CHECK(HelpHas(args, "Usage: t [options] --seed <number>") && HelpHas(args, "A random seed (required)"));
    CHECK(Reason(args, {}) == "--seed is required");
    args.AddPositional("out", "Where to write")         // out: a positional, required
        .SetOptional();                                 // out: one that may be left out
    CHECK(HelpHas(args, "Usage: t [options] --seed <number> [<out>]"));
    CHECK(!args.Parse(std::vector<std::string>{"--seed", "5"})->Has("out"));
}

TRACE(step18)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const auto args = Arguments("t", "").AddOption("frames", "", 1).SetRange(1, 1000);
    std::string a = Reason(args, {"--frames", "3x"});
                                    // --frames expects a whole number, got "3x"
    CHECK(a == "--frames expects a whole number, got \"3x\"");
    std::string b = Reason(args, {"--frames", "5000000000"});
                                    // --frames: 5000000000 is out of range for a 32-bit whole number
    CHECK(b == "--frames: 5000000000 is out of range for a 32-bit whole number");
    std::string c = Reason(args, {"--frames", "5000"});
                                    // --frames must be from 1 to 1000, got 5000
    CHECK(c == "--frames must be from 1 to 1000, got 5000");
}

TRACE(byhand_step18)
{
    Listen();
    const auto a = Arguments("t", "")
        .AddOption("i", "", 0).AddOption("big", "", int64_t{0}).AddOption("u", "", uint32_t{0}).AddOption("uu", "", uint64_t{0})
        .AddOption("f", "", 0.0f).AddOption("d", "", 0.0).AddOption("b", "", false).AddOption("name", "", "x")
        .AddChoice("mistake", "", {"none", "stage", "access"}, "none");
    const auto value = [&](std::vector<std::string> w) { return a.Parse(std::span<const std::string>(w)); };
    // the table of values that parse
    CHECK(value({"--i", "-42"})->Get<int>("i") == -42);
    CHECK(value({"--big", "-9000000000"})->Get<int64_t>("big") == -9000000000LL);
    CHECK(value({"--u", "4000000000"})->Get<uint32_t>("u") == 4000000000u);
    CHECK(value({"--uu", "18446744073709551615"})->Get<uint64_t>("uu") == 18446744073709551615ull);
    CHECK(value({"--f", "0.1"})->Get<float>("f") == 0.1f);
    CHECK(value({"--d", "2.5e3"})->Get<double>("d") == 2500.0);
    for (const char* w : {"true", "on", "1", "yes"}) CHECK(value({"--b", w})->Get<bool>("b"));
    for (const char* w : {"false", "off", "0", "no"}) CHECK(!value({"--b", w})->Get<bool>("b"));
    CHECK(value({"--name", "two words"})->Get<std::string>("name") == "two words");
    CHECK(value({"--mistake", "stage"})->Get<std::string>("mistake") == "stage");
    // and the ones refused
    CHECK(Reason(a, {"--u", "-1"}) == "--u expects a whole number of 0 or more, got \"-1\"");
    CHECK(Reason(a, {"--d", "fast"}) == "--d expects a number, got \"fast\"");
    CHECK(Reason(a, {"--b", "maybe"}) == "--b expects true or false, got \"maybe\"");
    CHECK(Reason(a, {"--mistake", "stages"}) == "--mistake must be one of none, stage or access, got \"stages\"");
    CHECK(Reason(a, {"--f", "1e39"}) == "--f: 1e39 is out of range for a 32-bit number");
    CHECK(Reason(a, {"--f", "-1e39"}) == "--f: -1e39 is out of range for a 32-bit number");
    CHECK(Reason(a, {"--u", "5000000000"}) == "--u: 5000000000 is out of range for a 32-bit whole number of 0 or more");
    CHECK(Reason(a, {"--i", "99999999999999999999"}) == "--i: 99999999999999999999 is out of range for a 64-bit whole number");
    // By hand: from_chars stops at the x; a version that does not ask whether it reached the end takes 3
    const auto frames = Arguments("t", "").AddOption("frames", "", 1).SetRange(1, 1000);
    CHECK(Reason(frames, {"--frames", "3x"}) == "--frames expects a whole number, got \"3x\"");
    WRONG("whole_word_unchecked", Reason(frames, {"--frames", "3x"}) == "(it parsed)");
    WRONG("whole_word_unchecked", frames.Parse(std::vector<std::string>{"--frames", "3x"})->Get<int>("frames") == 3);
    // By hand: a float limit compared without std::abs lets -1e39 through
    const auto scale = Arguments("t", "").AddOption("scale", "", 1.0f);
    CHECK(Reason(scale, {"--scale", "-1e39"}) == "--scale: -1e39 is out of range for a 32-bit number");
    WRONG("float_limit_signed", Reason(scale, {"--scale", "-1e39"}) == "(it parsed)");
    WRONG("float_limit_signed", Reason(scale, {"--scale", "1e39"}) == "--scale: 1e39 is out of range for a 32-bit number");
    // By hand: 5000000000 stored in an int without the check
    CHECK(static_cast<int32_t>(5000000000LL) == 705032704);
    // the range comes last: -2 is a whole number that fits, so the range speaks
    CHECK(Reason(frames, {"--frames", "-2"}) == "--frames must be from 1 to 1000, got -2");
    // every failure is returned, and logged once, by Parse
    Listen();
    (void)Reason(frames, {"--frames", "3x"});
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Error);
}

// ------------------------------------------------------------------------------------------------ Step 19
//== block shadows
// The tests' declarations: Step 8's, with two flags that have letters
Arguments Shadows()
{
    return Arguments("shadows", "Traced shadows, from lesson 129")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
        .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
        .AddFlag("own", "Plan from this GPU's own measurements").SetShortName('w')
        .AddFlag("verbose", "Log everything").SetShortName('v')
        .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none");
}
//== end

TRACE(step19)
{
    PAGE_TRACE;                                                             //~
    Listen();                                                               //~
    const auto parsed = Shadows().Parse(std::vector<std::string>{"--own", "--out", "my shots/a.png"});
    std::string line = parsed->Describe();
                    // --out="my shots/a.png" --frames=1 --own --mistake=none
    CHECK(line == "--out=\"my shots/a.png\" --frames=1 --own --mistake=none");
}

TRACE(byhand_step19)
{
    Listen();
    const auto a = Arguments("t", "").AddFlag("colour", "", true).AddOption("scale", "", 0.5).AddList("define", "")
                       .AddOption("seed", "", ArgumentType::UInt32).AddPositional("scene", "");
    const auto r = a.Parse(std::vector<std::string>{"--no-colour", "--define", "A", "--define=B", "my scene.gltf"});
    CHECK(r->Describe() == "--no-colour --scale=0.5 --define=A --define=B \"my scene.gltf\"");
    // a flag off by default and not given adds nothing; one on by default and not given is written
    const auto b = Arguments("t", "").AddFlag("quiet", "").AddFlag("colour", "", true);
    CHECK(b.Parse(std::vector<std::string>{})->Describe() == "--colour");
    // the parse logs the program's name and the line, once, at Info
    Listen();
    const auto s = Shadows().Parse(std::vector<std::string>{"--own", "--out", "my shots/a.png"});
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Info && Logged()[0].category == "Arguments");
    CHECK(Logged()[0].message == "shadows " + s->Describe());
    // the line parses back to the same values
    const auto again = Shadows().Parse(std::vector<std::string>{"--out=my shots/a.png", "--frames=1", "--own", "--mistake=none"});
    CHECK(again->Describe() == s->Describe());
}

// ------------------------------------------------------------------------------------------------ Step 20
TRACE(step20)
{
    PAGE_TRACE;                                                             //~
    Listen();                                                               //~
    const auto args = Shadows();
    std::string a = Reason(args, {"--frames", "3", "-o", "shots/a.png"});  // (it parsed)
    CHECK(a == "(it parsed)");
    std::string b = Reason(args, {"--outt", "a.png"});      // unknown option --outt (did you mean --out?)
    CHECK(b == "unknown option --outt (did you mean --out?)");
    std::string c = Reason(args, {"--out"});                // --out expects a value
    CHECK(c == "--out expects a value");
    std::string d = Reason(args, {"--frames", "banana", "-h"});
                                                            // (it parsed): the help was asked for
    CHECK(d == "(it parsed)" && args.Parse(std::vector<std::string>{"--frames", "banana", "-h"})->HelpRequested());
}

TRACE(byhand_step20)
{
    Listen();
    const auto s = Shadows();
    // the further cases table
    CHECK(s.Parse(std::vector<std::string>{"--frames=7", "--out=b.png"})->Get<int>("frames") == 7);
    CHECK(Reason(s, {"--frames", "-2"}) == "--frames must be from 1 to 1000, got -2");
    const auto wv = s.Parse(std::vector<std::string>{"-wv"});
    CHECK(wv->Get<bool>("own") && wv->Get<bool>("verbose"));
    CHECK(Reason(s, {"--own=yes"}) == "--own takes no value");
    CHECK(Reason(s, {"-o", "a.png", "--out", "b.png"}) == "--out given more than once");
    CHECK(Reason(s, {"-wo"}) == "--out expects a value");
    CHECK(Reason(s, {"-x"}) == "unknown option -x");
    CHECK(Reason(s, {"--zebra"}) == "unknown option --zebra");
    CHECK(Reason(s, {"--frame", "2"}) == "unknown option --frame (did you mean --frames?)");
    CHECK(Reason(s, {"--fxxmes", "2"}) == "unknown option --fxxmes (did you mean --frames?)");
    CHECK(Reason(s, {"--fxxxes", "2"}) == "unknown option --fxxxes");
    WRONG("suggest_three_edits", Reason(s, {"--fxxxes", "2"}) == "unknown option --fxxxes (did you mean --frames?)");
    const auto on = Arguments("t", "").AddFlag("validation", "", true);
    CHECK(on.Parse(std::vector<std::string>{})->Get<bool>("validation"));
    CHECK(!on.Parse(std::vector<std::string>{"--no-validation"})->Get<bool>("validation"));
    // positionals and --
    const auto p = Arguments("t", "").AddPositional("input", "").AddPositional("output", "").SetOptional();
    const auto one = p.Parse(std::vector<std::string>{"in.png"});
    CHECK(one->Get<std::string>("input") == "in.png" && !one->Has("output"));
    CHECK(Reason(p, {}) == "missing <input>");
    CHECK(Reason(p, {"a", "b", "c"}) == "unexpected argument \"c\"");
    CHECK(p.Parse(std::vector<std::string>{"--", "--odd-name.png"})->Get<std::string>("input") == "--odd-name.png");
    // a dash and a digit is a value, not a group of letters: -5 as a positional
    const auto n = Arguments("t", "").AddPositional("offset", "");
    CHECK(n.Parse(std::vector<std::string>{"-5"})->Get<std::string>("offset") == "-5");
    // a list
    const auto l = Arguments("t", "").AddList("define", "Define a shader macro");
    CHECK(l.Parse(std::vector<std::string>{"--define", "SHADOWS", "--define=SAMPLES=4"})->GetList("define") ==
          (std::vector<std::string>{"SHADOWS", "SAMPLES=4"}));
    CHECK(l.Parse(std::vector<std::string>{})->GetList("define").empty());
    // required
    const auto req = Arguments("t", "").AddOption("scene", "The scene to load", ArgumentType::Path).SetRequired();
    CHECK(Reason(req, {}) == "--scene is required");
    // the environment
    const auto env = Arguments("t", "").AddOption("frames", "Frames", 1).SetEnvironment("FRG_TEST_FRAMES");
    SetVariable("FRG_TEST_FRAMES", nullptr);
    CHECK(env.Parse(std::vector<std::string>{})->Get<int>("frames") == 1);
    SetVariable("FRG_TEST_FRAMES", "12");
    CHECK(env.Parse(std::vector<std::string>{})->Get<int>("frames") == 12);
    CHECK(!env.Parse(std::vector<std::string>{})->WasGiven("frames"));
    CHECK(env.Parse(std::vector<std::string>{"--frames", "3"})->Get<int>("frames") == 3);
#ifdef _WIN32
    CHECK(EmptyInChild() == 0);         // set, but empty: a child process (see EmptyInChild)
#else
    SetVariable("FRG_TEST_FRAMES", "");
    CHECK(env.Parse(std::vector<std::string>{})->Get<int>("frames") == 1);
#endif
    SetVariable("FRG_TEST_FRAMES", "x");
    CHECK(Reason(env, {}) == "$FRG_TEST_FRAMES expects a whole number, got \"x\"");
    SetVariable("FRG_TEST_FRAMES", nullptr);
    const auto flag = Arguments("t", "").AddFlag("validate", "Validation").SetEnvironment("FRG_TEST_VALIDATE");
    SetVariable("FRG_TEST_VALIDATE", "1");
    CHECK(flag.Parse(std::vector<std::string>{})->Get<bool>("validate"));
    CHECK(!flag.Parse(std::vector<std::string>{"--no-validate"})->Get<bool>("validate"));
    SetVariable("FRG_TEST_VALIDATE", "maybe");
    CHECK(Reason(flag, {}) == "$FRG_TEST_VALIDATE expects true or false, got \"maybe\"");
    SetVariable("FRG_TEST_VALIDATE", nullptr);
    // a list's variable reaches ParseValue, which reads no list
    const auto lv = Arguments("t", "").AddList("define", "").SetEnvironment("FRG_TEST_DEFINE");
    SetVariable("FRG_TEST_DEFINE", "A");
    CHECK(Reason(lv, {}) == "$FRG_TEST_DEFINE expects a value, got \"A\"");
    SetVariable("FRG_TEST_DEFINE", nullptr);
    // positionals are never found or suggested by name
    CHECK(Reason(Arguments("t", "").AddPositional("frames", ""), {"--framez"}) == "unknown option --framez");
    // a tie: the first declared is suggested
    CHECK(Reason(Arguments("t", "").AddFlag("aa", "").AddFlag("ab", ""), {"--ac"}) == "unknown option --ac (did you mean --aa?)");
    // argv[0] is skipped
    const char* argv[] = {"C:\\Apps\\shadows.exe", "--frames", "4"};
    const auto fromArgv = s.Parse(3, argv);
    CHECK(fromArgv->Get<int>("frames") == 4 && fromArgv->Positionals().empty());
    // one mistake, one record at Error
    Listen();
    (void)s.Parse(std::vector<std::string>{"--outt"});
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Error && Logged()[0].message.find("unknown option --outt") != std::string::npos);
    // the help, even after a broken word; but not after --
    CHECK(s.Parse(std::vector<std::string>{"--help"})->HelpRequested());
    CHECK(Reason(Arguments("t", "").AddPositional("file", ""), {"--", "-h"}) == "(it parsed)");
    CHECK(!Arguments("t", "").AddPositional("file", "").Parse(std::vector<std::string>{"--", "-h"})->HelpRequested());
}

// ------------------------------------------------------------------------------------------------ Step 21
TRACE(step21)
{
    PAGE_TRACE;                                                             //~
    Listen();                                                               //~
    CatchAssertions();                                                      //~
    const auto parsed = Shadows().Parse(std::vector<std::string>{"--frames", "4"});
    int frames = parsed->Get<int>("frames");                        // 4
    CHECK(frames == 4);
    auto out = parsed->Get<std::filesystem::path>("out");           // "frame.png", the default
    CHECK(out == std::filesystem::path("frame.png"));
    bool typed = parsed->WasGiven("out");                           // false: not on the command line
    CHECK(!typed);
    bool has = parsed->Has("out");                                  // true: it has a value all the same
    CHECK(has);
    int wrong = parsed->Get<int>("out");                            // a bug: "out is declared as a path,
                                                                    // not int", then 0
    CHECK(wrong == 0 && g_asserted.size() == 1u && g_asserted[0] == "out is declared as a path, not int");
    StopCatching();                                                 //~
}

TRACE(byhand_step21)
{
    Listen();
    CatchAssertions();
    const auto r = Shadows().Parse(std::vector<std::string>{});
    (void)r->Get<int>("nothing");
    CHECK(g_asserted.size() == 1u && g_asserted[0] == "there is no option named nothing");
    const auto seed = Arguments("t", "").AddOption("seed", "", ArgumentType::UInt32).Parse(std::vector<std::string>{});
    CatchAssertions();
    CHECK(seed->Get<uint32_t>("seed") == 0u && g_asserted.size() == 1u && g_asserted[0] == "seed has no value: check Has first");
    CatchAssertions();
    (void)r->GetList("frames");
    CHECK(g_asserted.size() == 1u && g_asserted[0] == "frames is declared as int, not a list");
    CatchAssertions();
    CHECK(r->Get<std::string>("mistake") == "none" && g_asserted.empty());
    const auto pos = Arguments("t", "").AddPositional("scene", "").Parse(std::vector<std::string>{"a.gltf"});
    CHECK(pos->Get<std::string>("scene") == "a.gltf" && g_asserted.empty());
    // the six assertions of the tests' check, in order: four from Step 17, two from here
    CatchAssertions();
    (void)Arguments("t", "").AddFlag("x", "").AddFlag("x", "");
    (void)Arguments("t", "").AddOption("p", "", std::filesystem::path("a")).SetRange(0, 1);
    (void)Arguments("t", "").SetRequired();
    (void)Arguments("t", "").AddOption("frames", "", 5000).SetRange(1, 1000);
    (void)r->Get<int>("out");
    (void)r->Get<int>("nothing");
    CHECK(g_asserted.size() == 6u);
    StopCatching();
}

// ------------------------------------------------------------------------------------------------ Step 22
TRACE(step22)
{
    PAGE_TRACE;                                                             //~
    const auto wide = Arguments("t", "").AddOption("frames", "How many frames", 1)
                          .AddOption("a-really-long-option-name", "Where it goes", std::filesystem::path("x"));
    std::string help = wide.Help();
    // help, line by line:
    //   t
    //
    //   Usage: t [options]
    //
    //   Options:
    //         --frames <number>  How many frames (default: 1)
    //         --a-really-long-option-name <path>
    //                            Where it goes (default: x)
    //     -h, --help             Show this help and exit
    CHECK(help == "t\n\nUsage: t [options]\n\nOptions:\n      --frames <number>  How many frames (default: 1)\n"
                  "      --a-really-long-option-name <path>\n                         Where it goes (default: x)\n"
                  "  -h, --help             Show this help and exit\n");
}

TRACE(byhand_step22)
{
    const auto a = Arguments("shadows", "Traced shadows")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
        .AddOption("frames", "How many frames", 1).SetRange(1, 1000)
        .AddFlag("own", "Plan from this GPU")
        .AddChoice("mistake", "A planted mistake", {"none", "stage"}, "none")
        .AddOption("seed", "A random seed", ArgumentType::UInt32).SetRequired()
        .AddPositional("scene", "The scene to load");
    CHECK(a.Help() ==
          "shadows — Traced shadows\n\nUsage: shadows [options] --seed <number> <scene>\n\nArguments:\n"
          "  <scene>                 The scene to load\n\nOptions:\n"
          "  -o, --out <path>        Where to write the image (default: frame.png)\n"
          "      --frames <number>   How many frames, 1 to 1000 (default: 1)\n"
          "      --own               Plan from this GPU\n"
          "      --mistake <choice>  A planted mistake: none or stage (default: none)\n"
          "      --seed <number>     A random seed (required)\n"
          "  -h, --help              Show this help and exit\n");
    const auto b = Arguments("t", "")
        .AddOption("name", "Who to greet", std::string("anyone")).SetValueName("who")
        .AddFlag("colour", "Use colour", true)
        .AddList("define", "A preprocessor define")
        .AddOption("level", "How much to log", 2).SetEnvironment("T_LEVEL");
    CHECK(b.Help() ==
          "t\n\nUsage: t [options]\n\nOptions:\n"
          "      --name <who>      Who to greet (default: anyone)\n"
          "      --[no-]colour     Use colour (default: on)\n"
          "      --define <text>   A preprocessor define (repeatable)\n"
          "      --level <number>  How much to log (default: 2) (or $T_LEVEL)\n"
          "  -h, --help            Show this help and exit\n");
    // wrapping: the first line at most 80, the rest from the description's column
    const auto w = Arguments("t", "").AddFlag("x", "one two three four five six seven eight nine ten eleven twelve "
                                                   "thirteen fourteen fifteen sixteen seventeen eighteen");
    const std::string h = w.Help();
    CHECK(h.find("      --x     one two three four five six seven eight nine ten eleven twelve\n"
                 "              thirteen fourteen fifteen sixteen seventeen eighteen\n") != std::string::npos);
    CHECK(std::string("      --x     one two three four five six seven eight nine ten eleven twelve").size() == 76u);
    // By hand: the column is two past the widest left column of at most 28
    CHECK(std::string("      --frames <number>").size() == 23u && std::string("      --a-really-long-option-name <path>").size() == 40u);
    CHECK(std::string("      --frames <number>  ").size() == 25u);
    // the value names
    CHECK(ValueNameOf(ArgumentType::Path) == "path" && ValueNameOf(ArgumentType::Boolean) == "true|false");
    CHECK(ValueNameOf(ArgumentType::Choice) == "choice" && ValueNameOf(ArgumentType::Float) == "number");
    CHECK(ValueNameOf(ArgumentType::UInt64) == "number" && ValueNameOf(ArgumentType::Text) == "text");
}

// ------------------------------------------------------------------------------------------------ the GPU
namespace
{
// The tests' helper (frg/tests/Test10Creation.cpp), copied: one invalid call the validation layer always reports, a
// queue priority of 2 where 0 to 1 is allowed (VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383).
void MakeOneValidationError(VkInstance instance)
{
    uint32_t count = 1u;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &gpu);
    const float priority = 2.0f;
    VkDeviceQueueCreateInfo queue{};
    queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue.queueCount = 1u;
    queue.pQueuePriorities = &priority;
    VkDeviceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    info.queueCreateInfoCount = 1u;
    info.pQueueCreateInfos = &queue;
    VkDevice device = VK_NULL_HANDLE;
    if (vkCreateDevice(gpu, &info, nullptr, &device) == VK_SUCCESS) vkDestroyDevice(device, nullptr);
}
bool LoggedLine(const std::string& start)
{
    const auto r = Logged();
    return std::any_of(r.begin(), r.end(), [&](const LogRecord& x) { return x.message.rfind(start, 0) == 0; });
}
std::string LoggedStarting(const std::string& start)
{
    for (const auto& x : Logged()) if (x.message.rfind(start, 0) == 0) return x.message;
    return "(none)";
}
Instance TestInstance()
{
    auto made = InstanceBuilder().SetApplicationName("lesson10 traces").SetValidation(true).Build();
    return std::move(made).Value();
}
const char* const kLlvmpipe = "llvmpipe (LLVM 21.1.7, 256 bits)";
} // namespace

// ------------------------------------------------------------------------------------------------ Step 23
TRACE(step23)
{
    PAGE_TRACE;                                                                 //~
    std::vector<std::string> loaders = EnumerateInstanceExtensions();   // 15 names here, as the loader lists them
    CHECK(loaders.size() == 15u);
    std::vector<std::string> layers = EnumerateInstanceLayers();        // 9: the Vulkan SDK's, among them
                                                                        //    VK_LAYER_KHRONOS_validation
    CHECK(layers.size() == 9u && Has(layers, "VK_LAYER_KHRONOS_validation"));
    std::vector<std::string> own = EnumerateInstanceExtensions("VK_LAYER_KHRONOS_validation");
                                                                        // 4, VK_EXT_validation_features among
                                                                        //    them, which loaders does not hold
    CHECK(own.size() == 4u && Has(own, "VK_EXT_validation_features") && !Has(loaders, "VK_EXT_validation_features"));
}

TRACE(byhand_step23)
{
    // the same names as Vulkan's own two calls, in Vulkan's order
    uint32_t count = 0u;
    vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> props(count);
    vkEnumerateInstanceExtensionProperties(nullptr, &count, props.data());
    const auto mine = EnumerateInstanceExtensions();
    CHECK(mine.size() == count);
    for (uint32_t i = 0; i < count; ++i) CHECK(mine[i] == props[i].extensionName);
    // a layer that does not exist: Vulkan answers VK_ERROR_LAYER_NOT_PRESENT, so the list is empty
    uint32_t n = 0u;
    CHECK(vkEnumerateInstanceExtensionProperties("VK_LAYER_FRG_no_such_layer", &n, nullptr) == VK_ERROR_LAYER_NOT_PRESENT);
    CHECK(EnumerateInstanceExtensions("VK_LAYER_FRG_no_such_layer").empty());
    // VK_INCOMPLETE: an array too short for everything is still filled as far as it goes
    uint32_t two = 2u;
    VkExtensionProperties first[2]{};
    CHECK(vkEnumerateInstanceExtensionProperties(nullptr, &two, first) == VK_INCOMPLETE && two == 2u);
    CHECK(std::string(first[0].extensionName) == mine[0]);
}

// ------------------------------------------------------------------------------------------------ Step 24
TRACE(step24)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    int heard = 0;
    auto made = InstanceBuilder().SetValidation(true)
                    .SetDebugCallback([&](MessageSeverity, const char*) { ++heard; }).Build();
    uint64_t counted = ValidationErrorsOnThisThread();  // the log's count of the layer's errors so far
    MakeOneValidationError(made->Handle());             // the tests' helper: a queue priority of 2
    CHECK(heard > 0);
                                                        // heard is 1 or more: your callback had it
    CHECK(ValidationErrorsOnThisThread() == counted);
                                                        // the log's count has not moved
}

TRACE(byhand_step24)
{
    Listen();
    // with no callback, the log has the message, at Error, and counts it
    {
        auto made = InstanceBuilder().SetValidation(true).Build();
        const uint64_t before = ValidationErrorsOnThisThread();
        MakeOneValidationError(made->Handle());
        CHECK(ValidationErrorsOnThisThread() > before);
        CHECK(LastValidationErrorOnThisThread().find("00383") != std::string::npos);
        const auto r = Logged();
        CHECK(std::any_of(r.begin(), r.end(), [](const LogRecord& x) {
            return x.level == LogLevel::Error && x.category == "Validation" && x.message.find("00383") != std::string::npos; }));
    }
    // the messenger is destroyed before the instance: creating and destroying reports nothing
    int errors = 0;
    {
        auto made = InstanceBuilder().SetValidation(true)
                        .SetDebugCallback([&](MessageSeverity s, const char*) { if (s == MessageSeverity::Error) ++errors; }).Build();
        CHECK(made.HasValue());
    }
    CHECK(errors == 0);
    // a moved instance keeps delivering: the callback lives on the heap
    int heard = 0;
    auto made = InstanceBuilder().SetValidation(true).SetDebugCallback([&](MessageSeverity, const char*) { ++heard; }).Build();
    Instance moved = std::move(made).Value();
    Instance again = std::move(moved);
    MakeOneValidationError(again.Handle());
    CHECK(heard > 0);
}

// ------------------------------------------------------------------------------------------------ Step 25
TRACE(step25)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    auto made = InstanceBuilder().SetValidation(true).Build();
                    // the log: "Instance created: Vulkan 1.4, 1 extension, validation on"
    CHECK(made.HasValue() && Logged().size() == 1u && Logged()[0].level == LogLevel::Info);
    CHECK(Logged()[0].message == "Instance created: Vulkan 1.4, 1 extension, validation on");
}

TRACE(byhand_step25)
{
    Listen();
    const auto detail = [](const Result<Instance>& r) { return r ? std::string("(created)") : r.GetError().Detail(); };
    const auto code = [](const Result<Instance>& r) { return r ? ErrorCode::None : r.GetError().Code(); };
    auto backwards = InstanceBuilder().SetValidation(false).SetMinimumApiVersion(ApiVersion{1u, 3u}).SetDesiredApiVersion(ApiVersion{1u, 2u}).Build();
    CHECK(code(backwards) == ErrorCode::InvalidArgument && detail(backwards) == "the desired Vulkan 1.2 is below the minimum 1.3");
    auto future = InstanceBuilder().SetValidation(false).SetMinimumApiVersion(ApiVersion{9u, 9u}).SetDesiredApiVersion(ApiVersion{9u, 9u}).Build();
    CHECK(code(future) == ErrorCode::LoaderTooOld && detail(future) == "the loader offers Vulkan 1.4; at least 9.9 is required");
    auto two = InstanceBuilder().SetValidation(false).AddRequiredExtension("VK_FRG_no_such_extension").AddRequiredExtension("VK_FRG_nor_this_one").Build();
    CHECK(code(two) == ErrorCode::ExtensionMissing && detail(two) == "required instance extensions missing: VK_FRG_no_such_extension, VK_FRG_nor_this_one");
    auto both = InstanceBuilder().SetValidation(false).AddRequiredLayer("VK_LAYER_FRG_no_such_layer").AddRequiredExtension("VK_FRG_no_such_extension").Build();
    CHECK(code(both) == ErrorCode::LayerMissing && detail(both) == "required layers missing: VK_LAYER_FRG_no_such_layer");
    auto optional = InstanceBuilder().SetValidation(false).AddOptionalLayer("VK_LAYER_FRG_no_such_layer").AddOptionalExtension("VK_FRG_no_such_extension").Build();
    CHECK(optional.HasValue() && !optional->HasExtension("VK_FRG_no_such_extension"));
    auto features = InstanceBuilder().SetValidation(true).AddOptionalExtension("VK_EXT_validation_features").Build();
    CHECK(features.HasValue() && features->HasExtension("VK_EXT_validation_features"));
    auto plain = InstanceBuilder().SetValidation(false).AddOptionalExtension("VK_EXT_validation_features").Build();
    CHECK(plain.HasValue() && !plain->HasExtension("VK_EXT_validation_features"));
    Listen();
    { auto quiet = InstanceBuilder().SetValidation(false).Build(); CHECK(quiet.HasValue()); }
    CHECK(LoggedStarting("Instance created: ") == "Instance created: Vulkan 1.4, 0 extensions, validation off");
    // each failure logged once, at Error
    Listen();
    (void)InstanceBuilder().SetValidation(false).AddRequiredExtension("VK_FRG_no_such_extension").Build();
    CHECK(Logged().size() == 1u && Logged()[0].level == LogLevel::Error && Logged()[0].category == "Instance");
    // the layer hidden from the loader: validation asked for, and off
    Listen();
    SetVariable("VK_LOADER_LAYERS_DISABLE", "VK_LAYER_KHRONOS_validation");
    CHECK(!Has(EnumerateInstanceLayers(), "VK_LAYER_KHRONOS_validation"));
    {
        auto hidden = InstanceBuilder().SetValidation(true).Build();
        CHECK(hidden.HasValue());
        CHECK(LoggedStarting("Instance created: ") == "Instance created: Vulkan 1.4, 1 extension, validation off");
        WRONG("validating_from_request", LoggedStarting("Instance created: ") == "Instance created: Vulkan 1.4, 1 extension, validation on");
    }
    SetVariable("VK_LOADER_LAYERS_DISABLE", nullptr);
    // a device left alive is reported as the instance goes: the messenger chained into the instance's pNext hears it
    int heard = 0;
    {
        auto made = InstanceBuilder().SetValidation(true)
                        .SetDebugCallback([&](MessageSeverity s, const char*) { if (s == MessageSeverity::Error) ++heard; }).Build();
        uint32_t count = 1u;
        VkPhysicalDevice gpu = VK_NULL_HANDLE;
        vkEnumeratePhysicalDevices(made->Handle(), &count, &gpu);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queue{};
        queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue.queueCount = 1u;
        queue.pQueuePriorities = &priority;
        VkDeviceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        info.queueCreateInfoCount = 1u;
        info.pQueueCreateInfos = &queue;
        VkDevice leaked = VK_NULL_HANDLE;
        const VkResult made2 = vkCreateDevice(gpu, &info, nullptr, &leaked);
        CHECK(made2 == VK_SUCCESS);
        CHECK(heard == 0);
    }
    CHECK(heard > 0);
}

// ------------------------------------------------------------------------------------------------ Step 26
TRACE(step26)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    auto made = InstanceBuilder().SetValidation(true).AddOptionalExtension("VK_FRG_no_such_extension").Build();
    const Instance& instance = *made;
    VkInstance handle = instance.Handle();                          // not VK_NULL_HANDLE
    CHECK(handle != VK_NULL_HANDLE);
    ApiVersion version = instance.NegotiatedVersion();              // 1.4
    CHECK(version == (ApiVersion{1u, 4u}));
    bool a = instance.HasExtension("VK_EXT_debug_utils");           // true: validation is on
    CHECK(a);
    bool b = instance.HasExtension("VK_FRG_no_such_extension");     // false: optional, and not there
    CHECK(!b);
    std::vector<VkPhysicalDevice> gpus = instance.EnumeratePhysicalDevices();
                                                                    // 1 here: lavapipe
    CHECK(gpus.size() == 1u && gpus[0] != VK_NULL_HANDLE);
}

TRACE(byhand_step26)
{
    Listen();
    const Instance instance = TestInstance();
    uint32_t count = 0u;
    vkEnumeratePhysicalDevices(instance.Handle(), &count, nullptr);
    std::vector<VkPhysicalDevice> direct(count);
    vkEnumeratePhysicalDevices(instance.Handle(), &count, direct.data());
    CHECK(instance.EnumeratePhysicalDevices() == direct);
    // the negotiated version is at most the loader's, and at most the desired one
    uint32_t loader = 0u;
    vkEnumerateInstanceVersion(&loader);
    CHECK(VK_API_VERSION_MAJOR(loader) == 1u && VK_API_VERSION_MINOR(loader) == 4u && VK_API_VERSION_PATCH(loader) == 357u);
    CHECK(instance.NegotiatedVersion() <= ApiVersion::FromPacked(loader) && instance.NegotiatedVersion() <= kApiDesired);
    CHECK(kApiDesired == (ApiVersion{1u, 4u}) && kApiFloor == (ApiVersion{1u, 3u}));
}

// ------------------------------------------------------------------------------------------------ Step 27
TRACE(step27)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];        //~
    DeviceDescription d = DescribePhysicalDevice(gpu, VK_NULL_HANDLE);      // no surface
    CHECK(d.handle == gpu);
    // d.name:              "llvmpipe (LLVM 21.1.7, 256 bits)"
    CHECK(d.name == kLlvmpipe);
    // d.type:              DeviceType::Cpu
    CHECK(d.type == DeviceType::Cpu);
    // d.apiVersion:        1.4.318
    CHECK(d.apiVersion.Major() == 1u && d.apiVersion.Minor() == 4u && d.apiVersion.Patch() == 318u);
    // d.subgroupSize:      8
    CHECK(d.subgroupSize == 8u);
    // d.extensions:        156 names
    CHECK(d.extensions.size() == 156u);
    // d.queueFamilies:     one, with graphics, compute and transfer, 1 queue, and present false
    CHECK(d.queueFamilies.size() == 1u && d.queueFamilies[0].graphics && d.queueFamilies[0].compute && d.queueFamilies[0].transfer);
    CHECK(d.queueFamilies[0].queueCount == 1u && !d.queueFamilies[0].present);
}

TRACE(byhand_step27)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    const DeviceDescription d = DescribePhysicalDevice(gpu, VK_NULL_HANDLE);
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu, &props);
    CHECK(d.apiVersion == ApiVersion::FromPacked(props.apiVersion));
    // the device-local memory: the sizes of the heaps with DEVICE_LOCAL, added up
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(gpu, &memory);
    uint64_t local = 0u;
    for (uint32_t i = 0; i < memory.memoryHeapCount; ++i)
        if (memory.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) local += memory.memoryHeaps[i].size;
    CHECK(d.deviceLocalBytes == local && memory.memoryHeapCount == 1u && local == 33190932480ull);
    // the family's bits, as Vulkan reports them: all of them set, so transfer from its bit alone cannot be told apart here
    uint32_t n = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, nullptr);
    std::vector<VkQueueFamilyProperties> f(n);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, f.data());
    CHECK(n == 1u && (f[0].queueFlags & VK_QUEUE_TRANSFER_BIT) && (f[0].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (f[0].queueFlags & VK_QUEUE_COMPUTE_BIT));
}

// ------------------------------------------------------------------------------------------------ Step 28
TRACE(step28)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    {
        const Instance instance = TestInstance();                               //~
        auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
        VkDevice handle = device->Handle();                         // not VK_NULL_HANDLE
        CHECK(handle != VK_NULL_HANDLE);
        VkPhysicalDevice gpu = device->PhysicalHandle();            // the instance's one GPU
        CHECK(gpu == instance.EnumeratePhysicalDevices()[0]);
        const Queue& queue = device->GraphicsQueue();               // queue 0 of family 0
        VkQueue direct = VK_NULL_HANDLE;                                        //~
        vkGetDeviceQueue(handle, 0u, 0u, &direct);                              //~
        CHECK(queue.FamilyIndex() == 0u && queue.Handle() == direct);
        std::string name = device->Properties().deviceName;         // "llvmpipe (LLVM 21.1.7, 256 bits)"
        CHECK(name == kLlvmpipe);
        bool on = device->EnabledFeatures().dynamicRendering;       // true: on by default
        CHECK(on);
    }                                                               // the device, then the instance, destroyed:
                                                                    // the layer reports nothing
    CHECK(ValidationErrorsOnThisThread() == before);
}

TRACE(byhand_step28)
{
    // the properties structure is 824 bytes here: a reference copies none of them
    CHECK(sizeof(VkPhysicalDeviceProperties) == 824u);
}

// ------------------------------------------------------------------------------------------------ Step 29
TRACE(step29)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];        //~
    VkPhysicalDeviceVulkan12Features v12{};
    v12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;     // says what it is
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &v12;                                                 // v12 chained behind it
    vkGetPhysicalDeviceFeatures2(gpu, &features2);                          // the driver fills both
    // v12.timelineSemaphore: VK_TRUE        v12.bufferDeviceAddressCaptureReplay: VK_FALSE
    CHECK(v12.timelineSemaphore == VK_TRUE && v12.bufferDeviceAddressCaptureReplay == VK_FALSE);
}

TRACE(byhand_step29)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    VkPhysicalDeviceVulkan11Features v11{}; v11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
    VkPhysicalDeviceVulkan12Features v12{}; v12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES; v12.pNext = &v11;
    VkPhysicalDeviceVulkan13Features v13{}; v13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES; v13.pNext = &v12;
    VkPhysicalDeviceFeatures2 f{}; f.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; f.pNext = &v13;
    vkGetPhysicalDeviceFeatures2(gpu, &f);
    // every feature DeviceFeatures can ask for in this lesson, this GPU has: so Lacking names nothing here
    CHECK(v13.dynamicRendering && v13.synchronization2 && v13.shaderDemoteToHelperInvocation);
    CHECK(v12.timelineSemaphore && v12.bufferDeviceAddress && v12.shaderFloat16 && v11.multiview);
    CHECK(v12.shaderOutputViewportIndex && v12.shaderOutputLayer);
    CHECK(v12.descriptorIndexing && v12.runtimeDescriptorArray && v12.descriptorBindingPartiallyBound &&
          v12.descriptorBindingSampledImageUpdateAfterBind && v12.descriptorBindingUpdateUnusedWhilePending &&
          v12.descriptorBindingVariableDescriptorCount && v12.shaderSampledImageArrayNonUniformIndexing);
    // so a device asking for all of them is made, with no validation error
    const uint64_t before = ValidationErrorsOnThisThread();
    {
        auto all = DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).SetBufferDeviceAddress(true)
                       .SetDescriptorIndexing(true).SetShaderFloat16(true).SetViewportIndexFromVertex(true).SetMultiview(true).Build(instance);
        CHECK(all.HasValue());
    }
    CHECK(ValidationErrorsOnThisThread() == before);
    // and the fields this GPU lacks, of the 47: 39 and 40
    const VkBool32* first = &v12.samplerMirrorClampToEdge;
    const size_t count = (offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32) -
                          offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)) / sizeof(VkBool32);
    std::vector<size_t> lacks;
    for (size_t k = 0; k < count; ++k) if (!first[k]) lacks.push_back(k);
    CHECK(count == 47u && lacks == (std::vector<size_t>{39u, 40u}));
    CHECK(&first[39] == &v12.bufferDeviceAddressCaptureReplay && &first[40] == &v12.bufferDeviceAddressMultiDevice);
    // the gates: a Vulkan 1.2 GPU is shown the 1.1 and 1.2 structures, never the 1.3 one
    CHECK(CanChainVulkan11Features(ApiVersion{1u, 2u}) && CanChainVulkan12Features(ApiVersion{1u, 2u}) && !CanChainVulkan13Features(ApiVersion{1u, 2u}));
}

// ------------------------------------------------------------------------------------------------ Step 30
TRACE(step30)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    const Instance instance = TestInstance();                                   //~
    VkPhysicalDeviceVulkan12Features own{};
    own.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    own.vulkanMemoryModel = VK_TRUE;                        // a feature with no setter
    auto device = DeviceBuilder().SetPresentRequired(false)
                      .SetTimelineSemaphores(true)          // in Create's own 1.2 structure
                      .AddExtensionStruct(&own)             // merged into that one
                      .Build(instance);
                                                            // a device, timeline semaphores
                                                            // enabled, and no validation error
    CHECK(device.HasValue() && device->EnabledFeatures().timelineSemaphores);
    CHECK(ValidationErrorsOnThisThread() == before);
}

TRACE(byhand_step30)
{
    Listen();
    const Instance instance = TestInstance();
    // a merged field this GPU lacks is named by its number
    VkPhysicalDeviceVulkan12Features lacking{};
    lacking.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    lacking.bufferDeviceAddressCaptureReplay = VK_TRUE;
    auto refused = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&lacking).Build(instance);
    CHECK(!refused && refused.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(refused.GetError().Detail() == std::string(kLlvmpipe) + " lacks: feature 39 of Vulkan 1.2 (0 is samplerMirrorClampToEdge)");
    // the padding: 208 bytes, 16 of header, 47 fields of 4 = 188, so 4 bytes after the last field
    CHECK(sizeof(VkPhysicalDeviceVulkan12Features) == 208u);
    CHECK(offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge) == 16u);
    CHECK(offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32) == 204u);
    CHECK(sizeof(VkPhysicalDeviceVulkan11Features) == 64u && sizeof(VkPhysicalDeviceVulkan13Features) == 80u);
    CHECK((offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters) + 4u - offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess)) / 4u == 12u);
    CHECK((offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + 4u - offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)) / 4u == 47u);
    CHECK((offsetof(VkPhysicalDeviceVulkan13Features, maintenance4) + 4u - offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess)) / 4u == 15u);
    // a structure of 0xFF bytes with only vulkanMemoryModel left on among its 47 fields: accepted; a walk to sizeof
    // reads the padding as a 48th field, which this GPU "lacks"
    VkPhysicalDeviceVulkan12Features padded;
    std::memset(&padded, 0xFF, sizeof padded);
    padded.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    padded.pNext = nullptr;
    std::memset(&padded.samplerMirrorClampToEdge, 0, 188u);
    padded.vulkanMemoryModel = VK_TRUE;
    auto again = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&padded).Build(instance);
    CHECK(again.HasValue());
    WRONG("merge_to_sizeof", !again && again.GetError().Detail() == std::string(kLlvmpipe) + " lacks: feature 47 of Vulkan 1.2 (0 is samplerMirrorClampToEdge)");
    // a merged field reaches the device: timelineSemaphore asked for only through your own structure, then used
    {
        VkPhysicalDeviceVulkan12Features own{};
        own.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
        own.timelineSemaphore = VK_TRUE;
        auto merged = DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&own).Build(instance);
        CHECK(merged.HasValue());
        VkSemaphoreTypeCreateInfo type{};
        type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        info.pNext = &type;
        const uint64_t before = ValidationErrorsOnThisThread();
        VkSemaphore semaphore = VK_NULL_HANDLE;
        vkCreateSemaphore(merged->Handle(), &info, nullptr, &semaphore);
        vkDestroySemaphore(merged->Handle(), semaphore, nullptr);
        const bool reported = ValidationErrorsOnThisThread() > before;
        CHECK(!reported);
        WRONG("merge_not_set", reported);
    }
    // by default only the three Vulkan 1.3 features are asked for
    const DeviceFeatures d{};
    CHECK(d.dynamicRendering && d.synchronization2 && d.shaderDemoteToHelperInvocation);
    CHECK(!d.timelineSemaphores && !d.bufferDeviceAddress && !d.descriptorIndexing && !d.shaderFloat16 && !d.viewportIndexFromVertex && !d.multiview);
}

// ------------------------------------------------------------------------------------------------ Step 31
TRACE(step31)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];        //~
    DeviceDesc desc;
    desc.physicalDevice = gpu;                      // family 0, priority 1, the default features
    auto device = Device::Create(instance, desc);
                // the log: "Device created: llvmpipe (LLVM 21.1.7, 256 bits), 0 extensions, queue family 0"
    CHECK(device.HasValue() && LoggedStarting("Device created") == std::string("Device created: ") + kLlvmpipe + ", 0 extensions, queue family 0");
    desc.requiredExtensions = {"VK_FRG_no_such_extension"};
    auto missing = Device::Create(instance, desc);
                // ExtensionMissing: "llvmpipe (LLVM 21.1.7, 256 bits) lacks required extensions:
                //    VK_FRG_no_such_extension", logged once
    CHECK(!missing && missing.GetError().Code() == ErrorCode::ExtensionMissing);
    CHECK(missing.GetError().Detail() == std::string(kLlvmpipe) + " lacks required extensions: VK_FRG_no_such_extension");
    CHECK(Count(LogLevel::Error) == 1u);
}

TRACE(byhand_step31)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    // the priority reaches the layer: 2 is VUID 00383
    DeviceDesc desc;
    desc.physicalDevice = gpu;
    desc.queuePriority = 2.0f;
    const uint64_t before = ValidationErrorsOnThisThread();
    { auto invalid = Device::Create(instance, desc); }
    const bool priorityReported = ValidationErrorsOnThisThread() > before;
    CHECK(priorityReported && LastValidationErrorOnThisThread().find("00383") != std::string::npos);
    WRONG("priority_constant", !priorityReported);
    // two private-data requests both reach the device: the first points at the second
    VkPhysicalDeviceVulkan13Features features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features.privateData = VK_TRUE;
    VkDevicePrivateDataCreateInfo first{};
    first.sType = VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO;
    first.privateDataSlotRequestCount = 1u;
    VkDevicePrivateDataCreateInfo second = first;
    const uint64_t clean = ValidationErrorsOnThisThread();
    {
        auto device = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false)
                          .AddExtensionStruct(&features).AddExtensionStruct(&first).AddExtensionStruct(&second).Build(instance);
        CHECK(device.HasValue() && first.pNext == &second);
    }
    CHECK(ValidationErrorsOnThisThread() == clean);
    // EnabledFeatures is what was asked for
    auto made = DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(instance);
    CHECK(made->EnabledFeatures().timelineSemaphores && made->EnabledFeatures().dynamicRendering && !made->EnabledFeatures().multiview);
    // the extension counted in the Info line
    Listen();
    DeviceDesc mesh;
    mesh.physicalDevice = gpu;
    mesh.requiredExtensions = {"VK_EXT_mesh_shader"};
    { auto m = Device::Create(instance, mesh); CHECK(m.HasValue()); }
    CHECK(LoggedStarting("Device created") == std::string("Device created: ") + kLlvmpipe + ", 1 extension, queue family 0");
}

// ------------------------------------------------------------------------------------------------ Step 32
TRACE(step32)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
        // the log: "Selected llvmpipe (LLVM 21.1.7, 256 bits): cpu, Vulkan 1.4, queue family 0"
        //    then Create's "Device created: ..." line
    CHECK(device.HasValue());
    CHECK(LoggedStarting("Selected ") == std::string("Selected ") + kLlvmpipe + ": cpu, Vulkan 1.4, queue family 0");
    CHECK(Logged().size() == 3u && Logged()[1].category == "Device" && Logged()[2].message.rfind("Device created: ", 0) == 0);
    auto none = DeviceBuilder().SetPresentRequired(false)
                    .AddRequiredExtension("VK_FRG_no_such_extension").Build(instance);
        // NoSuitableDevice: "no physical device meets the requirements:", then on a line of its own
        //    "llvmpipe (LLVM 21.1.7, 256 bits): missing extension VK_FRG_no_such_extension"
    CHECK(!none && none.GetError().Code() == ErrorCode::NoSuitableDevice);
    CHECK(none.GetError().Detail() == std::string("no physical device meets the requirements:\n") + kLlvmpipe + ": missing extension VK_FRG_no_such_extension");
}

TRACE(byhand_step32)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    // the GPU named, the family left to Build: judged, family 0, and no Selected line
    auto named = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false).Build(instance);
    CHECK(named.HasValue() && named->GraphicsQueue().FamilyIndex() == 0u && !LoggedLine("Selected "));
    // the GPU named, and a requirement it cannot meet
    auto refused = DeviceBuilder().SetPhysicalDevice(gpu).SetPresentRequired(false).SetMinimumApiVersion(ApiVersion{9u, 9u}).Build(instance);
    CHECK(!refused && refused.GetError().Code() == ErrorCode::NoSuitableDevice);
    CHECK(refused.GetError().Detail().rfind("the chosen physical device does not meet the requirements: ", 0) == 0);
    // a builder builds twice, and choosing does not change it
    const DeviceBuilder twice = DeviceBuilder().SetPresentRequired(false);
    {
        auto first = twice.Build(instance);
        auto second = twice.Build(instance);
        CHECK(first.HasValue() && second.HasValue() && !twice.PhysicalDeviceChosen() && twice.Desc().physicalDevice == VK_NULL_HANDLE);
    }
    // a refusal is logged once: Build's, not Create's as well
    Listen();
    (void)DeviceBuilder().SetPresentRequired(false).AddRequiredExtension("VK_FRG_no_such_extension").Build(instance);
    CHECK(Count(LogLevel::Error) == 1u);
}

// ------------------------------------------------------------------------------------------------ Step 33
TRACE(step33_memory)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);    //~
    const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    auto type = device->FindMemoryType(~0u, want);          // 0: this GPU's only type has both
    CHECK(type && *type == 0u);
    auto none = device->FindMemoryType(0u, want);           // NotSupported: "no memory type allowed by
                                                            //    typeBits 0x0 has the properties 0x6"
    CHECK(!none && none.GetError().Code() == ErrorCode::NotSupported && none.GetError().Detail() == "no memory type allowed by typeBits 0x0 has the properties 0x6");
}

TRACE(step33_format)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);    //~
    auto colour = device->FindSupportedFormat({VK_FORMAT_R64G64B64A64_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT},
                                              VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
                                                            // VK_FORMAT_R16G16B16A16_SFLOAT: the
                                                            //    first of the two it can draw into
    CHECK(colour && *colour == VK_FORMAT_R16G16B16A16_SFLOAT);
    auto depth = device->FindSupportedDepthFormat();        // VK_FORMAT_D32_SFLOAT
    CHECK(depth && *depth == VK_FORMAT_D32_SFLOAT);
}

TRACE(step33_samples)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);    //~
    VkSampleCountFlagBits samples = device->MaxUsableSampleCount();   // VK_SAMPLE_COUNT_4_BIT
    CHECK(samples == VK_SAMPLE_COUNT_4_BIT);
}

TRACE(byhand_step33)
{
    Listen();
    const Instance instance = TestInstance();
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(device->PhysicalHandle(), &memory);
    CHECK(memory.memoryTypeCount == 1u);
    const VkMemoryPropertyFlags all = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    CHECK(memory.memoryTypes[0].propertyFlags == all);
    CHECK(*device->FindMemoryType(~0u, 0u) == 0u);
    CHECK(!device->FindMemoryType(~0u & ~1u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
    // no candidate: the names tried
    auto none = device->FindSupportedFormat({VK_FORMAT_UNDEFINED}, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
    CHECK(!none && none.GetError().Detail() == "no candidate format supports the features asked for; tried VK_FORMAT_UNDEFINED");
    // depth with linear tiling: none on this GPU, so a finder reading the linear list for optimal images finds no depth format
    auto linear = device->FindSupportedFormat({VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
                                              VK_IMAGE_TILING_LINEAR, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
    CHECK(!linear);
    auto depth = device->FindSupportedDepthFormat();
    CHECK(depth.HasValue());
    WRONG("format_wrong_tiling", !depth.HasValue());
    // the sample counts: 1 and 4, for colour and depth alike
    CHECK(device->Properties().limits.framebufferColorSampleCounts == 0x5u && device->Properties().limits.framebufferDepthSampleCounts == 0x5u);
    // the longest NotSupported text of FindMemoryType: 75 characters, under its buffer of 96
    CHECK(std::string("no memory type allowed by typeBits 0xffffffff has the properties 0xffffffff").size() == 75u);
    // the figure's example GPU, by arithmetic: typeBits allows 0, 1 and 3; asked host-visible and coherent
    {
        const VkMemoryPropertyFlags HV = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, HC = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        const VkMemoryPropertyFlags types[4] = {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, HV | HC, HV | HC, HV | HC | VK_MEMORY_PROPERTY_HOST_CACHED_BIT};
        const uint32_t typeBits = 0b1011u;
        int forward = -1, backward = -1;
        for (int i = 0; i < 4 && forward < 0; ++i) if (((typeBits >> i) & 1u) && (types[i] & (HV | HC)) == (HV | HC)) forward = i;
        for (int i = 3; i >= 0 && backward < 0; --i) if (((typeBits >> i) & 1u) && (types[i] & (HV | HC)) == (HV | HC)) backward = i;
        CHECK(forward == 1 && backward == 3);
    }
    // colour 1, 4 and 8, depth 1 and 4: the highest in both is 4
    CHECK(((VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT | VK_SAMPLE_COUNT_8_BIT) & (VK_SAMPLE_COUNT_1_BIT | VK_SAMPLE_COUNT_4_BIT)) == 0x5u);
}

// ------------------------------------------------------------------------------------------------ Step 34
TRACE(step34)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const uint64_t before = ValidationErrorsOnThisThread();                     //~
    {
        const Instance instance = TestInstance();                               //~
        auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
        Result<void> a = device->WaitIdle();                    // success: the device has no work
        CHECK(a.HasValue());
        Result<void> b = device->GraphicsQueue().WaitIdle();    // success: nor has its queue
        CHECK(b.HasValue());
        CHECK(Count(LogLevel::Error) == 0u);
    }                                                           // nothing logged, nothing reported
    CHECK(ValidationErrorsOnThisThread() == before);
}

// ------------------------------------------------------------------------------------------------ Step 36
TRACE(step36)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];        //~
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)                  // this GPU has it
       .RequireExtension("VK_FRG_no_such_extension")                            // no GPU has it
       .Require(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader)
                                                                                // this GPU lacks its extension
       .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);             // optional: never missing
    std::vector<std::string> missing = set.Missing(gpu);
    // missing[0]: "extension VK_FRG_no_such_extension"
    // missing[1]: "feature clustercullingShader (VK_HUAWEI_cluster_culling_shader)"
    CHECK(missing == (std::vector<std::string>{"extension VK_FRG_no_such_extension",
                                               "feature clustercullingShader (VK_HUAWEI_cluster_culling_shader)"}));
}

TRACE(byhand_step36)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    DeviceFeatureSet nothing;
    nothing.Require(&VkPhysicalDeviceFeatures::robustBufferAccess);
    CHECK(nothing.Missing(gpu).empty());
    DeviceFeatureSet optional;
    optional.OptionalExtension("VK_FRG_no_such_optional_extension").Optional(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
    CHECK(optional.Missing(gpu).empty());
    // the GPU has no VK_HUAWEI_cluster_culling_shader: its structure is never shown to it
    CHECK(!Has(DescribePhysicalDevice(gpu, VK_NULL_HANDLE).extensions, "VK_HUAWEI_cluster_culling_shader"));
    const uint64_t before = ValidationErrorsOnThisThread();
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
    (void)set.Missing(gpu);
    CHECK(ValidationErrorsOnThisThread() == before);
    // without the zeroing the answers are the same here: the driver writes every member of each structure it is shown
    DeviceFeatureSet mixed;
    mixed.Require(&VkPhysicalDeviceFeatures::robustBufferAccess).Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16)
         .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddressCaptureReplay);
    const std::vector<std::string> lines = mixed.Missing(gpu);
    CHECK(lines == (std::vector<std::string>{"feature bufferDeviceAddressCaptureReplay (Vulkan 1.2)"}));
    WRONG("no_zeroing", lines == (std::vector<std::string>{"feature bufferDeviceAddressCaptureReplay (Vulkan 1.2)"}));
}

// ------------------------------------------------------------------------------------------------ Step 37
TRACE(step37)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];        //~
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)
       .Optional(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    Result<void> applied = set.ApplyTo(builder, gpu);       // success: the builder now names gpu
    CHECK(applied.HasValue() && builder.PhysicalDeviceChosen());
    auto device = builder.Build(instance);                  // a device
    CHECK(device.HasValue());
    bool a = set.IsEnabled(&VkPhysicalDeviceFeatures::robustBufferAccess);      // true
    CHECK(a);
    bool b = set.IsEnabled(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
                                                            // false: optional, and this GPU lacks it
    CHECK(!b);
    bool c = set.IsEnabled(&VkPhysicalDeviceFeatures::wideLines);               // false: never asked for
    CHECK(!c);
}

TRACE(byhand_step37)
{
    Listen();
    const Instance instance = TestInstance();
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices()[0];
    Listen();
    DeviceFeatureSet impossible;
    impossible.RequireExtension("VK_FRG_no_such_extension");
    DeviceBuilder untouched;
    const Result<void> refused = impossible.ApplyTo(untouched, gpu);
    CHECK(!refused && refused.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(refused.GetError().Detail() == std::string(kLlvmpipe) + " lacks: extension VK_FRG_no_such_extension");
    CHECK(!untouched.PhysicalDeviceChosen() && Count(LogLevel::Error) == 1u && Logged()[0].category == "Device");
    // an optional extension the GPU has is enabled, and said so
    DeviceFeatureSet mesh;
    mesh.OptionalExtension("VK_EXT_mesh_shader").OptionalExtension("VK_FRG_no_such_optional_extension");
    DeviceBuilder b;
    b.SetPresentRequired(false);
    const Result<void> meshApplied = mesh.ApplyTo(b, gpu);
    CHECK(meshApplied.HasValue() && mesh.IsExtensionEnabled("VK_EXT_mesh_shader") && !mesh.IsExtensionEnabled("VK_FRG_no_such_optional_extension"));
    CHECK(b.Desc().requiredExtensions == (std::vector<std::string>{"VK_EXT_mesh_shader"}));
    // wideLines shares robustBufferAccess's structure: IsEnabled needs the offset as well as the type
    DeviceFeatureSet rba;
    rba.Require(&VkPhysicalDeviceFeatures::robustBufferAccess);
    DeviceBuilder b2;
    b2.SetPresentRequired(false);
    const Result<void> rbaApplied = rba.ApplyTo(b2, gpu);
    CHECK(rbaApplied.HasValue());
    const bool wide = rba.IsEnabled(&VkPhysicalDeviceFeatures::wideLines);
    CHECK(!wide);
    WRONG("enabled_by_type", wide);
}

// ------------------------------------------------------------------------------------------------ Step 38
TRACE(step38)
{
    PAGE_TRACE;                                                                 //~
    Listen();                                                                   //~
    const Instance instance = TestInstance();                                   //~
    auto plain = DeviceBuilder().SetPresentRequired(false).Build(instance);
    DeviceFunctions none = DeviceFunctions::Load(plain->Handle());
    size_t a = none.LoadedCount();                          // 0: no extension enabled
    CHECK(a == 0u);
    Result<void> b = none.Require("vkCmdDrawMeshTasksEXT");
                    // NotSupported: "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device"
    CHECK(!b && b.GetError().Code() == ErrorCode::NotSupported && b.GetError().Detail() == "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device");
    Result<void> c = none.Require("vkFoo");
                    // InvalidArgument: "vkFoo is not a device extension function"
    CHECK(!c && c.GetError().Code() == ErrorCode::InvalidArgument && c.GetError().Detail() == "vkFoo is not a device extension function");

    auto mesh = DeviceBuilder().SetPresentRequired(false)
                    .AddRequiredExtension("VK_EXT_mesh_shader").Build(instance);
    DeviceFunctions loaded = DeviceFunctions::Load(mesh->Handle());
    size_t d = loaded.LoadedCount();                        // 3: VK_EXT_mesh_shader's three commands
    CHECK(d == 3u);
    bool e = loaded.vkCmdDrawMeshTasksEXT != nullptr;       // true
    CHECK(e && loaded.Require("vkCmdDrawMeshTasksEXT").HasValue());
    bool f = loaded.vkCmdSetLineStippleEnableEXT != nullptr;   // false: its extension is not enabled
    CHECK(!f);
}

TRACE(byhand_step38)
{
    // the generated table: 373 entries, each a name, an extension and an offset
    CHECK(std::size(kDeviceFunctions) == 373u);
    CHECK(std::count_if(std::begin(kDeviceFunctions), std::end(kDeviceFunctions),
                        [](const DeviceFunctionEntry& e) { return std::string_view(e.extension) == "VK_EXT_mesh_shader"; }) == 3);
    Listen();
    // nothing logged by Require
    const Instance instance = TestInstance();
    auto plain = DeviceBuilder().SetPresentRequired(false).Build(instance);
    Listen();
    const DeviceFunctions none = DeviceFunctions::Load(plain->Handle());
    (void)none.Require("vkCmdDrawMeshTasksEXT");
    CHECK(Logged().empty());
}
