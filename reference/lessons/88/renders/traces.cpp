// Lesson 88's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 88 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuDriven/GpuScene.cpp), which is linked first, so the answer's
// definitions are what runs. No trace needs a GPU: the GPU's own numbers are in make.out (measure88.cpp).
#include <GpuDriven/GpuScene.hpp>
#include "trace_support.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::GpuDriven;

namespace
{
using Problems = std::vector<std::string>;
std::vector<uint32_t> Offs(const StructLayout& l)
{
    std::vector<uint32_t> out;
    for (const StructMember& m : l.members) out.push_back(m.offset);
    return out;
}
bool Is(const StructLayout& l, std::vector<uint32_t> offsets, uint32_t alignment, uint32_t size)
{
    return Offs(l) == offsets && l.alignment == alignment && l.size == size;
}
StructLayout Scene(BlockRules rules = BlockRules::Std430)
{
    return LayoutStruct({GlslType::Mat4, GlslType::Vec3, GlslType::Float, GlslType::Uint, GlslType::Uint, GlslType::Uint},
                        rules);
}
} // namespace

// Step 1: the record's table, and element 2 of an array with a stride of 96.
TRACE(byhand_step1)
{
    CHECK(offsetof(ObjectRecord, transform) == 0u && offsetof(ObjectRecord, boundsCentre) == 64u);
    CHECK(offsetof(ObjectRecord, boundsRadius) == 76u && offsetof(ObjectRecord, firstVertex) == 80u);
    CHECK(offsetof(ObjectRecord, vertexCount) == 84u && offsetof(ObjectRecord, material) == 88u);
    CHECK(offsetof(ObjectRecord, pad0) == 92u && sizeof(ObjectRecord) == 96u);
    CHECK(Offs(Scene()) == (std::vector<uint32_t>{0u, 64u, 76u, 80u, 84u, 88u}) && ArrayStride(Scene()) == 96u);
    CHECK(2u * 96u == 192u);
}

TRACE(step7)
{
    StructLayout a = LayoutStruct({GlslType::Float, GlslType::Vec3});
                                             // a: members at 0 and 16; alignment 16; size 32
    CHECK(Is(a, {0u, 16u}, 16u, 32u));
    WRONG("vec3_align4", a.members[1].offset == 4u && a.size == 16u);
    StructMember v = a.members[1];           // v: offset 16, size 12, alignment 16: the vec3
    CHECK(v.offset == 16u && v.size == 12u && v.alignment == 16u);
    StructLayout b = LayoutStruct({GlslType::Uint, GlslType::Uint, GlslType::Uint});
                                             // b: members at 0, 4 and 8; alignment 4; size 12
    CHECK(Is(b, {0u, 4u, 8u}, 4u, 12u));
    WRONG("std430_from_1", Is(b, {0u, 4u, 8u}, 4u, 12u));
    StructLayout c = LayoutStruct({GlslType::Uint, GlslType::Uint, GlslType::Uint}, BlockRules::Std140);
                                             // c: members at 0, 4 and 8; alignment 16; size 16
    CHECK(Is(c, {0u, 4u, 8u}, 16u, 16u));
}

// Step 7: the type table, "rounded up", the further cases, By hand, and the reminder.
TRACE(byhand_step7)
{
    using T = GlslType;
    const struct { T type; uint32_t size, alignment; } types[] = {
        {T::Float, 4u, 4u}, {T::Int, 4u, 4u}, {T::Uint, 4u, 4u}, {T::Vec2, 8u, 8u}, {T::Vec3, 12u, 16u},
        {T::Vec4, 16u, 16u}, {T::Mat4, 64u, 16u}};
    for (const auto& t : types)
    {
        const StructLayout l = LayoutStruct({t.type});
        CHECK(l.members.size() == 1u && l.members[0].size == t.size && l.members[0].alignment == t.alignment);
    }
    CHECK((76u + 15u) / 16u * 16u == 80u && (64u + 15u) / 16u * 16u == 64u);   // "rounded up", arithmetic
    // further cases
    CHECK(Is(LayoutStruct({T::Vec3, T::Float}), {0u, 12u}, 16u, 16u));
    CHECK(Is(LayoutStruct({T::Vec3, T::Vec3}), {0u, 16u}, 16u, 32u));
    CHECK(Is(LayoutStruct({T::Float, T::Vec2}), {0u, 8u}, 8u, 16u));
    CHECK(Is(LayoutStruct({T::Float, T::Vec2}, BlockRules::Std140), {0u, 8u}, 16u, 16u));
    CHECK(Is(LayoutStruct({T::Float, T::Mat4}), {0u, 16u}, 16u, 80u) && 16u + 64u == 80u);
    CHECK(Is(LayoutStruct({T::Float, T::Vec4}), {0u, 16u}, 16u, 32u));
    CHECK(Is(LayoutStruct({T::Float, T::Vec4}, BlockRules::Std140), {0u, 16u}, 16u, 32u));
    const StructLayout e430 = LayoutStruct({});
    const StructLayout e140 = LayoutStruct({}, BlockRules::Std140);
    CHECK(e430.members.empty() && e430.alignment == 4u && e430.size == 0u);
    CHECK(e140.members.empty() && e140.alignment == 16u && e140.size == 0u);
    // By hand: the scene record; a vec3 after four that end at 76
    const StructLayout s = Scene();
    CHECK(Is(s, {0u, 64u, 76u, 80u, 84u, 88u}, 16u, 96u) && 88u + 4u == 92u);
    WRONG("size_not_rounded", s.size == 92u);
    // By hand: the same record under std140
    CHECK(Is(Scene(BlockRules::Std140), {0u, 64u, 76u, 80u, 84u, 88u}, 16u, 96u));
    const StructLayout m = LayoutStruct({T::Mat4, T::Float, T::Uint, T::Uint, T::Vec3});
    CHECK(Is(m, {0u, 64u, 68u, 72u, 80u}, 16u, 96u) && 72u + 4u == 76u && 80u + 12u == 92u);
    // By hand: std430 starting at 1 changes only the empty struct's alignment
    WRONG("std430_from_1", e430.alignment == 1u && Is(s, {0u, 64u, 76u, 80u, 84u, 88u}, 16u, 96u) &&
                               LayoutStruct({T::Float}).alignment == 4u && e140.alignment == 16u);
    // the reminder: whole-number division
    CHECK(76u / 16u == 4u && 4u * 16u == 64u);
}

