# FRG house style

Every header, source file and test in the engine track follows this. It is short
on purpose: a style guide nobody finishes reading is a style guide nobody applies.

If you disagree with something here, change it here first, then change the code.
A rule that lives only in your head is not a rule.

---

## 1. Naming

| Thing | Convention | Example |
|---|---|---|
| Types (class, struct, enum) | `PascalCase` | `MemoryAllocator`, `DeviceVerdict` |
| Methods and free functions | `PascalCase()` | `ScoreDevice()`, `FindMemoryType()` |
| Local variables and parameters | `camelCase` | `familyIndex`, `handleType` |
| Private data members | `camelCase_` | `instance_`, `familyIndex_` |
| Public data members (plain structs) | `camelCase` | `BufferDesc::usage`, `DeviceDesc::queueFamilyIndex` |
| Constants and `constexpr` | `kPascalCase` | `kApiFloor`, `kMaxRayTypes` |
| Enum values (`enum class`) | `PascalCase` | `LogLevel::Warning` |
| Namespaces | lowercase, short | `frg` |
| Macros (engine only) | `FRG_UPPER_SNAKE` | `FRG_ASSERT`, `FRG_TRY` |
| File names | match the primary type, in its module's folder | `include/Devices/Instance.hpp`, `src/Devices/Instance.cpp` |

The trailing underscore on private members is the one rule people push back on.
It earns its place: inside a method, `instance_` versus `instance` instantly tells
you whether you are touching object state or a local, with no scrolling and no IDE.
It also frees the clean name for constructor parameters, as `Queue` does in `Device.hpp`,
`Queue(VkQueue handle, uint32_t familyIndex) noexcept : handle_{handle}, familyIndex_{familyIndex} {}`,
without `this->` games.

## 2. Formatting

- Braces on their own line (Allman) for functions, classes and any block of more
  than one line. A one-line body stays on its line: `if (!ok) return Err(...);`.
- 4-space indent. No tabs.
- About 120 columns. Break when it helps reading, not because a counter says so.
- One blank line between functions.
- `#pragma once`, never include guards.
- Includes, in a `.cpp`: its module's `"Pch.hpp"` first (the standard library
  headers that module uses), then the file's own header, then the other engine
  headers it needs, as `<Module/Header.hpp>`, then third-party ones.
- Includes, in a header: exactly what its own declarations need, and nothing an
  implementation needs: engine headers, Vulkan, the standard library, each group
  together.

## 3. Comments

Three kinds, and they have different jobs.

**File banner.** Every file opens with one. What this file is for, and any context
a reader needs that is not obvious from the code. This is where you explain *why*
the file exists, not what it contains.

**Declaration comments.** Above every public declaration in a header. State the
contract: what it does, what it requires of the caller, what it guarantees, and
how it fails. Use `///` for a line or two, and a `/** */` block with `@brief` for more, so
tooling (Doxygen) can pick it up. From `Devices/PhysicalDevice.hpp`:

```cpp
/**
 * @brief   Judges one device.
 * @details Rejection always explains itself: "no suitable GPU found" with no
 *          reason is among the least actionable errors an application can emit.
 *          Scoring, for suitable devices only: discrete beats integrated beats
 *          the rest, and device-local memory breaks ties within a type.
 *
 * @par What must hold
 * A device that fails a requirement is not suitable, is not scored, and its rejectReason says why. The checks come
 * in this order, and the reason names the first that fails: the API version (a Vulkan version, at least the floor),
 * the required extensions, the subgroup operations, then a queue family meeting every demand simultaneously. That
 * last one is the bug this exists to prevent. A suitable device has the first such family in @c queueFamily, and a
 * score.
 */
[[nodiscard]] DeviceVerdict ScoreDevice(const DeviceDescription& device,
                                        const DeviceRequirements& requirements);
```

**Implementation comments.** Inside function bodies, using `//`. Only for things
the code cannot say itself: why this order, why this looks wrong but isn't, which
spec paragraph forced this. Never restate the line below you.

```cpp
// Not SPIR-V: refused here, before a driver can crash on it (found 28 September, by Lesson 21's tests).
```

A comment that repeats the code is worse than no comment, because it becomes a
lie the first time someone edits one and not the other.

## 4. Object orientation, and where to stop

Use classes for **lifetime and invariants**. A `Buffer` that cannot exist without
valid memory bound to it is a class doing its job.

Do not use classes for **grouping loose data that the GPU will read**. That is a
layout decision, and the GPU's needs win.

Concrete rules:

- No `virtual` unless two implementations exist *today*. Speculative interfaces
  age badly. Mark classes `final` by default; remove it when you need to.
- Never `virtual` in a path that runs per-draw or per-frame.
- Rule of five, or rule of zero. Nothing in between. If you write a destructor,
  you have decided what copying and moving mean; say so explicitly, even if the
  answer is `= delete`.
