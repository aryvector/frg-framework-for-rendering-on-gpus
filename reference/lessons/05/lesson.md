lesson: 5
title: The log and the instance
emoji: 🧩
kind: Engine
time: about four hours, in two or three sittings. Good places to stop: after Step 10 (versions and plans done), and after Step 15 (the log first works).
shape: 4

# Before you start

@outcome
Everything an instance needs before it is created. Version numbers compare the way Vulkan means them, a plan says
which extensions and layers to turn on, the framework's log works, and a builder describes the instance. Lesson 10
adds the call that creates it.

**Time:** about four hours, in two or three sittings. Good places to stop: after Step 10 (versions and plans done),
and after Step 15 (the log first works).

@figure route

@labels

# Part 1 · The problem

## Step 1 · What apiVersion promises {background}

**What it is for.** The first thing a Vulkan program creates is an
{{instance|instance|instances|The object that connects a program to the Vulkan loader; everything else is created through it, and it is destroyed last.}}:
the program's connection to the Vulkan *loader*. The loader is the library that finds the drivers on the machine, the
graphics card makers' software from [Lesson 01](lesson:1). Everything else in Vulkan is made through the instance.

**Where it sits.** Creating it means filling in a `VkApplicationInfo`, whose fields include a version:

```
VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
app.apiVersion = VK_API_VERSION_1_3;     // the highest Vulkan this program is written to use
```

(The value in the braces fills the structure's first field, `sType`, which says which structure it is. Step 20 comes
back to it.)

Three different versions meet here:

| Version | Who says it | Where you read it |
|---|---|---|
| the loader's | the Vulkan library installed on this machine | `vkEnumerateInstanceVersion`; a 1.0 loader does not have that function at all, and its absence is the answer |
| `apiVersion` | your program: the highest version it is written to use | the field above |
| each GPU's | each GPU's driver | its properties, one GPU at a time (Lesson 10 reads it; Lesson 06 compares it with the lowest version FRG accepts) |

**What `apiVersion` promises**, as the Vulkan specification (1.4.357, at `VkApplicationInfo`) says it, in short:

1. It is a ceiling you set yourself, not a request.
2. Only a **1.0** loader refuses an `apiVersion` above 1.0, with `VK_ERROR_INCOMPATIBLE_DRIVER`. Version 1.1 and later
   must accept any value. So asking for too much fails only on a machine whose Vulkan is 1.0.
3. With a GPU, you may use at most the lower of `apiVersion` and that GPU's own version.
4. The patch number in `apiVersion` is ignored.

So FRG asks the loader what it supports, asks for the lower of that and the version it would like (1.4), and refuses
to start below a floor (1.3), saying why. Lesson 10 writes that; this lesson writes versions that compare correctly.

@details Deeper: two more sentences of the specification
`VUID-VkApplicationInfo-apiVersion-04010` says that an `apiVersion` that is not 0 must be at least `VK_API_VERSION_1_0`.
And a note says that the validation layer checks your calls against the lower of `apiVersion` and the instance's or the GPU's version,
and reports a use of anything newer as an error. The course did not measure that note.
@end

## Step 2 · The version word {background}

Vulkan hands every version around as one 32-bit number, with four fields packed into it:

@figure word

**One version, by numbers: 1.3.275.**

| Field | Bits | Value | Its part of the word |
|---|---|---|---|
| variant | the top 3 | 0 | `0x00000000` |
| major | the next 7 | 1 | `0x00400000` (1 [[moved]] up 22 places) |
| minor | the next 10 | 3 | `0x00003000` (3 [[moved]] up 12 places) |
| patch | the low 12 | 275 | `0x00000113` |
| the word | all 32 | | `0x00403113` |

`VK_MAKE_API_VERSION(variant, major, minor, patch)` packs them. `ApiVersion`, in `frg/include/Devices/ApiVersion.hpp`,
already reads them back out with `Major()`, `Minor()`, `Patch()` and `Variant()`. Two rules decide how versions compare:

1. **Only major and minor matter.** 1.3.275 and 1.3.0 are the same Vulkan. The patch number counts corrections to the
   specification and its headers, not new abilities.
2. **A variant that is not 0 is not Vulkan at all.** It marks another API that shares the encoding: Vulkan SC, for
   safety-critical systems, uses variant 1. Comparing it with a Vulkan version means nothing, so code asks `IsVulkan()`
   (given) first.

## Step 3 · Extensions and layers, planned before creating {background}

Most of Vulkan's newer abilities are
{{extensions|extension|extensions|An optional piece of Vulkan, named by a string such as VK_KHR_surface, that a program must ask for by name before using it.}}:
named pieces a program must ask for by name. `VK_KHR_surface` lets it draw into a window (a *surface* is the window
as Vulkan sees it: [Lesson 36](lesson:36)); `VK_EXT_debug_utils` carries messages from the validation layer.

A {{layer|layer|layers|Code the loader inserts between a program and the driver, such as the validation layer, which checks every call.}}
is code the loader puts between your program and the driver. The one that matters here is the validation layer,
`VK_LAYER_KHRONOS_validation`, which checks every call you make against the specification's rules (the full story:
Lesson 10, Step 5).

Ask for a name this machine does not have, and `vkCreateInstance` fails with `VK_ERROR_EXTENSION_NOT_PRESENT` or
`VK_ERROR_LAYER_NOT_PRESENT`. That code does not say which name was missing. So FRG plans first: it compares what it
wants with what the loader lists, and only then creates. Each name is **required** or **optional**. The program
cannot run without a required one: a window needs `VK_KHR_surface`. An optional one is used when present: a machine
without the Vulkan SDK has no validation layer, and the program should still run. One plan, by names:

| Name | Asked for as | The loader lists it? | In the plan |
|---|---|---|---|
| `VK_KHR_surface` | required | yes | enabled |
| `VK_KHR_win32_surface` | required | no | missing, required |
| `VK_EXT_debug_utils` | optional | no | missing, optional |

This plan fails, because a required name is missing. The missing optional name alone would not fail it.

Step 10 writes the plan.

## Step 4 · One log for everything {background}

