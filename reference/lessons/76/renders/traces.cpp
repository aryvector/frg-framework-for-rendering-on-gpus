// Lesson 76's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 76 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. The lesson's answer is two apps, not engine
// code, so traces.py links no answer of its own: the traces call the reference engine (TilesInLevel, TileCount,
// IsInMipTail, ChooseEvictions, EncodeTexel) and work the apps' arithmetic as the READMEs give it (the camera, the
// wanted tiles, a pixel's tile, the copy regions, the mean of four, the floor's level, the arrivals). What the apps do
// with each mistake is measured by renders/appvariants.py, not here: the byhand_ traces check the arithmetic of the
// By-hand answers that are worked, not run. The tile shapes and the mip tail are the RX 9070 XT's, as
// renders/trace.out logged them.
#include <Formats/Formats.hpp>
#include <GpuMemory/Sparse.hpp>
#include <GpuMemory/Streaming.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

using namespace FRG;

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
static long Stored(float of1) { return std::lround(of1 * 255.0f); }   // a value of 0 to 1 as a UNORM byte, rounded

// The README's camera, in texels.
static glm::vec2 CameraAt(uint64_t frame)
{
    const float f = static_cast<float>(frame);
    return {1024.f + 760.f * std::sin(0.12f * f), 250.f + 10.f * f};
}

// App A's WantedTiles, as the README gives it: every tile within 176 texels, nearest first.
static std::vector<uint32_t> WantedTiles(glm::vec2 camera)
{
    std::vector<std::pair<float, uint32_t>> near;
    for (uint32_t ty = 0u; ty < 16u; ++ty)
        for (uint32_t tx = 0u; tx < 16u; ++tx)
        {
            const glm::vec2 corner{static_cast<float>(tx) * 128.f, static_cast<float>(ty) * 128.f};
            const glm::vec2 nearest = glm::clamp(camera, corner, corner + 128.f);
            if (glm::length(camera - nearest) <= 176.f)
                near.push_back({glm::length(camera - (corner + 64.f)), ty * 16u + tx});
        }
    std::sort(near.begin(), near.end());
    std::vector<uint32_t> ids;
    for (const auto& n : near)
        ids.push_back(n.second);
    return ids;
}

// App A's push constants, as Step 10 asks for them.
struct View
{
    glm::vec2 camera;
    float radius;
    float tiles;
    float frame;
};

// floor.frag's FloorUv at a pixel's middle (x, y) of the 512 x 512 target.
static glm::vec2 FloorUv(float x, float y)
{
    const glm::vec2 p{x / 512.f * 2.f - 1.f, y / 512.f * 2.f - 1.f};
    const float depth = 1.f / std::max(p.y + 0.6f, 0.02f);
    return glm::vec2(p.x * depth, depth) * 0.4f;
}

// App B's texture as this GPU laid it out (renders/trace.out): tiles of 256 x 128, a tail from level 3.
static GpuMemory::SparseImageLayout GlassLayout()
{
    GpuMemory::SparseImageLayout glass{};
    glass.extent = {1024u, 1024u};
    glass.mipLevels = 11u;
    glass.tile = {256u, 128u};
    glass.pageBytes = 65536u;
    glass.mipTailFirstLevel = 3u;
    glass.mipTailBytes = 65536u;
    return glass;
}

// =====================================================================================================================
// Step 8: the chart's colour, and the whole target
TRACE(step8)
{
    VkClearColorValue chart{{0.090f, 0.110f, 0.165f, 1.f}};                 // stored in the target as 23, 28, 42
    CHECK(Stored(chart.float32[0]) == 23 && Stored(chart.float32[1]) == 28 && Stored(chart.float32[2]) == 42);
    VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};  // level 0, one level; layer 0, one layer
    CHECK(all.baseMipLevel == 0u && all.levelCount == 1u && all.baseArrayLayer == 0u && all.layerCount == 1u);
}

// Step 9: the map's tiles, from the layout QuerySparseLayout gave here
TRACE(step9)
{
    GpuMemory::SparseImageLayout map{};            //~
    map.extent = {2048u, 2048u};                   //~
    map.mipLevels = 1u;                            //~
    map.mipTailFirstLevel = 1u;                    //~
    map.tile = {128u, 128u};                       // R8G8B8A8_UNORM's tile here: 128 x 128 texels
    map.pageBytes = 65536u;                        // one tile's memory, a page: 64 KiB
    VkExtent2D tiles = GpuMemory::TilesInLevel(map, 0u);   // 16 x 16
    CHECK(tiles.width == 16u && tiles.height == 16u);
    uint64_t count = GpuMemory::TileCount(map);    // 256 tiles: 16 MiB if each had its page
    CHECK(count == 256u && count * map.pageBytes == 16u * 1024u * 1024u);
}

