/**
 * @file    Test106SceneUpdate.cpp
 * @brief   Lesson 106. Uploading only what changed: the dirty tracker's ranges, each frame slot's own, and their checks;
 *          on the GPU, six frames with two in flight drawn from the copies the ranges keep up to date.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test106Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <GpuDriven/SceneUpdate.hpp>

#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::GpuDriven;

namespace
{
constexpr VkDeviceSize kObject = 64u;   // one object's transform and bounds
using Lines = std::vector<std::string>;

// Lesson 106's scene, Step 2: sixteen objects, object i at (4 + (i mod 4) x 16, 4 + (i div 4) x 16), moving 2 pixels
// right on each frame f with (i + f) mod 3 = 0; one vec4 each.
std::array<float, 64> SceneAt(uint32_t frame)
{
    std::array<float, 64> s{};
    for (uint32_t i = 0; i < 16u; ++i)
    {
        float x = 4.0f + float(i % 4u) * 16.0f;
        for (uint32_t f = 0; f <= frame; ++f)
            if ((i + f) % 3u == 0u) x += 2.0f;
        s[i * 4u] = x;
        s[i * 4u + 1u] = 4.0f + float(i / 4u) * 16.0f;
    }
    return s;
}

// The picture the test shader draws of a scene, worked out on the CPU, one packed RGBA8 word a pixel.
std::vector<uint32_t> PictureOf(const std::array<float, 64>& s)
{
    std::vector<uint32_t> out(64u * 64u, 0xFF000000u);
    for (uint32_t y = 0; y < 64u; ++y)
        for (uint32_t x = 0; x < 64u; ++x)
            for (int i = 0; i < 16; ++i)
            {
                const int ox = int(s[size_t(i) * 4u]), oy = int(s[size_t(i) * 4u + 1u]);
                if (int(x) >= ox && int(x) < ox + 4 && int(y) >= oy && int(y) < oy + 4)
                {
                    const auto u8 = [](float v) { return uint32_t(std::lround(v * 255.0f)); };
                    out[y * 64u + x] = u8(float((i * 5) % 16) / 15.0f) | u8(float((i * 11) % 16) / 15.0f) << 8 |
                                       u8(float(16 - i) / 16.0f) << 16 | 0xFF000000u;
                }
            }
    return out;
}
} // namespace

TEST_SUITE("L106") {

FRG_TEST("Marking an object makes every slot's copy of it stale, and nothing else",
         "With two frames in flight, a change is missing from both copies of the scene until each uploads it. The other "
         "objects are unchanged, and an object never marked is stale in no slot.",
         "MarkDirty sets the object's bit for every slot; IsStale reads one bit.")
{
    DirtyTracker t(8u, 2u);
    CHECK_FALSE(t.IsStale(3u, 0u));
    CHECK(t.MarkDirty(3u));
    CHECK(t.IsStale(3u, 0u));
    CHECK(t.IsStale(3u, 1u));
    CHECK_FALSE(t.IsStale(2u, 0u));
    CHECK_FALSE(t.IsStale(4u, 1u));
    CHECK_FALSE(t.IsStale(8u, 0u));   // an object that does not exist
}

FRG_TEST("Nothing changed, nothing to upload",
         "A frame where no object moved copies nothing. A tracker that always "
         "returns the whole scene is correct and wastes the bandwidth this lesson "
         "exists to save.",
         "Only stale objects produce ranges.")
{
    DirtyTracker t(100u, 2u);
    CHECK(t.TakeUploads(0u, kObject, 0u).empty());
}

FRG_TEST("One changed object is one range, at its own offset",
         "Object 7 of 64 bytes each lives at byte 448.",
         "offset = object x objectSize, size = objectSize.")
{
    DirtyTracker t(100u, 2u);
    t.MarkDirty(7u);
    const auto r = t.TakeUploads(0u, kObject, 0u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0].offset == 7u * kObject);
    CHECK(r[0].size == kObject);
}

FRG_TEST("Neighbouring changes become one range",
         "Objects 3, 4 and 5 are contiguous in the buffer. Three copy regions where "
         "one will do costs per-region overhead for nothing.",
         "Extend the current range when the next stale object follows it directly.")
{
    DirtyTracker t(100u, 2u);
    t.MarkDirty(3u); t.MarkDirty(5u); t.MarkDirty(4u);
    const auto r = t.TakeUploads(0u, kObject, 0u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0].offset == 3u * kObject);
    CHECK(r[0].size == 3u * kObject);
}

FRG_TEST("A small gap is copied over; a large one is not",
         "Objects 10 and 12 with 11 unchanged: copying 11 too makes one region of "
         "three objects instead of two regions. With maxGap 1 they merge; with 0 "
         "they do not. And 10 and 20 never merge at maxGap 1.",
         "Merge when the clean objects between two stale ones number at most maxGap.")
{
    DirtyTracker a(100u, 1u);
    a.MarkDirty(10u); a.MarkDirty(12u);
    const auto merged = a.TakeUploads(0u, kObject, 1u);
    REQUIRE(merged.size() == 1u);
    CHECK(merged[0].offset == 10u * kObject);
    CHECK(merged[0].size == 3u * kObject);   // 10, 11 and 12: the gap is copied too, and 12 is not cut off
    DirtyTracker b(100u, 1u);
    b.MarkDirty(10u); b.MarkDirty(12u);
    CHECK(b.TakeUploads(0u, kObject, 0u).size() == 2u);
    DirtyTracker c(100u, 1u);
    c.MarkDirty(10u); c.MarkDirty(20u);
    CHECK(c.TakeUploads(0u, kObject, 1u).size() == 2u);
}

FRG_TEST("Object 0 starts the first range, whatever maxGap is",
         "Before the first stale object there is no range to grow. Object 0 with maxGap 1 is 0 - (-1) - 1 = 0 clean "
         "objects after 'no object at all', and a merge then grows ranges.back() of an empty list, which is undefined: "
         "measured (Lesson 106, Step 8), that mistake crashed the run. If this test crashes, look there first.",
         "Merge only when there is a last range: lastStale is not -1.")
{
    DirtyTracker t(4u, 1u);
    t.MarkDirty(0u); t.MarkDirty(2u);
    const auto r = t.TakeUploads(0u, kObject, 1u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0].offset == 0u);
    CHECK(r[0].size == 3u * kObject);   // 0, 1 and 2: the clean object 1 copied over
}

FRG_TEST("A change reaches every frame in flight",
         "With two frames in flight there are two copies of the scene. Slot 0 "
         "uploading a change does not update slot 1's copy; slot 1 must upload it "
         "on its own frame. Clear both at once and slot 1 keeps the old position: "
         "measured (Step 3), frames 1 to 5 each wrong by 80 to 192 pixels.",
         "TakeUploads clears only its own slot's bit.")
{
    DirtyTracker t(100u, 2u);
    t.MarkDirty(42u);
    CHECK(t.TakeUploads(0u, kObject, 0u).size() == 1u);
    CHECK(t.IsStale(42u, 1u));
    CHECK(t.TakeUploads(1u, kObject, 0u).size() == 1u);
    CHECK(t.TakeUploads(0u, kObject, 0u).empty());
    CHECK(t.TakeUploads(1u, kObject, 0u).empty());
}

FRG_TEST("A change after a slot uploaded makes it stale again",
         "Slot 0 uploaded object 5, then object 5 moved again. Slot 0's copy is out "
         "of date once more.",
         "MarkDirty sets the stale bit for every slot, whatever they did before.")
{
    DirtyTracker t(10u, 2u);
    t.MarkDirty(5u);
    (void)t.TakeUploads(0u, kObject, 0u);
    t.MarkDirty(5u);
    CHECK(t.IsStale(5u, 0u));
    CHECK(t.IsStale(5u, 1u));
}

FRG_TEST("Marking twice uploads once",
         "An object moved by physics and then by animation in the same frame is "
         "one upload, not two.",
         "Stale is a bit, not a count.")
{
    DirtyTracker t(10u, 1u);
    t.MarkDirty(2u); t.MarkDirty(2u);
    const auto r = t.TakeUploads(0u, kObject, 0u);
    REQUIRE(r.size() == 1u);
    CHECK(r[0].size == kObject);
}

FRG_TEST("An object that does not exist is refused",
         "An id past the end would set a bit nothing reads and, in a careless "
         "implementation, write past the tracker's own array.",
         "Return false and change nothing.")
{
    DirtyTracker t(10u, 2u);
    CHECK_FALSE(t.MarkDirty(10u));
    CHECK(t.TakeUploads(0u, kObject, 0u).empty());
}

FRG_TEST("Ranges come out in order, never overlapping",
         "The specification, since 1.4.358, forbids two destination regions of one vkCmdCopyBuffer that write the "
         "same bytes (VUID-vkCmdCopyBuffer-pRegions-12482); neither registry here, 1.3.275 nor 1.4.357, has such a "
         "rule, and the 1.4.357 layer reported no error for it (Lesson 106, Step 4). Sorted ranges make the merge a "
         "single pass.",
         "Walk objects in increasing order.")
{
    DirtyTracker t(100u, 1u);
    for (uint32_t o : {50u, 2u, 70u, 3u, 90u}) t.MarkDirty(o);
    const auto r = t.TakeUploads(0u, kObject, 0u);
    CHECK(ValidateRanges(r, 100u * kObject).empty());
    for (size_t i = 1; i < r.size(); ++i) CHECK(r[i - 1].offset + r[i - 1].size <= r[i].offset);
}

FRG_TEST("Upload bytes add up",
         "The number the lesson compares with re-uploading the whole scene.",
         "Sum of the sizes.")
{
    CHECK(UploadBytes({{0u, 64u}, {128u, 192u}}) == 256u);
    CHECK(UploadBytes({}) == 0u);
}

FRG_TEST("Invalid ranges are reported",
         "An overlap, a range past the end of the buffer, and an empty range: each a validation error or undefined "
         "behaviour if handed to vkCmdCopyBuffer.",
         "Each range against the buffer's size, then each pair against each other.")
{
    CHECK(ValidateRanges({{0u, 128u}, {64u, 64u}}, 1024u) == Lines{"ranges 0 and 1 both write bytes 64 to 128"});
    CHECK(ValidateRanges({{960u, 128u}}, 1024u) == Lines{"range 0, bytes 960 to 1088, runs past the buffer's 1024"});
    CHECK(ValidateRanges({{0u, 64u}, {128u, 0u}}, 1024u) == Lines{"range 1 is empty"});
    CHECK(ValidateRanges({{0u, 64u}, {64u, 64u}}, 1024u).empty());
    // Near 2^64, offset + size wraps: 128 bytes at 2^64 - 64 end at 2^64 + 64, which wraps to 64, inside the buffer, and
    // 96 at 2^64 - 48 end at 2^64 + 48. Both run past the buffer, they share bytes, and every number is the true one.
    CHECK(ValidateRanges({{0xFFFFFFFFFFFFFFC0ull, 128u}, {0xFFFFFFFFFFFFFFD0ull, 96u}}, 1024u) ==
          Lines{"range 0, bytes 18446744073709551552 to 18446744073709551680, runs past the buffer's 1024",
                "range 1, bytes 18446744073709551568 to 18446744073709551664, runs past the buffer's 1024",
                "ranges 0 and 1 both write bytes 18446744073709551568 to 18446744073709551664"});
    // Larger than the buffer: bufferSize - size would wrap, so size > bufferSize is asked first.
    CHECK(ValidateRanges({{0u, 2048u}}, 1024u) == Lines{"range 0, bytes 0 to 2048, runs past the buffer's 1024"});
    // Each range of a pair is asked: the later one listed first, apart; and an empty one inside another shares nothing.
    CHECK(ValidateRanges({{128u, 64u}, {0u, 64u}}, 1024u).empty());
    CHECK(ValidateRanges({{0u, 128u}, {64u, 0u}}, 1024u) == Lines{"range 1 is empty"});
}

FRG_TEST("Every problem is said, each range's first, then the pairs",
         "A list with four faults says four things: whoever reads it fixes them all at once, not one a run.",
         "For each range in order: empty, then past the end. Then each pair, the earlier range first.")
{
    CHECK(ValidateRanges({{0u, 0u}, {900u, 200u}, {950u, 100u}}, 1024u) ==
          Lines{"range 0 is empty", "range 1, bytes 900 to 1100, runs past the buffer's 1024",
                "range 2, bytes 950 to 1050, runs past the buffer's 1024", "ranges 1 and 2 both write bytes 950 to 1050"});
}

FRG_TEST("A slot that does not exist uploads nothing and changes nothing",
         "Slot 2 of two frames in flight is a caller's bug: answering with the slot 0 or 1 ranges, or clearing either "
         "one's bits, would hide it. And bit 2 of a stale mask is not a slot of this tracker. A shift by 32 or more is "
         "undefined in C++; on x86-64, where the course was measured, a shift by 32 came out as a shift by 0, so an "
         "unchecked slot 32 read and cleared slot 0's bit (Lesson 106, Step 10).",
         "slot >= framesInFlight: no ranges, IsStale false, the other slots' bits kept, and no shift by the slot at all.")
{
    DirtyTracker t(10u, 2u);
    t.MarkDirty(4u);
    CHECK(t.TakeUploads(2u, kObject, 0u).empty());
    CHECK(t.TakeUploads(32u, kObject, 0u).empty());   // past 31: no shift by 32, which C++ leaves undefined
    CHECK(t.TakeUploads(40u, kObject, 0u).empty());   // nor by 40
    CHECK_FALSE(t.IsStale(4u, 2u));
    CHECK_FALSE(t.IsStale(4u, 32u));
    CHECK_FALSE(t.IsStale(4u, 40u));
    CHECK(t.IsStale(4u, 0u));
    CHECK(t.IsStale(4u, 1u));
}

FRG_TEST("Thirty-two frames in flight are 32 bits, all set",
         "A tracker of 32 slots is the most a uint32_t holds: 1 << 32 is undefined in C++, so the mask of every slot "
         "cannot be made by shifting.",
         "With 32 slots MarkDirty sets all 32 bits; framesInFlight above 32 is taken as 32, and 0 as 1.")
{
    DirtyTracker t(4u, 32u);
    t.MarkDirty(1u);
    CHECK(t.IsStale(1u, 0u));
    CHECK(t.IsStale(1u, 31u));
    DirtyTracker none(4u, 0u);
    none.MarkDirty(2u);
    CHECK(none.IsStale(2u, 0u));
    CHECK(none.TakeUploads(0u, kObject, 0u).size() == 1u);
    DirtyTracker many(4u, 40u);   // more than 32: taken as 32
    many.MarkDirty(1u);
    CHECK(many.IsStale(1u, 0u));
    CHECK(many.IsStale(1u, 31u));
    CHECK_FALSE(many.IsStale(1u, 32u));
    CHECK(many.TakeUploads(32u, kObject, 0u).empty());
}

FRG_TEST("The lesson's scene: 37 changes, far fewer bytes",
         "1,000 objects of 64 bytes, 37 of them moving in three clusters. The whole "
         "scene is 64,000 bytes a frame; the changes, merged with gaps of up to two, "
         "are a handful of ranges and a small fraction of that.",
         "TakeUploads with maxGap 2 over the scene.")
{
    DirtyTracker t(1000u, 2u);
    for (uint32_t o = 100u; o < 112u; ++o) t.MarkDirty(o);          // a crowd: 12, contiguous
    for (uint32_t o = 400u; o < 430u; o += 2u) t.MarkDirty(o);      // a flock: 15, every other one
    for (uint32_t o : {7u, 250u, 251u, 600u, 601u, 602u, 800u, 950u, 951u, 999u}) t.MarkDirty(o);   // 10 scattered
    const auto r = t.TakeUploads(0u, kObject, 2u);
    CHECK(UploadBytes(r) < 64000u / 10u);
    CHECK(r.size() <= 10u);
    CHECK(ValidateRanges(r, 1000u * kObject).empty());
}

FRG_TEST("On the GPU: six frames, two in flight, every object drawn where it is",
         "Lesson 106, Step 2's scene: two copies of the scene, one for each frame slot, each frame copying from staging "
         "only the ranges its slot's TakeUploads gives, then drawing from that copy. Step 3 measured the bug this catches: "
         "every slot cleared when one uploads, and frames 1 to 5 each wrong by 80 to 192 pixels.",
         "MarkDirty every object once at the start, and each object that moved each frame; TakeUploads(slot, 16, 1) "
         "clears only that slot's bits.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Device& device = kit->gpu.device;
        auto layout = DescriptorSetLayoutBuilder()
                          .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .Build(device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u).Build(device);
        REQUIRE(sets);
        Buffer staging = FRG::Test::MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        Buffer picture = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::vector<Buffer> scenes;
        std::vector<VkDescriptorSet> slotSets;
        for (uint32_t s = 0; s < 2u; ++s)
        {
            scenes.push_back(FRG::Test::MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                              MemoryUsage::HostCached));
            std::memset(scenes.back().MappedData(), 0, 256u);   // what a copy never received is at (0, 0)
            REQUIRE(scenes.back().Flush());                      // HostCached memory need not be coherent
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            DescriptorWriter()
                .WriteBuffer(0u, picture.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                .WriteBuffer(1u, scenes.back().Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                .Update(device, *set);
            slotSets.push_back(*set);
        }
        const FRG::Test::RawCompute draw(device.Handle(), std::span<const uint32_t>(test106::k_draw_comp), layout->Handle());
        DirtyTracker tracker(16u, 2u);
        for (uint32_t o = 0; o < 16u; ++o) tracker.MarkDirty(o);
        for (uint32_t frame = 0; frame < 6u; ++frame)
        {
            const uint32_t slot = frame % 2u;
            const auto now = SceneAt(frame);
            if (frame > 0u)
            {
                const auto before = SceneAt(frame - 1u);
                for (uint32_t i = 0; i < 16u; ++i)
                    if (now[i * 4u] != before[i * 4u]) tracker.MarkDirty(i);
            }
            std::memcpy(staging.MappedData(), now.data(), 256u);
            const std::vector<CopyRange> ranges = tracker.TakeUploads(slot, 16u, 1u);
            REQUIRE(ValidateRanges(ranges, 256u).empty());
            std::vector<VkBufferCopy> regions;
            for (const CopyRange& r : ranges) regions.push_back({r.offset, r.offset, r.size});
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                if (!regions.empty())
                    vkCmdCopyBuffer(cb, staging.Handle(), scenes[slot].Handle(), uint32_t(regions.size()), regions.data());
                VkMemoryBarrier toShader{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT};
                vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 1u, &toShader, 0u, nullptr,
                                     0u, nullptr);
            });
            draw.Dispatch(*kit, slotSets[slot], 64u);
            const std::vector<uint32_t> want = PictureOf(now);
            const std::vector<uint32_t> got = FRG::Test::Words(picture, 64u * 64u);
            int unlike = 0;
            for (size_t k = 0; k < want.size(); ++k)
                for (int c = 0; c < 3; ++c)
                    if (std::abs(int((got[k] >> (8 * c)) & 0xFFu) - int((want[k] >> (8 * c)) & 0xFFu)) > 2) { ++unlike; break; }
            CHECK_MESSAGE(unlike == 0, "frame " << frame << ", slot " << slot << ": " << unlike << " pixels unlike the scene now");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