The framework has things to report: the GPU it chose, a call that failed, a message from the validation layer. They
all go through one
{{log|log|logs,logging,logged|The framework's single way of reporting: a message is built with LogInfo() << ... << End() and handed to every sink.}}.

A message is written as a stream, and `End()` finishes it. In this lesson's examples, `memory` is a `MemorySink` (a
list of records in memory, which tests read) added to the log beforehand:

```
LogWarning() << LogCategory("Memory") << "Heap " << 0 << " is " << 91 << "% full" << End();
// memory holds one record: level Warning, category "Memory", text "Heap 0 is 91% full",
// and the file, line and function of the line above
```

Four words, one at a time.

A **record** is one finished message: its level, its category, its text, and where in the code it was written.

A **level** says how serious it is: Debug, Info, Warning, Error or Critical. The log has a level in force; a message
below it is dropped. Info is in force at the start, so Debug messages stay hidden until asked for.

A **category** says which part of the framework the message is about, so one part's messages can be turned up alone.
Step 5 says where it comes from.

A {{sink|sink|sinks|Where log records go: the console, a file, or a list in memory for tests.}} is where records go:
the console, a file, or a `MemorySink`. Every record goes to every sink.

@figure logflow

Where a message was written costs nothing to type: `LogWarning()` takes a `std::source_location` as a default
argument, and C++ fills that in with the file, line and function of the call. The console and file sinks show each
record as one line of the same shape:

@figure columns

## Step 5 · Categories {background}

Naming the category on every line would be repetitive and easy to get wrong, so it is declared once. A message then
streams `LogCategory()`, and C++ finds the nearest one:

```
FRG_LOG_CATEGORY_FILE(Startup)          // at the top of a .cpp file: this file's category

class Widget final
{
    FRG_LOG_CATEGORY(Widget)            // first in the class: the class's category
public:
    void Speak() const { LogInfo() << LogCategory() << "hello" << End(); }
    void SpeakFor() const { LogInfo() << LogCategory("Assets") << "missing" << End(); }
};
```

```
Widget{}.Speak();                                         // category "Widget": the class's own
Widget{}.SpeakFor();                                      // category "Assets": named on the spot
LogInfo() << LogCategory() << "from the file" << End();   // category "Startup": the file's
LogInfo() << "from nowhere" << End();                     // category "General": none streamed
```

Each macro declares two functions: `LogCategory()`, which returns its name, and `LogCategory(std::string_view)`, which
returns the name you give it (a `std::string_view` is a read-only [[view]] of characters kept elsewhere). The file's
pair is in an unnamed namespace, one only this file can see; the class's is in the class, and C++ looks there first.
There is no `FRG::Core::LogCategory`: code with no category declared writes a `LogCategoryName` itself (Step 17).

**Where the macros live.** The category macros, `FRG_ASSERT` (Step 6) and the engine's other macros are in
`src/Core/Macros.hpp`, not in `include/`. Every module's `Pch.hpp` includes it, so your `.cpp` files have them. An app
is built with `include/` only, so it never sees one: the course's rule is no macros for users. A class in a public
header writes the pair out instead: `InstanceBuilder`'s first two members, in `Devices/Instance.hpp`. An app's own
`LogCategory()` is `App`'s, which returns the app's name ([Lesson 37](lesson:37)).

Put `FRG_LOG_CATEGORY` first in the class. It ends with `private:`, so a member function declared after it, before
the next `public:`, is private, and a call from outside is refused: MSVC 19.51 says `cannot access private member
declared in class` (error C2248).

## Step 6 · Validation messages and bugs {background}

Two more kinds of report need a place.

**Validation messages.** The validation layer reports each broken rule as a message, through a *messenger*: an object
the extension `VK_EXT_debug_utils` provides, which the validation layer calls with each message. It belongs to an
instance. Lesson 10 makes one, and connects it to the log. Each message is logged in the category Validation. (Nearly
all are the validation layer's, but a driver can send its own through the same messenger: [Lesson 79](lesson:79),
Step 4, shows lavapipe, the software GPU this course runs on, doing it.)

An error is also counted, per *thread*. A thread is one line of execution inside a program; a program can run several
at once, and each Vulkan call runs on the thread that made it. For the layer's ordinary checks, the message arrives
on that same thread, during the call ([Lesson 107](lesson:107) meets the exception, GPU-assisted validation). So a count kept per thread can tell the call that it caused an error, and Lesson 10 fails the call then.

**Bugs.** A *failure* is something that can happen: a file missing, a GPU without ray tracing. It is returned to the
caller, who decides (Lesson 10). A *bug* is something that must never happen. It is the program's own mistake:

@figure bugs

`FRG_ASSERT(condition, message)` reports a bug at its line, as a Critical message, and stops the program there, before
the damage travels. A test can install a *handler* instead, which records the bug and returns, so the test can check
that the bug was caught.

# Part 2 · Where the code goes

## Step 7 · Four files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/include/Devices/ApiVersion.hpp` | the four `constexpr` functions, below `// YOUR IMPLEMENTATION GOES HERE.` A `constexpr` function is one the compiler can also run while it compiles, so its body must be visible wherever it is called: it goes in the header, as Lesson 01's template did | 8, 9 |
| `frg/src/Devices/Extensions.cpp` (new) | `PlanExtensions`, `PlanLayers` | 10 |
| `frg/src/Core/Log.cpp` (new) | the log: everything declared in `Log.hpp` | 11 to 18 |
| `frg/src/Devices/Instance.cpp` (new) | `LogLevelFor` and the builder's setters | 17, 19, 20 |

`TestEngine` compiles every `.cpp` in `frg/src` and its module folders, so making the file is all it takes. Every
`.cpp` has four parts, in this order (`frg/src/README.md` shows the same):

1. **`#include "Pch.hpp"`**, its own module's. Each module folder has one: the standard library headers that module's
   code uses, and the engine's macros (Step 5). If your code needs a header it lacks, add it there.
2. **Its own header, then the other engine headers whose names it uses.**
3. **A `using namespace FRG::Other;` line for each other module whose names it uses.** Each module is a namespace,
   named as its folder. Of this lesson's files, only `Instance.cpp` needs one, `using namespace FRG::Core;`: it uses
   `LogLevel` and `AssertionFailed` (`Core/Log.hpp`) and `MayRepeatInChain` (`Core/VkNames.hpp`). Never in a header,
   where it would reach every file that includes it.
4. **The definitions, inside the module's namespace**: `namespace FRG::Core { ... }` in `Log.cpp`,
   `namespace FRG::Devices { ... }` in the other two.

Run `TestEngine.bat 5` before writing anything. Two tests already pass, because they use only what the headers give
you. Every other test says the first function it is waiting for:

@terminal sim/step-0.txt 4-14

and, after all of them, the count and the checklist, grouped by file. It begins:

@terminal sim/step-0.txt 83-99

The checklist leaves out what only the framework's own code calls (the `LogMessage` constructor, `Enabled`,
`Log::Dispatch`, `ConsoleSink::Write`, `FileSink::Write`); the steps include them.

# Part 3 · Build it

## Step 8 · FromPacked and WithoutPatch {quick sim=8} `[[nodiscard]] static constexpr ApiVersion FromPacked(uint32_t packed) noexcept;   [[nodiscard("returns a modified copy; the original is unchanged")]] constexpr ApiVersion WithoutPatch() const noexcept;`

Vulkan gives you versions as packed words: the loader's, each GPU's. `FromPacked` wraps such a word in an `ApiVersion`,
exactly as Vulkan gave it. `WithoutPatch` gives a copy with the patch cleared, for comparing and reporting.

An `ApiVersion` is its word and nothing else: one private member, `packed_`, holds all four fields (Step 2). Both
functions work on that word.

```
ApiVersion v{1, 3, 275};                                // v: 1.3.275, its word 0x00403113
ApiVersion same = ApiVersion::FromPacked(v.Packed());   // same: 1.3.275, the same word
ApiVersion trimmed = v.WithoutPatch();                  // trimmed: 1.3.0, word 0x00403000
                                                        // v: still 1.3.275
```

**The contract.** `FromPacked` keeps every bit of the word. `WithoutPatch` clears the low 12 bits, the patch, and only
those, and changes nothing in the version it is called on. Neither can fail.

Two more cases:

| You call | You get | Why |
|---|---|---|
| `ApiVersion(1, 3, 7, 1).WithoutPatch()` | 1.3.0 of variant 1, word `0x20403000`; `IsVulkan()` false | the variant is in the top 3 bits, and stays |
| `ApiVersion::FromPacked(0x20403007)` | variant 1, 1.3.7; `IsVulkan()` false | the word is kept as it is, Vulkan or not |

`FromPacked` is a named function, not a constructor, because `ApiVersion{x}` with one number would read as
"major = x".

@byhand
Q: What is the word of 1.4.0?
A: `0x00404000`: 1 [[moved]] up 22 places is `0x00400000`, 4 [[moved]] up 12 is `0x00004000`, and patch and variant are 0.
Q: A version writes `WithoutPatch` as "make a new `ApiVersion` from `Major()` and `Minor()`". What does the first row of the table give?
A: 1.3.0 of variant 0, word `0x00403000`, and `IsVulkan()` true. The variant is lost, and a version that was not Vulkan now passes as Vulkan.
Q: `v.WithoutPatch();` on a line of its own. What happens to `v`?
A: Nothing: `WithoutPatch` returns a copy. The declaration's `[[nodiscard]]` makes the compiler warn about this line, with the reason "returns a modified copy; the original is unchanged".

**Also required.** These are definitions outside the class, in the header. Each keeps `constexpr` and `noexcept`, and
leaves out `static`, which belongs only to the declaration in the class. {os|The compiler refuses each mistake.|GCC refuses `static` written again and `constexpr` left out. For `noexcept` left out it only warns, and builds; clang refuses that too.}

**Write** `FromPacked` and `WithoutPatch`.

@details Need a reminder? Private members and static functions
A member function, static or not, may read and set the private members of any object of its class, not only its own.
A static member function has no `this`: it is called as `ApiVersion::FromPacked(...)`.
@end

@details Need a reminder? Bit operators
`x & mask` keeps the bits that are 1 in `mask` and clears the others. `~x` flips every bit of `x`. A number literal
ending in `u`, such as `0xFFu` (eight 1-bits), is `unsigned`, so `~0xFFu` is a 32-bit value: every bit except those
eight.
@end