// Step 9's By-hand answers
TRACE(byhand_step9)
{
    GpuMemory::SparseImageLayout map{};
    map.extent = {2048u, 2048u};
    map.mipLevels = 1u;
    map.mipTailFirstLevel = 1u;
    map.tile = {128u, 128u};
    map.pageBytes = 65536u;
    // the budget: 48 pages, 3 MiB, of 256 tiles
    CHECK(48u * map.pageBytes == 3u * 1024u * 1024u);
    // a tile of 256 x 128: 8 x 16 tiles, 128 in all
    map.tile = {256u, 128u};
    CHECK(GpuMemory::TilesInLevel(map, 0u).width == 8u && GpuMemory::TilesInLevel(map, 0u).height == 16u);
    CHECK(GpuMemory::TileCount(map) == 128u);
    // tile (tx, ty) has the id ty x 16 + tx: (7, 8) is 135, and id 135 is back at 135 % 16 = 7, 135 / 16 = 8
    CHECK(8u * 16u + 7u == 135u && 135u % 16u == 7u && 135u / 16u == 8u);
}

// Step 10: one pixel of map.frag at frame 87, worked on the CPU
TRACE(step10)
{
    glm::vec2 uv{48.5f / 512.f, 240.5f / 512.f};   // pixel (48, 240): uv (0.0947, 0.4697)
    CHECK(Near(uv.x, 0.0947f, 0.00005f) && Near(uv.y, 0.4697f, 0.00005f));
    glm::vec2 tile = glm::floor(uv * 16.f);        // (1, 7): the tile under it
    CHECK(tile.x == 1.f && tile.y == 7.f);
    glm::vec2 camera = CameraAt(87u) / 2048.f;     // (0.1847, 0.5469): frame 87's camera, as pushed
    CHECK(Near(camera.x, 0.1847f, 0.00005f) && Near(camera.y, 0.5469f, 0.00005f));
    glm::vec2 nearest = glm::clamp(camera, tile / 16.f, (tile + 1.f) / 16.f);   // (0.125, 0.5): its point nearest the camera
    CHECK(nearest.x == 0.125f && nearest.y == 0.5f);
    float d = glm::distance(nearest, camera);      // 0.0759: within 176 / 2048 = 0.0859, so wanted
    CHECK(Near(d, 0.0759f, 0.00005f) && Near(176.f / 2048.f, 0.0859f, 0.00005f) && d <= 176.f / 2048.f);
    View view{camera, 176.f / 2048.f, 16.f, 87.f}; // 20 bytes: camera at 0, radius at 8, tiles 12, frame 16
    CHECK(sizeof(View) == 20u && offsetof(View, camera) == 0u && offsetof(View, radius) == 8u &&
          offsetof(View, tiles) == 12u && offsetof(View, frame) == 16u && view.tiles == 16.f);
}

// Step 10's By-hand answers
TRACE(byhand_step10)
{
    // pixel (48, 48): tile (1, 1); its nearest point to frame 87's camera is far outside the circle: the chart
    const glm::vec2 uv{48.5f / 512.f, 48.5f / 512.f};
    const glm::vec2 tile = glm::floor(uv * 16.f);
    CHECK(tile.x == 1.f && tile.y == 1.f);
    const glm::vec2 camera = CameraAt(87u) / 2048.f;
    const glm::vec2 nearest = glm::clamp(camera, tile / 16.f, (tile + 1.f) / 16.f);
    CHECK(glm::distance(nearest, camera) > 0.4f);
    // one pixel of the 512 target is 1 / 512 of the map, 4 texels: fwidth(uv.x)
    CHECK(1.f / 512.f * 2048.f == 4.f);
    // the grid line: fract(uv x 16) below one pixel x 16 = 0.03125, the tile's first pixel column of 32
    CHECK(16.f / 512.f == 0.03125f && 0.03125f * 32.f == 1.f);
    // pixel (400, 176): tile (12, 5)
    CHECK(std::floor(400.5f / 512.f * 16.f) == 12.f && std::floor(176.5f / 512.f * 16.f) == 5.f);
}

