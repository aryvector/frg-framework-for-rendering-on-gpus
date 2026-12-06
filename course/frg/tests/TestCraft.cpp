/**
 * @file    TestCraft.cpp
 * @brief   Checks on how you wrote it, not only on what it does.
 *
 * @details Every other test file asks whether your implementation behaves
 *          correctly. This one asks whether the types you produced have the
 *          properties the design claims for them — the things a reviewer would
 *          raise and a behavioural test never catches.
 *
 *          Most of these are @c static_assert, so they fail at compile time
 *          with a message naming the property. The rest are advisories: they
 *          report a concern without failing the run, because the right answer
 *          sometimes depends on a trade-off only you can judge.
 */
#include "TestSupport.hpp"
#include <Devices/ApiVersion.hpp>
#include <Resources/Buffer.hpp>
#include <Devices/Device.hpp>
#include <Presentation/FrameRing.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/Result.hpp>
#include <Presentation/Swapchain.hpp>
#include <Core/UniqueHandle.hpp>

#include <type_traits>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Presentation;

namespace
{
struct Deleter { void operator()(int) const noexcept {} };
using Handle = UniqueHandle<int, Deleter>;
}

// ---- ownership types must be move-only -------------------------------------
static_assert(!std::is_copy_constructible_v<Handle>,
              "UniqueHandle must not be copyable: two owners means a double destroy");
static_assert(!std::is_copy_assignable_v<Handle>,
              "UniqueHandle must not be copy-assignable, for the same reason");
static_assert(std::is_move_constructible_v<Handle>,
              "UniqueHandle must be movable or it cannot be returned from a factory");

// ---- moves must be noexcept, or containers silently copy or fail ------------
static_assert(std::is_nothrow_move_constructible_v<Handle>,
              "Move must be noexcept: vector uses move_if_noexcept and copying is deleted");
static_assert(std::is_nothrow_move_assignable_v<Handle>,
              "Move assignment must be noexcept for the same reason");

// ---- every resource type follows the same rule ------------------------------
static_assert(!std::is_copy_constructible_v<Instance>, "Instance must be move-only");
static_assert(!std::is_copy_constructible_v<Device>, "Device must be move-only");
static_assert(!std::is_copy_constructible_v<Buffer>, "Buffer must be move-only");
static_assert(!std::is_copy_constructible_v<Swapchain>, "Swapchain must be move-only");
static_assert(!std::is_copy_constructible_v<MemoryAllocator>, "MemoryAllocator must be move-only");

// ---- value types must stay cheap -------------------------------------------
static_assert(std::is_trivially_copyable_v<ApiVersion>,
              "ApiVersion is passed by value everywhere; it must stay trivially copyable");
static_assert(sizeof(ApiVersion) == sizeof(uint32_t),
              "ApiVersion must be exactly the packed word, with no padding or extra members");
static_assert(std::is_trivially_copyable_v<Allocation>,
              "Allocation is a plain value handed back by the allocator; keep it trivial");
static_assert(std::is_trivially_copyable_v<FrameRing>,
              "FrameRing is four integers; it should cost nothing to copy");

// ---- constexpr claims must hold --------------------------------------------
static_assert(ApiVersion{1u, 3u}.Major() == 1u,
              "ApiVersion accessors must work at compile time");
static_assert(FrameRing{2u}.Slots() == 2u,
              "FrameRing must be usable in a constant expression");

TEST_SUITE("craft")
{

FRG_TEST("Your types have the properties the design claims",
         "The static assertions above run at compile time. If this file "
         "compiles, every one of them held: move-only where ownership is "
         "involved, noexcept moves so containers work, trivially copyable "
         "where a type is passed by value.",
         "If the build failed here rather than this test, read the assertion "
         "message. Each one names the property and why it matters.")
{
    CHECK(true);
}

FRG_TEST("Result stays small enough to return freely",
         "Every fallible call in the library returns one. An implementation "
         "that stores the value and the error side by side rather than as "
         "alternatives makes every call more expensive than it needs to be.",
         "A variant holds one alternative at a time. If this advises, check "
         "you did not add a bool or a second member alongside it.")
{
    FRG_ADVISE(sizeof(Result<int>) <= sizeof(Error) + sizeof(int) + sizeof(void*),
               "Result<int> is larger than an Error plus an int plus a word. That "
               "usually means the value and the error are stored side by side "
               "rather than as alternatives of a variant.");
    CHECK(sizeof(Result<int>) > 0u);
}

FRG_TEST("UniqueHandle costs no more than the handle and its deleter",
         "The wrapper exists to add safety, not size. With an empty deleter it "
         "should be the same size as the raw handle, which is what empty base "
         "optimisation or a [[no_unique_address]] member buys you.",
         "If this advises, your deleter is being stored as a full member even "
         "though it has no state. It is a legitimate design choice, but worth "
         "making deliberately rather than by accident.")
{
    FRG_ADVISE(sizeof(Handle) <= sizeof(int) * 2,
               "UniqueHandle is noticeably larger than the handle it wraps. With "
               "a stateless deleter it can be the same size. Look up "
               "[[no_unique_address]] and decide whether you want it here.");
    CHECK(sizeof(Handle) >= sizeof(int));
}

FRG_TEST("Observers are const and cheap",
         "A method that only reads should say so. Const-correctness is not "
         "decoration: it is what lets a caller hold your object by const "
         "reference, and what stops an accidental mutation compiling.",
         "The assertions check that Get and operator bool are callable on a "
         "const object. If they fail, drop the const from the object rather "
         "than from the method and see what else breaks — usually a lot.")
{
    const Handle handle;
    CHECK_FALSE(static_cast<bool>(handle));
    CHECK(handle.Get() == int{});
}

} // TEST_SUITE