@details Deeper: what the compiler says
MSVC 19.51's words (`renders/compilers.out`). `static` written again: `'static' should not be used on member functions
defined at file scope` (error C2724). `constexpr` left out: `redefinition; 'constexpr' specifier mismatch` (error
C2475). `noexcept` left out: `redefinition; different exception specifications` (error C2382).
@end

@nudge
`FromPacked` has to make an `ApiVersion` and give it a word. Which constructor makes one you can then change?

@nudge
For `WithoutPatch`, which bits must survive? Can you write the result with `FromPacked`?

@mine

@seen

## Step 9 · Comparing versions {think sim=9} `[[nodiscard]] constexpr std::weak_ordering operator<=>(const ApiVersion& other) const noexcept;   constexpr bool operator==(const ApiVersion& other) const noexcept;`

Lesson 06 refuses a GPU whose version is below the floor, and Lesson 10 takes the lower of two versions. Both need
`<`. With `operator<=>` written, C++20 writes `<`, `<=`, `>` and `>=` from it. It does not write `==` from a
hand-written `<=>`, so `operator==` is written too.

```
bool older = ApiVersion{1, 3} < ApiVersion{1, 4};           // true: 1.3 is older than 1.4
bool newer = ApiVersion{2, 0} > ApiVersion{1, 9};           // true: 2.0 is newer than 1.9
bool same = ApiVersion{1, 3, 275} == ApiVersion{1, 3, 0};   // true: the same Vulkan, 1.3
```

One new word first: the answer is a **`std::weak_ordering`**. It says less, *equivalent* or greater. "Weak" means
that two versions can be equivalent without being the same: 1.3.0 and 1.3.275 are equivalent, yet `Patch()` tells
them apart.

**The contract.** Major decides, and minor decides only when the majors are equal; patch and variant take no part.
`==` agrees with `<=>`: `a == b` exactly when `a <=> b` says equivalent.

Two more cases:

| You compare | You get | Why |
|---|---|---|
| `ApiVersion{1, 3, 275} <=> ApiVersion{1, 3, 0}` | equivalent | patch takes no part |
| `ApiVersion(1, 3, 0, 1) > ApiVersion{1, 4}` | false | variant takes no part: 1.3 is below 1.4 (and `IsVulkan()` is the guard against comparing it at all) |

@byhand
Q: A version returns `packed_ <=> other.packed_`. What does `ApiVersion{1, 3, 275} > ApiVersion{1, 3, 0}` give? And the second row of the table?
A: `true`, because `0x00403113` is above `0x00403000`. The second row gives `true` too: `0x20403000` is above `0x00404000`, so a variant-1 version is "newer" than every Vulkan. The word holds patch and variant as well.
Q: A version compares the minors first, and the majors only on a tie. What does the trace's second line give?
A: `false`: 0 is below 9, and the majors are never looked at. 2.0 would count as older than 1.9.
Q: A version writes `==` as `packed_ == other.packed_`. What do the trace's third line and the table's first row give?
A: `false` and equivalent. The two operators disagree about the same pair, which is exactly what must never happen.

**Also required.** `constexpr`, `const` and `noexcept`, as declared (Step 8 said why).

**Write** `operator<=>` and `operator==`.

@details Need a reminder? Three-way comparison, <=>
`a <=> b` answers less, equivalent or greater in one result, and you compare that result with the literal `0`:
`(a <=> b) < 0` means `a` is less, `!= 0` means they differ. Two `uint32_t` values compared with `<=>` give a
`std::strong_ordering`, which turns into a `std::weak_ordering` by itself.
@end

@nudge
`Major()` and `Minor()` are given. What does `Major() <=> other.Major()` tell you, and when is it the whole answer?

@nudge
C++17 lets an `if` declare a name: `if (auto x = ...; x != 0)`. Where would that save a line?

@mine

@seen

## Step 10 · Planning extensions and layers {think sim=10} `[[nodiscard]] ExtensionPlan PlanExtensions(const std::vector<std::string>& available, const std::vector<std::string>& required, const std::vector<std::string>& optional);   [[nodiscard]] ExtensionPlan PlanLayers(const std::vector<std::string>& available, const std::vector<std::string>& required, const std::vector<std::string>& optional);`

This is Step 3's plan. It takes three lists of names: what the loader offers (`available`), what the program cannot
run without (`required`), and what it would like (`optional`). It returns an `ExtensionPlan` (given, in
`Devices/Extensions.hpp`): the names to `enable`, the required ones missing (`missingRequired`) and the optional ones
missing (`missingOptional`). Its `Ok()` (given) is true when no required name is missing. Nothing here calls Vulkan.

Single letters stand for names here, as in the tests:

```
ExtensionPlan plan = PlanExtensions({"A", "B", "C"},     // available: what the loader lists
                                    {"B", "X"},          // required
                                    {"C", "Y"});         // optional
