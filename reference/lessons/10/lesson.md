lesson: 10
title: Errors and the command line
emoji: 🚦
kind: Engine
time: about eight hours, in four sittings: the warm-up and Steps 1 to 16 (Result and Error), Steps 17 to 22 (the command line), Steps 23 to 34 (the instance and the device), then Steps 35 to 39 (steps joined with &&, and what an app needs of a GPU). Each of those is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 08, about ten minutes. It is a colleague's shader: work out which numbers `gl_PrimitiveID` holds
on the top of the cube before you open a hint.

@fixit 08a

# Before you start

@outcome
FRG's one way to fail: `Result`, a value or the reason there is none, with an `Error` that says what went wrong, where,
and what each caller was attempting. The command-line parser under every app's options. Then, with somewhere for a
failure to go at last, the two calls Lessons 05 and 06 prepared: creating the instance and the device, on the real
loader and GPU. Last, four pieces the framework's apps lean on: steps joined with `&&`, a GPU asked what it lacks, an
app's needs turned into a device, and a device's extension functions loaded by name.

**Time:** about eight hours, in four sittings:

- the warm-up and Steps 1 to 16 (Result and Error);
- Steps 17 to 22 (the command line);
- Steps 23 to 34 (the instance and the device);
- then Steps 35 to 39 (steps joined with `&&`, and what an app needs of a GPU).

Each of those is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A failure that keeps its reason {background}

You have written this function, or one very like it:

```
bool InitRenderer()
{
    if (!CreateInstance())  return false;
    if (!PickDevice())      return false;
    if (!CreateSwapchain()) return false;
    return true;
}
```

When something fails, the caller learns `false`, and nothing else. Each of those functions knew what went wrong when it
gave up: which extension was missing, which driver was too old. It returned one bit, and the reason was gone. On a
colleague's machine the log says "initialisation failed", and three emails later you learn which extension was
missing: a fact your own code had in hand once, and threw away.

`std::optional` says "nothing here", but not why. An exception carries a reason, but nothing in a function's
signature says it can throw, and many graphics codebases build with exceptions switched off. So FRG returns a third
thing, a `Result`: the value, or the reason there is none. The caller has to ask which before it can use either.
(C++23 has the same idea, `std::expected`. FRG is C++20, so it has its own, close enough that switching later would be
mechanical.)

## Step 2 · One of two, never both {background}

**What it is for.** Every FRG function that can fail returns a `Result<T>`: `Result<Device>` from creating a device,
`Result<int>` from reading a number.

**Where it sits.** Inside, a `Result<T>` holds a
{{variant|variant|variants,std::variant|A value that holds exactly one of a fixed set of types at a time, and knows which one it holds: std::variant in C++.}}:
a `std::variant<T, Error>`. A variant holds exactly one of its types at a time, and knows which.

@figure result

**One unit, by numbers.**

```
Result<int> ok{42};                     // holds the int 42
Result<int> bad{Error{ErrorCode::OutOfMemory, "no memory left"}};
                                        // holds the Error, and no int at all
```

What each takes, measured here (MSVC 19.51, x64):

| The object | Bytes |
|---|---|
| a `std::string` | 32 |
| an `Error` | 96 |
| a `Result<std::string>`: the larger of the two, and the variant's note of which it holds | 104 |
| a `std::string` and an `Error` side by side, as two members | 128 |

A `Result` is returned from every call that can fail, so it is kept as small as one of the two. And asking a variant
for the type it does not hold is detected: `std::get` throws (Step 13), never answering with the other type's bytes.

A variant cannot hold `void`: no object has that type. So `Result<void>`, for a call that succeeds with nothing to
give back, is a separate class that holds only an `Error`. Success is the state where that error's code is
`ErrorCode::None`.

## Step 3 · Getting the value out of a move-only Result {background}

Most of what a `Result` carries cannot be copied: an `Instance`, a `Device`, a `Buffer`, each owning a handle that
must be destroyed exactly once (Lesson 01). So the value has to *move* out: be handed to a new owner, the old one left
empty (Lesson 01, Step 8). `std::move(x)` moves nothing itself. It marks `x` as an object being given away, and that
mark decides which function is called.