- Resource types are non-copyable. Two objects owning one `VkBuffer` means two
  destroy calls on one handle.
- Movable where it buys something (returning from a factory). Moved-from objects
  must be safely destructible, which means nulling the source handles.
- Prefer handles or indices into flat arrays over pointer graphs for anything
  you traverse often.

## 5. Error handling

The engine does not throw. Anything that can fail returns a `Result`: the value,
or the reason there is none (Lesson 10). An object that needs Vulkan to exist is
made by a function that returns `Result<T>` (`Instance::Create`, a builder's
`Build`), so a half-made object is never handed out.

A broken promise by the caller (a null handle passed where one is required, an
index out of range) is a bug in the program, not a failure to report: `FRG_ASSERT`
stops there, with the reason.

Every `VkResult` is checked. No "this one can't fail". Inside the engine, Lesson 10's
macros make that one line: `FRG_CHECK(vkCall(...))` turns a failed call into an error
returned from the function, and `FRG_TRY(auto x, Make())` passes on the error of a
`Result`. The macros live in `frg/src/Core/Macros.hpp`, which an app never sees. An app
writes `Core::Call("vkCall", [&] { return vkCall(...); })`, which returns a
`Result<void>`, and passes on an error with `if (!x) return x.GetError();`.

## 6. Testing

Public behaviour is tested. Private helpers are tested through the public surface.

A test names one property. If you cannot name the property in the test title,
you do not yet know what you are testing.

Prefer pure functions for anything with real logic in it. A function that takes
facts and returns a decision can be tested on a laptop with no GPU, in
microseconds, with fabricated inputs that would be difficult to produce on real
hardware. This is the single highest-leverage design decision in the library and
most Vulkan code does not make it.

## How a lesson is written

The engine style above is about code. This is about the prose, and it exists
because the first draft of the course failed at it: pages that told an
experienced engineer which decisions had been made, instead of teaching anyone
the thing. The rules below are what changed.

### The scenario must be a story a beginner can follow

The opening scenario is not a teaser and not a war story. It is the reason the
lesson exists, told so that someone who has never met the topic understands what
is about to go wrong and why they should care.

- Start where the reader already lives: ordinary C++, a game they have played, a
  bug anyone could hit. Not inside the failure of a system they have not built yet.
- Explain the thing before it breaks. A scenario that opens on a validation error
  assumes the reader knows what was supposed to happen.
- Say what the reader would reasonably expect, then show what actually happens.
  The gap between those two is the lesson.

Bad, and the reason this section exists: *"A validation error at shutdown: a
buffer destroyed twice. You find the call site and it looks fine."* — the reader
does not yet know what a handle is, what destroys it, or why anything would
destroy it twice.

### Build the idea up, do not state its conclusions

Every explanation earns its conclusions in this order: what the thing is; how it
generally works; what goes wrong if you do the obvious thing; why the fix works;
what it costs. A sentence like *"one template is one place to be correct"* is the
last line of that chain, and on its own it teaches nothing.

- Show the naive version first, in code, and let it fail.
- Then the fix, and say plainly what is better and what is worse about it.
- Prefer a worked example to an assertion. If you write that something is slow,
  wrong or subtle, show the case.

### Every number is explained where it appears

If a number appears — 32 lanes, 64 bytes, 256 vertices, 16 bytes of alignment —
the same paragraph says where it comes from, who decides it, whether it differs
by device, and how the reader finds theirs. A number the reader cannot account
for is a number they will mistrust or, worse, hardcode.

### No one-line summaries standing in for explanation

Each thing the reader implements gets a real explanation: what it is for, what
would happen without it, and what a reader might wrongly assume. "In one line:
an empty wrapper that owns nothing" was in the first draft of every lesson, 139
times over, and it described the shape of the code rather than its purpose.

### It should read like someone explaining, not like notes

Full sentences, in an order that carries the reader. Tables and lists are for
things that are genuinely parallel — a comparison, a set of options — not a way
to avoid writing the connective tissue between ideas.

### Say it once, and open the box first

Added 27 November, after the pages had grown to say one fact up to six times and
still left the thing itself a black box. Lesson 01 is the first page written this
way; the others follow.

- **Explain once.** Every new word is defined and every "why" is given, once,
  where it is needed. Saying a thing twice is not explaining it more fully.
- **Open the box before building.** What the thing is for, where it sits, then
  one example followed through with numbers.
- **One new word at a time**, with its own sentence and a small example.
- **Show before telling.** A picture, a table or a trace first, sentences after.
- **Never dictate the code.** A step that asks for code gives a *trace* (code
  that calls the function, with the state after each line), the contract, any
  further cases, and questions to work by hand. It shows the function from
  outside; how it works inside is for the learner to find.
- **Details that are true but not needed** to write the code go in a closed box.