// Step 11: frame 87's wanted tiles, and one eviction
TRACE(step11)
{
    std::vector<uint32_t> wanted = WantedTiles(CameraAt(87u));   // 14 ids, nearest first: (2, 8), (3, 8), (2, 9) ...
    CHECK(wanted.size() == 14u && wanted[0] == 8u * 16u + 2u && wanted[1] == 8u * 16u + 3u && wanted[2] == 9u * 16u + 2u);
    std::vector<GpuMemory::Streamable> resident{{20u, 65536u, 0.f, 60u}, {21u, 65536u, 0.f, 86u}};   // last used 60, 86
    GpuMemory::EvictionPlan room = GpuMemory::ChooseEvictions(resident, 2u * 65536u, 65536u, 87u, 1u);   // fits: evict 20
    CHECK(room.fits && room.evict.size() == 1u && room.evict[0] == 20u);
}

// Step 11's By-hand answers
TRACE(byhand_step11)
{
    // the waiting tiles at frame 87: (1, 7) and (2, 10) are wanted; the frame loads (1, 8) and (1, 9), the nearest missing
    const std::vector<uint32_t> wanted = WantedTiles(CameraAt(87u));
    CHECK(std::find(wanted.begin(), wanted.end(), 7u * 16u + 1u) != wanted.end());
    CHECK(std::find(wanted.begin(), wanted.end(), 10u * 16u + 2u) != wanted.end());
    const auto at = [&](uint32_t id) { return std::find(wanted.begin(), wanted.end(), id) - wanted.begin(); };
    CHECK(at(8u * 16u + 1u) < at(9u * 16u + 1u) && at(9u * 16u + 1u) < at(10u * 16u + 2u) &&
          at(10u * 16u + 2u) < at(7u * 16u + 1u));
    // both resident items used by this frame (87): nothing may go, no fit
    std::vector<GpuMemory::Streamable> busy{{20u, 65536u, 0.f, 87u}, {21u, 65536u, 0.f, 87u}};
    const GpuMemory::EvictionPlan none = GpuMemory::ChooseEvictions(busy, 2u * 65536u, 65536u, 87u, 1u);
    CHECK(!none.fits);
    // the budget given as 48, read as bytes: one page of 65536 never fits
    const std::vector<GpuMemory::Streamable> empty;
    CHECK(!GpuMemory::ChooseEvictions(empty, 48u, 65536u, 0u, 1u).fits);
    // with room: nothing evicted
    const GpuMemory::EvictionPlan roomy = GpuMemory::ChooseEvictions(busy, 3u * 65536u, 65536u, 87u, 1u);
    CHECK(roomy.fits && roomy.evict.empty());
}

// Step 12: the copy region of tile (7, 8), loaded alone at frame 77
TRACE(step12)
{
    uint32_t id = 8u * 16u + 7u;                   // 135: tile (7, 8)
    CHECK(id == 135u);
    VkBufferImageCopy region{};                    // every member 0: rows packed tight, level 0, layer 0
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};   // the colour, level 0, layer 0, one layer
    CHECK(region.bufferRowLength == 0u && region.bufferImageHeight == 0u && region.imageSubresource.layerCount == 1u);
    region.bufferOffset = 0u * 128u * 128u * 4u;   // 0: the frame's first tile starts the buffer
    CHECK(region.bufferOffset == 0u);
    region.imageOffset = {int32_t(id % 16u * 128u), int32_t(id / 16u * 128u), 0};   // (896, 1024): the tile's corner
    CHECK(region.imageOffset.x == 896 && region.imageOffset.y == 1024 && region.imageOffset.z == 0);
    region.imageExtent = {128u, 128u, 1u};         // one whole tile
    CHECK(region.imageExtent.width == 128u && region.imageExtent.height == 128u && region.imageExtent.depth == 1u);
    VkDeviceSize second = 1u * 128u * 128u * 4u;   // 65536: where a frame's second tile starts in the buffer
    CHECK(second == 65536u);
}