The `&`, `const &` and `&&` after a member function's parameter list are its
{{ref-qualifiers|ref-qualifier|ref-qualifier,ref-qualifiers,ref-qualified|The & or && after a member function's parameter list: it says whether the function is called on a named object (&) or on one being moved from (&&).}}.
They choose an overload by the object the function is called on, as parameter types choose one by the arguments:

```
struct Box
{
    const char* Which() &       { return "&"; }
    const char* Which() const & { return "const &"; }
    const char* Which() &&      { return "&&"; }
};
```

```
Box b;
const Box& c = b;
std::string first = b.Which();              // "&": b is a named object
std::string second = c.Which();             // "const &": c is a const reference
std::string third = std::move(b).Which();   // "&&": b is marked as given away
std::string fourth = Box{}.Which();         // "&&": a temporary is being given away too
```

`Value()` comes in the same three versions:

@figure overloads

The `&&` one is the one a move-only value needs. Without it, `Device device = Device::Create(...).Value();` does not
compile: the `Result` there is a temporary, the only other version a temporary can call is the `const &` one, and a
`Device` cannot be copied out of a `const` reference. (Measured with a class like `Result` that has only the first two
versions: MSVC 19.51 stops with error C2280, `attempting to reference a deleted function`, naming the copy constructor.)

## Step 4 · Where it happened, and what was being attempted {background}

A bare "file not found" says almost nothing: which file, trying to do what? An `Error` answers three questions.

- **What went wrong:** a code for the program to branch on (`ErrorCode::FileNotFound`), a detail for the person
  reading the log (`"shaders/lit.frag"`), and for a failed Vulkan call its `VkResult` (Step 5).
- **Where it was made:** the constructor's last parameter is `std::source_location where =
  std::source_location::current()`, as on `LogWarning()` (Lesson 05, Step 4). A default argument is worked out where
  the call is written, so the error records the file and line that made it, with nothing typed.
- **What each caller was attempting:** on its way up, a caller can add a *frame*, `Context("building the lit
  material")`. A frame is a sentence, and the caller's own place, recorded the same way.

A program of four functions, each calling the next, with the file not there:

@figure chain

The real output of that program, from `renders/make.out` (the script that made it trims the log's time, and the place
the line was logged from):

@terminal renders/make.out 2-5

The frames were added innermost first, as the error travelled up. `ToString` tells them outermost first: what you
asked for on the first line, what went wrong on the last. The `BuildMaterial()` frame was added by `FRG_TRY`, one of
the macros in Step 6.

## Step 5 · Vulkan's results, and the validation layer's {background}

Every Vulkan call that can fail returns a `VkResult`, a number:

| `VkResult` | Its value | What it means |
|---|---|---|
| `VK_SUCCESS` | 0 | it worked |
| `VK_INCOMPLETE` | 5 | it worked, but the array you gave was too short for everything |
| `VK_SUBOPTIMAL_KHR` | 1000001003 | it worked; the swapchain (the images a window shows in turn, Lesson 36) no longer quite matches its window |
| `VK_ERROR_OUT_OF_DEVICE_MEMORY` | -2 | it failed |

Negative is an error. Positive means the call worked and has something to add. Treating those as failures would fail
every list asked for into a short array, so FRG fails a call only on a negative result.

The
{{validation layer|validation-layer|validation layer,validation layers|Khronos's layer that sits between your program and the driver, checks every call against the specification's rules, and reports each broken rule as a message: VK_LAYER_KHRONOS_validation.}}
is a second way to fail. A layer is code the loader puts between your program and the driver (Lesson 05, Step 3).
This one checks each call against the specification's rules, and reports each rule broken as a message, usually while
the call is still running, to a messenger (Step 9). FRG's messenger answers `VK_FALSE`, and the layer then lets the
call go on to the driver with its `VkResult` unchanged: a call can return `VK_SUCCESS` and still be wrong. Lesson 05's
log counts the layer's errors per thread (Lesson 05, Step 17), so the framework can read the count before a call and
after it. If it rose, that call caused it.

@details Deeper: a messenger that answers VK_TRUE
Validation layer 1.4.357 then stops the call: a call that returns a `VkResult` returns
`VK_ERROR_VALIDATION_FAILED_EXT` (-1000011001), a negative result, so `FRG_CHECK` (Step 6) reports a failed call.
[Lesson 108](lesson:108#step-3), Step 3 measures it. The GPU tests from Lesson 11 on add such a messenger of their own,
so that no driver is handed a mistake; this lesson's tests do not.
@end

## Step 6 · Three macros, given {background}

Most of FRG is functions. These three are macros, in `frg/src/Core/Macros.hpp`, and they are given: you read them
rather than write them, because each does something a function cannot.

| Macro | What it does | Why a function cannot |
|---|---|---|
| `FRG_CHECK(call)` | a negative result returns `Error{VulkanCallFailed, "call", result}`; if the layer's error count rose during the call, it returns `Error{ValidationFailed, ...}` with the layer's message | it returns from the function it is written in, and puts the call's own text in the error |
| `FRG_TRY(declaration, expression)` | a value: declares your variable with it; an error: returns it, with a frame naming the expression | it returns, and it declares a variable in your scope |
| `FRG_TRY_VOID(expression)` | the same for a `Result<void>`, with nothing to declare | it returns |

Beside them, `Result.hpp` gives one small function: `Fail<T>(code, detail)` is a failed `Result<T>`, without the type
written twice. `return Fail<int>(ErrorCode::InvalidArgument, "size was zero");` is `Result<int>{Error{...}}`.

`FRG_TRY` in a function of two steps that can fail. `ReadText` and `CountLines` are the example's own, not the
framework's:

```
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
```

Asked for a file that is not there, `LinesIn` returns the error `ReadText` made, with one frame added on the way out.
Its `ToString()`, from a program made of these lines, compiled and run (`renders/make.out`; `step6.cpp` is that program's file):

@terminal renders/make.out 9-10

The frame records the macro's line, 21: a macro is pasted where it is written, so `Context`'s default argument is
worked out there. The error's own line, 30, is the one in `ReadText` that made it. (`FRG_CHECK` makes its error where
it is written, so that error has the macro's line.)

**Who logs.** `FRG_CHECK` returns the error and logs nothing. Whether a function logs its own failure is part of what
its header promises. This lesson's functions that build something promise it: `Instance::Create`, `Device::Create`,
`DeviceBuilder::Build`, `Parse` and `ApplyTo` log a failure once, where they find it, and then return it. A thin
wrapper over one Vulkan call, such as `WaitIdle` (Step 34), returns its error unlogged, and the caller decides. So the
two `Create`s check their creating call by hand: `FRG_CHECK` would return before they could log.

**Where the macros live.** Beside Lesson 05's, in `frg/src/Core/Macros.hpp` (Lesson 05, Step 5). The engine's `.cpp`
files have them through each module's `Pch.hpp`, and the tests through `tests/TestSupport.hpp`. An app is built with
`include/` only and never sees them: the course's rule is no macros for users. An app that calls Vulkan itself uses
`Core::Call`, a template in `Result.hpp`, also given. It does `FRG_CHECK`'s work as a function, so it takes the call as
a lambda, it is told the call's name, and it cannot return from your function: you write the `if` and the `return`.
`FakeCreatePool` stands in for `vkCreateQueryPool` and fails as it can:

```
Result<void> MakePool(VkQueryPool& pool)
{
    if (Result<void> made = Call("vkCreateQueryPool", [&] { return FakeCreatePool(&pool); }); !made)
        return made;
    return Ok();
}
```

The error's `ToString()`, from the same program run (`renders/make.out`; its file is `call.cpp`):

@terminal renders/make.out 13-13

@details Deeper: why FRG_CHECK and FRG_TRY_VOID are wrapped in do ... while (false), and FRG_TRY is not
Wrapped, each is one statement that needs its `;`, and an `if` with one of them as its body works as it reads.
`FRG_TRY` cannot be wrapped: the variable it declares must stay in your scope. It is three statements, so never write
it as the body of an `if` without braces. Its temporary has the line number in its name (`frgTry_21`), so two in one
function never collide.
@end

## Step 7 · A bug is not a failure {background}

`ReadText` is Step 6's:

```
Result<std::string> text = ReadText("no/such/file.txt");   // a failure: an Error, handed back
std::vector<int> v(3);
FRG_ASSERT(5u < v.size(), "index 5 of a vector of 3");     // a bug: logged as Critical, and the
                                                           // program stops (a test's handler
                                                           // records it and returns instead)
```

A missing file is a **failure**: it happens, on someone's machine, and the caller decides what to do. A `Result`
carries it. An index past the end of an array is a **bug**: it must never happen, and carrying on only [[moves]] the
damage somewhere harder to find. `FRG_ASSERT(condition, message)` is for bugs (Lesson 05, Step 18). It calls
`AssertionFailed`, which logs the condition as Critical, at its line, and stops the program. A test can set a handler
that records the report and returns instead.

The two never mix. A bug is never returned as an `Error`, because no caller can handle "the program is wrong". A
failure never stops the program, because a missing file is not the program's fault. The command line, next, has both.

## Step 8 · The command line: declared once, parsed strictly {background}

**What it is for.** Every app takes options. The Framework module, which you write in [Lesson 37](lesson:37), gives
every app the same standard ones (`--frames`, `--output_image`, `--width` and more) and lets each app add its own, all
declared with this lesson's parser. Parsing options by hand in every program is where "3x" becomes 3 frames and a typo
is silently ignored.

**Where it sits.** A program declares its options once, then parses its command line against them. A small tool of
its own, not a framework app, that uses the parser directly, run here as `shadows --frames 3 --own`:

```
const auto args = Arguments("shadows", "Traced shadows, from lesson 129")
    .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
    .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
    .AddFlag("own", "Plan from this GPU's own measurements")
    .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none")
    .ParseOrExit(argc, argv);

const int frames = args.Get<int>("frames");
```

The `Add` functions declare an option. Each `Set` function changes the option declared last. Parsing, each value's
type, the defaults, the `--help` text and the line that records each run all come from these declarations, so none can
drift from the others.

**One program, run six ways.** These lines in a `main`, run by the script behind `renders/make.out`, which adds each
exit code and trims the log's time and place:

@terminal renders/make.out 15-36

The last four are a **user's** mistakes, so they are failures: `Parse` returns an `Error` saying exactly what,
logged once, and `ParseOrExit` ends the program with exit code 1. A **programmer's** mistake, declaring `out` twice or
asking `Get<int>` for an option declared as a path, cannot be caused by whoever runs the program. It is a bug: an
assertion, from inside the parser.

Where a value comes from, in order:

@figure sources

So `SetEnvironment("FRG_FRAMES")` on `--frames` would let a test machine set `FRG_FRAMES` for every run, while a
person at the keyboard still overrides it.

@details Deeper: Windows hands argv over in the ANSI code page
{os||On Linux `argv` holds the bytes the shell passed, none changed: `é.png` and `日本.png` from a UTF-8 terminal arrive whole, in UTF-8 (`C3 A9 2E 70 6E 67` for the first). A program for both systems must handle Windows too:} `argv` arrives in Windows' ANSI code page, not UTF-8: on this machine code page 1252, whatever the console's is
(`chcp 65001` changes nothing). Started with `é.png` and `日本.png`, a program's `argv` holds the bytes
`E9 2E 70 6E 67`, `é` as one byte where UTF-8 has two, and `3F 3F 2E 70 6E 67`, `??.png`. Characters outside the
code page are lost before the parser sees them (`renders/claims.out`). `Arguments.hpp`'s first comment says what to
do about it.
@end

## Step 9 · What an instance is made of {background}

Lesson 05 gave you an instance's pieces: the version comparisons, the extension and layer plans, the log, the builder.
It could not give you `Instance::Create`, which puts them together, because `Create` must report failure, and until
this lesson a failure had nowhere to go. Five things go into an instance:

| What goes in | On this course's machine |
|---|---|
| a version | 1.4 |
| the names to switch on | one extension, `VK_EXT_debug_utils`, and the layer `VK_LAYER_KHRONOS_validation` |
| validation | on |

Each, one at a time, with the two messengers and your callback after them.

**A version.** The loader says the highest Vulkan version it can handle (`vkEnumerateInstanceVersion`; a 1.0 loader
lacks that function, so it is looked up by name first, and missing means 1.0). The instance asks for the lower of that
and the desired version, patch numbers left out (Lesson 05, Step 1). On this course's machine the loader is 1.4.357 and
the desired version 1.4, so the instance gets 1.4.

**Names.** The extensions and layers to switch on, planned with Lesson 05's `PlanExtensions` and `PlanLayers` against
what is on offer. A layer can bring extensions of its own. Here the loader offers {os|15|19} instance extensions and {os|9 layers|1 layer},
and the validation layer offers 4 extensions, among them `VK_EXT_validation_features`, which is not among the loader's
{os|15|19}.

**Validation, if it can be had.** With validation asked for, two optional names join the lists: the layer
`VK_LAYER_KHRONOS_validation` and the extension `VK_EXT_debug_utils`. Optional, because an app must still run on a
machine without the layer; it simply runs unchecked there.

**A messenger, twice.** A
{{messenger|messenger|messenger,messengers|The object VK_EXT_debug_utils provides that the validation layer calls with each message: it belongs to an instance.}}
is the object the validation layer calls with its messages. It belongs to an instance, so it is made after the instance
and destroyed before it, and what happens inside `vkCreateInstance` and `vkDestroyInstance` would go unheard. That is
exactly where a device you forgot to destroy is reported. So its create info (the structure that says what to make) is
also chained into the instance's own `pNext` (Lesson 06, Step 5): Vulkan uses a messenger chained there for those two
calls alone. After the instance exists, the same create info makes the lasting messenger.

**A callback that outlives every move.** The layer calls FRG's callback with a raw pointer, the messenger's
`pUserData`, and through it FRG finds your `DebugCallback`, if you gave one. An `Instance` is returned by value, so it
moves at least once. A pointer at a local inside `Create`, or at the `Instance` itself, would be left pointing at
memory that has died or moved. So your callback lives on the heap, owned by a `std::unique_ptr` member: moving the
`Instance` moves the pointer, never the callback. And members are destroyed in the reverse of their declaration order,
which the header uses:

@figure lifetimes

@details Need a reminder? std::unique_ptr
`std::unique_ptr<T>` owns one object on the heap, made with `std::make_unique<T>(...)`, and deletes it when it is
destroyed. It can be moved, never copied: moving it moves only the pointer, so the object stays where it is (Lesson
01's `UniqueHandle` is the same idea, for a Vulkan handle). `.get()` gives the raw pointer.
@end

## Step 10 · What a device is made of {background}

A *physical device* is one GPU as Vulkan describes it, a `VkPhysicalDevice`, which you never create or destroy
(Lesson 06 judged them). A *device*, `VkDevice`, is your program's connection to one of them. Lesson 06 taught you to
choose a GPU; `DeviceBuilder::Build` does that for real (Step 32), and `Device::Create` makes the device.

Everything after this lesson is made from a device. A *buffer* is an object that stands for a run of bytes the GPU will
use (Lesson 11): a list of vertices, say. An *image* is a picture the GPU reads or draws into (Lesson 26). A *pipeline*
is the GPU's fixed setup for one kind of draw (Lesson 21). And work reaches the GPU through a *queue* of the device,
which runs what it is given in order (Lesson 15).

A *feature* is one optional ability, switched on when the device is made: `timelineSemaphore`, `multiview`. Vulkan
gathers a version's features as `VkBool32` fields of one structure each, `VkPhysicalDeviceVulkan11Features`,
`12Features` and `13Features`, given to the device's create info through its `pNext` chain (Lesson 06, Step 5).
`Create` does three things the driver would not.

**It refuses by name.** Left to the driver, a feature the GPU lacks is `VK_ERROR_FEATURE_NOT_PRESENT` from
`vkCreateDevice`: correct, and no help. `Create` asks the GPU first, and names each feature missing.

**It merges, never chains twice.** `Create` fills its own three structures from what `DeviceFeatures` asks, each only
where the GPU's version knows it (Lesson 06, Step 13's gates). It fills one only when something in it is wanted: a
feature switched on and never used can cost performance. Some features have no setter (`vulkanMemoryModel`, say), so
you pass your own `VkPhysicalDeviceVulkan12Features`. Chained beside `Create`'s, that would be two structures of one
type in one chain, which Vulkan forbids. So a structure of yours of one of those three types is merged into
`Create`'s, field by field. Anything else of yours is linked in front of `Create`'s chain, with `LinkExtensionStructs`
(Lesson 06, Step 14):

@figure merge

**It checks the extensions again.** Selection refuses a GPU without a required extension, unless you named the GPU
yourself with `SetPhysicalDevice`, and then selection never ran.

# Part 2 · Where the code goes

## Step 11 · Nine files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/include/Core/Result.hpp` | the `Result` members and `MoveInto`, below `// YOUR IMPLEMENTATION GOES HERE.`: they are templates | 12, 13, 14, 35 |
| `frg/src/Core/Result.cpp` (new) | `NameOf(ErrorCode)`, `Error::Context`, `Error::ToString`, the two `operator<<`; then `Result<void>`'s constructor from `bool`, `Ok` and `Failed` | 15, 16, 35 |
| `frg/src/Core/Arguments.cpp` (new) | the whole command line | 17 to 22 |
| `frg/src/Devices/Extensions.cpp` (Lesson 05's) | what the loader offers | 23 |
| `frg/src/Devices/Instance.cpp` (Lesson 05's) | the messenger's callback, the deleters, `Instance::Create`, `InstanceBuilder::Build`, the accessors | 24, 25, 26 |
| `frg/src/Devices/PhysicalDevice.cpp` (Lesson 06's) | `DescribePhysicalDevice` | 27 |
| `frg/src/Devices/Device.cpp` (Lesson 06's) | the device's deleter and accessors, `Device::Create`, `DeviceBuilder::Build`, the finders, the waits | 28 to 34 |
| `frg/src/Devices/DeviceFeatureSet.cpp` (Lesson 06's) | `Missing`, `ApplyTo`, `IsEnabled`, `IsExtensionEnabled` | 36, 37 |
| `frg/src/Devices/DeviceFunctions.cpp` (new) | `DeviceFunctions::Load`, `Require`, `LoadedCount` | 38 |

Each `.cpp` puts its definitions inside its module's namespace, `FRG::Core` or `FRG::Devices`, and names the other
modules it uses with `using namespace` lines above it (`frg/src/README.md` shows the shape).

`Result.hpp` also declares `AndThen`. It is not part of this lesson: it is optional, no lesson's tests need it, and
`TestEngine.bat bonus` checks it, as its comment in the header says.

Run `TestEngine.bat 10` before writing anything. Two tests pass already, because they
need only what the header gives (the `Error` constructors, and the size of a `Result`). Each of the others names the
first function it is waiting for:

@terminal sim/step-0.txt 4-7

and so on for every test, then the count, and the list of what to write:

@terminal sim/step-0.txt 153-156

Twenty-nine of the 74 tests run on your GPU, against the real loader and driver. Without a Vulkan device they are
reported as skipped, never as passed.

# Part 3 · Build it

In the traces below, the log writes into a `MemorySink` (Lesson 05, Step 4), as the tests' does, so a comment can say
what it holds. Where an assertion is expected, a handler records it and returns (Lesson 05, Step 18).

Every trace was run on this course's machine, and "here" on this page means that machine:

- {os|Windows 11, MSVC 19.51 (Visual Studio 2026)|Linux (CachyOS), GCC 16.2};
- {os|the Vulkan SDK 1.4.357's loader and validation layer|the Vulkan loader and validation layer 1.4.370};
- FRG's own messenger (which answers `VK_FALSE`);
- one GPU, *lavapipe*.

Lavapipe is Mesa's software Vulkan driver: it draws on the CPU, through the LLVM compiler, so it calls itself
`llvmpipe (LLVM 21.1.7, 256 bits)`, reports the type "CPU", and speaks Vulkan 1.4.318. The layers other programs
install for themselves (a GPU maker's, a screen recorder's) were hidden from the loader, so {os|the layers it lists are
the SDK's nine|the only layer it lists is
the validation layer}. No real GPU was checked: on yours, the names, counts and sizes will differ.

## Step 12 · Asking what a Result holds {quick sim=12} `bool HasValue() const noexcept;   explicit operator bool() const noexcept;`

Every caller's first question of a `Result`: is there a value in it? `HasValue` answers it, and `operator bool` gives
the same answer, so that `if (result)` reads naturally. Each is written twice: for `Result<T>`, the template, and for
`Result<void>`.

```
Result<int> ok{42};
Result<int> bad{Error{ErrorCode::OutOfMemory, "no memory left"}};
bool a = ok.HasValue();             // true
bool b = bad.HasValue();            // false
bool c = static_cast<bool>(ok);     // true: always the same answer as HasValue()

Result<void> done;                  // made with nothing: its error's code is None
Result<void> lost{Error{ErrorCode::DeviceLostDuringWait, "device lost"}};
bool d = done.HasValue();           // true
bool e = lost.HasValue();           // false
```

**The contract.** `Result<T>`: true exactly when its variant holds a `T`. `Result<void>`: true exactly when its error's
code is `ErrorCode::None`. `operator bool` returns `HasValue()`.

@byhand
Q: `Result<void> r{Error{ErrorCode::None, "all is well"}};` What does `r.HasValue()` say?
A: true. Success is the code `None`; the detail plays no part.
Q: `Result<int> zero{0};` Is `if (zero)` taken?
A: Yes. It asks whether a value is held, not what the value is.

**Also required.** All four in `Result.hpp`, below `// YOUR IMPLEMENTATION GOES HERE.`: a template's bodies must be
seen by every file that uses it (Lesson 01, Step 4). `Result<void>` is a full specialisation, an ordinary class, so
its two start with `inline`, not a template line. Without it, every `.cpp` that includes the header defines them
again, and the link fails. {os|The MSVC linker (link.exe 14.51) says `error LNK2005` (`already defined in a.obj`), then `fatal error LNK1169: one or more multiply defined symbols found` (`renders/claims.out`).|The linker says `multiple definition of`, the function's name, and `first defined here`.} `noexcept` again on all
four, as declared; `explicit` not again, which MSVC 19.51 refuses outside the class (error C2178,
`'operator bool' cannot be declared with 'explicit' specifier`).

@details Need a reminder? A template's member defined below its class
The definition names the class in full and repeats the template line: `template <typename T>`, then
`bool Result<T>::HasValue() const noexcept`, then the body. For `Result<void>`, there is no template line to repeat:
`inline bool Result<void>::HasValue() const noexcept`. A conversion operator has no return type in front of it
(Lesson 01, Step 6).
@end

@nudge
A variant already knows which of its types it holds. Which standard function asks it?

@nudge
`Result<void>` has no variant. What does it hold, and which part of that says success?

@mine

@seen One more passes: `Result<void>`'s, which needs only this step. The others that ask `HasValue` also read a value or an error, Step 13.

## Step 13 · Getting the value out, and the error {think sim=13} `T& Value() &;   const T& Value() const &;   T&& Value() &&;   const Error& GetError() const &;   Error& GetError() &;   Error&& GetError() &&;`

`Value` hands out what the `Result` holds, and `GetError` the error, each in Step 3's three versions: for a named
`Result` (`&`), a `const` one (`const &`), and one being given away (`&&`). `MoveOnly` is the tests' stand-in for a
`Device`: a number that can be moved and never copied.

```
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
```

```
Result<std::string> r{std::string("frame.png")};
std::string& v = r.Value();                 // a reference to the string inside r
v += "!";                                   // r now holds "frame.png!"
const Result<std::string>& c = r;
const std::string& w = c.Value();           // the const & version: the same string, to read

Result<MoveOnly> m{MoveOnly{7}};
MoveOnly taken = std::move(m).Value();      // the && version: taken.value is 7
                                            // (MoveOnly cannot be copied, so it moved)

Result<int> bad{Error{ErrorCode::FileNotFound, "a.frag"}};
const Error& e = bad.GetError();            // e.Code() is FileNotFound, e.Detail() "a.frag"
```

**The contract.** The `&` and `const &` versions return a reference to what is held; the `&&` version an rvalue
reference to it, so that it can be moved out. Asking for the one that is not held is a bug, not a failure.

@byhand
Q: `bad` holds an `Error`. What does `bad.Value()` do?
A: `std::get` throws `std::bad_variant_access`, and nothing in FRG catches it. {os|A program built by MSVC 19.51 ends there, printing nothing, with the exit code 0xC0000409|A program built by GCC ends there, printing `terminate called after throwing an instance of 'std::bad_variant_access'`, with the exit code 134}; under TestEngine the test library catches it and reports that test failed, `THREW exception: "bad variant access"` (`renders/claims.out`). Check `HasValue()` first.
Q: Why does `MoveOnly taken = std::move(m).Value();` compile, when `MoveOnly` cannot be copied?
A: `std::move(m)` picks the `&&` version, which returns `MoveOnly&&`, and the move constructor takes that. The `const &` one could only give a copy.
Q: Inside the `&&` version, what does `std::get<T>(storage_)` return, and can it be the return value?
A: `T&`, because `storage_` is a named member. A `T&` cannot be returned as `T&&`: MSVC 19.51 stops with error C2440, `cannot convert from '_First' to 'T &&'`, and the note `You cannot bind an lvalue to an rvalue reference`. `std::get<T>(std::move(storage_))` returns `T&&`.

**Also required.** `FRG_TRY` (Step 6) hands an error on with `std::move(tmp).GetError()`: that is the `&&`
`GetError`, which moves the error, frames and all, instead of copying it.

@details Need a reminder? std::get on a variant
`std::get<T>(v)` returns a reference to the `T` that `v` holds, or throws `std::bad_variant_access` if `v` holds
another type. `std::get<1>(v)` asks by position instead.
@end

@nudge
Which standard function reads one alternative of a variant, and what does it do when the variant holds the other?

@nudge
`std::get` returns `T&&` only for a variant that is itself being given away. How do you mark `storage_` as one?

@mine

@seen Eight more pass: values come out, moved where they must be. `Fail` and `FRG_CHECK` are given (Step 6), and their tests pass now because they read the results with what this step wrote. `FRG_TRY` waits for `Context`, Step 15.

## Step 14 · Reading it like a pointer, and a fallback {quick sim=14} `T* operator->();   const T* operator->() const;   T& operator*() &;   const T& operator*() const &;   T&& operator*() &&;   T ValueOr(T fallback) const;`

`result->Member()` and `*result` read a checked `Result` the way a `std::optional` is read. `ValueOr(fallback)` gives
the value if there is one and the fallback otherwise, for a caller with an obvious default that does not care why
there is no value.

```
Result<std::string> r{std::string("frame.png")};
size_t n = r->size();                   // 9: the arrow reaches the string's members
std::string copy = *r;                  // "frame.png": a copy; r still holds its string
std::string moved = *std::move(r);      // "frame.png": moved out of r

const Result<int> ok{5};
const Result<int> bad{Error{ErrorCode::NotSupported, "nope"}};
int a = ok.ValueOr(99);                 // 5
int b = bad.ValueOr(99);                // 99: no value, so the fallback
```

**The contract.** Each arrow returns the address of what `Value()` returns, and each `*` what the matching `Value()`
returns. `ValueOr` gives the value, or, when there is none, the fallback.

@byhand
Q: A `ValueOr` that returns `Value()` without asking `HasValue()` first. What is `b`?
A: There is no `b`: `std::get` throws on `bad`, as in Step 13's first question, instead of giving 99.
Q: Inside `operator*() &&`, which `Value()` does a plain `Value()` call? How do you reach the `&&` one?
A: The `&` one: inside a member function, `*this` is a named object, even when the function was called on a temporary. `std::move(*this).Value()` reaches `Value() &&`.

**Also required.** `ValueOr` takes its fallback by value and returns by value, so a caller may pass a temporary,
`r.ValueOr(std::string("none"))`, and never gets back a reference to it after it has gone.

@nudge
None of these needs to read the variant. Which function already does, and what does it give back?

@nudge
`r->size()` needs a pointer. A pointer to what?

@mine

@seen Two more: a `Result` reads like a pointer to its value, and `ValueOr` gives the fallback when there is none.

## Step 15 · Names, frames and one line {think sim=15} `std::string_view NameOf(ErrorCode code) noexcept;   Error& Context(std::string what, std::source_location where = std::source_location::current()) &;   Error&& Context(std::string what, std::source_location where = std::source_location::current()) &&;   std::string ToString() const;`

Three things about an `Error`, in a new file, `frg/src/Core/Result.cpp`, inside `namespace FRG::Core`. `NameOf` gives
each `ErrorCode` its name as written (`"FileNotFound"`). `Context` adds a frame on the error's way up. `ToString` writes
the whole story, in Step 4's shape.

```
Error e{ErrorCode::FileNotFound, "a.frag"};     // made on line A
e.Context("loading a.frag");                    // a frame, added on line B
e.Context("building the material");             // a frame, added on line C
std::string text = e.ToString();                // three lines: see the table below
```

With A, B and C the three lines, and `traces.cpp` the name of the file these lines were run in:

| Line of `text` | Why it is there |
|---|---|
| `building the material  (traces.cpp:C)` | the frame added last comes first |
| `<- loading a.frag  (traces.cpp:B)` | then each earlier frame |
| `<- FileNotFound: a.frag  (traces.cpp:A)` | the error's own line comes last |

**The contract.** `Context` appends a frame (the text and the place) and returns the error. `ToString` is one line,
`CODE: DETAIL  (FILE:LINE)`, under the frames, the last added first, each line after the first starting `<- `.

Three more errors, each made on its own line D, E or F, with no frames:

| The error | Its `ToString()` |
|---|---|
| `Error{ErrorCode::FileNotFound, "a.frag"}` | `FileNotFound: a.frag  (traces.cpp:D)` |
| `Error{ErrorCode::VulkanCallFailed, "vkCreateBuffer(...)", VK_ERROR_OUT_OF_DEVICE_MEMORY}` | `VulkanCallFailed: vkCreateBuffer(...) -> VK_ERROR_OUT_OF_DEVICE_MEMORY  (traces.cpp:E)` |
| the same, with the `VkResult` -12345, which has no name | `VulkanCallFailed: vkSomething -> VkResult(-12345)  (traces.cpp:F)` |

`NameOf(ErrorCode::StepFailed)` is `"StepFailed"`. A number cast to `ErrorCode` that names no code gives `"Unknown"`.
No test makes an error whose `VkResult` has no name: a version that leaves the name blank passes every test
(`renders/mutations.out`, "15 tostring"), so only the third row holds it.

@byhand
Q: Four frames are added: "1", then "2", "3" and "4". Which text is on the first line, and which on the line before the error's own?
A: "4" first, and "1" just before the error's own line.
Q: `where.file_name()` gives the file as the compiler was told it, often a whole path. What does each line show instead, and why?
A: Only the file's name, `traces.cpp`: the path differs from one machine to the next, and the tests compare the whole text.
Q: Why does `Context` return the error, and not `void`?
A: So that it can sit inside a `return`: `return result.GetError().Context("loading a.frag");`, as `FRG_TRY` does.

**Also required.** `NameOf` is a `switch` with one `case` per code and no `default`, so that a compiler can warn when a
code is added and forgotten. MSVC 19.51 does, with warning C4062 (`enumerator 'E::B' in switch of enum 'E' is not
handled`), but only when that warning is switched on with `/w14062`. At `TestEngine.bat`'s `/W3`, and at `/W4`, it
says nothing (`renders/claims.out`). `"Unknown"` is returned after the `switch`. A `VkResult`'s name comes from
`NameOf(VkResult)` in Lesson 05's `Core/VkNames.hpp`, which gives an empty name for one it does not know. The default
arguments stay in the header: MSVC 19.51 refuses one written again on the definition (error C2572, `redefinition of
default argument`).

@details Need a reminder? std::filesystem::path and std::source_location
`std::filesystem::path(text).filename()` is the part after the last folder: `"src/Core/a.cpp"` gives `"a.cpp"`, and
`.string()` turns it back into text. A `std::source_location` has `file_name()` and `line()`.
@end

@nudge
Frames are added innermost first. In what order does a reader want them, and what does that say about the loop?

@nudge
Every line ends with a place written the same way. What small helper does that suggest?

@nudge
Counting down with an unsigned index, how do you visit every earlier frame without going below zero?

@mine

@seen Six more pass: the chain reads outermost first, the codes have names, and `FRG_TRY` can add its frame.

## Step 16 · Into the log {quick sim=16} `LogMessage& operator<<(LogMessage& message, const Error& error);   LogMessage& operator<<(LogMessage&& message, const Error& error);`

An error streams into a log message as its `ToString()`, every line of the chain, so Step 4's output reads as one
block. Two overloads, in `Result.cpp`.

```
Error e{ErrorCode::FileNotFound, "a.frag"};
e.Context("loading a.frag");
LogError() << LogCategory("Demo") << e << End();    // one record: Error, Demo, text e.ToString()
LogError() << e << End();                           // straight into the temporary: the && overload
```

**The contract.** Each overload streams `error.ToString()` into the message, once, and returns the message, so that
`<< End()` can follow.

**Also required.** Both overloads: in `LogError() << e`, the message is still the temporary `LogError()` made, which a
`LogMessage&` cannot take (MSVC 19.51: error C2678, `no operator found`, with the note `A non-const reference may only be bound to an lvalue`); after `<< LogCategory()` it is the reference that
`<<` returned. Lesson 05's log keeps a message's later lines under its first (Step 4's output). No test streams into a
temporary message: a version that gives it the detail alone passes every test (`renders/mutations.out`, "16 log").

@nudge
Lesson 05's `LogMessage` already streams a `std::string`. What does that `<<` give back?

@nudge
Inside the overload for a temporary, `message` has a name. What kind of object is it there?

@mine

@seen With Result and Error written, 20 of Result's 25 tests pass; the other five wait for Step 35. A good place to stop.

## Step 17 · Declaring options {think sim=17} `Arguments(std::string program, std::string description);   Arguments& AddFlag(std::string name, std::string help, bool defaultOn = false);   Arguments& SetRange(double min, double max);   the other 19 Add and Set functions`

The declaring half of the command line, in a new file, `frg/src/Core/Arguments.cpp`, inside `namespace FRG::Core`:

- the constructor, which keeps the program's name and description;
- the fifteen `Add` functions, each declaring one option;
- the six `Set` functions, each changing the option declared last.

Every option is one `ArgumentSpec` (in the header): its name, help, type, its default as text, and the rules on it.
Declaring only fills a spec in and appends it to the member `specs_`. Step 8 showed what the declarations are for.
Three parts: the declarations, a programmer's mistakes, the setters.

### Declaring

```
Arguments args("shadows", "Traced shadows");                        // no options yet
args.AddOption("frames", "How many frames", 1)                      // frames: Int32, default "1"
    .SetRange(1, 1000);                                             // frames: and its range, 1 to 1000
args.AddOption("out", "Where to write it", std::filesystem::path("frame.png"));
                                                                    // out: Path, default "frame.png"
args.AddFlag("own", "Plan from this GPU");                          // own: Flag, default "false"
args.SetShortName('o');                                             // own is -o: it was declared last
```

**The contract.** Each `Add` function appends one spec, its type fixed by which overload was called; each `Set`
function changes the spec declared last. Every one returns the builder, so calls chain.

The type comes from the default's C++ type, so the two cannot disagree, and the default is kept as text, as a person
would type it:

| Declared with | Its type | Its default, as text |
|---|---|---|
| `AddOption("i", "", 1)` | `Int32` | `"1"` |
| `int64_t{0}`, `uint32_t{0}`, `uint64_t{0}` | `Int64`, `UInt32`, `UInt64` | `"0"` |
| `0.1` (a `double`), `0.1f` (a `float`) | `Double`, `Float` | `"0.1"`: the shortest text that reads back as the same number |
| `false` | `Boolean` | `"false"` |
| `std::filesystem::path("a/b.png")` | `Path` | `"a/b.png"` |
| `"anyone"`, or `std::string("anyone")` | `Text` | `"anyone"` |
| `ArgumentType::UInt32` | `UInt32` | none: after a parse with nothing given, `Has` says false |
| `AddFlag("own", "...")`; `AddFlag("colour", "...", true)` | `Flag` | `"false"`; `"true"` |
| `AddList`; `AddPositional` | `List`; `Positional`, required | none |

@byhand
Q: `AddOption("scale", "", 0.1)`. Why keep the default as "0.1", and not as `std::to_string`'s "0.100000"?
A: The help prints the default as written, `(default: 0.1)`, and Step 20 reads it back with the same reader as a value typed by a user.
Q: Without the `const char*` overload, which overload would `AddOption("name", "...", "anyone")` call?
A: The `bool` one. A string literal becomes a pointer, and a pointer turns into a `bool` by a built-in conversion, which C++ prefers to the constructor that makes a `std::string` (checked with MSVC 19.51).

### A programmer's mistakes

Each is a bug in the program (Step 7), reported with `AssertionFailed(condition, message)` (Lesson 05, Step 18), and
the builder carries on unharmed: nothing is added or changed.

| The declaration | The message |
|---|---|
| `.AddFlag("x", "").AddFlag("x", "")` | `option x declared twice` (the first `x` is kept) |
| `.AddFlag("help", "")` | `option help is reserved for the help` |
| `Arguments("t", "").SetRequired()` | `SetRequired called before any option was declared` |
| `.AddOption("p", "", std::filesystem::path("a")).SetRange(0, 1)` | `SetRange on p, which is not a number` |
| `.AddOption("frames", "", 5000).SetRange(1, 1000)` | `the default 5000 of frames is outside its range, 1 to 1000` |
| `.AddFlag("a", "").SetShortName('h')` | `short name -h is reserved for the help` |
| two options given the letter `a` | `short name -a declared twice` |
| `.AddChoice("mode", "", {"fast", "slow"}, "medium")` | `the default medium of mode is not one of its choices` |

The six number types (`Int32`, `Int64`, `UInt32`, `UInt64`, `Float`, `Double`) take a range; a range's numbers and a
default checked against it are written as their shortest text.

@byhand
Q: `Arguments("t", "").SetRequired()`: after the assertion, `SetRequired` must still change some spec and return. Which spec, when none has been declared?
A: One of its own: a static scratch spec, cleared first. In a test the handler returns, so the function cannot stop at the assertion.
Q: Why call `AssertionFailed` after an `if`, rather than writing `FRG_ASSERT`?
A: The function must go on to return something harmless after the report, so the condition is tested by an `if` that can also skip the change. (`FRG_ASSERT(c, m)` only calls `AssertionFailed` when `c` is false.)

### The setters

Each changes the option declared last. `SetShortName` gives its letter, `SetRange` its range (both in the first
trace), and these four the rest:

```
Arguments args("t", "");
args.AddOption("level", "How much to log", 2)       // level: Int32, default "2"
    .SetEnvironment("T_LEVEL")                      // and the variable T_LEVEL to fall back on
    .SetValueName("n");                             // and the help's word, <n>
args.AddOption("seed", "A random seed", 1)          // seed: Int32, default "1"
    .SetRequired();                                 // seed: required, its default dropped
args.AddPositional("out", "Where to write")         // out: a positional, required
    .SetOptional();                                 // out: one that may be left out
```

@byhand
Q: `AddOption("seed", "", 1).SetRequired()`, parsed with nothing given. What comes back?
A: `--seed is required`: `SetRequired` drops the default, so nothing can stand in for the value. A version that keeps the default passes every test (`renders/mutations.out`, "17 declare: SetRequired keeps the default"), so only this question holds it.
Q: The default `0.1` of a `double` kept with `std::to_string`. What would the help say?
A: `(default: 0.100000)`. No test shows a `double` default's text (in the help or in `Describe`), so no test catches it (`renders/mutations.out`, "17 declare: a double default kept with std::to_string").

@details Need a reminder? std::to_chars
`std::to_chars(first, last, value)` writes `value` into the characters from `first`, stopping before `last`, and returns
where it stopped (`ptr`). Given a `double` and nothing else, it writes the shortest text that reads back as the same
number: `0.1`, not `0.100000`.
@end

@nudge
Every `Add` function does the same two things: check the name, append. What private helper does that suggest, and what does every `Set` function need from a second one?

@nudge
After an assertion whose handler returns, what can `Last` give back when `specs_` is empty?

@nudge
How do you write a `double` as the shortest text that reads back as itself? Look at `std::to_chars`.

@mine

@seen Nothing more passes yet: every one of these tests also calls `Parse` (Step 20), and three call `Help` (Step 22). The runner now names those instead of the constructor.

## Step 18 · Reading one value strictly {think sim=18} `a helper of your own: Result<ArgumentValue> ParseValue(spec, text, who)`

One function turns a word into a typed value: `ParseValue(spec, text, who)`, a helper of your own in an unnamed
namespace in `Arguments.cpp`. Every value is read by it, from the command line, an environment variable or a default,
so all three are read by the same rules. It returns an `ArgumentValue` (the header's variant, which holds only the
widest of each kind: `int64_t`, `uint64_t`, `double`), or an `InvalidArgument` error. `who` is how the error names the
source: `--frames` for the command line, `$FRG_FRAMES` for a variable.

No ordinary code can call a helper in an unnamed namespace, so this trace reaches it through `Parse` (Step 20). `Reason`
is a small function of the trace's own:

```
// The detail of the error a parse fails with, or "(it parsed)"
std::string Reason(const Arguments& args, std::vector<std::string> words)
{
    const Result<ParsedArguments> parsed = args.Parse(words);
    return parsed ? "(it parsed)" : parsed.GetError().Detail();
}
```

```
const auto args = Arguments("t", "").AddOption("frames", "", 1).SetRange(1, 1000);
std::string a = Reason(args, {"--frames", "3x"});
                                // --frames expects a whole number, got "3x"
std::string b = Reason(args, {"--frames", "5000000000"});
                                // --frames: 5000000000 is out of range for a 32-bit whole number
std::string c = Reason(args, {"--frames", "5000"});
                                // --frames must be from 1 to 1000, got 5000
```

**The contract.** The whole word or nothing, then the declared type's limits, then the range, last. Every failure is
returned as `Fail<ArgumentValue>(ErrorCode::InvalidArgument, ...)`, never logged: `Parse` logs the one error it returns.

Words that are read, each declared with a default of 0 of its type:

| Declared as | The word | The value |
|---|---|---|
| `Int32` | `-42` | -42 |
| `Int64` | `-9000000000` | -9000000000 |
| `UInt32` | `4000000000` | 4000000000 |
| `UInt64` | `18446744073709551615` | 18446744073709551615 |
| `Float`; `Double` | `0.1`; `2.5e3` | 0.1; 2500 |
| `Boolean` | `true`, `on`, `1`, `yes`; `false`, `off`, `0`, `no` | true; false |
| `Text` | `two words` | `"two words"` |
| `Choice` of none, stage, access | `stage` | `"stage"` |

And words that are refused, with the reason:

| Declared as | The word | The reason |
|---|---|---|
| `UInt32` | `-1` | `--u expects a whole number of 0 or more, got "-1"` |
| `UInt32` | `5000000000` | `--u: 5000000000 is out of range for a 32-bit whole number of 0 or more` |
| `Int32` | `99999999999999999999` | `--i: 99999999999999999999 is out of range for a 64-bit whole number` |
| `Double` | `fast` | `--d expects a number, got "fast"` |
| `Float` | `1e39`, and `-1e39` | `--f: 1e39 is out of range for a 32-bit number`, and the same for `-1e39` |
| `Boolean` | `maybe` | `--b expects true or false, got "maybe"` |
| `Choice` of none, stage, access | `stages` | `--mistake must be one of none, stage or access, got "stages"` |

A `Path` is the word as a `std::filesystem::path`; a `Positional` the word as it is. A `Flag` reaches here only from its
environment variable, and reads a `Boolean`'s words. A type not named here (a `List`, from its variable) is
`WHO expects a value, got "TEXT"`.

@byhand
Q: `std::from_chars` reads "3x" as 3, stops at the x, and reports success. A version that trusts that success: what does `--frames 3x` give?
A: 3 frames, and no error. Ask a second question too: did it stop at the end of the word?
Q: "5000000000" read straight into an `int`, and stored: what number is left?
A: 705032704: the bits that do not fit are dropped. Read into an `int64_t` first, it arrives whole, and a comparison with `int32_t`'s limits refuses it.
Q: A `Float`'s limit compared as `v > std::numeric_limits<float>::max()`. Which of 1e39 and -1e39 gets through?
A: -1e39, which is below the largest `float`. Compare `std::abs(v)`.
Q: `--frames -2`, with a range of 1 to 1000. Which message, and why not "expects a whole number"?
A: `--frames must be from 1 to 1000, got -2`. -2 is a whole number that fits in an `int`, so only the range refuses it.

@details Need a reminder? An unnamed namespace
`namespace { ... }` in a `.cpp` file holds what only that file may use: its names are seen nowhere else, so two files'
[[helpers]] of the same name never collide. Code outside the file, a test included, cannot call them.
@end

@details Need a reminder? std::from_chars
`std::from_chars(first, last, value)` reads a number from the characters `first` to `last` into `value`, and returns a
result with `ec` (`std::errc{}` when it read one) and `ptr` (where it stopped). It never throws, and it reads a number
written as a person writes one: no spaces, no leading `+`.
@end

@nudge
`std::from_chars` tells you where it stopped. Where must that be, for the word to be a number?

@nudge
Which C++ types are wide enough to read any whole number the six types can hold, before you check the declared one?

@nudge
"Not a number", "too big for its type", "outside its range": in what order must they be asked?

@mine

@seen Still 20: `ParseValue` is only called from `Parse`, Step 20.

## Step 19 · Describing a run {quick sim=19} `std::string Describe() const;`

`ParsedArguments::Describe` writes every value a run has as one command line that would repeat it. `Parse` logs it on
every successful run (Step 20), so the log records exactly what each run was given, defaults included.

```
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
```

```
const auto parsed = Shadows().Parse(std::vector<std::string>{"--own", "--out", "my shots/a.png"});
std::string line = parsed->Describe();
                // --out="my shots/a.png" --frames=1 --own --mistake=none
```

**The contract.** Every option with a value, in declaration order, as `--name=value`. A flag as `--name`, or
`--no-name` when off though declared on; a list once per value. Then the positionals; a value with a space quoted.

Two more:

| Declared | Given | `Describe()` |
|---|---|---|
| `AddFlag("colour", "", true)`, `AddOption("scale", "", 0.5)`, `AddList("define", "")`, `AddOption("seed", "", ArgumentType::UInt32)`, `AddPositional("scene", "")` | `--no-colour --define A --define=B "my scene.gltf"` | `--no-colour --scale=0.5 --define=A --define=B "my scene.gltf"` |
| `AddFlag("quiet", "")`, `AddFlag("colour", "", true)` | nothing | `--colour` |

`seed` has no value, so it is left out. `0.5` is written as its shortest text, as in Step 17, not as `0.500000`. No
test describes a `double` or a flag turned off: a version that writes `0.500000`, or one that leaves `--no-colour` out,
passes every test (`renders/mutations.out`, "19 describe"), so only this table holds them.

**Also required.** The line parses back to the same values: `--out=my shots/a.png --frames=1 --own --mistake=none`
given as four words describes itself the same way.

@nudge
`values_` is a map from names to values. Which list gives the declaration order?

@nudge
A value is a variant of seven types. How do you ask which one it holds without throwing? (`std::get_if`.)

@mine

@seen Still 20: every test of `Describe` parses first.

## Step 20 · Parsing {think sim=20} `Result<ParsedArguments> Parse(int argc, const char* const* argv) const;   Result<ParsedArguments> Parse(std::span<const std::string> arguments) const;`

`Parse(words)` reads a command line against the declarations: words from a test or a launcher. `Parse(argc, argv)`
takes `main`'s arguments, skips `argv[0]` (the path the program was started by), and hands the rest to the other. The
result holds a value for every option that has one (given, from its variable, or its default) and the positionals;
or it is an `InvalidArgument` error naming the first mistake, logged once. A successful parse logs one Info line: the
program's name, a space, and `Describe()`.

```
const auto args = Shadows();
std::string a = Reason(args, {"--frames", "3", "-o", "shots/a.png"});  // (it parsed)
std::string b = Reason(args, {"--outt", "a.png"});      // unknown option --outt (did you mean --out?)
std::string c = Reason(args, {"--out"});                // --out expects a value
std::string d = Reason(args, {"--frames", "banana", "-h"});
                                                        // (it parsed): the help was asked for
```

**The contract.** `--help` or `-h` before any `--`: the help was asked for, and nothing else is checked. Otherwise
each word is read in turn, then each option not given is filled; the first mistake ends the parse.

### Values, flags and letters

| The words, given to `Shadows()` | What `Parse` gives |
|---|---|
| `--frames=7 --out=b.png` | frames 7: a value joined with `=` is split off at the first `=` |
| `--frames -2` | `--frames must be from 1 to 1000, got -2`: a value option takes the next word, whatever it looks like |
| `-wv` | `own` and `verbose` on: a dash and letters is a group of short names |
| `--own=yes` | `--own takes no value` |
| `-o a.png --out b.png` | `--out given more than once` |
| `-wo` | `--out expects a value`: `o` needs a word after it, and there is none |
| `AddFlag("validation", "", true)`, then `--no-validation` | `validation` off |

A letter that takes a value may only come last in its group, and a dash followed by a digit is a value, not letters.
No test gives a value letter in the middle of a group, or a word such as `-5` where an option could start. Versions
that get those wrong pass every test (`renders/mutations.out`, "20 parse"), so this sentence and the `-5` row below
hold them.

### Unknown names

| The words, given to `Shadows()` | What `Parse` gives |
|---|---|
| `-x` | `unknown option -x` |
| `--frame 2` | `unknown option --frame (did you mean --frames?)` |
| `--fxxmes 2` | `unknown option --fxxmes (did you mean --frames?)` |
| `--fxxxes 2` | `unknown option --fxxxes` |
| `--zebra` | `unknown option --zebra` |

The suggestion is the declared long name nearest by *edit distance*: the number of single letters that must be
inserted, deleted or replaced to turn one word into the other. Only a name two or fewer away is suggested. On a tie
the first declared is suggested. Positionals are never found or suggested by name: a positional `frames`, and the
word `--framez`, give `unknown option --framez`.

### Positionals, `--`, lists and required options

| Declared | The words | What `Parse` gives |
|---|---|---|
| `AddPositional("input", "").AddPositional("output", "").SetOptional()` | `in.png` | `input` is `"in.png"`; `output` has no value |
| the same | nothing | `missing <input>` |
| the same | `a b c` | `unexpected argument "c"` |
| the same | `-- --odd-name.png` | `input` is `"--odd-name.png"`: after `--`, every word is a positional |
| `AddPositional("offset", "")` | `-5` | `offset` is `"-5"`: a dash and a digit is not a group of letters |
| `AddList("define", "...")` | `--define SHADOWS --define=SAMPLES=4` | `GetList` gives `SHADOWS`, `SAMPLES=4`: a list appends |
| `AddOption("scene", "...", ArgumentType::Path).SetRequired()` | nothing | `--scene is required` |

### What was not given

Every option the words did not give takes its environment variable, if it has one that is set and not empty, then its
default (Step 8's order). `frames` here is declared `AddOption("frames", "Frames", 1).SetEnvironment("FRG_TEST_FRAMES")`,
and `validate` is `AddFlag("validate", "Validation").SetEnvironment("FRG_TEST_VALIDATE")`:

| The variable | The words | What `Parse` gives |
|---|---|---|
| `FRG_TEST_FRAMES` not set | nothing | frames 1 |
| `FRG_TEST_FRAMES=12` | nothing | frames 12, and `WasGiven("frames")` false |
| `FRG_TEST_FRAMES=12` | `--frames 3` | frames 3 |
| `FRG_TEST_FRAMES=` (set, but empty) | nothing | frames 1 |
| `FRG_TEST_FRAMES=x` | nothing | `$FRG_TEST_FRAMES expects a whole number, got "x"` |
| `FRG_TEST_VALIDATE=1` | nothing; then `--no-validate` | `validate` on; then off |
| `FRG_TEST_VALIDATE=maybe` | nothing | `$FRG_TEST_VALIDATE expects true or false, got "maybe"` |

{os|A variable is set but empty only when a parent process hands it down so: a Command Prompt's `set FRG_TEST_FRAMES=` removes it, and so does `_putenv_s` with `""`, which the tests set their variables with (`renders/claims.out`).|A variable is easily set but empty in a Linux shell: `FRG_TEST_FRAMES= ./program` starts the program so. The tests never do: they remove a variable with `unsetenv`, as Windows removes one that is set to nothing.} So no
test holds the empty row: a version that reads an empty variable as a value passes every test (`renders/mutations.out`,
"environment: set but empty read as a value"), and only this row holds it.

@byhand
Q: `Arguments("t", "").AddPositional("file", "")` given `-- -h`. Was the help asked for?
A: No. After `--` every word is a positional: this is the file named `-h`.
Q: What is the edit distance from `--outt` to `--out`, and from `--fxxmes` to `--frames`?
A: 1, one letter deleted; 2, two letters replaced.
Q: A version that suggests a name up to three edits away. What does `--fxxxes 2` give?
A: `unknown option --fxxxes (did you mean --frames?)`. Three letters away the guess is usually wrong, and a wrong suggestion is worse than none.
Q: Why may only a list be given twice?
A: For anything else, which of the two values was meant would be a guess.
Q: `Parse(3, argv)` with `argv` holding `C:\Apps\shadows.exe`, `--frames`, `4`. What are the positionals?
A: None. `argv[0]` is not an argument; frames is 4.

**Also required.** A value from a variable is not "given": `WasGiven` means typed on this command line.
A mistake is logged in the class's category, `Arguments`, as Step 6's rule says.

@details Need a reminder? std::span
`std::span<const std::string>` is a [[view]] of strings that live elsewhere: a pointer and a count, which a `std::vector`
turns into without copying. `words[i]` and `words.size()` work as on the vector.
@end

@nudge
`--frames banana -h` must still give the help. When must you look for `-h`: before the walk, or during it?

@nudge
A word starting with a dash can be a long option, a group of letters, `--`, or a value such as `-5`. What tells them apart?

@nudge
Edit distance is a table of single-letter changes. Each row needs only the row above it: what do you keep from the row above as you go left to right?

@mine

@seen Six more pass. The tests that read values wait for `Get`, Step 21.

## Step 21 · Reading the values {quick sim=21} `template <> int ParsedArguments::Get<int>(std::string_view name) const;   the eight other Get specialisations   std::vector<std::string> GetList(std::string_view name) const;   bool Has(std::string_view name) const;   bool WasGiven(std::string_view name) const;`

The app reads what was parsed. `Get<T>(name)` returns an option's value as the type it was declared with, for the nine
types the header lists. `GetList` returns a list's values, in order. `Has` says whether there is a value at all, and
`WasGiven` whether the user typed it.

```
const auto parsed = Shadows().Parse(std::vector<std::string>{"--frames", "4"});
int frames = parsed->Get<int>("frames");                        // 4
auto out = parsed->Get<std::filesystem::path>("out");           // "frame.png", the default
bool typed = parsed->WasGiven("out");                           // false: not on the command line
bool has = parsed->Has("out");                                  // true: it has a value all the same
int wrong = parsed->Get<int>("out");                            // a bug: "out is declared as a path,
                                                                // not int", then 0
```

**The contract.** Each `Get<T>` reads only the declared types `T` stands for, converting the stored value to `T`. An
undeclared name, the wrong type, or no value is the program's bug: an assertion, then a zero value.

| `T` | The declared types it reads |
|---|---|
| `std::string` | `Text`, `Choice`, `Positional` |
| `std::filesystem::path` | `Path` |
| `bool` | `Flag`, `Boolean` |
| `int`, `int64_t`, `uint32_t`, `uint64_t`, `float`, `double` | `Int32`, `Int64`, `UInt32`, `UInt64`, `Float`, `Double`, each its own |

| The mistake | The message |
|---|---|
| `Get<int>("nothing")`, never declared | `there is no option named nothing`, once |
| `Get<uint32_t>("seed")`, declared with no default and not given | `seed has no value: check Has first` |
| `GetList("frames")` | `frames is declared as int, not a list` |

The types in words, for the messages: `a path`, `text`, `a choice`, `a flag`, `a boolean`, `a list`, `a positional`, or
the number type's C++ name; `T` by its C++ name.

**Also required.** Each specialisation starts `template <>` and lives in `Arguments.cpp`. The header's own `Get<T>`
refuses to compile for any other `T`, with a message listing the nine. `Get<std::vector<int>>` stops with "Get
supports std::string, std::filesystem::path, bool, int, ...", MSVC 19.51's error C2338. The tests count every
assertion, so an undeclared name is reported once, by the one private `Find` every reader calls. A list given nothing
is an empty list.

@nudge
Nine specialisations each find the option, check it, and read it. Which parts can a helper do for all nine?

@nudge
`ArgumentValue` holds an `int64_t` for every signed whole number. What must `Get<int>` do to it?

@mine

@seen Eleven more: the rest of the parser's tests, which read the values they parsed.

## Step 22 · The help, and a program's one line {think sim=22} `std::string_view ValueNameOf(ArgumentType type) noexcept;   std::string Help() const;   ParsedArguments ParseOrExit(int argc, const char* const* argv) const;`

`Help` generates the `--help` text from the declarations: a title line, a usage line, then a row per positional and per
option, in two columns, wrapped at 80 characters. Step 8's help is its first example. `ValueNameOf(type)` gives the
word in a row's `<...>` when the option has no value name of its own. `ParseOrExit` is the one line a small program's
`main` writes. One more help:

```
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
```

@figure help

**The contract.** Each row is a left column (the names, the value name) and a description. Descriptions start two past
the widest left column of at most 28 (a wider one gets a line of its own), wrapped word by word, at most 80 characters
a line.

What each declaration adds to its row, from two of the tests' helps:

| Declared | Its row |
|---|---|
| `AddOption("seed", "A random seed", ArgumentType::UInt32).SetRequired()` | `      --seed <number>     A random seed (required)`, and the usage line gains ` --seed <number>` |
| `AddPositional("scene", "The scene to load")` | under `Arguments:`, `  <scene>                 The scene to load`; the usage line ends ` <scene>` |
| `AddChoice("mistake", "A planted mistake", {"none", "stage"}, "none")` | `      --mistake <choice>  A planted mistake: none or stage (default: none)` |
| `AddOption("frames", "How many frames", 1).SetRange(1, 1000)` | `      --frames <number>   How many frames, 1 to 1000 (default: 1)` |
| `AddFlag("own", "Plan from this GPU")` | `      --own               Plan from this GPU` |
| `AddFlag("colour", "Use colour", true)` | `      --[no-]colour     Use colour (default: on)` |
| `AddOption("name", "Who to greet", std::string("anyone")).SetValueName("who")` | `      --name <who>      Who to greet (default: anyone)` |
| `AddList("define", "A preprocessor define")` | `      --define <text>   A preprocessor define (repeatable)` |
| `AddOption("level", "How much to log", 2).SetEnvironment("T_LEVEL")` | `      --level <number>  How much to log (default: 2) (or $T_LEVEL)` |

The first help's title is `shadows — Traced shadows` (an em dash with a space each side), and its usage line
`Usage: shadows [options] --seed <number> <scene>`; with an empty description the title is the program's name alone.
A row with a short name starts `  -o, `, one without four spaces in its place, so the long names line up. The value
names: `path`, `true|false` for a `Boolean`, `choice`, `number` for the six number types, `text` for the rest.

@byhand
Q: In the trace, the left columns are 23 and 40 characters wide. After how many characters do the descriptions start?
A: 25: two past 23, the widest of at most 28. The 40-wide one gets a line of its own, and its description starts at 25 on the next line.
Q: A flag declared off by default: what does its row say about its default?
A: Nothing: `      --own               Plan from this GPU`.
Q: Why is the last row always `  -h, --help`?
A: `Parse` always answers `-h` and `--help` (Step 20), so the help always lists it: `Show this help and exit`.

**Also required.** `ParseOrExit`: a failed parse ends the program with `std::exit(1)` (`Parse` has logged why); a help
request writes `Help()` to `std::cout` and ends it with `std::exit(0)`; otherwise the parsed arguments are moved out.
No test can run it, because it ends the program; Step 8's runs show it: exit 0 after `--help`, exit 1 after each
mistake. (The Framework module, [Lesson 37](lesson:37), calls `Parse` and `Help` itself, because a refused command line
ends an app with exit code 2.)

@nudge
Where the descriptions start depends on every row. What must you build before you write the first row?

@nudge
Before each word, what tells you it would pass 80 characters?

@mine

@seen The three help tests pass, and with them all 20 of the command line's. A good place to stop.

## Step 23 · What the loader offers {quick sim=23} `std::vector<std::string> EnumerateInstanceExtensions(const char* layerName = nullptr);   std::vector<std::string> EnumerateInstanceLayers();`

The two lists Lesson 05's `PlanExtensions` and `PlanLayers` compare a request with (Lesson 05, Step 10): the instance
extensions on offer, and the layers. Both go in your `frg/src/Devices/Extensions.cpp` from Lesson 05. Given a layer's
name, `EnumerateInstanceExtensions` lists that layer's own extensions instead.

Vulkan's pattern for every list: the caller owns the memory, so it asks twice. The first call, with no array, writes
how many there are; the second fills an array of that size and writes how many it really filled.

```
std::vector<std::string> loaders = EnumerateInstanceExtensions();   // 15 names here, as the loader lists them
std::vector<std::string> layers = EnumerateInstanceLayers();        // 9: the Vulkan SDK's, among them
                                                                    //    VK_LAYER_KHRONOS_validation
std::vector<std::string> own = EnumerateInstanceExtensions("VK_LAYER_KHRONOS_validation");
                                                                    // 4, VK_EXT_validation_features among
                                                                    //    them, which loaders does not hold
```

@linux
On Linux, `loaders` holds 19 names here, and `layers` one: `VK_LAYER_KHRONOS_validation`.
@end

**The contract.** Every name, in Vulkan's order, from the first `count` entries the second call filled. The layer's
name, or null for the loader, goes to both calls. When Vulkan cannot answer, the list is empty.

Two more: a layer that does not exist makes the first call return `VK_ERROR_LAYER_NOT_PRESENT`, so its list is empty.
And an array of two, too short, comes back `VK_INCOMPLETE` (5, positive: Step 5), with both entries filled.

**Also required.** After the first call, anything but `VK_SUCCESS` means the count cannot be trusted, so nothing is
sized by it; after the second, only a negative result does. The default argument `= nullptr` stays in the header
(Step 15).

@nudge
`vkEnumerateInstanceExtensionProperties` takes the layer's name as its first argument. What does null ask?

@nudge
After the second call, which entries of the array hold a name?

@mine

@seen One more: your extension list is the loader's, name for name, and your layer list has as many as the loader's.

## Step 24 · The messenger's callback and the deleters {think sim=24} `void operator()(VkInstance handle) const noexcept;   void operator()(VkDebugUtilsMessengerEXT handle) const noexcept;`

Three things `Instance::Create` (Step 25) will need, in your `frg/src/Devices/Instance.cpp` from Lesson 05. The
messenger's callback, the function the validation layer calls with each message (Step 9). And the two deleters
`UniqueHandle` calls (Lesson 01, Step 3: a deleter is how a wrapper is told what "destroy" means): `InstanceDeleter`
for the instance, `MessengerDeleter` for the messenger. The file also gets its log category,
`FRG_LOG_CATEGORY_FILE(Instance)` (Lesson 05, Step 5), so that `Create`'s lines read as `Instance`.

The layer calls the callback directly, through a function pointer, so it is a plain function that captures nothing.
A *calling convention* is the agreement between a caller and a function on how arguments and the result are passed;
Vulkan names its own with two macros, so the callback is declared `VKAPI_ATTR VkBool32 VKAPI_CALL`. {os||On Linux both macros are empty, and written all the same: the same line then compiles on Windows.} On Windows
`VKAPI_ATTR` is empty and `VKAPI_CALL` is `__stdcall` (`vk_platform.h`). Built for 64 bits, as here, a callback declared
without the macros compiles too; built for 32 bits, MSVC 19.51 refuses it (error C2440, `cannot convert from 'VkBool32
(__cdecl *)(...)' to 'PFN_vkDebugUtilsMessengerCallbackEXT'`, `renders/claims.out`).

The callback's last argument, `pUserData`, is what FRG chose (Step 9): the address of your `DebugCallback`, or null.
`Create` calls these, so this trace shows them once Step 25 is written too. The last function the trace calls is
the tests' own (`Test10Creation.cpp`). It asks the instance's GPU for a device with a queue priority of 2, where 0 to
1 is allowed. The validation layer always reports it (`VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383`).

```
int heard = 0;
auto made = InstanceBuilder().SetValidation(true)
                .SetDebugCallback([&](MessageSeverity, const char*) { ++heard; }).Build();
uint64_t counted = ValidationErrorsOnThisThread();  // the log's count of the layer's errors so far
MakeOneValidationError(made->Handle());             // the tests' helper: a queue priority of 2
                                                    // heard is 1 or more: your callback had it
                                                    // the log's count has not moved
```

**The contract.** With user data, the callback calls the `DebugCallback` it points at; without, `LogValidationMessage`
with `LogLevelFor` of the severity (Lesson 05, Step 17). Never both; it returns `VK_FALSE`. Each deleter destroys its handle, if any.

`LogValidationMessage` logs the message in the category Validation, and counts the errors on this thread.

Two more. Without a callback, the same mistake reaches the log as an Error record in the category Validation, naming
`00383`, and `ValidationErrorsOnThisThread()` rises. And an instance made with validation and destroyed reports no
error: the messenger is gone before its instance.

@byhand
Q: The callback is handed data whose `pMessage` is null. What does it pass on?
A: `""`. The registry marks `pMessage` optional (`vk.xml`, 1.4.357), and a null pointer handed on as text would crash.
Q: `InstanceDeleter` needs only the handle. Why does `MessengerDeleter` carry its instance, `owner`?
A: `vkDestroyDebugUtilsMessengerEXT` belongs to an extension: it is asked for by name from that instance, with `vkGetInstanceProcAddr(owner, ...)`, and called with it. This machine's loader, {os|`vulkan-1.dll`|`libvulkan.so.1`}, exports neither messenger function (`renders/make.out`).
Q: An empty `UniqueHandle` holds a default-made `MessengerDeleter`. What must its call do?
A: Nothing: there is no handle and no owner. A null instance is not a valid one to destroy a messenger of.

**Also required.** Severity: the error bit gives `MessageSeverity::Error`, then the warning bit `Warning`, the info bit
`Info`, anything else `Verbose`, so an error reaches the log as an error, where it is counted. `VK_FALSE`, because the
specification says "The application should always return VK_FALSE" (what `VK_TRUE` does is up to the layer: Step 5).

@details Need a reminder? Turning the user data back into your callback
`pUserData` arrives as `void*`. `static_cast<DebugCallback*>(user)` gives back the pointer `Create` stored, and
`(*callback)(severity, message)` calls the `std::function` it points at.
@end

@nudge
What is in `pUserData`, and what does null mean there?

@nudge
`vkGetInstanceProcAddr` returns a generic function pointer. How do you call it as `vkDestroyDebugUtilsMessengerEXT`?

@mine

@seen Still 41: these are called by `Create`, the next step.

## Step 25 · Creating the instance {think sim=25} `static Core::Result<Instance> Create(const InstanceDesc& desc);   Result<Instance> Build() const;`

`Instance::Create` turns an `InstanceDesc` (Lesson 05's description, which `InstanceBuilder` fills) into a working
instance:

- at a version the loader can give;
- with every required extension and layer;
- when validating, with the two messengers of Step 9.

When it cannot, the error says what stopped it, logged once (Step 6). On success it logs one
Info line saying what it got. `InstanceBuilder::Build` is `Create` with the builder's description.

```
auto made = InstanceBuilder().SetValidation(true).Build();
                // the log: "Instance created: Vulkan 1.4, 1 extension, validation on"
```

**The contract.** The version is the lower of the loader's and the desired one, without patch; the names are planned,
layers first; a required one missing stops it, every one named. Validating needs both names in the plans.

| Asked for | What `Create` gives |
|---|---|
| desired 1.2, minimum 1.3 | `InvalidArgument`: `the desired Vulkan 1.2 is below the minimum 1.3` |
| desired 9.9, minimum 9.9 | `LoaderTooOld`: `the loader offers Vulkan 1.4; at least 9.9 is required` |
| two required extensions that do not exist | `ExtensionMissing`: `required instance extensions missing: VK_FRG_no_such_extension, VK_FRG_nor_this_one` |
| a required layer and a required extension, neither there | `LayerMissing`: `required layers missing: VK_LAYER_FRG_no_such_layer` |
| an optional layer and an optional extension, neither there | an instance; `HasExtension` says false for the extension |
| validation, and `VK_EXT_validation_features` optional | an instance with it enabled: the validation layer offers it (Step 23) |
| the same without validation | an instance without it: the loader does not offer it |
| no validation | `Instance created: Vulkan 1.4, 0 extensions, validation off` |
| validation, with the layer hidden from the loader | `Instance created: Vulkan 1.4, 1 extension, validation off` |

The layer is hidden by setting `VK_LOADER_LAYERS_DISABLE=VK_LAYER_KHRONOS_validation`, as one of the tests does. The
1.4.357 loader's documentation gives it to loaders "built with version 1.3.234 of the Vulkan headers and later" (its
table of environment variables, `LoaderInterfaceArchitecture.md`, and "Disable Layers" in `LoaderDebugging.md`); this
machine's is 1.4.357. Each failure is one Error
record, in the category `Instance`.

@byhand
Q: Desired 1.2, minimum 1.3. Why `InvalidArgument`, and not `LoaderTooOld`?
A: The loader is not to blame: the caller's own two settings disagree. So that is checked first, before the loader is asked.
Q: A missing layer and a missing extension together: why is the layer the one named?
A: The extensions a missing layer would have brought are missing with it, so the layer is the cause.
Q: With the layer hidden, a version that takes "validating" from the request alone. What does its Info line say?
A: `validation on`, while nothing is checked. The loader itself offers `VK_EXT_debug_utils`, so the messenger is made without complaint, and no layer ever calls it.
Q: A device that was never destroyed is reported inside `vkDestroyInstance`. Which messenger hears it?
A: Only the one chained into the instance's `pNext`, because the lasting one was destroyed just before (`messenger_` is declared after `instance_`: Step 9's figure).

**Also required.**

- The instance's `pNext`: your structures in your order (`LinkExtensionStructs`, Lesson 06, Step 14), then the messenger's create info.
- Your callback's heap copy exists before `vkCreateInstance`: the chained messenger can call it during that call.
- A negative `vkCreateInstance` or `vkCreateDebugUtilsMessengerEXT` is `VulkanCallFailed`, naming the call.
- The Info line says `extension` for 1, and `extensions` otherwise.


@details Need a reminder? ApiVersion
Lesson 05's `ApiVersion` holds a major, minor and patch. `ApiVersion::FromPacked(v)` unpacks Vulkan's `uint32_t`,
`Packed()` packs it again, `WithoutPatch()` returns a copy with the patch 0 (Lesson 05, Step 8), and `<` compares two
(Step 9).
@end

@nudge
The loader's version comes from a function a 1.0 loader does not have. How do you ask for it without linking to it?

@nudge
The extensions on offer depend on which layers are enabled. Which plan must come first?

@nudge
After `vkCreateInstance` succeeds, every way out of `Create` must destroy the instance. What does that with no cleanup code at all?

@mine

@seen Four more pass: the ways creation can stop, and a clean create and destroy. The others need the instance's accessors, next.

## Step 26 · What the instance can tell you {quick sim=26} `VkInstance Handle() const noexcept;   ApiVersion NegotiatedVersion() const noexcept;   bool HasExtension(const std::string& name) const noexcept;   std::vector<VkPhysicalDevice> EnumeratePhysicalDevices() const;`

Four accessors: the instance's handle, the version it negotiated, whether an extension was enabled, and the GPUs Vulkan
sees through this instance. The first three report what `Create` recorded; the fourth asks Vulkan each time, as the
header promises, so nothing kept can go stale.

```
auto made = InstanceBuilder().SetValidation(true).AddOptionalExtension("VK_FRG_no_such_extension").Build();
const Instance& instance = *made;
VkInstance handle = instance.Handle();                          // not VK_NULL_HANDLE
ApiVersion version = instance.NegotiatedVersion();              // 1.4
bool a = instance.HasExtension("VK_EXT_debug_utils");           // true: validation is on
bool b = instance.HasExtension("VK_FRG_no_such_extension");     // false: optional, and not there
std::vector<VkPhysicalDevice> gpus = instance.EnumeratePhysicalDevices();
                                                                // 1 here: lavapipe
```

**The contract.** `Handle`, `NegotiatedVersion` and `HasExtension` read what `Create` recorded. `EnumeratePhysicalDevices`
is Step 23's two calls, for physical devices, with the same rule on what they return.

**Also required.** The list is resized to the count the second call wrote, which can be fewer than the first said. On
this machine the two counts never differ, so no test here catches a list left at the first count
(`renders/mutations.out`); elsewhere it could end in null handles.

@nudge
`instance_` is a `UniqueHandle` (Lesson 01). What gives its handle?

@mine

@seen Eight more: validation messages reach the log or your callback, even after the instance has moved twice, and an extension the validation layer offers is enabled with it. The instance is done.

## Step 27 · Describing a GPU {think sim=27} `DeviceDescription DescribePhysicalDevice(VkPhysicalDevice device, VkSurfaceKHR surface);`

Lesson 06 judged GPUs by `DeviceDescription`s its tests filled in by hand (Lesson 06, Step 10). This fills one from
Vulkan for a real GPU, in your `frg/src/Devices/PhysicalDevice.cpp`:

- the handle, the name, the type, the Vulkan version;
- the subgroup size and operations, the device-local memory;
- every extension;
- every queue family with what it can do.

With a surface (the window as Vulkan sees it, Lesson 36), each family also says whether it can present to
it. Here `instance` is made as in Step 25, and `gpu` is its one GPU.

```
DeviceDescription d = DescribePhysicalDevice(gpu, VK_NULL_HANDLE);      // no surface
// d.name:              "llvmpipe (LLVM 21.1.7, 256 bits)"
// d.type:              DeviceType::Cpu
// d.apiVersion:        1.4.318
// d.subgroupSize:      8
// d.extensions:        156 names
// d.queueFamilies:     one, with graphics, compute and transfer, 1 queue, and present false
```

@linux
On Linux, `d.extensions` holds 185 names here, and the one queue family has 2 queues.
@end

**The contract.** Each field is one answer of four Vulkan queries (the properties, the memory, the extensions, the
queue families), in FRG's words. Present is `false` when there is no surface.

A *memory heap* is one pool of memory a GPU can reach (its own memory, or the computer's); the memory types of Lesson
11, Step 5 each take their memory from a heap. Here, `d.deviceLocalBytes` is 33190932480: the size of the one heap,
which has the device-local bit.
The subgroup size and operations are not in the basic properties: they come from a `VkPhysicalDeviceSubgroupProperties`
chained onto `vkGetPhysicalDeviceProperties2`'s `pNext`, the chain of Lesson 06, Step 5 used for reading.
`SubgroupOps::FromMask` (Lesson 06, Step 8) takes the mask as it is, because Lesson 06's `SubgroupOp` values are
Vulkan's own bits (Lesson 06, Step 4).

@byhand
Q: A family that can do graphics, but whose transfer bit is not set. Can it copy?
A: Yes. The specification says a queue that supports graphics or compute allows every transfer command, and that reporting the transfer bit for such a family is optional. So `transfer` is any of the three bits. Here the one family sets all three, so no test can tell the difference.
Q: No surface is given. What is each family's `present`?
A: `false`: there is nothing to present to.

**Also required.** The type: `DiscreteGpu`, `IntegratedGpu`, `VirtualGpu`, `Cpu`, or else `Other`. Every list is read
with Step 23's two calls, and the families in their order: a family's index is its place in the list, which
selection reports back.

@nudge
Which query has a `pNext` for the subgroup properties: `vkGetPhysicalDeviceProperties`, or its `2` form?

@nudge
How many heaps can have the device-local bit, and what do you do with each one's size?

@mine

@seen One more: the description you build is what Vulkan reports for this GPU.

## Step 28 · The device's deleter and accessors {quick sim=28} `void operator()(VkDevice handle) const noexcept;   VkDevice Handle() const noexcept;   VkPhysicalDevice PhysicalHandle() const noexcept;   const Queue& GraphicsQueue() const noexcept;   const DeviceFeatures& EnabledFeatures() const noexcept;   const VkPhysicalDeviceProperties& Properties() const noexcept;`

The plumbing of a `Device`, in your `frg/src/Devices/Device.cpp` from Lesson 06: the deleter `UniqueHandle` calls to
destroy the `VkDevice`, and five accessors for what `Device::Create` (Step 31) keeps. The file also gets
`FRG_LOG_CATEGORY_FILE(Device)`. `instance` is made as in Step 25:

```
{
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    VkDevice handle = device->Handle();                         // not VK_NULL_HANDLE
    VkPhysicalDevice gpu = device->PhysicalHandle();            // the instance's one GPU
    const Queue& queue = device->GraphicsQueue();               // queue 0 of family 0
    std::string name = device->Properties().deviceName;         // "llvmpipe (LLVM 21.1.7, 256 bits)"
    bool on = device->EnabledFeatures().dynamicRendering;       // true: on by default
}                                                               // the device, then the instance, destroyed:
                                                                // the layer reports nothing
```

**The contract.** `DeviceDeleter` destroys the device if there is one. Each accessor returns what `Create` kept; the
queue, the features and the properties by `const` reference.

**Also required.** References, because those three live as long as the device: the properties structure alone is 824
bytes here, copied every time a limit is read otherwise. A device never destroyed would be reported as its instance
goes (`VUID-vkDestroyInstance-instance-00629`).

@mine

@seen Still 54: every device test but one waits for `DeviceBuilder::Build` (Step 32); that one, on `Device::Create`, passes at Step 31.

## Step 29 · What the GPU has, and what is missing {think sim=29} `helpers of your own: QuerySupported(gpu, version), Lacking(want, have)`

Two [[helpers]] for `Device::Create`, in an unnamed namespace in `Device.cpp`. `QuerySupported(gpu, version)` asks the GPU
which features it has, as the three structures that gather a Vulkan version's features, held in a small struct of your
own, `Supported`. `Lacking(want, have)` compares a `DeviceFeatures` request with that answer and names every feature
asked for that the GPU lacks, as one text (`"shaderFloat16, multiview"`), empty when nothing is missing.

The query, by hand, for one of the three structures, on `gpu`, the instance's one GPU (Step 26):

```
VkPhysicalDeviceVulkan12Features v12{};
v12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;     // says what it is
VkPhysicalDeviceFeatures2 features2{};
features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
features2.pNext = &v12;                                                 // v12 chained behind it
vkGetPhysicalDeviceFeatures2(gpu, &features2);                          // the driver fills both
// v12.timelineSemaphore: VK_TRUE        v12.bufferDeviceAddressCaptureReplay: VK_FALSE
```

**The contract.** `QuerySupported` chains each structure its gate allows (Lesson 06, Step 13) and fills them with one
`vkGetPhysicalDeviceFeatures2`. `Lacking` names each feature asked and not had, in FRG's words, with `", "` between.

| `DeviceFeatures` asks | Had when the GPU's answer has |
|---|---|
| `dynamicRendering`, `synchronization2`, `shaderDemoteToHelperInvocation` | the 1.3 fields of the same names |
| `timelineSemaphores` | the 1.2 field `timelineSemaphore` |
| `bufferDeviceAddress`, `shaderFloat16` | the 1.2 fields of the same names |
| `multiview` | the 1.1 field `multiview` |
| `viewportIndexFromVertex` | both 1.2 fields `shaderOutputViewportIndex` and `shaderOutputLayer` |
| `descriptorIndexing` | all seven 1.2 fields `descriptorIndexing`, `runtimeDescriptorArray`, `descriptorBindingPartiallyBound`, `descriptorBindingSampledImageUpdateAfterBind`, `descriptorBindingUpdateUnusedWhilePending`, `descriptorBindingVariableDescriptorCount`, `shaderSampledImageArrayNonUniformIndexing` |

This GPU has every one of them, and a device asking for all of them is made with no validation error, so here `Lacking`
names nothing and no test can see it refuse. It lacks two of the 47 Vulkan 1.2 fields, numbers 39 and 40
(`bufferDeviceAddressCaptureReplay` and `bufferDeviceAddressMultiDevice`), which `DeviceFeatures` never asks for:
Step 30 meets them.

@byhand
Q: A Vulkan 1.2 GPU. Which of the three structures does `QuerySupported` chain, and what does the 1.3 one read afterwards?
A: The 1.1 and 1.2 ones. The 1.3 one is never shown to that driver, so it stays all false: "not supported", the right answer.
Q: Why does `Lacking` say `timelineSemaphores`, and not Vulkan's `timelineSemaphore`?
A: The message uses the name the caller wrote, in `DeviceFeatures`.

@nudge
`FeatureChain::Add` takes a `ChainNode*`. What does the address of a feature structure have to be turned into?

@nudge
Nine comparisons of "asked, and not had": what small lambda keeps each one a single line?

@mine

@seen Still 54: Step 31 calls these.

## Step 30 · Create's own structures, and yours merged in {think sim=30} `helpers of your own: Wanted(want), Merge(into, from, have, first, end, version, lacking)`

Two more [[helpers]]. `Wanted(want)` builds `Create`'s own three feature structures (a `Supported`, Step 29) with exactly
what the `DeviceFeatures` asks switched on: the fields of Step 29's table, and nothing else. `Merge` takes a feature
structure of yours of one of those three types, switches on in `Create`'s each field yours has on, and names each one
the GPU lacks: Step 10's merge. `instance` is made as in Step 25.

```
VkPhysicalDeviceVulkan12Features own{};
own.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
own.vulkanMemoryModel = VK_TRUE;                        // a feature with no setter
auto device = DeviceBuilder().SetPresentRequired(false)
                  .SetTimelineSemaphores(true)          // in Create's own 1.2 structure
                  .AddExtensionStruct(&own)             // merged into that one
                  .Build(instance);
                                                        // a device, timeline semaphores
                                                        // enabled, and no validation error
```

**The contract.** `Merge` walks the fields by position, from the first up to just past the last, never to `sizeof`. It
sets each field of `Create`'s that is set in yours. A field the GPU lacks is added to the lacking text as
`feature K of VERSION`.

After `sType` and `pNext`, these structures hold nothing but `VkBool32` fields: 12 for 1.1, 47 for 1.2, 15 for 1.3. So
field `k` of yours sits beside field `k` of `Create`'s, and one loop merges every field without naming any. The walk
ends at the last field, not at the structure's size, because the compiler pads the end:

@figure layout

Two more, through `DeviceBuilder::AddExtensionStruct`:

| Your `VkPhysicalDeviceVulkan12Features` | What `Build` gives |
|---|---|
| `bufferDeviceAddressCaptureReplay` on: field 39, which this GPU lacks | `FeatureUnsupported`: `llvmpipe (LLVM 21.1.7, 256 bits) lacks: feature 39 of Vulkan 1.2 (0 is samplerMirrorClampToEdge)` |
| every byte `0xFF`, then its 47 fields cleared but `vulkanMemoryModel` | a device: the 4 bytes of padding are no feature |
| `timelineSemaphore` on, and no setter used | a device on which a timeline semaphore is made with no validation error |

`Create` (Step 31) calls `Merge` for each of the three types with its label, `Vulkan 1.X (0 is FIRST)`, and its range:

- 1.1 from `storageBuffer16BitAccess` to `shaderDrawParameters`;
- 1.2 from `samplerMirrorClampToEdge` to `subgroupBroadcastDynamicId`;
- 1.3 from `robustImageAccess` to `maintenance4`.

The end is the last field's offset plus the size of a `VkBool32`.

@byhand
Q: A version whose walk ends at `sizeof`. What does the `0xFF` structure give?
A: `... lacks: feature 47 of Vulkan 1.2 (0 is samplerMirrorClampToEdge)`: the padding is read as a 48th field, every bit set, which no GPU has.
Q: With the defaults alone, which of `Create`'s three structures has anything switched on?
A: Only the 1.3 one: `dynamicRendering`, `synchronization2` and `shaderDemoteToHelperInvocation` are on by default; everything else in `DeviceFeatures` is off.
Q: A `Merge` that names the fields the GPU lacks, but never sets `Create`'s field. Your structure asks for `timelineSemaphore` alone: what happens when a timeline semaphore is made?
A: The validation layer reports an error: the feature never reached the device. No test catches this one (`renders/mutations.out`, "30 merge: your fields not switched on"); this question and the table's last row hold it.
Q: A merged field has no name the code knows. How would you find what field 39 is?
A: Count it in `vulkan_core.h`, from `samplerMirrorClampToEdge` as 0: it is `bufferDeviceAddressCaptureReplay`.

@details Need a reminder? offsetof
`offsetof(S, m)` is the number of bytes from the start of a structure of type `S` to its member `m`.
`offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge)` is 16 on this machine.
@end

@details Deeper: why shaderDemoteToHelperInvocation is on by default
A *shader module* is a compiled shader handed to the device (Lesson 21, Step 11), and *glslang* is the compiler that
turns the course's GLSL into SPIR-V (Lesson 17). A shader's `discard` needs this feature with newer compilers: glslang
15.4 and later compile `discard` for Vulkan 1.3 to `OpDemoteToHelperInvocation`, and a shader module holding it needs
the feature (`VUID-VkShaderModuleCreateInfo-pCode-08740`). Measured (`renders/discard.out`): glslang 16.4.0, the
Vulkan SDK 1.4.357's, gives the demote for Vulkan 1.3, and `OpKill` for Vulkan 1.2. No older glslang is on this
machine, so the change at 15.4 was not measured here. The test makes a module of 15.4.0's `discard` and expects no
validation error.
@end

@nudge
How do you reach field `k` of a structure, given the byte offset of its first field?

@nudge
How many fields lie between the first field's offset and the end of the last one?

@mine

@seen Still 54.

## Step 31 · Creating the device {think sim=31} `static Core::Result<Device> Create(const Instance& instance, const DeviceDesc& desc);`

`Device::Create` turns a `DeviceDesc` (a GPU, a queue family, the features and extensions wanted, your structures) into
a working device with one queue. It refuses by name, before the driver is asked: a feature the GPU lacks
(`FeatureUnsupported`), a structure of yours twice (`InvalidArgument`), a required extension missing
(`ExtensionMissing`). A failed call is `VulkanCallFailed`. Every failure is logged once; success logs one Info line.
Here the description is filled by hand for `gpu`, the instance's one GPU (Step 26); Step 32's `Build` fills it for you.

```
DeviceDesc desc;
desc.physicalDevice = gpu;                      // family 0, priority 1, the default features
auto device = Device::Create(instance, desc);
            // the log: "Device created: llvmpipe (LLVM 21.1.7, 256 bits), 0 extensions, queue family 0"
desc.requiredExtensions = {"VK_FRG_no_such_extension"};
auto missing = Device::Create(instance, desc);
            // ExtensionMissing: "llvmpipe (LLVM 21.1.7, 256 bits) lacks required extensions:
            //    VK_FRG_no_such_extension", logged once
```

**The contract.** `Create` refuses by name before calling `vkCreateDevice` with one queue and Step 10's chain. It
keeps the handle, the GPU, the features asked for, the properties, and queue 0 of the family.

| The description | What `Create` gives |
|---|---|
| `queuePriority` 2, outside 0 to 1 | the validation layer reports `VUID-VkDeviceQueueCreateInfo-pQueuePriorities-00383` |
| a 1.3 structure with `privateData`, and two `VkDevicePrivateDataCreateInfo` | a device, and the first request's `pNext` points at the second |
| `requiredExtensions` `VK_EXT_mesh_shader` | a device: `Device created: llvmpipe (LLVM 21.1.7, 256 bits), 1 extension, queue family 0` |

@byhand
Q: Your structures reach the device through `LinkExtensionStructs`, not through the `FeatureChain`. What would the `FeatureChain` do with two `VkDevicePrivateDataCreateInfo`?
A: Keep one: it refuses a type it already holds (Lesson 06, Step 12), so the second request would never reach the device. Vulkan lets this type repeat.
Q: A priority cannot be read back from Vulkan. How does the test know `desc.queuePriority` reached the driver?
A: It passes 2: the layer reports VUID 00383 only if the 2 got there. A constant 1.0 in its place would be reported by nothing.

**Also required.**

- Each of your structures is told apart by its `sType`, read through `VkBaseOutStructure`.
- A Vulkan 1.3 feature structure on a GPU below 1.3 adds `Vulkan 1.3 features on a Vulkan X.Y device` to the lacking text.
- Two of yours that are one pointer, or of a type `MayRepeatInChain` (`Core/VkNames.hpp`) says no to: `InvalidArgument`. No test catches a version that never refuses (`renders/mutations.out`, "31 create").
- Failures read `NAME lacks: ...` and `NAME lacks required extensions: ...`, with the GPU's name.

@nudge
Which three questions can stop `Create` before `vkCreateDevice` is ever called, and why must each come first?

@nudge
What, in each of your structures, tells you which of the three kinds it is?

@mine

@seen One test passes: a feature this GPU lacks is refused by name. Every other device test makes its device through `Build`, next.

## Step 32 · Choosing the GPU {think sim=32} `Result<Device> Build(const Instance& instance) const;`

`DeviceBuilder::Build` makes the device the builder describes, choosing the GPU and its queue family first, unless you
named them. Lesson 06's judging and choosing meet real GPUs here: the descriptions come from Step 27, and the device
from Step 31. When no GPU will do, the error gives every GPU's reason; when `Build` chose, it says so in the log. `instance` is made as in
Step 25.

```
auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    // the log: "Selected llvmpipe (LLVM 21.1.7, 256 bits): cpu, Vulkan 1.4, queue family 0"
    //    then Create's "Device created: ..." line
auto none = DeviceBuilder().SetPresentRequired(false)
                .AddRequiredExtension("VK_FRG_no_such_extension").Build(instance);
    // NoSuitableDevice: "no physical device meets the requirements:", then on a line of its own
    //    "llvmpipe (LLVM 21.1.7, 256 bits): missing extension VK_FRG_no_such_extension"
```

**The contract.** No GPU named: every GPU is described and `SelectBestDevice` (Lesson 06, Step 11) chooses, its family
from `ScoreDevice`'s verdict (Lesson 06, Step 10), unless named; none suitable is `NoSuitableDevice`. Then `Device::Create`.

The reasons after `no physical device meets the requirements:` are what Lesson 06's `DescribeRejections` (Step 11)
gives for the GPUs, its last new line removed. For a GPU you named, the reason is its verdict's `rejectReason`.

Two more:

| The builder | What `Build` gives |
|---|---|
| `SetPhysicalDevice(gpu)`, no family named | that GPU judged with `ScoreDevice`, family 0, a device, and no "Selected" line |
| `SetPhysicalDevice(gpu).SetMinimumApiVersion(ApiVersion{9u, 9u})` | `NoSuitableDevice`: `the chosen physical device does not meet the requirements: ` and the reason |

@byhand
Q: `Build` is `const`. Why copy its description before filling in the GPU and the family?
A: So a builder can build twice: choosing must not change it.
Q: A successful `Build` logs two lines. Which function writes each?
A: "Selected ..." is `Build`'s, written only when it chose; "Device created: ..." is `Create`'s. `Build` adds no line about `Create`'s result.
Q: A refusal for a missing extension: how many Error records?
A: One, `Build`'s: it refused before `Create` was called.

**Also required.** The "Selected" line names the type in words, `other`, `integrated`, `discrete`, `virtual`, `cpu` (in
`DeviceType`'s order), and the GPU's own Vulkan version, with its category the class's, `Device`. An empty GPU list
gives `no GPU found` in place of the reasons. Ties in `SelectBestDevice` go to the first GPU, the same choice every run.
The family is the verdict's: this GPU has one, so no test catches a version that always takes family 0
(`renders/mutations.out`, "32 build").

@nudge
Which three cases does `Build` have: no GPU named; a GPU but no family; both named?

@nudge
`DeviceVerdict` (Lesson 06) holds an optional `queueFamily`. Where does `Build` take it from?

@mine

@seen Seven more: devices are made, with their queue, their features and your structures.

## Step 33 · What the device can find for you {think sim=33} `Result<uint32_t> FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags properties) const;   Result<VkFormat> FindSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const;   Result<VkFormat> FindSupportedDepthFormat() const;   VkSampleCountFlagBits MaxUsableSampleCount() const noexcept;`

Four questions later lessons ask the device, in three parts: memory, formats, samples. `device` is made as in Step 32.

### Memory types

A *memory type* is one kind of memory the GPU offers, numbered from 0, each with its properties (Lesson 11, Step 5). A
resource says which types it may live in as `typeBits`: bit `i` set means type `i` will do (Lesson 11 reads it from the
resource's memory requirements). `FindMemoryType` returns the first type that `typeBits` allows and that has every
property you need.

```
const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
auto type = device->FindMemoryType(~0u, want);          // 0: this GPU's only type has both
auto none = device->FindMemoryType(0u, want);           // NotSupported: "no memory type allowed by
                                                        //    typeBits 0x0 has the properties 0x6"
```

**The contract.** The first type from 0 up whose bit is set in `typeBits` and that has every property asked; none is
`NotSupported`, never type 0.

The specification orders memory types so that, walking from 0, the first fit never carries extra properties when a
type with fewer would do. On an example GPU with four types:

@figure memory

This machine has one memory type, with all four properties (device-local, host-visible, host-coherent, host-cached:
Lesson 11, Step 5 says what each means). So the order cannot show here, and no test catches a walk from the last type
down (`renders/mutations.out`, "33 memory").

@byhand
Q: The figure's GPU, walked from the last type down. Which type is found?
A: 3, which is cached as well: a property nobody asked for. From 0 up, the walk finds 1.

**Also required.** The failure reads `no memory type allowed by typeBits 0x%x has the properties 0x%x`, written with
`std::snprintf` into a [[buffer]] of 96 characters (the longest such text is 75, by counting).

@details Need a reminder? std::snprintf
`std::snprintf(text, size, "typeBits 0x%x", bits)` writes into the `char` array `text` at most `size` characters,
the last a terminating zero: `%x` writes an unsigned number in hexadecimal. A text that does not fit is cut short.
@end

### Formats and tiling

A *texel* is one pixel of an image (Lesson 26). A *format* says how a texel is stored: `VK_FORMAT_R8G8B8A8_UNORM` is four
8-bit numbers, red, green, blue and alpha (Lesson 49, Step 1). A *depth format* stores a distance instead of a colour,
for the depth test: `VK_FORMAT_D32_SFLOAT` is one 32-bit float. An *attachment* is an image a draw writes into: a colour
attachment receives the colours, a depth attachment the depths (Lesson 21 draws into them). *Tiling* is how an image's
texels are laid out in memory: in plain rows (linear), or in the GPU's own arrangement (optimal). What a GPU can do
with a format depends on the tiling (Lesson 50, Step 1). `FindSupportedFormat` returns the first of your candidate
formats this GPU supports, for a tiling, for every use asked; `FindSupportedDepthFormat`, a depth format it can draw
into.

```
auto colour = device->FindSupportedFormat({VK_FORMAT_R64G64B64A64_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT},
                                          VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT);
                                                        // VK_FORMAT_R16G16B16A16_SFLOAT: the
                                                        //    first of the two it can draw into
auto depth = device->FindSupportedDepthFormat();        // VK_FORMAT_D32_SFLOAT
```

**The contract.** The first candidate whose features for the tiling asked (`linearTilingFeatures` or
`optimalTilingFeatures`) include every one asked; none is `NotSupported`, naming what was tried.

@byhand
Q: A version that reads `linearTilingFeatures` for an optimal image, and the optimal list for a linear one. What does `FindSupportedDepthFormat` give here?
A: `NotSupported`: on this GPU no depth format can be a depth attachment with linear tiling.

**Also required.** The failure reads `no candidate format supports the features asked for; tried A, B`, each by
`NameOf(VkFormat)`, or `VkFormat N` when it has no name. `FindSupportedDepthFormat` tries `VK_FORMAT_D32_SFLOAT`,
`VK_FORMAT_D32_SFLOAT_S8_UINT` and `VK_FORMAT_D24_UNORM_S8_UINT` with optimal tiling and
`VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT`.

### Samples

A *sample* is one point inside a pixel at which a draw is tested; drawing with several per pixel smooths edges
(Lesson 45, Step 1). Colour and depth attachments each allow some sample counts, and they are drawn together, so the
count must be one both allow.

```
VkSampleCountFlagBits samples = device->MaxUsableSampleCount();   // VK_SAMPLE_COUNT_4_BIT
```

**The contract.** The highest of 64, 32, 16, 8, 4 and 2 set in both `framebufferColorSampleCounts` and
`framebufferDepthSampleCounts`, otherwise 1.

@byhand
Q: Colour counts 1, 4 and 8; depth counts 1 and 4. What is the most usable?
A: 4: the highest count set in both.

**Also required.** Here colour and depth both allow 1 and 4, so no test catches a version that reads the colour limit
alone (`renders/mutations.out`, "33 samples").

@nudge
Two tests per memory type: what are they, and which one asks about `typeBits`?

@nudge
`vkGetPhysicalDeviceFormatProperties` answers for two tilings at once. Which answer does the caller's tiling pick?

@mine

@seen Three more: the memory type, the format and the sample count this device finds are ones it really has.

## Step 34 · Waiting for the GPU {quick sim=34} `Result<void> WaitIdle() const;`

`Device::WaitIdle` blocks until the device has finished all its work, and `Queue::WaitIdle` until one queue has.
Shutdown uses the first: wait, then destroy. Each is one Vulkan call, `vkDeviceWaitIdle` or `vkQueueWaitIdle`: Step 6's
case for `FRG_CHECK`. `instance` is made as in Step 25:

```
{
    auto device = DeviceBuilder().SetPresentRequired(false).Build(instance);
    Result<void> a = device->WaitIdle();                    // success: the device has no work
    Result<void> b = device->GraphicsQueue().WaitIdle();    // success: nor has its queue
}                                                           // nothing logged, nothing reported
```

**The contract.** Each wait returns success, or its call's error as `FRG_CHECK` makes it, unlogged: only the caller
knows whether this is shutdown or the middle of a frame.

**Also required.** A lost device comes back as `VulkanCallFailed`, with `VK_ERROR_DEVICE_LOST` (-4) in `Vk()`: that is
`FRG_CHECK`'s doing. The code `DeviceLostDuringWait` is for the waits that can time out, on fences (Lesson 15). No test
can lose a device.

@mine

@seen One more, 66 of 74: the instance and the device are done. The eight still waiting are Steps 35 to 38's.

## Step 35 · Steps that stop at the first failure {think sim=35} `Result(bool succeeded, std::source_location where = std::source_location::current());   Result<void> Ok() noexcept;   Result<void> Failed(ErrorCode code, std::string detail, std::source_location where = std::source_location::current());   template <typename U> Result<void> MoveInto(U& destination) &&;`

Four small additions to `Result`, for code that does one thing after another, an app's setup most of all. The
constructor, `Ok` and `Failed` go in `Result.cpp`; `MoveInto` is a template, in `Result.hpp`. Two parts, each with its
own tests: steps joined with `&&`, then `MoveInto`. Between them is a good place to pause.

### Steps joined with &&

`return CreateDevice() && CreateBuffers() && CreatePipeline();` runs the steps in order and stops at the first that
fails, with no code of yours. Each `Result` becomes a `bool` through its explicit `operator bool` (Step 12), which the
built-in `&&` may use. `&&` never runs its right side when its left is false. The new constructor turns the `bool`
it gives back into a `Result<void>`. `Ok()` is success, said in a word. `Failed(code, detail)` is a failure your own code
finds: made, logged once where it is found, and returned.

@figure steps

`Good` and `Bad` are the trace's own steps:

```
int ran = 0;                                                    // how many steps ran
Result<void> Good() { ++ran; return Ok(); }                     // a step that works
Result<void> Bad()  { ++ran; return Failed(ErrorCode::NotSupported, "no mesh shaders"); }
                                                                // a step that fails, and logs why
```

```
Result<void> r = Good() && Bad() && Good();     // ran is 2: the third step never ran
                                                // r: StepFailed, "an earlier step failed:
                                                //    its error was logged where it happened"
                                                // the log: one Error record, category Failed,
                                                //    "NotSupported: no mesh shaders  (...)"
```

**The contract.** `true` is success; `false` is a `StepFailed` error with exactly that detail, recording the line that
made it. `Ok()` logs nothing; `Failed` makes its error, logs it once, and returns it.

`Failed`'s error has the code, the detail and the place given, and no frames; its one record is at Error, in the
category `Failed`, at that place, and its text is the error's `ToString()`. The `StepFailed` error's line is only
checked to be not 0: a version that records the constructor's own line passes every test (`renders/mutations.out`,
"35 bool").

Two more: `Good() && Good() && Good()` is success, with `ran` 3; `Bad() && Good()` stops after one.

@byhand
Q: What does `r`'s error say about "no mesh shaders"?
A: Nothing: a `bool` cannot carry it. It reached the log only because `Failed` logged it where it was found.
Q: `Result<void> f(int* p) { return p; }` Does it compile?
A: No. The header declares a constructor template for every other type, deleted: an exact match beats the conversion to `bool`, and it is refused (MSVC 19.51: error C2280, `attempting to reference a deleted function`). A pointer must never quietly mean "not null".

**Also required.** `Core::Call` (Step 6) returns `Ok()` when the call worked, so its test passes now too.

### MoveInto

`MoveInto(destination)` uses a `Result<T>` up: with a value, it moves it into a variable of yours and returns success;
with an error, it hands the error back as it was. Keeping what setup makes is then one line,
`return Buffer::Create(device, allocator, desc).MoveInto(vertices_);`.

```
MoveOnly kept{1};
Result<void> a = Result<MoveOnly>{MoveOnly{42}}.MoveInto(kept);     // success: kept.value is 42

Error e{ErrorCode::FileNotFound, "shaders/shadow.frag"};
e.Context("loading shaders");
Result<void> b = Result<MoveOnly>{e}.MoveInto(kept);                // b: that error, its frame too
                                                                    // kept.value is still 42
```

**The contract.** On success the destination is move-assigned the value, and `Ok()` returned. On failure the
destination is left alone, and the error comes back with its code, detail and frames, not logged again.

@byhand
Q: A `MoveInto` that move-assigns before it asks `HasValue()`. What happens to `b`'s line?
A: `std::get` throws on the error, as in Step 13's first question: the program ends there, or under TestEngine the test fails.
Q: Inside `MoveInto`, why `std::move(*this).GetError()` and not plain `GetError()`?
A: `*this` is a named object, so plain `GetError()` picks the `&` version and the return copies the error. `std::move(*this)` reaches the `&&` one, which moves it (Step 14 did the same for `operator*`).

@details Need a reminder? A member template of a class template, defined outside
Two template lines, the class's first, then the function's own: `template <typename T>`, then `template <typename U>`,
then `Result<void> Result<T>::MoveInto(U& destination) &&`.
@end

@nudge
The `false` must become a `StepFailed` error. What does a `true` need, given what a default `Error` already means?

@nudge
`Failed` logs at a place it is given, not where `Failed` itself is. Which log call takes a place?

@nudge
`MoveInto` must not touch the destination on failure. What must it ask first?

@mine

@seen Five more. Setup steps can be joined with `&&`, `Ok` and `Failed` speak for your own code, and a value moves out in one line. With them, all 25 of Result's tests pass.

## Step 36 · Asking a GPU what it lacks {think sim=36} `std::vector<std::string> Missing(VkPhysicalDevice gpu) const;`

Lesson 06's `DeviceFeatureSet` (Lesson 06, Step 16) collects what an app needs of a GPU: queue abilities, required and
optional extensions, and features, each named by its member (`Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)`).
Now there is a GPU to ask. `Missing(gpu)` says what that GPU lacks of what is required, one line each. It goes in your
`frg/src/Devices/DeviceFeatureSet.cpp`; the Framework module (Lesson 37) uses it to choose a GPU that has everything an
app requires. `gpu` is the instance's one GPU, as in Step 27:

```
DeviceFeatureSet set;
set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)                  // this GPU has it
   .RequireExtension("VK_FRG_no_such_extension")                            // no GPU has it
   .Require(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader)
                                                                            // this GPU lacks its extension
   .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);             // optional: never missing
std::vector<std::string> missing = set.Missing(gpu);
// missing[0]: "extension VK_FRG_no_such_extension"
// missing[1]: "feature clustercullingShader (VK_HUAWEI_cluster_culling_shader)"
```

**The contract.** Required extensions first, then required features, each in the order asked: `extension NAME`, or
`feature ` and `NameOf` (Lesson 06, Step 17). Optional ones are never missing; empty means the GPU has everything.

@figure askable

Every feature is a `VkBool32` member of a feature structure, and every structure belongs to a Vulkan version or to an
extension: the generated table `kFeatureStructs` (`FeatureStructs.hpp`) says which, and gives each structure's size. A
structure whose extension the GPU lacks, or whose version is above the GPU's, is never chained, and its features are
missing without asking. The others are made by `MakeStructures` (Lesson 06, Step 17), linked behind a
`VkPhysicalDeviceFeatures2` with `LinkExtensionStructs`, and filled by one `vkGetPhysicalDeviceFeatures2`. Vulkan 1.0's
features have no structure of their own: they are read inside the `VkPhysicalDeviceFeatures2` head, at offsets counted
from its start. The others are read in their own structure, found by `Find` (Lesson 06, Step 17).

Two more: a set requiring only `robustBufferAccess`, which every GPU has, gives no lines; one with only an optional
extension and an optional feature, neither there, gives none either.

@byhand
Q: `MakeStructures` sets the members asked to `VK_TRUE`. Why set every byte after each structure's header back to zero before the query?
A: So what is read afterwards can only be the driver's answer, never your own request. It is a precaution: the driver writes every member of each structure it is shown, so a version without the zeroing gives the same lines here.
Q: Required `clustercullingShader`, on a GPU without `VK_HUAWEI_cluster_culling_shader`. May its structure be chained to ask?
A: No. The specification says each structure in a `pNext` chain must be defined by a supported core version or a supported extension. Chained anyway, here it passes every test, and validation layer 1.4.357 says nothing (`renders/unknownstruct.out`, `renders/mutations.out`): the rule is one only reading the code can keep.

@nudge
For each request, what two facts decide whether its structure may be shown to this GPU at all?

@nudge
Where does a Vulkan 1.0 feature live, and where do all the others?

@mine

@seen One more: this GPU is asked exactly what it lacks.

## Step 37 · Enabling what was asked {think sim=37} `Result<void> ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu);   bool IsEnabled(VkStructureType sType, size_t offset) const noexcept;   bool IsExtensionEnabled(std::string_view name) const noexcept;`

`ApplyTo(builder, gpu)` turns the set into what Lesson 06's `DeviceBuilder` takes, for one GPU:

- the GPU itself;
- compute, if it was asked for;
- the extensions;
- the feature structures that switch on every required feature and each optional one the GPU has.

A GPU lacking anything required is refused before the builder is touched. Afterwards
`IsEnabled(member)` and `IsExtensionEnabled(name)` say what was switched on, so an app can ask before it uses an optional
feature. `gpu` is the instance's one GPU, as in Step 27.

```
DeviceFeatureSet set;
set.Require(&VkPhysicalDeviceFeatures::robustBufferAccess)
   .Optional(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
DeviceBuilder builder;
builder.SetPresentRequired(false);
Result<void> applied = set.ApplyTo(builder, gpu);       // success: the builder now names gpu
auto device = builder.Build(instance);                  // a device
bool a = set.IsEnabled(&VkPhysicalDeviceFeatures::robustBufferAccess);      // true
bool b = set.IsEnabled(&VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI::clustercullingShader);
                                                        // false: optional, and this GPU lacks it
bool c = set.IsEnabled(&VkPhysicalDeviceFeatures::wideLines);               // false: never asked for
```

**The contract.** A GPU lacking anything `Missing` lists is refused, `FeatureUnsupported`, logged once, the builder
untouched. Otherwise the builder gets the GPU, compute if asked, the extensions and the structures; success is `Ok()`.

The refusal reads `NAME lacks: LINE, LINE`, with the GPU's name and `Missing`'s lines, in the category `Device`. The
builder's setters are Lesson 06's (Step 15): `SetPhysicalDevice`, `SetComputeRequired`, `AddRequiredExtension` and
`AddExtensionStruct`.

Two more: a set requiring `VK_FRG_no_such_extension` gives `llvmpipe (LLVM 21.1.7, 256 bits) lacks: extension
VK_FRG_no_such_extension`, one Error record, and a builder that has chosen no GPU. A set with `VK_EXT_mesh_shader` and
`VK_FRG_no_such_optional_extension` both optional enables the first: `IsExtensionEnabled` says true for it, false for
the other. This GPU lacks the optional feature of the trace, so no test catches a version that leaves every optional
feature off (`renders/mutations.out`, "37 apply").

@byhand
Q: `AddExtensionStruct` keeps only the structures' addresses, and `Build` reads them later. Where must the structures live?
A: In the set itself (the member `structures_`), which must outlive the builder's `Build`. Structures that die when `ApplyTo` returns are read after they are freed. {os|Here that passed every test, in five runs of five.|Here one test fails: "ApplyTo enables what was asked and the GPU has; a GPU lacking a requirement is refused" (`renders/mutations.out`). On Windows it passed every test, in five runs of five, so do not count on a test to catch it.} `TestEngine.bat 10 sanitize` builds the tests with AddressSanitizer, which checks every memory access as the program runs: it stops this one at `heap-use-after-free` in `Device::Create` (`renders/mutations-apply.out`).
Q: Why must `IsEnabled` match the structure type and the offset both?
A: Many features share a structure: `wideLines`, never asked for, lives in the same one as `robustBufferAccess`.
Q: An optional extension the GPU has: required or optional, to the builder?
A: Required: the GPU is known to have it.

@nudge
What does the refusal need from the GPU, besides `Missing`'s lines?

@nudge
Which features are switched on: every one asked, or only some? Which helper of Step 36 says which the GPU has?

@mine

@seen One more: what was asked becomes a device, and a GPU that lacks a requirement is refused before anything is made.

## Step 38 · A device's extension functions {think sim=38} `static DeviceFunctions Load(VkDevice device);   Result<void> Require(std::string_view name) const;   size_t LoadedCount() const noexcept;`

Core Vulkan's commands come from the loader's library and are called directly. An extension's are not: each must be
asked of the device by name, with `vkGetDeviceProcAddr`, which gives null for one the device does not have.
`DeviceFunctions` is given, generated from the Vulkan registry: one function-pointer member for every device command of
an extension in `vulkan_core.h`, 373 with the 1.4.357 headers. `Load(device)` fills every one at once; `Require(name)`
says plainly whether one was loaded; `LoadedCount` counts the pointers that are not null. In a new file,
`frg/src/Devices/DeviceFunctions.cpp`. `instance` is made as in Step 25:

```
auto plain = DeviceBuilder().SetPresentRequired(false).Build(instance);
DeviceFunctions none = DeviceFunctions::Load(plain->Handle());
size_t a = none.LoadedCount();                          // 0: no extension enabled
Result<void> b = none.Require("vkCmdDrawMeshTasksEXT");
                // NotSupported: "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device"
Result<void> c = none.Require("vkFoo");
                // InvalidArgument: "vkFoo is not a device extension function"

auto mesh = DeviceBuilder().SetPresentRequired(false)
                .AddRequiredExtension("VK_EXT_mesh_shader").Build(instance);
DeviceFunctions loaded = DeviceFunctions::Load(mesh->Handle());
size_t d = loaded.LoadedCount();                        // 3: VK_EXT_mesh_shader's three commands
bool e = loaded.vkCmdDrawMeshTasksEXT != nullptr;       // true
bool f = loaded.vkCmdSetLineStippleEnableEXT != nullptr;   // false: its extension is not enabled
```

**The contract.** `Load` asks for every entry by name and stores the pointer at the entry's offset. `Require` says
whether one was loaded (`NotSupported` naming the extension, `InvalidArgument` for no such entry); neither logs.

Beside the struct, the generated `kDeviceFunctions` lists every member as an entry: the command's name, the extension
that brings it, and the member's byte offset in the struct. One loop over it does what 373 assignments would:

@figure table

@byhand
Q: Why copy the pointer into the struct's bytes with `std::memcpy`, at the entry's offset?
A: Every member is a function pointer of the same size, so one copy, at the offset the table gives, fills whichever member the entry names: no member is named in the loop.
Q: `Require` finds a missing function. Should it log?
A: No: whether a missing function is a failure is the caller's decision (the header). Nothing is logged.

@nudge
Where in the struct does an entry's pointer live, as a byte address?

@nudge
`Require` and `LoadedCount` both read a pointer back. What small helper do they share?

@mine

@seen The last one: 74 of 74.

# Run the tests

## Step 39 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 10
TestEngine.bat 10 upto
```

The table says which step makes each test pass, as measured by running the steps in order:

@tests
A Result is no larger than it needs to be | a variant: one alternative at a time
An error records where it was made | the constructors' default argument (given)
Result<void> reports success with no value attached | success is the code None
A Result holding a value reports that it has one | `std::holds_alternative`
A Result holding an error reports that it does not | the other alternative
A move-only type survives a round trip through Result | `Value() &&`
A value can be moved out without copying | `std::get` on `std::move(storage_)`
Fail builds a failed Result without naming the type twice | given, made of what you wrote
FRG_CHECK fails a call the validation layer objected to, though it returned VK_SUCCESS | the count before and after
FRG_CHECK lets a successful call through — positive results included | only a negative result fails
FRG_CHECK turns a failed call into an error naming the call and its result | `#call` and the macro's line
Core::Call does what FRG_CHECK does, for code that cannot use a macro | the count before the lambda, and after (given)
A Result reads like a pointer to its value | `operator->` and `operator*`
ValueOr returns the fallback when there is no value | by value in, by value out
An error carries context, not just a code | the code and the detail together
An error with no context, and a Vulkan one, read on one line | `NameOf`, `" -> "`, the place
Context tells the story outermost first | frames reversed for reading
Error codes have names | the `switch`
FRG_TRY hands on the value, or the error with where it passed | the `&&` `Context`
FRG_TRY_VOID stops at the first failed step | the same, for `Result<void>`
An error streams into the log whole | `ToString` into the message
--help is noticed before anything is checked | the help looked for first
A failed parse is logged once, with its reason | `fail`, in `Parse`
A number too big for its type is refused, not wrapped | the widest type, then narrow; a float's limit both ways (`-1e39` too)
A value option at the end, and one given twice, are errors | "expects a value", "given more than once"
An unknown option is named, with the nearest known one | edit distance within two: two edits suggested, three not
Describe records the whole run as a command line | declaration order, every value
A choice must be one of its choices | `ChoiceList` and the check
A list collects every value, in order | lists append
A required option must be given | after the environment, before the default
A value can follow its option, or be joined to it with = | `--name value` and `--name=value`
Every value type parses strictly | the whole text, or nothing
Flags switch on, off, and group | `--no-name`, `-abc`
Positionals are taken in order; -- ends the options | `--`, and the next positional
Programmer mistakes are bugs, not failures | `AssertionFailed`, not `Error`
The command line wins over the environment, the environment over the default | Step 8's order; a flag's variable takes a boolean's words
With nothing given, every option has its default | each default read with `ParseValue`
argv[0] is the program, not an argument | the words from `argv[1]`
Long help wraps under its own column | the column, and wrapping before 80; a left column over 28 on a line of its own
The help is generated from the declarations | the rows, one per declared option
Value names, text defaults, lists and variables appear in the help | the description's additions
The loader's extensions and layers are listed as Vulkan lists them | two calls, every name
A minimum version the loader cannot give stops creation, and so does a minimum above the desired version | `LoaderTooOld`; desired 1.2 with minimum 1.3 is `InvalidArgument`
A required extension that does not exist stops creation, and every one missing is named | every missing name
A required layer that does not exist stops creation; an optional one does not, and without the validation layer validation is off | the plans; a missing layer named before a missing extension; `validating` from the plans, with the layer hidden
An extension a layer offers is enabled with that layer | the layers planned first; their own extensions on offer
Creating and destroying an instance reports nothing | the deleters and the members' order
A callback of your own receives the messages instead of the log | `pUserData`
A moved instance keeps delivering to its callback | the callback on the heap
A validation error reaches the log, and is counted | `LogValidationMessage`
An instance is created, and says what it negotiated | the lower version, recorded
An optional extension that does not exist is left out, not fatal | optional lists apart
Something left alive when the instance goes is still reported | the chained messenger
The instance lists the physical devices Vulkan sees | two calls, and `resize`
DescribePhysicalDevice reports what Vulkan reports | every field, every list
A feature this GPU does not have stops creation, and is named | refused before the driver
A device extension that does not exist stops creation, and is named | planned again in `Create`
A device is created on a GPU that can draw, with its queue, at the priority asked for | queue 0 of the family; a priority of 2 reaches the layer as VUID 00383
A structure Vulkan allows twice reaches the device twice | `LinkExtensionStructs`, not the `FeatureChain`
An optional device extension that does not exist is left out, not fatal | the plan
Build says which GPU it chose, and why | the "Selected" line
The features asked for are the features enabled - and work | the 1.2 structure chained when wanted; `shaderDemoteToHelperInvocation`, on by default, set in the 1.3 one
Your own Vulkan 1.2 feature structure is merged with the engine's, not refused | `Merge`, up to the last field, not `sizeof`
FindMemoryType takes the first type that fits, and says when none does | both tests, from type 0
FindSupportedFormat takes the first candidate this GPU supports | candidates in order
The depth format and the sample count are ones this GPU can really use | the tiling's features, both counts
Waiting for an idle device and queue succeeds; creating and destroying reports nothing | `FRG_CHECK`, and the deleter
Steps joined with && stop at the first that fails | `Result<void>` from `bool`: false is `StepFailed`
Only a bool becomes a Result<void> | the deleted template (given); the line recorded
MoveInto moves the value out, or hands the error back untouched | move-assigned, or the error as it was
Ok is success, and Failed logs its error once | `LogError(where)`, category `Failed`
Missing names what a GPU lacks, and only what is required | extensions first; a structure the GPU cannot know not chained
ApplyTo enables what was asked and the GPU has; a GPU lacking a requirement is refused | refused first
DeviceFunctions loads what the device enabled, and Require names what it did not | `vkGetDeviceProcAddr` by name, stored at the offset

**Done when** all 74 pass, and `TestEngine.bat 10 upto` passes too. Check that the summary says 74 passing, not fewer
with some skipped (Step 11).

@box At work
A driver test tool is a program like these: it takes options (which GPU, which test, how many iterations), creates an
instance and a device, and must say why when it cannot. Three habits from this lesson pay for themselves there. The
"Selected" line answers "which GPU ran this?" in every log. An error that names what failed, such as this lesson's own
`FeatureUnsupported: llvmpipe (LLVM 21.1.7, 256 bits) lacks: feature 39 of Vulkan 1.2 (0 is samplerMirrorClampToEdge)`,
with a frame for each caller above it, turns a failed run into a bug report someone can act on without asking you. And
a run recorded as one command line (`Describe`) can be repeated exactly, by you or by whoever is looking at the failure.
@end

# Going deeper

@details Why not exceptions
The strongest case for exceptions:

- error handling leaves the main path, so code reads as what it does;
- a constructor can fail properly, without `Create` functions;
- an error cannot be ignored silently, the way a return value can;
- cleanup is automatic, through destructors, which this course relies on anyway.

The case against, for this framework. A thrown exception is cheap only when nothing is thrown: throwing walks the
stack's unwind tables, work a plain return never does. Many
engines and platforms build with exceptions off, and a library that throws cannot be used there at all. And every call
becomes a place the function can leave, which makes it harder to reason about state that must be consistent, such as a
command buffer half recorded. FRG's answer is `Result`, with `[[nodiscard]]` on the functions that return one, so
that ignoring a failure at least draws a warning.
@end

# Where this shows up next

- [Lesson 11](lesson:11) allocates memory from the device, and picks each allocation's memory type with `FindMemoryType`.
- [Lesson 37](lesson:37) writes the Framework module on this lesson's pieces. Every app's command line is declared
  with `Arguments`. The GPU is chosen with `Missing` and the device made with `ApplyTo`. The device's extension
  functions are loaded once with `DeviceFunctions::Load`. From [Lesson 56](lesson:56) on, every app is built on it.
- Every `Create` in FRG from here on returns a `Result`.