TRACE(step8)
{
    StructLayout r = LayoutStruct({GlslType::Mat4, GlslType::Vec3, GlslType::Float,
                                   GlslType::Uint, GlslType::Uint, GlslType::Uint});   // r.size: 96
    CHECK(r.size == 96u);
    uint64_t padded = RecordsInBuffer(384u, r);     // padded: 4: four records of 96
    CHECK(padded == 4u && 4u * 96u == 384u);
    uint64_t unpadded = RecordsInBuffer(368u, r);   // unpadded: 3: four C++ records of 92, as in Step 4
    CHECK(unpadded == 3u && 4u * 92u == 368u);
    WRONG("by_members_end", unpadded == 4u);
    uint64_t none = RecordsInBuffer(1000u, LayoutStruct({}));   // none: 0: a size of 0 holds no record
    CHECK(none == 0u);
}

TRACE(byhand_step8)
{
    CHECK(RecordsInBuffer(95u, Scene()) == 0u);
    CHECK(RecordsInBuffer(1000u, StructLayout{}) == 0u);
}

TRACE(step9)
{
    StructLayout r = LayoutStruct({GlslType::Mat4, GlslType::Vec3, GlslType::Float,
                                   GlslType::Uint, GlslType::Uint, GlslType::Uint});
    std::vector<uint32_t> at = {0u, 64u, 76u, 80u, 84u, 88u};    // offsetof each of ObjectRecord's six members
    CHECK(at == (std::vector<uint32_t>{uint32_t(offsetof(ObjectRecord, transform)), uint32_t(offsetof(ObjectRecord, boundsCentre)),
                                       uint32_t(offsetof(ObjectRecord, boundsRadius)), uint32_t(offsetof(ObjectRecord, firstVertex)),
                                       uint32_t(offsetof(ObjectRecord, vertexCount)), uint32_t(offsetof(ObjectRecord, material))}));
    std::vector<std::string> same = CompareLayout(r, at, 96u);    // same: empty: sizeof(ObjectRecord) is 96
    CHECK(same.empty() && sizeof(ObjectRecord) == 96u);
    std::vector<std::string> unpadded = CompareLayout(r, at, 92u);
    // unpadded: one problem, "C++ steps by 92 bytes, the shader by 96: element 0 is read right,
    //           element 1 from 4 bytes off, and each later one 4 bytes further"
    CHECK(unpadded == (Problems{"C++ steps by 92 bytes, the shader by 96: element 0 is read right, element 1 from 4 bytes "
                                "off, and each later one 4 bytes further"}));
}

// Step 9: the further cases, By hand, and the reminder.
TRACE(byhand_step9)
{
    using T = GlslType;
    const StructLayout two = LayoutStruct({T::Vec3, T::Vec3});
    const StructLayout three = LayoutStruct({T::Uint, T::Uint, T::Uint});
    CHECK(Is(two, {0u, 16u}, 16u, 32u) && Is(three, {0u, 4u, 8u}, 4u, 12u));
    const Problems row1 = CompareLayout(two, {0u, 12u}, 24u);
    CHECK(row1 == (Problems{"member 1: C++ puts it at 12, the shader at 16",
                            "C++ steps by 24 bytes, the shader by 32: element 1 from 8 bytes off, and each later one 8 bytes "
                            "further"}));
    WRONG("element0_always", row1.size() == 2u && row1[1] == "C++ steps by 24 bytes, the shader by 32: element 0 is read "
                             "right, element 1 from 8 bytes off, and each later one 8 bytes further");
    WRONG("size_only_alone", row1 == (Problems{"member 1: C++ puts it at 12, the shader at 16"}));
    const Problems row2 = CompareLayout(three, {0u, 4u}, 12u);
    CHECK(row2 == (Problems{"C++ has 2 members, the shader 3"}));
    const Problems row3 = CompareLayout(three, {0u, 4u, 8u}, 16u);
    CHECK(row3 == (Problems{"C++ steps by 16 bytes, the shader by 12: element 0 is read right, element 1 from 4 bytes off, "
                            "and each later one 4 bytes further"}));
    WRONG("difference_one_way", row3.size() == 1u && row3[0] == "C++ steps by 16 bytes, the shader by 12: element 0 is "
                                "read right, element 1 from 4294967292 bytes off, and each later one 4294967292 bytes further");
    CHECK(uint32_t(12u - 16u) == 4294967292u);
    // By hand: three uints against offsets 0 and 4, size 8
    CHECK(CompareLayout(three, {0u, 4u}, 8u) ==
          (Problems{"C++ has 2 members, the shader 3",
                    "C++ steps by 8 bytes, the shader by 12: element 1 from 4 bytes off, and each later one 4 bytes further"}));
    // the reminder
    CHECK(offsetof(ObjectRecord, material) == 88u && sizeof(ObjectRecord) == 96u && std::to_string(96) == "96");
}