// Step 12's By-hand answers
TRACE(byhand_step12)
{
    // frame 74 loads (9, 8) then (10, 9): (10, 9)'s region from 65536, its corner (1280, 1152)
    CHECK(10u * 128u == 1280u && 9u * 128u == 1152u);
    // x and y swapped: tile (7, 8) is copied to (1024, 896), tile (8, 7)'s place
    CHECK(8u * 128u == 1024u && 7u * 128u == 896u);
    // a frame of two tiles: 2 x 65536 bytes of staging
    CHECK(2u * 128u * 128u * 4u == 131072u);
}

// Step 13: the horizon's colour
TRACE(step13)
{
    VkClearColorValue horizon{{0.86f, 0.80f, 0.70f, 1.f}};   // the sky at the horizon: the whole frame, for now
    CHECK(horizon.float32[0] == 0.86f && horizon.float32[1] == 0.80f && horizon.float32[2] == 0.70f &&
          horizon.float32[3] == 1.f);
}

// Step 14: a mean of four, and one texel encoded
TRACE(step14)
{
    float red[4] = {1.f, 1.f, 0.f, 0.f};           // the red of four texels of level k - 1: two red, two blue
    float mean = (red[0] + red[1] + red[2] + red[3]) / 4.f;   // 0.5: level k's red at the texel over them
    CHECK(mean == 0.5f);
    Formats::TexelValue glass{{178 / 255.0, 34 / 255.0, 52 / 255.0, 1.0}};   // glass B22234: 178, 34, 52
    std::vector<std::byte> encoded = Formats::EncodeTexel(VK_FORMAT_R5G6B5_UNORM_PACK16, glass).Value();   // 06 B1: the word B106
    CHECK(encoded.size() == 2u && encoded[0] == std::byte{0x06} && encoded[1] == std::byte{0xB1});
    uint16_t word = 22u << 11 | 8u << 5 | 6u;      // red 22 of 31 on top, green 8 of 63, blue 6 of 31
    CHECK(word == 0xB106u && std::lround(178 / 255.0 * 31) == 22 && std::lround(34 / 255.0 * 63) == 8 &&
          std::lround(52 / 255.0 * 31) == 6);
}

// Step 14's By-hand answers
TRACE(byhand_step14)
{
    // read back: 22 / 31, 8 / 63, 6 / 31 of 255: 181, 32, 49
    CHECK(std::lround(22 / 31.0 * 255) == 181 && std::lround(8 / 63.0 * 255) == 32 && std::lround(6 / 31.0 * 255) == 49);
    // every level from 1024 x 1024 down to 1 x 1: 1398101 texels, 2796202 bytes, 2730 KiB
    uint64_t texels = 0u;
    for (uint32_t k = 0u; k < 11u; ++k)
        texels += uint64_t(1024u >> k) * (1024u >> k);
    CHECK(texels == 1398101u && texels * 2u == 2796202u && texels * 2u / 1024u == 2730u);
    // as RGBA8: twice the bytes
    CHECK(texels * 4u == 2u * 2796202u);
    // red and blue swapped: the word 6 << 11 | 8 << 5 | 22
    CHECK((6u << 11 | 8u << 5 | 22u) == 0x3116u);
    // level 10 is the mean of the whole glass: 1 x 1
    CHECK((1024u >> 10) == 1u);
}

// Step 15: the texture's tiles as this GPU lays them out
TRACE(step15)
{
    GpuMemory::SparseImageLayout glass = GlassLayout();   //~
    glass.tile = {256u, 128u};                     // R5G6B5_UNORM_PACK16's tile here: 256 x 128 texels
    glass.mipTailFirstLevel = 3u;                  // this GPU's tail: levels 3 to 10, bound whole
    VkExtent2D level0 = GpuMemory::TilesInLevel(glass, 0u);   // 4 x 8
    CHECK(level0.width == 4u && level0.height == 8u);
    VkExtent2D level2 = GpuMemory::TilesInLevel(glass, 2u);   // 1 x 2: 256 x 256 texels
    CHECK(level2.width == 1u && level2.height == 2u);
    bool tail = GpuMemory::IsInMipTail(glass, 3u); // true: level 3, 128 x 128, is in the tail
    CHECK(tail && !GpuMemory::IsInMipTail(glass, 2u));
    uint64_t tiles = GpuMemory::TileCount(glass);  // 42: 32 + 8 + 2, the tail bound apart
    CHECK(tiles == 42u);
}