// plan.enable:           B, C
// plan.missingRequired:  X
// plan.missingOptional:  Y
// plan.Ok():             false, because a required name is missing
```

**The contract.** Each name asked for is enabled if `available` holds it, and reported in its own missing list if not;
only a missing required name fails the plan. Each name is planned once, in the order asked, required names first.

More cases, each with the rule it shows:

| available | required | optional | enable | missingRequired | missingOptional | Ok() | The rule |
|---|---|---|---|---|---|---|---|
| none | A, B, C | none | none | A, B, C | none | false | every missing name is reported, so the error can name them all |
| none | none | D | none | none | D | true | a missing optional name never fails the plan: a machine without the SDK still runs |
| A | A, A | A | A | none | none | true | a name is enabled once |
| none | X, X | X | none | X | none | false | asked for both ways, a name is planned as required, and reported once |
| C, B, A, D | B, A | D, C | B, A, D, C | none | none | true | the order asked, required first, so two runs' logs compare |
| `VK_KHR_surface` | `vk_khr_surface` | none | none | `vk_khr_surface` | none | false | names match exactly, case included, as Vulkan's do |

`PlanLayers` follows the same rules, for layer names.

@byhand
Q: A version returns the plan as soon as it finds a required name missing. What is `missingRequired` in the table's first row?
A: A alone. B and C are never looked at, so the person fixes A, runs again, and meets B.
Q: In the fourth row, X is asked for as required (twice) and as optional. A version's optional loop skips only the names already in `enable`. What are the two missing lists?
A: X in `missingRequired`, and X in `missingOptional` too: reported twice, once as each. So "planned already" must look in every list a name can have gone to.
Q: A version keeps the enabled names in a `std::set`, or sorts them at the end. What is `enable` in the fifth row?
A: A, B, C, D: sorted, not in the order asked.
Q: Which list must be planned first, and why?
A: Required. Planned second, the required names would come after the optional ones in `enable`: the table's fifth row would give D, C, B, A. And the fourth row would report X twice, as optional and as required.

**Write** `PlanExtensions` and `PlanLayers`, in the new `frg/src/Devices/Extensions.cpp`.

@details Need a reminder? Does a vector hold a name?
`std::find(v.begin(), v.end(), 3)` looks through `v` for 3, and returns the place where it is, or `v.end()` when it
is not there. A vector, not a set: a set would lose the order, and the lists are a few dozen names, so searching them
costs nothing.
@end

@details Need a reminder? An unnamed namespace
`namespace { ... }` with no name makes what is inside this file's own: nothing outside can call it, and its names
cannot clash with another file's. [[Helpers]] of your own go there.
@end

@nudge
Extensions and layers follow the same rules. If you write the loop twice, the two copies will drift apart. What is
the shared piece?

@nudge
Two loops, one per list asked. For each name, what are the two questions, and which comes first?

@nudge
A small helper, "does this list hold this name?", keeps every condition short. How many lists does each loop's
"planned already" look in?

@mine

@seen

## Step 11 · Level names and the line {think sim=11} `std::string_view NameOf(LogLevel level) noexcept;   std::string FormatLogRecord(const LogRecord& record);`

Every console and file line has the same shape, whoever logged it (Step 4's columns). One function makes that line, so
the columns always line up, and the tests can call it with records they made. `NameOf` gives each level's word.

```
LogRecord r;                                       // a record made by hand, as the tests make them
r.level = LogLevel::Info;
r.category = "Device";
r.message = "Selected GPU 0";
r.file = "C:\\Users\\you\\frg\\src\\Devices\\Device.cpp";
r.line = 142;
r.millisecondsOfDay = 43471207;                    // 12:04:31.207, in milliseconds since midnight
std::string line = FormatLogRecord(r);             // the line, in the table below
```

@linux
The path in this trace is a Windows one. On Linux, `std::filesystem` splits a path at `/` only, so read `r.file` as
`frg/src/Devices/Device.cpp`.
@end

The line, 115 characters, counted from 0:

| Column | Characters | Text there |
|---|---|---|
| time, `HH:MM:SS.mmm`, 24-hour | 0 to 11 | `12:04:31.207` |
| a gap | 12 and 13 | two spaces |
| level, padded to 9 | 14 to 22 | `INFO` and five spaces |
| category, padded to 18 | 23 to 40 | `Device` and twelve spaces |
| the message's first line, padded to 60 | 41 to 100 | `Selected GPU 0` and 46 spaces |
| where: the file's name, a colon, the line | 101 to the end | `Device.cpp:142` |

**The contract.** `FormatLogRecord` builds the line in the table, with no newline at the end: each sink adds its own.
`NameOf` gives each level's word: `"DEBUG"`, `"INFO"`, `"WARNING"`, `"ERROR"`, `"CRITICAL"`, `"OFF"`.

More cases:

| The record | What the line holds | Why |
|---|---|---|
| category `"PipelineCacheStore"`, exactly 18 characters | `PipelineCacheStore  Selected GPU 0`: two spaces, though the column is full | a text as wide as its column, or wider, is kept whole and followed by two spaces, so the columns still separate |
| category `"AccelerationStructureBuilder"`, 28 | the whole name, then two spaces | a cut word can change what a message means |
| a message of exactly 60 characters | the message, two spaces, `Device.cpp:142` | the same rule, for the message's column |
| file {os|`C:\Users\you\frg\src\Devices\Device.cpp`|`frg/src/Devices/Device.cpp`}, as in the trace | `Device.cpp:142` | only the file's name: the full path is long, and differs between machines |
| message `"building the shadow pipeline\n<- loading shadow.frag"` | the first line, with `Device.cpp:142`; then a newline, 41 spaces and `<- loading shadow.frag` | a further line starts under the message's column, and the place stays on the first |
| `millisecondsOfDay` 5 | time `00:00:00.005` | two digits each, three for the milliseconds |
| `millisecondsOfDay` 86399999 | time `23:59:59.999` | a 24-hour clock |
| level Critical | `CRITICAL ` at characters 14 to 22 | the level's word, padded to 9 |

@byhand
Q: Why does the message's column start at character 41?
A: 12 for the time, 2 for the gap, 9 for the level and 18 for the category: 12 + 2 + 9 + 18 = 41. That is also where each further line of a message starts.
Q: A version pads with "if the text is longer than its column, add two spaces; otherwise pad it to the column". What does the table's first row show between the category and the message?
A: Nothing: `PipelineCacheStoreSelected GPU 0`. A text exactly as wide as its column is padded by 0 spaces, and the two columns run together.
Q: How do you get hours, minutes, seconds and milliseconds out of 43471207?
A: 43471207 / 3600000 is 12 hours; / 60000 % 60 is 4 minutes; / 1000 % 60 is 31 seconds; % 1000 is 207.
Q: A version keeps what follows the last `/` in `file`. What does the trace's line end with?
A: {os|`C:\Users\you\frg\src\Devices\Device.cpp:142`: the path has no `/`, so nothing is cut. The paths `std::source_location` gives here are written with `\` (`renders/compilers.out`), and a test formats one. `std::filesystem::path(file).filename()` splits at `\` as well as `/`.|`Device.cpp:142`, the right text: on Linux a path is written with `/`, and this version passes every test. On Windows it fails one. The paths there are written with `\`, so nothing is cut, where `std::filesystem::path(file).filename()` splits at `\` as well as `/`.}

**Also required.** `NameOf` is declared `noexcept`, and the definition says so too.

**Write** `NameOf` and `FormatLogRecord`, in the new `frg/src/Core/Log.cpp`.

@details Need a reminder? Writing numbers into a buffer: std::snprintf
`std::snprintf(buffer, sizeof buffer, "%04d-%d", year, day)` writes into a `char` array as `printf` writes to the
screen, and never writes more than `sizeof buffer` characters, the terminating zero included. In the format, a number
after `%` is a width, and a `0` before it pads with zeros: `%04d` writes 7 as `0007`.
@end

@details Need a reminder? Pieces of a string: std::string_view
`find(c)` gives where the first `c` is, or `npos` if there is none: in `"a,b"`, `find(',')` is 1. `substr(start, n)`
is `n` characters from `start`, and `substr(start)` everything from `start` to the end.
@end

@details Need a reminder? std::filesystem::path
A `std::filesystem::path` holds a file's path, and its members take it apart: `parent_path()`, `filename()`,
`extension()`. `/` joins two parts with {os|Windows' separator, `\`|Linux's separator, also `/`}. `string()` gives the path as it is held{os|, with `\` between the parts it joined|}; `generic_string()` gives it with `/` between every two parts{os||, which on Linux is the same text}.
@end

@details Deeper: a switch with no default
With a `case` for each of the six values and no `default:`, a compiler can warn when a seventh level is added and not
named. MSVC 19.51 does not at `TestEngine`'s `/W3`, nor at `/W4`: its warning C4062 is off until asked for. With
`/w34062` it warns, for `enum class E { A, B, C }` and a switch naming only `A` and `B`: `enumerator 'E::C' in switch
of enum 'E' is not handled` (`renders/compilers.out`). {os||GCC does warn here, with the `-Wall` that `TestEngine.sh` uses: `enumeration value 'C' not handled in switch`.} A `return` after the switch covers a value outside the enum.
@end

@nudge
The three columns are all "a text, padded to a width". What small helper would do all three?

@nudge
What should that helper do when the text is exactly as wide as the column?

@nudge
For the later lines: what do you search for, and where does each later line end?

@mine

@seen

## Step 12 · The log's shared state {think sim=12} `namespace Log { void SetLevel(LogLevel); void SetLevel(std::string_view, LogLevel); LogLevel LevelFor(std::string_view); void AddSink(...); void ClearSinks(); void Dispatch(const LogRecord&); void Reset(); }`

The levels and the list of sinks belong to the whole program, and any thread may log, set a level or add a sink at
any moment. This step writes the one place they live, and the `Log::` functions that use it.

```
LogRecord record;                              // an empty record, to hand on
Log::Reset();                                  // default Info, no category levels, no sinks
Log::SetLevel(LogLevel::Warning);              // default Warning
Log::SetLevel("Memory", LogLevel::Debug);      // Memory's own level: Debug
LogLevel forMemory = Log::LevelFor("Memory");  // Debug: Memory has its own
LogLevel forDevice = Log::LevelFor("Device");  // Warning: Device has none, so the default
auto memory = std::make_shared<MemorySink>();
Log::AddSink(memory);                          // sinks: memory
Log::Dispatch(record);                         // memory holds 1 record
Log::Reset();                                  // default Info again, no category levels, no sinks
```

**The contract.** `LevelFor` gives a category's own level if it has one, and the default level otherwise. `Dispatch`
hands a record to every sink, or to a `ConsoleSink` (Step 13) if there is none; `Reset` puts back Info, no levels, no sinks.

More cases:

| You do | What happens | Why |
|---|---|---|
| add two `MemorySink`s, then log one message | each holds the record | a file and a window can both log at once |
| `Log::ClearSinks()`, then `LogInfo() << "to the console alone" << End();` | standard error gets the formatted line, holding `  INFO     General           to the console alone`, and exactly one newline | a program that never set the log up still sees its messages |
| eight threads log 250 messages each, at once | all 2000 arrive, and no sink is ever entered by two threads at once | `Dispatch` holds the log's lock while it writes, so one line never lands inside another, and a console or file sink needs no lock of its own |
| `Log::Reset()` | Info, no category levels, no sinks | one test's settings never leak into the next |

Every other `Log::` function takes the lock too, since any thread may call it at any moment (checked only by reading
it: no test makes them race). The state starts as `Reset` leaves it (checked only by reading it: every test resets
first). It is made the first time it is used: a global made at start-up could be used by another file's start-up code
before it existed.

@byhand
Q: A version's `Reset` puts the levels back and keeps the sinks. After the trace's last line, another `Log::Dispatch(record)`: how many records does `memory` hold?
A: 2, where it should stay 1. The next test would find the last test's sink still there.
Q: A version of `Dispatch` takes no lock. The tests run eight threads of 250 messages each, through a sink that notices two threads inside it at once. What does it see?
A: Overlaps: two threads inside one sink at once. All 2000 messages still arrive, but a file or console line could be written in the middle of another.
Q: The per-category levels are a `std::map<std::string, LogLevel, std::less<>>`. What does the `std::less<>` buy `LevelFor`, which is given a `std::string_view`?
A: `find` can take the `std::string_view` as it is, without making a `std::string` first.

**Also required.** `SetLevel(LogLevel)` is declared `noexcept`, and its definition says so too. Define each function
by its qualified name (`Log::SetLevel`) outside any `namespace Log`: a typo in a name is then an error, not a new
function nobody calls.

**Write** the state and the seven `Log::` functions, in `Log.cpp`.

@details Need a reminder? std::mutex and std::lock_guard
A `std::mutex` is a lock that one thread holds at a time; another thread that asks for it waits. `std::lock_guard
lock(m);` takes `m` and releases it when `lock` goes out of scope, however the function leaves.
@end

@details Need a reminder? std::shared_ptr and std::make_shared
`std::make_shared<MemorySink>()` makes a `MemorySink` on the heap and returns a `std::shared_ptr` to it: a pointer that
counts its copies and destroys the object when the last copy goes. The log keeps one copy, the test another, so both
can reach the same sink.
@end

@details Need a reminder? A static object inside a function
`static T t;` inside a function is made the first time the function runs, and lives until the program ends. C++
guarantees that only one thread makes it, even if several call the function at once.
@end

@nudge
Where can one object live that every `Log::` function, on every thread, finds, and that exists before anyone uses it?

@nudge
What does each function do first, before it reads or changes anything?

@nudge
With no sink in the list, what writes the record? Does it need to be made anew each time?

@mine

@seen Nothing new passes yet: every log test still waiting writes a message, which needs Steps 13 to 15 as well.

## Step 13 · Sinks {quick sim=13} `ConsoleSink::Write, FileSink(path), ~FileSink(), FileSink::IsOpen, FileSink::Write, MemorySink::Write, Records, Clear`

A sink is a class with one virtual function, `Write(const LogRecord&)`, which `Dispatch` calls. Three are declared in
`Log.hpp`. Each is a few lines, and the decisions are about losing nothing.

```
std::filesystem::remove("run.log");           // run.log does not exist yet
LogRecord record;                              // a record to write
record.message = "written";
{
    FileSink file{"run.log"};                  // run.log opened for appending; file.IsOpen() is true
    file.Write(record);                        // run.log: 1 line, on disk already
}                                              // file's scope ends: run.log is closed
FileSink again{"run.log"};
again.Write(record);                           // run.log: 2 lines: added to, not wiped
FileSink nowhere{"/no/such/folder/run.log"};   // nowhere.IsOpen() is false
nowhere.Write(record);                         // writes nothing, and is no error
```

```
LogRecord record;                   // a record to keep
MemorySink sink;
sink.Write(record);                 // sink.Records(): 1 record
sink.Write(record);                 // sink.Records(): 2 records
sink.Clear();                       // sink.Records(): empty
```

**The contract.** Each sink's `Write` passes one record on: `ConsoleSink` and `FileSink` as its formatted line (Step 11)
and a newline, `MemorySink` as the record itself. The table says where each one puts it, and why.

| Sink | The rule | Why |
|---|---|---|
| `ConsoleSink` | writes to standard error | it is not fully buffered, so a finished line is out even if the program crashes next, and it stays apart from a program's real output |
| `FileSink` | opened once, when it is made, for appending | each run adds to the file instead of wiping it |
| `FileSink` | [[flushed]] after every line: pushed out of the stream's [[buffer]] to the file | the last lines before a crash are the ones you need, and a [[buffer]] dies with the program |
| `FileSink` | a file that will not open is no error: `IsOpen()` is false, and `Write` writes nothing | the program logs on, whatever happened to its file |
| `MemorySink` | `Records()` returns a copy, and `Clear()` empties that sink only | a test can read while other threads still log, and empty one sink between checks |
| `MemorySink` | `Write`, `Records` and `Clear` each hold its own lock, `mutex_` | a test can read while threads write. Checked only by reading it: `Dispatch` already holds the log's lock, and no test reads a `MemorySink` while threads write to it |

@byhand
Q: A version opens the file without asking to append. How many lines does `run.log` hold after `again.Write(record)`?
A: 1: opening it again wiped the first line.
Q: A version writes the line and the newline, and does not [[flush]]. The tests read the file while the sink still has it open. What do they find after `file.Write(record)`?
A: An empty file. The line is still in the stream's [[buffer]], and reaches the file only when the stream is [[flushed]] or closed.

**Also required.** `IsOpen` is `const noexcept` and `Records` is `const`, as declared. `~FileSink` is defined in
`Log.cpp`, as the default (Deeper says why).

**Write** the three sinks, in `Log.cpp`.

@details Need a reminder? A virtual function and override
`LogSink::Write` is virtual: `Dispatch` calls it through a `LogSink`, and the call reaches the `Write` of whichever sink
it really is. Each sink's declaration says `override`; outside the class, the definition is an ordinary
`void ConsoleSink::Write(const LogRecord& record)`.
@end

@details Deeper: why the file's stream lives behind a pointer
`FileSink` holds a `std::unique_ptr<State>`, a struct `Log.hpp` only declares. `Log.cpp` defines it, holding the
`std::ofstream`. So `Log.hpp` need not include `<fstream>`, and every file that includes the log stays as quick to
compile. For the same reason the destructor is defined in `Log.cpp`: `std::unique_ptr<State>` must see the whole
`State` to destroy it, and only that file does. {os|Microsoft's C library, which MSVC links,|Linux's C library, glibc,} gives standard error no
[[buffer]] at all, even when it goes to a file: after `fputs("x", stderr)`, with no flush, the byte is already in the
file{os| (`renders/compilers.out`)|}. The C standard requires only that it is not fully buffered.
@end

@nudge
`FileSink`'s constructor must make a `State` and open its stream. Which open mode keeps what the file already holds?

@nudge
`Write` must not touch a stream that never opened. What can it ask first?

@mine

@seen Nothing new yet: a message still has to be written (Step 14) and to carry text (Step 15).

## Step 14 · A message: begin, decide, end {think sim=14} `LogMessage(LogLevel level, std::source_location where);   ~LogMessage();   bool Enabled() const;   LogMessage& operator<<(LogCategoryName category);   LogMessage& operator<<(LogEnd);   LogDebug() ... LogCritical()`

`LogInfo()` makes a `LogMessage`, each `<<` adds to it, and `<< End()` writes it: one object, living for one
statement. This step writes its beginning and its end. From here on, each trace starts from `Log::Reset()`, with
`memory` added as a sink (Step 4).

```
LogInfo() << "twice" << End() << End();     // memory: "twice", once
LogInfo() << "forgotten";                   // memory: "forgotten" too: the destructor wrote it at the ;
LogDebug() << "hidden" << End();            // nothing new: Debug is below Info, the level in force
LogInfo() << "shown" << End();              // memory: "shown": Info is at the level in force
```

```
Log::SetLevel("Memory", LogLevel::Debug);
LogDebug() << LogCategory("Memory") << "shown" << End();   // memory: "shown", category "Memory"
LogDebug() << "hidden" << End();                           // nothing: General is still at Info
```

**The contract.** The constructor records the level, the place and the time; streaming a category sets it. `End()`
writes the message once, if its level is at or above its category's (General, if none); the destructor ends it if nobody did.

More cases:

| You write | What happens | Why |
|---|---|---|
| `LogError() << "e" << End();` then `LogCritical() << "c" << End();` | records of level Error, then Critical | `LogDebug()` to `LogCritical()` each make their own level |
| `Log::SetLevel(LogLevel::Warning);`, then an Info message and an Error message | the Info is dropped, the Error written | the level in force is Warning now |
| a message at Off, or a category set to Off | never written | Off means never. Checked only by reading it: no test logs at Off or sets it |

Nothing is decided until `End()`: only then is it certain which category, and so which level, applies.

@byhand
Q: A version has no "written already" flag. What does the first trace's first line leave in `memory`?
A: Three records, all "twice": each `End()` writes it, and so does the one the destructor streams.
Q: A version's destructor does nothing. What does the second line leave?
A: Nothing: "forgotten" is lost, and nobody sees it was ever written.
Q: A version's `Enabled()` asks "above", not "at or above". What does the first trace leave in `memory` at its end?
A: Nothing at all. Every message in it is Info or Debug, and an Info message at the level in force, Info, is now dropped too.
Q: A version's `Enabled()` always asks General's level, as a check made in the constructor would have to, before any category is streamed. What does the second trace's second line leave in `memory`?
A: Nothing: General is at Info, so "shown" is dropped, although Memory is at Debug.

**Also required.** A destructor is `noexcept` unless it says otherwise, and an exception leaving it would end the
program. Losing one line is better, so the destructor's `End()` goes inside a `try` that catches everything. The
members to use are `record_`, `categorySet_` and `written_`. The time is the local time of day in milliseconds, with
the hours, minutes and seconds from {os|`localtime_s`|`localtime_r`}, never plain `localtime`, which returns a [[buffer]] the C library
may share between threads. No test reads a live message's time: checked only by reading it.

**Write** the constructor, the destructor, `Enabled`, the two `operator<<`, and `LogDebug()` to `LogCritical()`.

@details Deeper: my code's time, run outside the tests
My code was run outside the tests{os| (`renders/compilers.out`)|}. A message's time matches {os|Windows' own clock|what `date` prints}. With the C
library told it is in Pacific time (`TZ=PST8PDT`), the time is eight hours earlier. So {os|`localtime_s`|`localtime_r`} gives local time.
@end

@details Need a reminder? std::source_location
`std::source_location::current()`, used as a default argument, is worked out at the call. So `LogInfo()` gets the
file, line and function of the line that called it, and passes them to the constructor as `where`:
`where.file_name()`, `where.line()`, `where.function_name()`.
@end

@details Need a reminder? Returning an object that cannot be copied
`LogMessage` cannot be copied or moved: its copy constructor is deleted, so it has no move constructor either.
Returning a temporary, `return T(...);`, still compiles: a temporary returned directly is built in the caller's place,
as C++17 guarantees, so nothing is copied. Returning a named local does not compile: MSVC 19.51 says
`attempting to reference a deleted function` (error C2280).
@end

@details Need a reminder? The time of day
`std::chrono::system_clock::now()` is the time now, and `to_time_t` turns it into the C library's `std::time_t`. A
`std::tm` holds a time broken into fields, such as `tm_hour`. {os|`localtime_s`|`localtime_r`} fills one in local time; look up the order
of its two arguments. {os||(Windows has `localtime_s` instead, with the two the other way round.)}
@end

@nudge
`End()` can be streamed twice, and the destructor streams it once more. What must `End()` remember?

@nudge
Which level does `Enabled()` compare with, and where does it find it? What if no category was streamed?

@mine

@seen Still nothing new: the tests' messages carry text, which is the next step.

## Step 15 · Streaming text and numbers {quick sim=15} `operator<<(std::string_view), (const char*), (char), (bool), (long long), (unsigned long long), (double), (float), (const std::filesystem::path&)`

Nine `operator<<` overloads. Each appends a value's text to the message and returns the message, so the next
`<<` continues it. The header already writes `std::string`, `int`, `long`, `unsigned` and `unsigned long` in terms of
these, so these nine cover every type the framework streams.

```
LogInfo() << -42 << ' ' << 18446744073709551615ull << ' ' << 0.1 << ' ' << 3.0 << End();
// text: "-42 18446744073709551615 0.1 3"
LogInfo() << 0.1f << ' ' << true << ' ' << false << End();      // text: "0.1 true false"
const char* nothing = nullptr;
LogInfo() << "name: " << nothing << End();                      // text: "name: (null)"
LogInfo() << (std::filesystem::path("apps") / "demo" / "lit.frag") << End();   // text: "apps/demo/lit.frag"
```

**The contract.** Each overload appends its value's text to the message and returns the message, so the next `<<`
continues it. The table says what text each kind of value becomes, and why.

| Value | Text | Why |
|---|---|---|
| a number | written with `std::to_chars`, with no precision: `3.0` is `3` | the shortest text that reads back as the same number; `std::to_chars` also ignores the machine's language settings |
| a `float` | converted as a `float`, in its own overload | its shortest text is often shorter than as a `double` |
| a null `const char*` | `(null)` | making a string from a null pointer is undefined behaviour, and a log must never be what crashes |
| `true`, `false`, a `char` | `true`, `false`, the one character | |
| a path | `generic_string()`: `/` between every two parts | one file logs one way, however its path was built. {os|`string()` gives `apps\demo` for `path("apps") / "demo"` and `apps/demo` for `path("apps/demo")` (`renders/compilers.out`); the tests refuse `string()`|On Linux `string()` gives the same text, so no test tells the two apart. On Windows it can give `apps\demo`, and a test refuses it} |

@byhand
Q: A version's `float` overload converts the value as a `double`. What does the `0.1f` line's text become?
A: `0.10000000149011612 true false`: that is the `float` 0.1 exactly, written as a `double`. (For `0.5f` the two agree.)
Q: A version writes a `double` with `std::to_string`. What does the first `LogInfo()` line's text become?
A: `-42 18446744073709551615 0.100000 3.000000`: six decimals, always.

**Write** the nine overloads, in `Log.cpp`.

@details Need a reminder? std::to_chars
`std::to_chars(first, last, value)` writes `value` into the characters from `first` up to `last`, and returns a result
whose `.ptr` points one past the last character written. It adds no terminating zero.
@end

@nudge
Which one overload does the real appending, and how can the others hand their text to it?

@mine

@seen A message now goes from `LogInfo()` to every sink: twelve tests pass at once.

## Step 16 · Streaming Vulkan values {quick sim=16} `operator<<(VkResult), (VkFormat), (VkPresentModeKHR), (VkExtent2D)`

`VK_ERROR_DEVICE_LOST` is much easier to read in a log than `-4`. Four more overloads stream Vulkan's values as words:

- `VkResult` (what a Vulkan call returned)
- `VkFormat` (how each pixel of a picture is stored; images are [Lesson 26](lesson:26)'s)
- `VkPresentModeKHR` (how finished pictures are handed to the screen)
- `VkExtent2D` (a width and a height).

`frg/include/Core/VkNames.hpp` (given) has a `NameOf` for each of the three enums: it returns the value's name, or an
empty string for a value it does not know.

```
LogInfo() << VK_ERROR_DEVICE_LOST << End();         // text: "VK_ERROR_DEVICE_LOST"
LogInfo() << VK_FORMAT_B8G8R8A8_SRGB << End();      // text: "VK_FORMAT_B8G8R8A8_SRGB"
LogInfo() << VK_PRESENT_MODE_FIFO_KHR << End();     // text: "VK_PRESENT_MODE_FIFO_KHR"
LogInfo() << VkFormat(123456) << End();             // text: "VkFormat(123456)": the table has no name for it
LogInfo() << VkExtent2D{1920, 1080} << End();       // text: "1920 x 1080"
```

**The contract.** A value with a name streams the name; one without streams the type's name and its number, as
`VkFormat(123456)`, since a newer driver can return a value the table has never heard of. An extent streams `1920 x 1080`.

@byhand
Q: A version streams only the number for a value with no name. What does the `VkFormat(123456)` line give?
A: `123456`, and nothing says it was a format.
Q: To stream the number, you write `*this << value`, where `value` is still the `VkFormat`. Which overload does `<<` pick?
A: `operator<<(VkFormat)`, this very function, because an exact match beats turning the enum into a number. It would call itself until the stack ran out. `static_cast<long long>(value)` picks Step 15's integer overload.

**Write** the four overloads, in `Log.cpp`.

@nudge
`NameOf(value)` returns a `std::string_view`. What does `.empty()` tell you?

@mine

@seen

## Step 17 · Validation messages {quick sim=17} `void LogValidationMessage(LogLevel level, std::string_view message, std::source_location where = std::source_location::current());   uint64_t ValidationErrorsOnThisThread() noexcept;   std::string LastValidationErrorOnThisThread();   LogLevel LogLevelFor(MessageSeverity severity) noexcept;`

`LogValidationMessage` is what Lesson 10's messenger calls for each message (Step 6). It logs the message, and counts
an error on the calling thread. `LogLevelFor` turns the messenger's severity into a log level: `MessageSeverity`, in
`Devices/Instance.hpp`, has the messenger's four, Verbose, Info, Warning and Error.

```
uint64_t before = ValidationErrorsOnThisThread();             // this thread's count so far
LogValidationMessage(LogLevel::Warning, "a warning");         // logged; the count is still before
LogValidationMessage(LogLevel::Error, "VUID-x: an error");    // logged; the count is before + 1
LogValidationMessage(LogLevel::Warning, "a later warning");   // logged; the count is still before + 1
std::string last = LastValidationErrorOnThisThread();         // "VUID-x: an error": the error, not the warning
LogLevel level = LogLevelFor(MessageSeverity::Verbose);       // Debug
```

```
uint64_t mine = ValidationErrorsOnThisThread();     // this thread's count
uint64_t theirs = 0;
std::thread([&theirs] {
    LogValidationMessage(LogLevel::Error, "VUID-y: another thread's error");
    theirs = ValidationErrorsOnThisThread();
}).join();                                         // theirs: 1, that thread's own count
uint64_t now = ValidationErrorsOnThisThread();     // now: the same as before the thread ran
```

**The contract.** The message is logged at its level and place, in the category Validation; an Error or Critical one is
also counted on this thread, and its text kept. `LogLevelFor` maps Verbose to Debug, and Info, Warning, Error to themselves.

More cases, and why:

| Case | What happens | Why |
|---|---|---|
| a Critical message | counted, and its text kept | Error and above count |
| a Warning, or anything below | logged, not counted | warnings are advice; Lesson 10 fails a call only for an error |
| a message at Off | not counted | checked only by reading it: no test logs at Off |

`Log.cpp` declares no category, so it writes `LogCategoryName{"Validation"}` itself. `LogLevelFor` belongs in
`Instance.cpp`: `MessageSeverity` is the instance's type, and the log knows nothing of Vulkan's messenger.

@byhand
Q: A version counts at Warning and above. After the trace's second line, what is the count?
A: before + 1, where it should still be before. A warning would fail the call that caused it.
Q: A version keeps one count for all threads. What is `now` in the second trace?
A: `mine` + 1: the other thread's error is counted against this thread's calls too.

**Also required.** `ValidationErrorsOnThisThread` and `LogLevelFor` are declared `noexcept`, and their definitions say
so too. `LogLevelFor` is a `switch` with a `return` after it, as `NameOf(LogLevel)` has (Step 11).

**Write** the three validation functions in `Log.cpp`, and `LogLevelFor` in `Instance.cpp`.

@details Need a reminder? A lambda, and std::thread
`[&theirs] { ... }` is a *lambda*: a function written on the spot. The names in the square brackets are what it may
use from around it; `&` means by reference, so it can change them. `std::thread(f)` starts running `f` on a new
thread; `.join()` waits until it has finished.
@end

@details Need a reminder? thread_local
`thread_local` in front of a variable gives each thread its own copy of it, made when the thread first uses it.

```
thread_local int calls = 0;   // one per thread: a thread that adds to it sees only its own
```
@end

@nudge
`LogInfo()` and its siblings each have a fixed level. Which way of making a message takes any level, and a place?

@nudge
Where do the count and the text live, so that each thread has its own?

@mine

@seen

## Step 18 · Assertions {think sim=18} `void SetAssertHandler(std::function<void(const AssertionInfo&)> handler);   void AssertionFailed(std::string_view condition, std::string_view message, std::source_location where = std::source_location::current());`

`FRG_ASSERT(condition, message)`, given in `src/Core/Macros.hpp` (Step 5), calls `AssertionFailed` when the condition
is false. `AssertionFailed` reports the bug (Step 6). `SetAssertHandler` installs a handler, or, given `nullptr`, puts
the default back. `AssertionInfo` (given, in `Log.hpp`) is what a handler is given: the condition, the message and
the place.

```
AssertionInfo seen{};                                   // what the handler is given, once it is called
SetAssertHandler([&seen](const AssertionInfo& info) { seen = info; });   // keeps it, and returns
int index = 9, count = 4;
FRG_ASSERT(index < count, "bindless index past the end");
// memory: one record, Critical, category "Assert",
//         "Assertion failed: index < count — bindless index past the end"
// seen:   condition "index < count", message "bindless index past the end", this line
SetAssertHandler(nullptr);                              // the default again: stop the program
```

**The contract.** `AssertionFailed` reports a bug in two parts: first a line in the log, then the handler, or a stop.
`SetAssertHandler` installs the handler, and `nullptr` puts the default back. The table gives each part, and why.

| Part | The rule | Why |
|---|---|---|
| the line | Critical, in the category Assert: `"Assertion failed: "` and the condition, then `" — "` and the message if there is one, at the place given | what follows may never return, so the line saying what went wrong is out first. The message part is checked only by reading it: the test looks only for the condition |
| the handler | called with the condition, the message and the place; then `AssertionFailed` returns | the one way back: how a test checks that a bug was caught |
| the handler's lock | released before the handler is called | the handler may assert again, or install another handler |
| no handler | stop in a debugger, if one is attached; then `std::abort()` | the program's state is already wrong, and carrying on spreads the damage. No test can stop or abort, so this is checked only by reading it |

{os|A debugger is attached when `IsDebuggerPresent()` is not 0. To stop in it: `__debugbreak()`.|A debugger is attached when the line `TracerPid:` of the file `/proc/self/status` holds a number other than 0: the debugger's process. To stop in it: `std::raise(SIGTRAP)`.}

@byhand
Q: The handler is shared between threads, so it is kept under a mutex. A version calls it while still holding that mutex, and the handler calls `SetAssertHandler`. What happens?
A: {os|The program ends.|The call never returns.} `SetAssertHandler` asks for the same `std::mutex` on the same thread, which is undefined behaviour. {os|MSVC's `std::mutex` notices and throws `std::system_error` (`resource deadlock would occur`), nothing on that thread catches it, and `TestEngine` reports the test as `CRASHED`.|On Linux the thread waits for a lock it holds itself: the test gives up after 10 seconds, and fails. (On Windows, MSVC's `std::mutex` notices and throws, and the test is reported as `CRASHED`.)} So: copy the handler under the lock, let the lock go, then call the copy.
Q: `FRG_ASSERT(index < 16, "never shown");` with `index` 9. What is logged, and is the handler called?
A: Nothing, and no: the condition holds.
Q: Why is the line logged before the handler is looked at?
A: Without a handler, `AssertionFailed` never returns. Logged afterwards, the line saying what went wrong would never be written.

**Also required.** {os|Two lines at the top of `Log.cpp`, after the includes and before `namespace FRG::Core`: `#include <intrin.h>`, Microsoft's header for `__debugbreak`, and a declaration of `IsDebuggerPresent` written by hand (it is in my code). Declaring it saves including `<windows.h>`, whose macros (`min`, `max`, `ERROR`) break ordinary code.|Nothing beyond the headers `Pch.hpp` includes. My code serves both systems, so it holds Windows' lines too, between `#ifdef _WIN32` and `#else`: yours needs only Linux's.}