// Step 15's By-hand answers
TRACE(byhand_step15)
{
    GpuMemory::SparseImageLayout glass = GlassLayout();
    // level 1: 2 x 4 tiles, 512 KiB
    CHECK(GpuMemory::TilesInLevel(glass, 1u).width == 2u && GpuMemory::TilesInLevel(glass, 1u).height == 4u);
    CHECK(8u * 65536u / 1024u == 512u);
    // with no tail (first level 11): every level from 3 has one tile of its own, 50 in all
    glass.mipTailFirstLevel = 11u;
    glass.mipTailBytes = 0u;
    CHECK(GpuMemory::TileCount(glass) == 50u);
}

// Step 16: the level the floor wants at pixel (256, 264), and what it reads at frame 8
TRACE(step16)
{
    glm::vec2 here = FloorUv(256.5f, 264.5f) * 1024.f;          // (1.26, 646.87): in texels of level 0
    CHECK(Near(here.x, 1.26f, 0.005f) && Near(here.y, 646.87f, 0.01f));
    glm::vec2 down = FloorUv(256.5f, 265.5f) * 1024.f - here;   // (-0.01, -3.97): to the pixel below
    CHECK(Near(down.x, -0.01f, 0.005f) && Near(down.y, -3.97f, 0.005f));
    glm::vec2 across = FloorUv(257.5f, 264.5f) * 1024.f - here; // (2.53, 0): to the pixel on the right
    CHECK(Near(across.x, 2.53f, 0.005f) && across.y == 0.f);
    float wanted = std::log2(std::max(glm::length(across), glm::length(down)));   // 1.99: rho is 3.97
    CHECK(Near(wanted, 1.99f, 0.005f) && wanted < 2.f);
    float read = std::max(wanted, 2.f);            // 2: at frame 8 the finest level with memory is 2
    CHECK(read == 2.f);
}

// Step 16's By-hand answers, and the bar
TRACE(byhand_step16)
{
    // row 263, the middle column: wants more than 2
    {
        const glm::vec2 here = FloorUv(256.5f, 263.5f) * 1024.f;
        const glm::vec2 down = FloorUv(256.5f, 264.5f) * 1024.f - here;
        const glm::vec2 across = FloorUv(257.5f, 263.5f) * 1024.f - here;
        CHECK(std::log2(std::max(glm::length(across), glm::length(down))) > 2.f);
    }
    // row 400, the middle column: the change across is the larger, about 0.46
    {
        const glm::vec2 here = FloorUv(256.5f, 400.5f) * 1024.f;
        const glm::vec2 down = FloorUv(256.5f, 401.5f) * 1024.f - here;
        const glm::vec2 across = FloorUv(257.5f, 400.5f) * 1024.f - here;
        CHECK(glm::length(across) > glm::length(down));
        CHECK(Near(glm::length(across), 1.37f, 0.005f) && Near(glm::length(down), 1.18f, 0.005f));
        CHECK(Near(std::log2(glm::length(across)), 0.46f, 0.005f));
    }
    // Step 5: across a whole row, every pixel wants less than 2 only from row 294 down
    {
        const auto rowMax = [](float row) {
            float most = -100.f;
            for (int x = 0; x < 512; ++x)
            {
                const glm::vec2 here = FloorUv(x + 0.5f, row + 0.5f) * 1024.f;
                const glm::vec2 down = FloorUv(x + 0.5f, row + 1.5f) * 1024.f - here;
                const glm::vec2 across = FloorUv(x + 1.5f, row + 0.5f) * 1024.f - here;
                most = std::max(most, std::log2(std::max(glm::length(across), glm::length(down))));
            }
            return most;
        };
        CHECK(rowMax(293.f) >= 2.f && rowMax(294.f) < 2.f);
    }
    // row 140: about 6.14
    {
        const glm::vec2 here = FloorUv(256.5f, 140.5f) * 1024.f;
        const glm::vec2 down = FloorUv(256.5f, 141.5f) * 1024.f - here;
        const glm::vec2 across = FloorUv(257.5f, 140.5f) * 1024.f - here;
        CHECK(Near(std::log2(std::max(glm::length(across), glm::length(down))), 6.14f, 0.005f));
    }
    // the bar: pixel x 79 is in cell 2, x 53 in cell 1; lit (0.98, 0.86, 0.45) is stored 250, 219, 115; dark 41, 46, 66
    CHECK(std::floor((79.5f - 16.f) / 26.f) == 2.f && 79.5f - 16.f - 26.f * 2.f < 22.f);
    CHECK(std::floor((53.5f - 16.f) / 26.f) == 1.f && 53.5f - 16.f - 26.f * 1.f < 22.f);
    CHECK(Stored(0.98f) == 250 && Stored(0.86f) == 219 && Stored(0.45f) == 115);
    CHECK(Stored(0.16f) == 41 && Stored(0.18f) == 46 && Stored(0.26f) == 66);
    // the push block: two floats, 8 bytes
    struct Residency { float firstResident, levels; };
    CHECK(sizeof(Residency) == 8u);
}