**Write** `SetAssertHandler` and `AssertionFailed`, in `Log.cpp`.

@details Deeper: my code's stop, run outside the tests
My code builds with {os|MSVC 19.51 at `TestEngine`'s `/W3`|GCC 16.2 at `TestEngine`'s `-Wall`} with no warnings, and was run outside the tests{os| (`renders/compilers.out`)|}. With no handler and no debugger, the Critical line reaches standard error, then the program
ends with exit code {os|`0xC0000409`|134}, the code a plain `std::abort()` ends with too. Started under a debugger{os||, `gdb`}, it stops at
{os|`__debugbreak()`|`std::raise(SIGTRAP)`} instead.
@end

@details Need a reminder? std::function
`std::function<void(const AssertionInfo&)>` holds anything that can be called with an `AssertionInfo`: a lambda, a
function. An empty one converts to `false`. Copying one copies what it holds.
@end

@nudge
The line, the handler, the debugger, the abort: in what order, and which of them may return?

@nudge
Where must the lock be released, relative to calling the handler?

@nudge
`AssertionInfo` holds the message as a `std::string`, and you have a `std::string_view`. Does one turn into the other
by itself?

@mine The lines from `#ifdef _WIN32` to `#endif` go at the top of `Log.cpp`, after the includes and before
`namespace FRG::Core`; the rest goes inside the namespace. Where the two systems differ, `#ifdef _WIN32` keeps one's
lines from the other's compiler: yours needs only your system's.