// Step 17: what frame 0 brings on this GPU
TRACE(step17)
{
    GpuMemory::SparseImageLayout glass = GlassLayout();   //~
    uint32_t firstResident = 11u;                  // no level has memory
    uint64_t due = std::min<uint64_t>(11u, (0u + 1u) * 1u);   // 1: frame 0, one level a frame
    CHECK(due == 1u && firstResident > 11u - due);
    uint32_t next = firstResident - 1u;            // 10: the coarsest level without memory
    CHECK(next == 10u);
    bool inTail = GpuMemory::IsInMipTail(glass, next);   // true: the whole tail arrives, levels 3 to 10
    CHECK(inTail);
    firstResident = glass.mipTailFirstLevel;       // 3
    CHECK(firstResident == 3u);
}

// Step 17's By-hand answers: frames 1 to 10, one level a frame, on this GPU
TRACE(byhand_step17)
{
    const GpuMemory::SparseImageLayout glass = GlassLayout();
    uint32_t firstResident = 11u;
    std::vector<uint32_t> after(11u);
    std::vector<uint32_t> arrived(11u, 0u);   // levels (or the tail, counted once) that arrived at each frame
    for (uint64_t f = 0u; f < 11u; ++f)
    {
        const uint64_t due = std::min<uint64_t>(11u, (f + 1u) * 1u);
        while (firstResident > 11u - due)
        {
            const uint32_t next = firstResident - 1u;
            firstResident = GpuMemory::IsInMipTail(glass, next) ? glass.mipTailFirstLevel : next;
            ++arrived[f];
        }
        after[f] = firstResident;
    }
    CHECK(after[0] == 3u && after[7] == 3u && after[8] == 2u && after[9] == 1u && after[10] == 0u);
    for (uint64_t f = 1u; f <= 7u; ++f)
        CHECK(arrived[f] == 0u);   // frames 1 to 7 bring nothing
    // --levels_per_frame 3: frame 0 due 3, the tail; frame 2 due 9: level 2; frame 3: 1 and 0
    firstResident = 11u;
    for (uint64_t f = 0u; f < 4u; ++f)
    {
        const uint64_t due = std::min<uint64_t>(11u, (f + 1u) * 3u);
        while (firstResident > 11u - due)
        {
            const uint32_t next = firstResident - 1u;
            firstResident = GpuMemory::IsInMipTail(glass, next) ? glass.mipTailFirstLevel : next;
        }
        after[f] = firstResident;
    }
    CHECK(after[0] == 3u && after[1] == 3u && after[2] == 2u && after[3] == 0u);
    // level 2's memory: 1 x 2 tiles, 128 KiB; level 0's 4 x 8, 2048 KiB
    CHECK(2u * 65536u / 1024u == 128u && 32u * 65536u / 1024u == 2048u);
}

// Step 18: where each level of the tail starts in its staging buffer
TRACE(step18)
{
    VkDeviceSize level3 = 128u * 128u * 2u;        // 32768: level 3's bytes, so level 4's region starts there
    CHECK(level3 == 32768u);
    VkDeviceSize level4 = level3 + 64u * 64u * 2u; // 40960: and level 5's
    CHECK(level4 == 40960u);
}

// Step 18's By-hand answers
TRACE(byhand_step18)
{
    // the tail's staging buffer: levels 3 to 10, 21845 texels, 43690 bytes
    uint64_t texels = 0u;
    for (uint32_t k = 3u; k < 11u; ++k)
        texels += uint64_t(1024u >> k) * (1024u >> k);
    CHECK(texels == 21845u && texels * 2u == 43690u);
    // level 2 alone: 131072 bytes
    CHECK(256u * 256u * 2u == 131072u);
}