@seen

## Step 19 · The instance builder's setters {quick sim=19} `InstanceBuilder& SetApplicationName(std::string name); ...`

`InstanceBuilder` is a readable way to fill in an `InstanceDesc`, the plain struct that describes an instance
(`Devices/Instance.hpp` names its fields). A builder only collects: Lesson 10's `Build` makes the instance from what it
collected. Every setter returns the builder, so calls chain. (`VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR` below is one of
Vulkan's instance flags; what it does does not matter here.)

```
InstanceBuilder builder;
builder.SetApplicationName("frginfo")                     // applicationName: "frginfo"
       .SetApplicationVersion(1, 2, 3)                    // applicationVersion: 1.2.3, packed
       .AddRequiredExtension("VK_KHR_surface")            // requiredExtensions: VK_KHR_surface
       .AddOptionalExtension("VK_EXT_debug_utils")        // optionalExtensions: VK_EXT_debug_utils
       .AddFlags(VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR)   // flags: that bit, 0x1
       .AddFlags(0x80000000u);                            // flags: 0x80000001, both bits
const InstanceDesc& desc = builder.Desc();                // what the setters built
```

**The contract.** Each setter stores its value in its own field of the builder's `desc_`, changes nothing else, and
returns the builder:

| Setter | Field |
|---|---|
| `SetApplicationName`, `SetEngineName` | `applicationName`, `engineName` |
| `SetApplicationVersion`, `SetEngineVersion` | `applicationVersion`, `engineVersion`, packed as `VK_MAKE_API_VERSION(0, major, minor, patch)`, as `VkApplicationInfo` takes them |
| `SetDesiredApiVersion`, `SetMinimumApiVersion` | `desiredApiVersion`, `minimumApiVersion` |
| `AddRequiredExtension`, `AddOptionalExtension`, `AddRequiredLayer`, `AddOptionalLayer` | each appends to its own list, in the order called: the order they are planned in (Step 10) |
| `SetValidation`, `SetMessageSeverities`, `SetDebugCallback` | `enableValidation`, `messageSeverities`, `debugCallback` |
| `AddFlags` | ORed into `flags`: added to what is there, not put in its place |

So two parts of a program can each add the flag they need, and a flag added to Vulkan after FRG was written still
gets through.

@byhand
Q: What number does `SetApplicationVersion(1, 2, 3)` store?
A: `0x00402003`: 1 [[moved]] up 22 places, 2 [[moved]] up 12, and 3.
Q: A version's `AddFlags` assigns instead of ORing. What are the flags at the end of the trace?
A: `0x80000000` alone: the portability bit is gone.

**Write** the fourteen setters, in `Instance.cpp`.

@details Need a reminder? Taking a string by value, then moving it
A function that keeps a string can take it by value, `void Keep(std::string s)`, and move it on where it is kept. A
caller passing a temporary then pays no copy. A caller passing a named string pays the one copy that cannot be
avoided.
@end

@nudge
Each body is two statements. What is the second one, in every setter?

@mine

@seen

## Step 20 · Chaining your own structures {think sim=20} `InstanceBuilder& AddExtensionStruct(void* structure);`

A Vulkan create-info can be extended: its `pNext` field points to one more structure, whose own `pNext` can point to
another, a chain ([Lesson 06](lesson:6), Step 5, explains it; its Step 14 links one). The builder cannot have a setter
for every structure, so it keeps yours, in order. Each begins with `sType`, its type, and `pNext`, so any of them can
be read as a `VkBaseInStructure` to learn its type.

The trace uses two structures an instance's chain may hold: `VkValidationFeaturesEXT`, which turns on extra checks of
the validation layer, and `VkLayerSettingsCreateInfoEXT`, which carries settings for layers. It counts bugs with a
handler (Step 18):

```
int bugs = 0;
SetAssertHandler([&bugs](const AssertionInfo&) { ++bugs; });   // counts the bugs reported, and returns
VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
InstanceBuilder builder;
builder.AddExtensionStruct(&features);     // extensionStructs: &features
builder.AddExtensionStruct(&settings);     // extensionStructs: &features, &settings     bugs 0
```

**The contract.** A structure is appended after those added before. These are bugs instead: a null pointer, the same
structure again, a second of a type Vulkan allows once. Each is reported with `AssertionFailed`, and nothing is added.

Then, one after another, on the same builder:

| You add | What happens | `AssertionFailed` is given |
|---|---|---|
| `&features` again | refused: the same structure twice. Its `pNext` would end up pointing at itself | `"unique sType"`, `"the same structure was added twice"` |
| `&more`, a second `VkValidationFeaturesEXT` | refused: Vulkan allows that type only once in a chain | `"unique sType"`, `"a structure of type VK_STRUCTURE_TYPE 1000247000 is already in the chain, and Vulkan allows that type only once"` |
| `nullptr` | refused: nothing can be read through a null pointer | `"structure != nullptr"`, `"AddExtensionStruct was given a null structure"` |

Every call returns the builder, refused or not. The message names a type by its number
(`VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT` is 1000247000), because `VkNames.hpp` has no names for structure types;
Lessons 06 and 10 write a type the same way.

A few types may repeat. Two `VkDebugUtilsMessengerCreateInfoEXT` give `vkCreateInstance` two messengers, so a builder
given two different ones keeps both. `MayRepeatInChain(type)` in `Core/VkNames.hpp` (given, generated from the Vulkan
registry) says whether a type is one of them.

@byhand
Q: Which check has to come first, and why?
A: The null check. Every other check reads the structure's `sType`, and reading through a null pointer is undefined behaviour.
Q: A version refuses a structure only for a repeated type, and has no same-pointer check. A builder holds two different `VkDebugUtilsMessengerCreateInfoEXT`, `a` and `b`; you add `&a` again. What does the builder hold?
A: `a`, `b`, `a`: the type may repeat, so nothing objects. Linked, `a`'s `pNext` would point back along the chain to itself. The same pointer must be refused even for a type that may repeat.
Q: After a refusal, the test's handler returns. Why must nothing have been added?
A: The builder must still describe a valid instance. Adding the structure anyway would put the bug into the chain.

**Write** `AddExtensionStruct`, in `Instance.cpp`.

@details Deeper: which types may repeat in an instance's chain
`VUID-VkInstanceCreateInfo-sType-unique` requires each `sType` in the chain to be unique, "with the exception of
structures of type `VkDebugUtilsMessengerCreateInfoEXT`, `VkExportMetalObjectCreateInfoEXT`, or
`VkLayerSettingsCreateInfoEXT`". The table covers every kind of chain, so it lists more than these three. The registry
of Vulkan-Docs 1.4.357 (`vk.xml`) marks 16 types `allowduplicate`. The others cannot be in an instance's chain at all:
`VUID-VkInstanceCreateInfo-pNext-pNext` lists the seven structure types that can. The counts and the texts are in
`renders/registry.out`.
@end

@nudge
Every refusal reads something about the structure, except one. Which check must come before any reading?

@nudge
For each structure already kept, there are two questions. What are they, and does one of them need
`MayRepeatInChain`?

@mine

@seen All {os|39|38} pass.

# Run the tests

## Step 21 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second runs this lesson's and every one
before it.

```
cd frg
TestEngine.bat 5
TestEngine.bat 5 upto
```

@tests
A version compares by major and minor only | patch and variant take no part
A version can be taken apart and put back together | `FromPacked` and the readers agree
Clearing the patch field leaves everything else alone | only the low 12 bits change
A non-zero variant is not a newer Vulkan | `IsVulkan` (given) refuses it
Required extensions that exist are enabled | the ordinary path
Every missing required extension is reported, not just the first | no early return
A missing optional extension never fails the plan | `Ok()` looks at required only
A name is never enabled twice | the skip at the top of each loop: enabled once, and reported missing once
Extension names are matched exactly | plain string equality
The enabled list has a stable, predictable order | required first, each list in the order asked
Layer planning follows the same rules as extensions | one plan for both
Validation messages are logged at the matching level | `LogLevelFor`
An instance builder starts from InstanceDesc's defaults | the builder holds a default `InstanceDesc` (given)
Every instance setter lands in its field | one assignment per setter
Extensions and layers keep their order, required apart from optional | four lists, appended in order
Instance flags accumulate | `|=`
Your own structures chain in the order you add them | appended in order
A structure type twice, or no structure, is a bug | the assertions, and nothing added
A type Vulkan allows more than once can be chained more than once | `MayRepeatInChain`
A message reaches the sinks with its level, category and text | one record, whole
Where a message was written is captured without being typed | `std::source_location`
A class names its category once, in its declaration | `FRG_LOG_CATEGORY` and name lookup
Outside a class, the file's category applies; with none named, General | `FRG_LOG_CATEGORY_FILE`, and General
Any string type streams | one `string_view` overload, and `"(null)"`
Numbers and booleans stream as they read | `std::to_chars`
A path streams in full, with forward slashes | `generic_string()`
Vulkan values stream by name | `NameOf`, or the number
End writes once; a forgotten End still writes | `written_`, and the destructor
Messages below the level in force are dropped | `Enabled()`
Every line has the same shape | `FormatLogRecord`'s columns
A long category and a long message keep their words, and still separate | pad, never cut; two spaces even at exactly the column's width
A message of several lines keeps its later lines under the first | 41 spaces
Every sink receives every message; clearing leaves the console | `Dispatch`, and with no sink the formatted line on standard error
A file sink writes the formatted lines | read while the sink is still open (the [[flush]]), then a second sink on the file adds to it (`std::ios::app`)
Messages from many threads arrive whole | the mutex in `Dispatch`: no sink is ever written by two threads at once
Validation messages are logged, and errors counted on their thread | `thread_local`; Error and Critical counted, warnings not
Level names read as the columns show them | `NameOf(LogLevel)`
A failed assertion is logged as critical, with its condition, and reaches the handler | `AssertionFailed`, with the handler called after the lock is released
A Windows path keeps only the file's name | `std::filesystem::path(file).filename()`, which splits at `\` as well as `/`

**Done when** all {os|39|38} pass{os|| (the test of a Windows path is in Windows' list only)}, and `TestEngine.bat 5 upto` passes too: Lesson 01's tests still pass with Lesson 05's code
beside them.

@details Deeper: how the tests themselves were tested
75 wrong versions of the reference engine's Lesson 05 code (which passes the same {os|39|38} tests as my answer), each with
one mistake, were run (`renders/mutations.out`). {os|68|66} of them fail at least one of these tests. Among them: a column
made narrower, {os|a Windows path cut at the last `/`, |}a lock left out, a list sorted, a flag replaced instead of added
to. {os|3 never reach the tests: the compiler refuses them (`static` written again on `FromPacked`, `constexpr` or
`noexcept` left off `WithoutPatch`). 4 pass all 39|2 never reach the tests: the compiler refuses them (`static` written
again on `FromPacked`, `constexpr` left off `WithoutPatch`). 7 pass all 38. Three of these are caught on Windows only:
`noexcept` left off `WithoutPatch`, which GCC builds with a warning, a path cut at the last `/` (Step 11), and `string()`
in place of `generic_string()` (Step 15). The other 4 pass on Windows too}, and the steps say so where they belong, as "checked only by reading it":

- the default level before any `Reset`, and `MemorySink`'s own lock (Steps 12 and 13)
- a message at `Off` (Step 14)
- the message part of an assertion's line (Step 18).
@end

@box At work
Every test application you write for a driver starts with the instance, and the first support question is often "it
does not work on my machine". Logging, at Info, what the loader offered, what was asked for and what was enabled, in
one line each, answers most of those questions from the log alone. The version rules from Step 1 matter there: a line
saying, in effect, "asked for 1.4, the loader offers 1.3, using 1.3" is the framework working correctly, not failing.
@end

# Going deeper

@details Why operator== is written, and not derived from operator<=>
C++20 derives `==` from `<=>` only when `<=>` is defaulted (`= default`), because a defaulted one compares every member
in order and the compiler then knows `==` can do the same. A hand-written `<=>` could mean anything, so the language
makes you write `==` too. Here the two must agree, and they do: both look at major and minor only.
@end

@details Why the log decides at End, and what that costs
Because the level is checked at `End()`, a message below the level is still built: its text is appended, its numbers
formatted, and then it is dropped. For the handful of messages an engine writes per frame, that is nothing. A message
in a loop that runs a million times a frame would be different, and the answer is to ask the level before building
the message at all: `if (Log::LevelFor("Memory") <= LogLevel::Debug) { LogDebug() << ... << End(); }`. (Not
`if (LogDebug().Enabled())`: that makes a message just to ask, and asks about the General category, not yours; when
it is enabled, the message then writes an empty line as it is destroyed.)
@end

@details Why std::source_location and not __FILE__ and __LINE__
`__FILE__` and `__LINE__` are macros: they say where they are written, so a function that wants its caller's place has
to be a macro too. `std::source_location::current()`, used as a default argument, is evaluated at the call, so an
ordinary function gets its caller's file, line and function name. That is what lets `LogInfo()` be a function.
@end

# Where this shows up next

- [Lesson 06](lesson:6) compares each GPU's version, as an `ApiVersion`, with the lowest FRG accepts, and keeps a
  reason for every GPU it refuses. [Lesson 10](lesson:10) reads each GPU's version from Vulkan, and logs the GPU it
  chose, or, when none will do, every GPU's reason.
- [Lesson 10](lesson:10) creates the instance from the builder, negotiates the version from Step 1, connects the
  validation messenger to Step 17, and turns failures into errors that say what went wrong.
