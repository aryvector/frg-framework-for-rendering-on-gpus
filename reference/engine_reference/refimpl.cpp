// The engine's macros, frg/src/Core/Macros.hpp: beside this file when it is compiled in frg/src; otherwise found through
// -I .../frg/third_party or -I tests, which every build of this file passes (both sit beside frg/src). There is no copy
// under include/, so a build of an app, with the reference headers laid over include/, sees no macro, as the learner's.
#if __has_include("Core/Macros.hpp")
#include "Core/Macros.hpp"
#else
#include "../src/Core/Macros.hpp"
#endif
#include <cstddef>
#include <algorithm>
#include <functional>
#include <map>
#include <tuple>
#include <tuple>
#include <Devices/Extensions.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Devices/FeatureChain.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <algorithm>
// The reference implementation is one file holding every module; each definition sits in its module's
// namespace, and every module's names are visible to all of them.
namespace FRG::Core {}
namespace FRG::Devices {}
namespace FRG::Debug {}
namespace FRG::GpuMemory {}
namespace FRG::Resources {}
namespace FRG::Formats {}
namespace FRG::Commands {}
namespace FRG::Sync {}
namespace FRG::Profiling {}
namespace FRG::Shaders {}
namespace FRG::Descriptors {}
namespace FRG::Pipelines {}
namespace FRG::Rasterizer {}
namespace FRG::MeshShading {}
namespace FRG::Presentation {}
namespace FRG::FrameGraph {}
namespace FRG::GpuDriven {}
namespace FRG::RayTracing {}
namespace FRG::PathTracing {}
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Debug;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Profiling;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::Rasterizer;
using namespace FRG::MeshShading;
using namespace FRG::Presentation;
using namespace FRG::FrameGraph;
using namespace FRG::GpuDriven;
using namespace FRG::RayTracing;
using namespace FRG::PathTracing;
namespace FRG::Devices
{
static bool Has(const std::vector<std::string>& v, const std::string& s){
    return std::find(v.begin(),v.end(),s)!=v.end(); }
static ExtensionPlan Plan(const std::vector<std::string>& a,const std::vector<std::string>& r,
                          const std::vector<std::string>& o){
    ExtensionPlan p;
    for(const auto& x:r){ if(Has(a,x)){ if(!Has(p.enable,x)) p.enable.push_back(x);} 
                          else if(!Has(p.missingRequired,x)) p.missingRequired.push_back(x); }
    for(const auto& x:o){ if(Has(p.enable,x)||Has(p.missingRequired,x)) continue;
                          if(Has(a,x)) p.enable.push_back(x);
                          else if(!Has(p.missingOptional,x)) p.missingOptional.push_back(x); }
    return p; }
// Fault switches, for checking TestEngine's crash report and its sanitize mode: off unless a maintainer's build defines them
// (through the CL environment variable). Never defined in a learner's build — this is the reference engine.
ExtensionPlan PlanExtensions(const std::vector<std::string>& a,const std::vector<std::string>& r,
                             const std::vector<std::string>& o){
#if defined(FRG_REFERENCE_CRASH)
    volatile int* nowhere = nullptr; *nowhere = 1;                              // a crash, not a failed check
#endif
#if defined(FRG_REFERENCE_OVERFLOW)
    { std::vector<int> four(4); volatile int* p = four.data(); p[4] = 1; }        // one past the end: quiet without AddressSanitizer
#endif
    return Plan(a,r,o); }
ExtensionPlan PlanLayers(const std::vector<std::string>& a,const std::vector<std::string>& r,
                         const std::vector<std::string>& o){ return Plan(a,r,o); }

DeviceVerdict ScoreDevice(const DeviceDescription& d,const DeviceRequirements& r){
    DeviceVerdict v;
    if(!d.apiVersion.IsVulkan()){ v.rejectReason="its version is not a Vulkan version (variant "+std::to_string(d.apiVersion.Variant())+")"; return v; }
    if(d.apiVersion < r.minimumApiVersion){ v.rejectReason="Vulkan "+std::to_string(d.apiVersion.Major())+"."+std::to_string(d.apiVersion.Minor())
        +", below the "+std::to_string(r.minimumApiVersion.Major())+"."+std::to_string(r.minimumApiVersion.Minor())+" required"; return v; }
    for(const auto& e:r.requiredExtensions) if(!Has(d.extensions,e)){ v.rejectReason="missing extension "+e; return v; }
    if(!d.subgroupOps.Contains(r.requiredSubgroupOps)){ v.rejectReason="missing required subgroup operations"; return v; }
    for(size_t i=0;i<d.queueFamilies.size();++i){ const auto& q=d.queueFamilies[i];
        if(!q.graphics||q.queueCount==0u) continue;
        if(r.needsPresent&&!q.present) continue;
        if(r.needsCompute&&!q.compute) continue;
        v.queueFamily=static_cast<uint32_t>(i); break; }
    if(!v.queueFamily){ v.rejectReason="no queue family satisfies all requirements"; return v; }
    int s=0; switch(d.type){ case DeviceType::DiscreteGpu:s=1000000;break; case DeviceType::IntegratedGpu:s=500000;break;
        case DeviceType::VirtualGpu:s=200000;break; case DeviceType::Cpu:s=10000;break; default:s=0; }
    s+=static_cast<int>(d.deviceLocalBytes>>30); v.suitable=true; v.score=s; return v; }
std::optional<size_t> SelectBestDevice(const std::vector<DeviceDescription>& ds,const DeviceRequirements& r){
    std::optional<size_t> best; int bs=0;
    for(size_t i=0;i<ds.size();++i){ auto v=ScoreDevice(ds[i],r); if(!v.suitable) continue;
        if(!best||v.score>bs){best=i;bs=v.score;} } return best; }
std::string DescribeRejections(const std::vector<DeviceDescription>& ds,const DeviceRequirements& r){
    std::string out; for(const auto& d:ds){ auto v=ScoreDevice(d,r);
        out+=d.name+": "+(v.suitable?"suitable":v.rejectReason)+"\n"; } return out; }

bool FeatureChain::Add(ChainNode* n){ if(!n) return false; if(Contains(n->sType)) return false;
    n->pNext=nullptr; if(!nodes_.empty()) nodes_.back()->pNext=n; nodes_.push_back(n); return true; }
ChainNode* FeatureChain::Head() const noexcept { return nodes_.empty()?nullptr:nodes_.front(); }
size_t FeatureChain::Length() const noexcept { return nodes_.size(); }
bool FeatureChain::Contains(uint32_t t) const noexcept { for(auto* n:nodes_) if(n->sType==t) return true; return false; }
void FeatureChain::Reset() noexcept { for(auto* n:nodes_) n->pNext=nullptr; nodes_.clear(); }
bool CanChainVulkan11Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,2u}; }   // Vulkan11Features came with 1.2
bool CanChainVulkan12Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,2u}; }
bool CanChainVulkan13Features(ApiVersion v) noexcept { return v.IsVulkan() && v>=ApiVersion{1u,3u}; }
} // namespace FRG::Devices
namespace FRG::GpuMemory
{
FreeList::FreeList(VkDeviceSize b):blockSize_{b}{ if(b>0u) ranges_.push_back({0u,b}); }
std::optional<VkDeviceSize> FreeList::Take(VkDeviceSize size,VkDeviceSize align){
    if(size==0u) return std::nullopt;
    if(align==0u) align=1u;
    for(size_t i=0;i<ranges_.size();++i){ auto& r=ranges_[i];
        const VkDeviceSize a=((r.offset+align-1u)/align)*align;
        const VkDeviceSize pad=a-r.offset;
        if(pad>r.size||size>r.size-pad) continue;            // no sum to overflow
        const VkDeviceSize tailOff=a+size, tailSize=r.size-pad-size;
        if(pad>0u){ r.size=pad; if(tailSize>0u) ranges_.insert(ranges_.begin()+i+1,{tailOff,tailSize}); }
        else { if(tailSize>0u){ r.offset=tailOff; r.size=tailSize; } else ranges_.erase(ranges_.begin()+i); }
        return a; }
    return std::nullopt; }
void FreeList::Give(VkDeviceSize off,VkDeviceSize size){ if(size==0u) return;
    size_t i=0; while(i<ranges_.size()&&ranges_[i].offset<off) ++i;
    ranges_.insert(ranges_.begin()+i,{off,size});
    if(i+1<ranges_.size()&&ranges_[i].offset+ranges_[i].size==ranges_[i+1].offset){
        ranges_[i].size+=ranges_[i+1].size; ranges_.erase(ranges_.begin()+i+1); }
    if(i>0&&ranges_[i-1].offset+ranges_[i-1].size==ranges_[i].offset){
        ranges_[i-1].size+=ranges_[i].size; ranges_.erase(ranges_.begin()+i); } }
VkDeviceSize FreeList::LargestFree() const noexcept { VkDeviceSize m=0u; for(const auto& r:ranges_) m=std::max(m,r.size); return m; }
VkDeviceSize FreeList::TotalFree() const noexcept { VkDeviceSize t=0u; for(const auto& r:ranges_) t+=r.size; return t; }
size_t FreeList::RangeCount() const noexcept { return ranges_.size(); }
} // namespace FRG::GpuMemory
namespace FRG::Shaders
{
// Until 28 September this validated the stream and returned an empty result: every reflection test checked only malformed
// input, so it passed them all. The engine exerciser's reflection area found it; the tests now check what is extracted.
// Lesson 17 (second edition) splits the reader into SplitSpirv, ReadSpirvString, GatherSpirvFacts, SpirvSizeOf and
// SpirvDescriptorType, each tested on its own, and ReflectSpirv puts them together.
Result<std::vector<SpirvInstruction>> SplitSpirv(std::span<const uint32_t> s) {
    if (s.size() < 5u) return Error(ErrorCode::InvalidSpirv, "fewer than five words: too short for a SPIR-V header");
    if (s[0] != 0x07230203u) return Error(ErrorCode::InvalidSpirv, "the first word is not the SPIR-V magic number 0x07230203");
    std::vector<SpirvInstruction> out;
    size_t w = 5u;
    while (w < s.size()) {
        const uint16_t count = static_cast<uint16_t>(s[w] >> 16), op = static_cast<uint16_t>(s[w] & 0xFFFFu);
        if (count == 0u) return Error(ErrorCode::InvalidSpirv, "an instruction with a word count of 0, at word " + std::to_string(w));
        if (count > s.size() - w) return Error(ErrorCode::InvalidSpirv, "an instruction runs past the end of the module, at word " + std::to_string(w));
        out.push_back(SpirvInstruction{op, s.subspan(w, count)});
        w += count;
    }
    return out;
}
std::string ReadSpirvString(std::span<const uint32_t> words, size_t& at) {
    std::string out;
    for (; at < words.size(); ++at)
        for (int b = 0; b < 4; ++b) {
            const char c = static_cast<char>((words[at] >> (8 * b)) & 0xFFu);
            if (c == '\0') { ++at; return out; }
            out += c;
        }
    return out;
}
SpirvFacts GatherSpirvFacts(std::span<const SpirvInstruction> instructions) {
    SpirvFacts f;
    std::array<uint32_t, 3> sizeIds{0u, 0u, 0u}; bool sizeFromIds = false;
    for (const SpirvInstruction& in : instructions) {
        const std::span<const uint32_t> w = in.words;
        switch (in.opcode) {
        case 5: if (w.size() >= 3) { size_t at = 2; f.names[w[1]] = ReadSpirvString(w, at); } break;                      // OpName
        case 15: if (w.size() >= 4) {                                                                                       // OpEntryPoint
            switch (w[1]) {
            case 0: f.stage = ShaderStage::Vertex; break;        case 1: f.stage = ShaderStage::TessControl; break;
            case 2: f.stage = ShaderStage::TessEval; break;      case 3: f.stage = ShaderStage::Geometry; break;
            case 4: f.stage = ShaderStage::Fragment; break;      case 5: f.stage = ShaderStage::Compute; break;
            case 5313: f.stage = ShaderStage::RayGeneration; break; case 5314: f.stage = ShaderStage::Intersection; break;
            case 5315: f.stage = ShaderStage::AnyHit; break;     case 5316: f.stage = ShaderStage::ClosestHit; break;
            case 5317: f.stage = ShaderStage::Miss; break;       case 5318: f.stage = ShaderStage::Callable; break;
            case 5364: f.stage = ShaderStage::Task; break;       case 5365: f.stage = ShaderStage::Mesh; break;
            default: break;
            }
            size_t at = 3; f.entryPointName = ReadSpirvString(w, at);
        } break;
        case 16: if (w.size() >= 6 && w[2] == 17u) f.localSize = {w[3], w[4], w[5]}; break;                                // LocalSize
        case 331: if (w.size() >= 6 && w[2] == 38u) { sizeIds = {w[3], w[4], w[5]}; sizeFromIds = true; } break;          // LocalSizeId
        case 71: if (w.size() >= 3) f.decorations[w[1]][w[2]] = w.size() >= 4 ? w[3] : 1u; break;                          // OpDecorate
        case 72:                                                                                                            // OpMemberDecorate
            if (w.size() >= 5 && w[3] == 35u) f.memberOffsets[w[1]][w[2]] = w[4];
            else if (w.size() >= 5 && w[3] == 7u) f.memberMatrixStrides[w[1]][w[2]] = w[4];
            break;
        case 43: case 50: if (w.size() >= 4) f.constants[w[2]] = w[3]; break;                                              // OpConstant, OpSpecConstant
        case 59: if (w.size() >= 4) f.variables.push_back(SpirvVariable{w[1], w[2], w[3]}); break;                        // OpVariable
        default:
            if (((in.opcode >= 19u && in.opcode <= 32u) || in.opcode == 5341u) && w.size() >= 2)
                f.types[w[1]] = SpirvType{in.opcode, std::vector<uint32_t>(w.begin() + 2, w.end())};
        }
    }
    if (sizeFromIds)
        for (int k = 0; k < 3; ++k) { const auto c = f.constants.find(sizeIds[k]); f.localSize[k] = c != f.constants.end() ? c->second : 1u; }
    return f;
}
namespace {
bool SpvHas(const SpirvFacts& f, uint32_t id, uint32_t decoration) {
    const auto d = f.decorations.find(id); return d != f.decorations.end() && d->second.count(decoration) != 0u;
}
uint32_t SpvDeco(const SpirvFacts& f, uint32_t id, uint32_t decoration) {
    const auto d = f.decorations.find(id); if (d == f.decorations.end()) return 0u;
    const auto v = d->second.find(decoration); return v != d->second.end() ? v->second : 0u;
}
uint32_t SpvConst(const SpirvFacts& f, uint32_t id, uint32_t otherwise) {
    const auto c = f.constants.find(id); return c != f.constants.end() ? c->second : otherwise;
}
} // namespace
uint32_t SpirvSizeOf(const SpirvFacts& f, uint32_t id, uint32_t matrixStride, uint32_t depth) {
    if (depth > 32u) return 0u;                                    // deeper than any real type: a damaged module
    const auto t = f.types.find(id); if (t == f.types.end()) return 0u;
    const SpirvType& ty = t->second; const std::vector<uint32_t>& o = ty.operands;
    switch (ty.opcode) {
    case 21: case 22: return o.empty() ? 0u : o[0] / 8u;                                                   // OpTypeInt, OpTypeFloat
    case 23: return o.size() < 2 ? 0u : SpirvSizeOf(f, o[0], 0u, depth + 1u) * o[1];                       // OpTypeVector
    case 24: return o.size() < 2 ? 0u : (matrixStride ? matrixStride : SpirvSizeOf(f, o[0], 0u, depth + 1u)) * o[1];   // OpTypeMatrix
    case 28: return o.size() < 2 ? 0u : (SpvHas(f, id, 6u) ? SpvDeco(f, id, 6u) : SpirvSizeOf(f, o[0], 0u, depth + 1u)) * SpvConst(f, o[1], 0u);  // OpTypeArray
    case 30: {                                                                                              // OpTypeStruct
        uint32_t end = 0u;
        const auto offsets = f.memberOffsets.find(id); const auto strides = f.memberMatrixStrides.find(id);
        for (uint32_t m = 0; m < o.size(); ++m) {
            uint32_t offset = 0u, stride = 0u;
            if (offsets != f.memberOffsets.end()) if (const auto x = offsets->second.find(m); x != offsets->second.end()) offset = x->second;
            if (strides != f.memberMatrixStrides.end()) if (const auto x = strides->second.find(m); x != strides->second.end()) stride = x->second;
            end = std::max(end, offset + SpirvSizeOf(f, o[m], stride, depth + 1u));
        }
        return end;
    }
    default: return 0u;
    }
}
VkDescriptorType SpirvDescriptorType(const SpirvFacts& f, uint32_t storage, uint32_t id) {
    if (storage == 12u) return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;                                          // StorageBuffer
    if (storage == 2u) return SpvHas(f, id, 3u) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;   // Uniform; BufferBlock
    if (storage != 0u) return VK_DESCRIPTOR_TYPE_MAX_ENUM;                                                 // not UniformConstant
    const auto t = f.types.find(id); if (t == f.types.end()) return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    const std::vector<uint32_t>& o = t->second.operands;
    switch (t->second.opcode) {
    case 27: return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;                                              // OpTypeSampledImage
    case 26: return VK_DESCRIPTOR_TYPE_SAMPLER;                                                             // OpTypeSampler
    case 5341: return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    case 25: {                                                                                              // OpTypeImage: Dim o[1], Sampled o[5]
        if (o.size() < 6) return VK_DESCRIPTOR_TYPE_MAX_ENUM;
        const uint32_t dim = o[1], sampled = o[5];
        if (dim == 6u) return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;                                          // SubpassData
        if (dim == 5u) return sampled == 2u ? VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;   // Buffer
        return sampled == 2u ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    }
    default: return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    }
}
Result<ReflectionResult> ReflectSpirv(std::span<const uint32_t> s) {
    FRG_TRY(std::vector<SpirvInstruction> instructions, SplitSpirv(s));
    const SpirvFacts f = GatherSpirvFacts(instructions);
    ReflectionResult out;
    out.stage = f.stage; out.entryPointName = f.entryPointName;
    out.localSizeX = f.localSize[0]; out.localSizeY = f.localSize[1]; out.localSizeZ = f.localSize[2];
    const auto pointee = [&](uint32_t pointer) -> uint32_t {
        const auto t = f.types.find(pointer);
        return t != f.types.end() && t->second.opcode == 32u && t->second.operands.size() >= 2 ? t->second.operands[1] : 0u;
    };
    const auto nameOf = [&](uint32_t id) { const auto n = f.names.find(id); return n != f.names.end() ? n->second : std::string(); };
    for (const SpirvVariable& v : f.variables) {
        const uint32_t type = pointee(v.pointerType);
        if (v.storageClass == 9u) { out.pushConstantSize = std::max(out.pushConstantSize, SpirvSizeOf(f, type)); continue; }   // PushConstant
        if (v.storageClass == 1u || v.storageClass == 3u) {                                                    // Input, Output
            if (SpvHas(f, v.id, 11u) || !SpvHas(f, v.id, 30u)) continue;     // built-ins, and blocks of them, have no Location
            uint32_t components = 1u;
            if (const auto t = f.types.find(type); t != f.types.end() && t->second.opcode == 23u && t->second.operands.size() >= 2)
                components = t->second.operands[1];
            (v.storageClass == 1u ? out.inputs : out.outputs).push_back(ReflectedIoVariable{SpvDeco(f, v.id, 30u), components, nameOf(v.id)});
            continue;
        }
        if (v.storageClass != 0u && v.storageClass != 2u && v.storageClass != 12u) continue;
        if (!SpvHas(f, v.id, 33u)) continue;                                                                   // no Binding: not a descriptor
        ReflectedBinding b;
        b.set = SpvDeco(f, v.id, 34u); b.binding = SpvDeco(f, v.id, 33u); b.name = nameOf(v.id);
        uint32_t inner = type;
        if (const auto t = f.types.find(inner); t != f.types.end() && t->second.opcode == 28u && t->second.operands.size() >= 2) {
            b.count = SpvConst(f, t->second.operands[1], 1u); inner = t->second.operands[0];                  // an array: its length
        } else if (t != f.types.end() && t->second.opcode == 29u && !t->second.operands.empty()) {
            b.count = 0u; inner = t->second.operands[0];                                                       // a runtime array: unbounded
        }
        b.type = SpirvDescriptorType(f, v.storageClass, inner);
        out.bindings.push_back(b);
    }
    std::sort(out.bindings.begin(), out.bindings.end(), [](const ReflectedBinding& a, const ReflectedBinding& c) { return std::tie(a.set, a.binding) < std::tie(c.set, c.binding); });
    std::sort(out.inputs.begin(), out.inputs.end(), [](const ReflectedIoVariable& a, const ReflectedIoVariable& c) { return a.location < c.location; });
    std::sort(out.outputs.begin(), out.outputs.end(), [](const ReflectedIoVariable& a, const ReflectedIoVariable& c) { return a.location < c.location; });
    return out;
}
std::vector<std::string> ValidateStageInterface(const ReflectionResult& p,const ReflectionResult& c){
    std::vector<std::string> out;
    for(const auto& in:c.inputs){ bool found=false;
        for(const auto& o:p.outputs) if(o.location==in.location){ found=true;
            if(o.componentCount!=in.componentCount)
                out.push_back("location "+std::to_string(in.location)+": the output is "+std::to_string(o.componentCount)+" wide, the input "+std::to_string(in.componentCount));
            break; }
        if(!found) out.push_back("location "+std::to_string(in.location)+": an input with no output writing it"); }
    return out; }
} // namespace FRG::Shaders
#include <Resources/Buffer.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
namespace FRG::Resources
{
UploadPath ChooseUploadPath(const UploadQuery& q) noexcept {
    const bool hostVisible = q.hostVisible, canTransfer = q.canTransfer;
    const VkDeviceSize bufferSize = q.bufferSize, byteCount = q.byteCount, offset = q.offset;
    if (offset > bufferSize) return UploadPath::Rejected;
    if (byteCount > bufferSize - offset) return UploadPath::Rejected;
    if (byteCount == 0u) return UploadPath::Direct;
    if (hostVisible) return UploadPath::Direct;
    if (!canTransfer) return UploadPath::Rejected;
    return UploadPath::Staging;
}
} // namespace FRG::Resources
#include <Resources/Image.hpp>
#include <Descriptors/BindlessTable.hpp>
namespace FRG::Resources
{
BarrierMasks ComputeBarrierMasks(VkImageLayout o, VkImageLayout n) noexcept {
    BarrierMasks m;
    if (n == VK_IMAGE_LAYOUT_UNDEFINED || n == VK_IMAGE_LAYOUT_PREINITIALIZED) return m;
    constexpr VkPipelineStageFlags2 kShaders = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    switch (o) {
    case VK_IMAGE_LAYOUT_UNDEFINED: case VK_IMAGE_LAYOUT_PREINITIALIZED: m.srcStage = VK_PIPELINE_STAGE_2_NONE; m.srcAccess = VK_ACCESS_2_NONE; break;
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: m.srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; m.srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        m.srcStage = kTests; m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: m.srcStage = kShaders; m.srcAccess = VK_ACCESS_2_NONE; break;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        m.srcStage = kTests | kShaders; m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;   // STORE writes
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL: m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccess = VK_ACCESS_2_NONE; break;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; m.srcAccess = VK_ACCESS_2_NONE; break;
    default: m.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT; break;
    }
    switch (n) {
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        m.dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        m.dstStage = kTests; m.dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL: m.dstStage = kShaders; m.dstAccess = VK_ACCESS_2_SHADER_READ_BIT; break;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL: case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        m.dstStage = kTests | kShaders; m.dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT; break;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL: m.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT; break;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL: m.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT; break;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; m.dstAccess = VK_ACCESS_2_NONE; break;
    default: m.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.dstAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; break;
    }
    m.valid = true;
    return m;
}
uint32_t MipLevelCount(VkExtent2D e) noexcept {
    uint32_t d = e.width > e.height ? e.width : e.height;
    uint32_t levels = 1u;
    while (d > 1u) { d >>= 1u; ++levels; }
    return levels;
}
VkImageAspectFlags AspectFromFormat(VkFormat f) noexcept {
    switch(f){
        case VK_FORMAT_D16_UNORM: case VK_FORMAT_X8_D24_UNORM_PACK32:
        case VK_FORMAT_D32_SFLOAT: return VK_IMAGE_ASPECT_DEPTH_BIT;
        case VK_FORMAT_D16_UNORM_S8_UINT: case VK_FORMAT_D24_UNORM_S8_UINT:
        case VK_FORMAT_D32_SFLOAT_S8_UINT:
            return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
        case VK_FORMAT_S8_UINT: return VK_IMAGE_ASPECT_STENCIL_BIT;
        default: return VK_IMAGE_ASPECT_COLOR_BIT; }
}
} // namespace FRG::Resources
namespace FRG::Descriptors
{
std::vector<PoolRequirement> ComputePoolRequirements(
        const std::vector<DescriptorBinding>& bindings, uint32_t setCount) {
    std::vector<PoolRequirement> out;
    if (setCount == 0u) return out;
    for (const auto& b : bindings) {
        const uint32_t total = b.count * setCount;
        if (total == 0u) continue;
        bool merged = false;
        for (auto& r : out) if (r.type == b.type) { r.count += total; merged = true; break; }
        if (!merged) out.push_back(PoolRequirement{b.type, total});
    }
    return out;
}
} // namespace FRG::Descriptors
namespace FRG::Descriptors
{
static std::string DescriptorTypeName(VkDescriptorType t);   // below, with the allocator
std::vector<std::string> ValidateDescriptorWrites(const std::vector<DescriptorBinding>& layout,
                                                  const std::vector<PlannedWrite>& writes)
{
    std::vector<std::string> problems;
    uint32_t highest = 0u;
    for (const DescriptorBinding& b : layout)
        highest = std::max(highest, b.binding);
    // A SAMPLER binding with immutable samplers holds its samplers from allocation, and may not be written (02752).
    const auto fixedSamplers = [](const DescriptorBinding& b) {
        return b.type == VK_DESCRIPTOR_TYPE_SAMPLER && !b.immutableSamplers.empty();
    };
    // How many descriptors the bindings after this one hold, one of count 0 holding none: Vulkan carries the rest of a
    // write into them (Step 4), and a write that runs past them all has nowhere to go (00321).
    const auto roomAfter = [&](uint32_t binding) {
        uint64_t room = 0u;
        for (const DescriptorBinding& b : layout)
            if (b.binding > binding)
                room += b.count;
        return room;
    };
    std::map<uint32_t, std::vector<std::pair<uint64_t, uint64_t>>> written;   // binding -> [first, end) of each write
    for (const PlannedWrite& w : writes)
    {
        const std::string name = "binding " + std::to_string(w.binding);
        const auto found = std::find_if(layout.begin(), layout.end(),
                                        [&](const DescriptorBinding& b) { return b.binding == w.binding; });
        if (found == layout.end() || found->count == 0u)
        {
            const char* vuid = layout.empty()          ? " (VUID-VkWriteDescriptorSet-dstBinding-10009)"
                               : w.binding > highest   ? " (VUID-VkWriteDescriptorSet-dstBinding-00315)"
                                                       : " (VUID-VkWriteDescriptorSet-dstBinding-00316)";
            problems.push_back("a write to " + name + ", which the set layout does not declare" +
                               (found == layout.end() ? "" : " with any descriptors") + vuid);
            continue;                                         // kept out of `written`: it wrote nothing that counts
        }
        if (w.count == 0u)
        {
            problems.push_back("a write to " + name + " of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)");
            continue;
        }
        if (found->type != w.type)
            problems.push_back(name + " is a " + DescriptorTypeName(found->type) + " in the set layout, and the write a " +
                               DescriptorTypeName(w.type) + " (VUID-VkWriteDescriptorSet-descriptorType-00319)");
        if (fixedSamplers(*found) && w.type == VK_DESCRIPTOR_TYPE_SAMPLER)
            problems.push_back(name + " has immutable samplers, which a write may not replace "
                               "(VUID-VkWriteDescriptorSet-descriptorType-02752)");
        const uint64_t first = w.arrayElement;
        const uint64_t end = first + w.count;                  // 64 bits: element plus count cannot wrap
        if (end > found->count)
            problems.push_back("the write of elements " + std::to_string(first) + " to " + std::to_string(end - 1u) + " of " +
                               name + " runs past its " + std::to_string(found->count) + ": one write, one binding" +
                               (end - found->count <= roomAfter(w.binding)
                                    ? " (Vulkan would carry the rest into the bindings after it, if they match)"
                                    : " (VUID-VkWriteDescriptorSet-dstArrayElement-00321)"));
        for (const auto& [otherFirst, otherEnd] : written[w.binding])
            if (first < otherEnd && otherFirst < end)
            {
                problems.push_back(name + " has elements written twice: the second write wins");
                break;
            }
        written[w.binding].emplace_back(first, end);
    }
    for (const DescriptorBinding& b : layout)
    {
        if (b.count == 0u || (b.flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u || fixedSamplers(b))
            continue;                                          // nothing to write, allowed gaps, or filled at allocation
        auto ranges = written[b.binding];
        std::sort(ranges.begin(), ranges.end());
        uint64_t covered = 0u, missing = 0u, firstMissing = b.count;   // walk [0, count) along the sorted ranges
        for (const auto& [rangeFirst, rangeEnd] : ranges)
        {
            if (rangeFirst > covered)
            {
                missing += std::min<uint64_t>(rangeFirst, b.count) - covered;
                firstMissing = std::min(firstMissing, covered);
            }
            covered = std::max(covered, std::min<uint64_t>(rangeEnd, b.count));
            if (covered >= b.count)
                break;
        }
        if (covered < b.count)
        {
            missing += b.count - covered;
            firstMissing = std::min(firstMissing, covered);
        }
        if (missing == b.count)
            problems.push_back("binding " + std::to_string(b.binding) +
                               " is never written: a dispatch or draw whose shader uses it is invalid "
                               "(VUID-vkCmdDispatch-None-08114, for a dispatch)");
        else if (missing != 0u)
            problems.push_back("binding " + std::to_string(b.binding) + " has " + std::to_string(missing) + " of its " +
                               std::to_string(b.count) + " elements never written, the first at element " +
                               std::to_string(firstMissing) + ": a shader that uses the array uses them all, unless the "
                               "binding is PARTIALLY_BOUND");
    }
    return problems;
}
} // namespace FRG::Descriptors
namespace FRG::Devices
{
bool FeatureChain::HasCycle(const ChainNode* head) noexcept {
    const ChainNode* slow = head; const ChainNode* fast = head;
    while (fast != nullptr && fast->pNext != nullptr) {
        slow = static_cast<const ChainNode*>(slow->pNext);
        fast = static_cast<const ChainNode*>(
                   static_cast<const ChainNode*>(fast->pNext)->pNext);
        if (slow == fast) { return true; }
    }
    return false;
}
} // namespace FRG::Devices
#include <Descriptors/BindlessIndex.hpp>
#include <Presentation/Swapchain.hpp>
#include <cstring>
namespace FRG::Pipelines
{
CacheVerdict InspectCache(std::span<const std::byte> blob, const CacheHeader& dev) noexcept {
    if (blob.size() < 32u) return CacheVerdict::TooSmall;
    uint32_t hs, hv, vid, did; uint8_t uuid[16];
    std::memcpy(&hs, blob.data(), 4);
    std::memcpy(&hv, blob.data()+4, 4);
    std::memcpy(&vid, blob.data()+8, 4);
    std::memcpy(&did, blob.data()+12, 4);
    std::memcpy(uuid, blob.data()+16, 16);
    if (hs != dev.headerSize) return CacheVerdict::BadHeaderSize;
    if (hv != dev.headerVersion) return CacheVerdict::BadVersion;
    if (vid != dev.vendorId) return CacheVerdict::WrongVendor;
    if (did != dev.deviceId) return CacheVerdict::WrongDevice;
    if (std::memcmp(uuid, dev.uuid, 16) != 0) return CacheVerdict::WrongUuid;
    return CacheVerdict::Usable;
}
} // namespace FRG::Pipelines
namespace FRG::Descriptors
{
BindlessIndexAllocator::BindlessIndexAllocator(uint32_t cap, uint32_t fif)
    : capacity_{cap}, framesInFlight_{fif}, held_(cap, false) {}
std::optional<uint32_t> BindlessIndexAllocator::Acquire() {
    uint32_t i = 0u;
    if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
    else if (nextUnused_ < capacity_) { i = nextUnused_++; }
    else return std::nullopt;
    held_[i] = true;
    ++inUse_;
    return i;
}
bool BindlessIndexAllocator::Release(uint32_t index) {
    if (index >= capacity_ || !held_[index]) return false;
    held_[index] = false;
    --inUse_;
    if (frame_ >= frame_ + framesInFlight_) free_.push_back(index);   // the rule EndFrame applies: true only for 0
    else pending_.push_back(PendingSlot{index, frame_});
    return true;
}
void BindlessIndexAllocator::EndFrame() {
    ++frame_;
    std::vector<PendingSlot> still;
    for (const auto& p : pending_) {
        if (frame_ >= p.releasedOnFrame + framesInFlight_) free_.push_back(p.index);
        else still.push_back(p);
    }
    pending_.swap(still);
}
uint32_t BindlessIndexAllocator::Capacity() const noexcept { return capacity_; }
uint32_t BindlessIndexAllocator::InUse() const noexcept { return inUse_; }
uint32_t BindlessIndexAllocator::Pending() const noexcept {
    return static_cast<uint32_t>(pending_.size()); }
} // namespace FRG::Descriptors
namespace FRG::Presentation
{
VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& av, VkFormat want) noexcept {
    if (av.empty()) return VkSurfaceFormatKHR{VK_FORMAT_UNDEFINED, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    for (const auto& f : av)
        if (f.format == want && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) return f;
    for (const auto& f : av) if (f.format == want) return f;
    for (const auto& f : av)
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) return f;
    return av.front();
}
VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& av, VkPresentModeKHR want) noexcept {
    for (auto m : av) if (m == want) return m;
    return VK_PRESENT_MODE_FIFO_KHR;
}
uint32_t ChooseImageCount(const SurfaceCapabilities& c, uint32_t want) noexcept {
    uint32_t n = want < c.minImageCount ? c.minImageCount : want;
    if (c.maxImageCount != 0u && n > c.maxImageCount) n = c.maxImageCount;
    return n;
}
VkExtent2D ChooseExtent(const SurfaceCapabilities& c, VkExtent2D want) noexcept {
    if (c.currentExtent.width != 0xFFFFFFFFu) return c.currentExtent;
    VkExtent2D e = want;
    if (e.width < c.minImageExtent.width) e.width = c.minImageExtent.width;
    if (e.width > c.maxImageExtent.width) e.width = c.maxImageExtent.width;
    if (e.height < c.minImageExtent.height) e.height = c.minImageExtent.height;
    if (e.height > c.maxImageExtent.height) e.height = c.maxImageExtent.height;
    return e;
}
} // namespace FRG::Presentation
namespace FRG::Descriptors
{
VkDescriptorBindingFlags RequiredBindingFlags() noexcept {
    return VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT
         | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT
         | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT
         | VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
}
std::vector<WriteRun> GroupWrites(std::vector<BindlessUpdate> updates) {
    std::vector<WriteRun> runs;
    if (updates.empty()) return runs;
    std::sort(updates.begin(), updates.end(),
              [](const BindlessUpdate& a, const BindlessUpdate& b){ return a.index < b.index; });
    WriteRun cur{updates.front().index, 1u};
    for (size_t i = 1; i < updates.size(); ++i) {
        const uint32_t idx = updates[i].index;
        if (idx == cur.firstIndex + cur.count) { ++cur.count; }
        else if (idx == cur.firstIndex + cur.count - 1u) { /* duplicate */ }
        else { runs.push_back(cur); cur = WriteRun{idx, 1u}; }
    }
    runs.push_back(cur);
    return runs;
}
} // namespace FRG::Descriptors
namespace FRG::Resources
{
OwnershipTransfer BuildOwnershipTransfer(VkImageLayout oldL, VkImageLayout newL,
                                         uint32_t srcF, uint32_t dstF) noexcept {
    OwnershipTransfer t{};
    t.srcFamily = srcF; t.dstFamily = dstF;
    const BarrierMasks full = ComputeBarrierMasks(oldL, newL);
    if (srcF == dstF) { t.release = full; t.acquire = full; return t; }
    t.release = full; t.release.dstStage = VK_PIPELINE_STAGE_2_NONE; t.release.dstAccess = VK_ACCESS_2_NONE;
    t.acquire = full; t.acquire.srcStage = VK_PIPELINE_STAGE_2_NONE; t.acquire.srcAccess = VK_ACCESS_2_NONE;
    return t;
}
} // namespace FRG::Resources
namespace FRG::Shaders
{
std::vector<SpecConstant> ReflectSpecConstants(std::span<const uint32_t> w) {
    std::vector<SpecConstant> out;                       // a module SplitSpirv refuses has none
    const auto split = SplitSpirv(w); if (!split) return out;
    const SpirvFacts f = GatherSpirvFacts(split.Value());
    for (const auto& [target, decorations] : f.decorations)
        if (const auto specId = decorations.find(1u); specId != decorations.end()) {          // SpecId
            SpecConstant c; c.id = specId->second;
            if (const auto n = f.names.find(target); n != f.names.end()) c.name = n->second;
            out.push_back(c);
        }
    return out;
}
} // namespace FRG::Shaders
namespace FRG::Resources
{
StagingRing::StagingRing(uint64_t cap, uint32_t fif) noexcept
    : capacity_{cap}, framesInFlight_{fif} {}
std::optional<uint64_t> StagingRing::Allocate(uint64_t bytes, uint64_t align) {
    if (align == 0u) align = 1u;
    uint64_t start = (head_ + align - 1u) / align * align;
    if (start + bytes > capacity_) {
        if (!live_.empty()) return std::nullopt;   // cannot wrap over work in flight
        start = 0u;
        if (bytes > capacity_) return std::nullopt;
    }
    live_.push_back(Region{start, bytes, frame_});
    head_ = start + bytes;
    inUse_ += bytes;
    return start;
}
void StagingRing::EndFrame() noexcept {
    ++frame_;
    std::vector<Region> still;
    for (const auto& r : live_) {
        if (frame_ >= r.frame + framesInFlight_) { inUse_ -= r.bytes; }
        else still.push_back(r);
    }
    live_.swap(still);
    if (live_.empty()) head_ = 0u;
}
uint64_t StagingRing::Capacity() const noexcept { return capacity_; }
uint64_t StagingRing::InUse() const noexcept { return inUse_; }
} // namespace FRG::Resources
#include <Commands/Command.hpp>
namespace FRG::Commands
{
bool IsLegalTransition(RecordingState from, RecordingState to) noexcept {
    using S = RecordingState;
    switch (to) {
        case S::Initial:    return from != S::Pending;                                     // a reset
        case S::Recording:  return from == S::Initial;                                     // begin
        case S::Executable: return from == S::Recording || from == S::Pending;             // end; execution completes
        case S::Pending:    return from == S::Executable;                                  // submit
        case S::Invalid:    return from == S::Recording || from == S::Executable || from == S::Pending;
    }
    return false;
}
} // namespace FRG::Commands
#include <Pipelines/Compute.hpp>
namespace FRG::Pipelines
{
DispatchSize DispatchFor(DispatchSize p, DispatchSize l) noexcept {
    auto up = [](uint32_t a, uint32_t b) -> uint32_t {
        return b == 0u ? 0u : a / b + (a % b != 0u ? 1u : 0u); };   // no a + b - 1: it overflows near 2^32
    return DispatchSize{up(p.x,l.x), up(p.y,l.y), up(p.z,l.z)};
}
ComputeLimits QueryComputeLimits(VkPhysicalDevice physical) noexcept {
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(physical, &p);
    ComputeLimits c;
    for (int i = 0; i < 3; ++i) { c.maxWorkGroupCount[i] = p.limits.maxComputeWorkGroupCount[i]; c.maxWorkGroupSize[i] = p.limits.maxComputeWorkGroupSize[i]; }
    c.maxWorkGroupInvocations = p.limits.maxComputeWorkGroupInvocations;
    c.maxSharedMemorySize = p.limits.maxComputeSharedMemorySize;
    return c;
}
std::vector<std::string> ValidateDispatch(DispatchSize g, DispatchSize l,
                                          const ComputeLimits& lim) {
    std::vector<std::string> m;
    const uint32_t gs[3]{g.x,g.y,g.z}; const uint32_t ls[3]{l.x,l.y,l.z};
    const char* axis[3]{"x","y","z"};
    const char* count[3]{"groupCountX-00386","groupCountY-00387","groupCountZ-00388"};
    const char* size[3]{"x-06429","y-06430","z-06431"};
    for (int i=0;i<3;++i)
        if (gs[i] > lim.maxWorkGroupCount[i])
            m.push_back(std::string("group count ") + axis[i] + " " + std::to_string(gs[i]) + " is more than maxComputeWorkGroupCount[" +
                        std::to_string(i) + "], " + std::to_string(lim.maxWorkGroupCount[i]) + " (VUID-vkCmdDispatch-" + count[i] + ")");
    for (int i=0;i<3;++i)
        if (ls[i] > lim.maxWorkGroupSize[i])
            m.push_back(std::string("local size ") + axis[i] + " " + std::to_string(ls[i]) + " is more than maxComputeWorkGroupSize[" +
                        std::to_string(i) + "], " + std::to_string(lim.maxWorkGroupSize[i]) + " (VUID-RuntimeSpirv-" + size[i] + ")");
    const uint64_t inv = uint64_t(l.x)*l.y*l.z;   // three uint32_t multiplied can pass 2^32
    if (inv > lim.maxWorkGroupInvocations)
        m.push_back("local size " + std::to_string(l.x) + " x " + std::to_string(l.y) + " x " + std::to_string(l.z) + " is " + std::to_string(inv) +
                    " invocations, more than maxComputeWorkGroupInvocations, " + std::to_string(lim.maxWorkGroupInvocations) +
                    " (VUID-RuntimeSpirv-x-06432)");
    return m;
}
bool SharedMemoryFits(uint32_t b, const ComputeLimits& lim) noexcept {
    return b <= lim.maxSharedMemorySize;
}
} // namespace FRG::Pipelines
#include <Devices/Queues.hpp>
namespace FRG::Devices
{
std::optional<uint32_t> FindGraphicsFamily(const std::vector<QueueFamily>& f) noexcept {
    for (const auto& q : f)
        if ((q.flags & VK_QUEUE_GRAPHICS_BIT) && q.supportsPresent) return q.index;
    return std::nullopt;
}
std::optional<uint32_t> FindAsyncComputeFamily(const std::vector<QueueFamily>& f) noexcept {
    for (const auto& q : f)
        if ((q.flags & VK_QUEUE_COMPUTE_BIT) && !(q.flags & VK_QUEUE_GRAPHICS_BIT)) return q.index;
    for (const auto& q : f)
        if (q.flags & VK_QUEUE_COMPUTE_BIT) return q.index;
    return std::nullopt;
}
std::optional<uint32_t> FindTransferFamily(const std::vector<QueueFamily>& f) noexcept {
    for (const auto& q : f)
        if ((q.flags & VK_QUEUE_TRANSFER_BIT)
            && !(q.flags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))) return q.index;
    for (const auto& q : f)                                  // graphics and compute queues take transfer commands too
        if (q.flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) return q.index;
    return std::nullopt;
}
std::optional<uint32_t> FindSeparateComputeFamily(const std::vector<QueueFamily>& f, uint32_t graphicsFamily) noexcept {
    for (const QueueFamily& other : f)                       // a family of compute without graphics, never the graphics one
        if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT) && !(other.flags & VK_QUEUE_GRAPHICS_BIT)) return other.index;
    for (const QueueFamily& other : f)                       // then any other family with compute
        if (other.index != graphicsFamily && (other.flags & VK_QUEUE_COMPUTE_BIT)) return other.index;
    return std::nullopt;
}
} // namespace FRG::Devices
#include <Commands/CommandPoolSet.hpp>
namespace FRG::Commands
{
std::vector<std::string> ValidateRecordingPlan(const std::vector<PlannedRecording>& plan) {
    std::vector<std::string> out;
    for (size_t i = 0; i < plan.size(); ++i) {
        for (size_t j = i + 1; j < plan.size(); ++j) {
            if (plan[i].pool != plan[j].pool) continue;
            if (plan[i].thread != plan[j].thread)
                out.push_back("pool " + std::to_string(plan[i].pool)
                    + " is recorded from two threads; a command pool is not internally synchronised");
            else if (plan[i].frame != plan[j].frame)
                out.push_back("pool " + std::to_string(plan[i].pool)
                    + " is reused across frames; the earlier frame may still be executing");
        }
    }
    return out;
}
} // namespace FRG::Commands
#include <Core/Flags.hpp>
namespace FRG::Core
{
// stubs so the reference engine links; not part of the course
} // namespace FRG::Core
#include <FrameGraph/RenderGraph.hpp>
#include <algorithm>
namespace FRG::FrameGraph
{
static bool Writes(Access a){ return a != Access::Read; }
std::vector<uint32_t> DependenciesOf(const std::vector<PassDescription>& p, uint32_t pass) {
    std::vector<uint32_t> out;
    for (uint32_t i = 0; i < pass; ++i) {
        bool edge = false;
        for (const auto& mine : p[pass].uses)
            for (const auto& theirs : p[i].uses)
                if (mine.resource == theirs.resource
                    && (Writes(mine.access) || Writes(theirs.access))) edge = true;
        if (edge) out.push_back(i);
    }
    return out;
}
std::vector<uint32_t> TopologicalOrder(const std::vector<PassDescription>& p) {
    const size_t n = p.size();
    std::vector<std::vector<uint32_t>> edges(n);
    std::vector<uint32_t> indeg(n, 0u);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            if (i == j) continue;
            bool edge = false;
            for (const auto& a : p[i].uses)
                for (const auto& b : p[j].uses)
                    if (a.resource == b.resource && (Writes(a.access) || Writes(b.access)))
                        edge = true;
            if (edge && i < j) { edges[i].push_back(j); ++indeg[j]; }
            else if (edge && i > j) { /* handled when the pair is seen the other way */ }
        }
    std::vector<uint32_t> ready, out;
    for (uint32_t i = 0; i < n; ++i) if (indeg[i] == 0u) ready.push_back(i);
    while (!ready.empty()) {
        const uint32_t v = ready.back(); ready.pop_back(); out.push_back(v);
        for (uint32_t w : edges[v]) if (--indeg[w] == 0u) ready.push_back(w);
    }
    if (out.size() != n) return {};
    // A cycle in declared order cannot be detected by index ordering alone,
    // so check the result really is valid before returning it.
    if (!OrderIsValid(p, out)) return {};
    return out;
}
bool OrderIsValid(const std::vector<PassDescription>& p, const std::vector<uint32_t>& order) {
    if (order.size() != p.size()) return false;                 // every pass, once
    std::vector<uint32_t> pos(p.size(), 0u);
    std::vector<bool> seen(p.size(), false);
    for (uint32_t i = 0; i < order.size(); ++i) {
        if (order[i] >= p.size() || seen[order[i]]) return false;
        seen[order[i]] = true;
        pos[order[i]] = i;
    }
    for (uint32_t i = 0; i < p.size(); ++i)
        for (uint32_t d : DependenciesOf(p, i))
            if (pos[d] >= pos[i]) return false;
    return true;
}
std::vector<bool> PassesNeeded(const std::vector<PassDescription>& p, const std::vector<uint32_t>& outputs) {
    std::vector<bool> needed(p.size(), false);
    std::vector<uint32_t> live(outputs.begin(), outputs.end());
    auto isLive = [&](uint32_t r) { return std::find(live.begin(), live.end(), r) != live.end(); };
    for (size_t i = p.size(); i-- > 0;) {
        bool need = false;
        for (const auto& u : p[i].uses) if (Writes(u.access) && isLive(u.resource)) need = true;
        if (!need) continue;
        needed[i] = true;
        for (const auto& u : p[i].uses)
            if (u.access == Access::Write) live.erase(std::remove(live.begin(), live.end(), u.resource), live.end());
        for (const auto& u : p[i].uses)
            if (u.access != Access::Write && !isLive(u.resource)) live.push_back(u.resource);
    }
    return needed;
}
std::vector<std::optional<uint32_t>> AssignMemorySlots(const std::vector<std::optional<Lifetime>>& lifetimes) {
    std::vector<uint32_t> ids;
    for (uint32_t r = 0; r < lifetimes.size(); ++r) if (lifetimes[r]) ids.push_back(r);
    std::stable_sort(ids.begin(), ids.end(), [&](uint32_t a, uint32_t b) { return lifetimes[a]->first < lifetimes[b]->first; });
    std::vector<std::optional<uint32_t>> slot(lifetimes.size());
    std::vector<std::vector<uint32_t>> slots;                  // the resources in each slot
    for (uint32_t r : ids) {
        uint32_t s = 0u;
        for (; s < slots.size(); ++s) {
            bool fits = true;
            for (uint32_t other : slots[s]) fits = fits && CanAlias(*lifetimes[r], *lifetimes[other]);
            if (fits) break;
        }
        if (s == slots.size()) slots.emplace_back();
        slots[s].push_back(r);
        slot[r] = s;
    }
    return slot;
}
std::vector<std::optional<Lifetime>> ResourceLifetimes(
    const std::vector<PassDescription>& p, const std::vector<uint32_t>& order) {
    uint32_t maxId = 0u;
    for (const auto& pass : p) for (const auto& u : pass.uses) maxId = std::max(maxId, u.resource);
    std::vector<std::optional<Lifetime>> out(maxId + 1u);
    for (uint32_t i = 0; i < order.size(); ++i)
        for (const auto& u : p[order[i]].uses) {
            if (!out[u.resource]) out[u.resource] = Lifetime{i, i};
            else out[u.resource]->last = i;
        }
    return out;
}
} // namespace FRG::FrameGraph
namespace FRG::FrameGraph
{
StageAccess StageAccessFor(Usage u) noexcept {
    switch (u) {
    case Usage::ColourAttachment: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    case Usage::DepthAttachment: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    case Usage::SampledTexture: return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    case Usage::StorageRead: return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL};
    case Usage::StorageWrite: return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL};
    case Usage::TransferSource: return {VK_PIPELINE_STAGE_2_COPY_BIT,
        VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
    case Usage::TransferDest: return {VK_PIPELINE_STAGE_2_COPY_BIT,
        VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
    case Usage::Present: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
    }
    return {};
}
bool NeedsBarrier(Usage a, Usage b) noexcept {
    const auto x = StageAccessFor(a), y = StageAccessFor(b);
    const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;
    return writes || x.layout != y.layout;
}
std::optional<Barrier> BarrierFor(Usage a, Usage b) noexcept {
    if (!NeedsBarrier(a, b)) return std::nullopt;
    const auto x = StageAccessFor(a), y = StageAccessFor(b);
    return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, x.layout, y.layout};
}
bool BarrierIsOverbroad(const Barrier& p, const Barrier& r) noexcept {
    auto stageCovers = [](VkPipelineStageFlags2 wide, VkPipelineStageFlags2 need) {
        if (wide & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) return true;   // a bit of its own, not the others ORed
        if (wide & VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT) need &= ~(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT |
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
        if (wide & VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT) need &= ~VK_PIPELINE_STAGE_2_COPY_BIT;
        return (wide & need) == need;
    };
    auto accessCovers = [](VkAccessFlags2 wide, VkAccessFlags2 need) {
        if (wide & VK_ACCESS_2_MEMORY_READ_BIT) need &= ~kReadAccesses;
        if (wide & VK_ACCESS_2_MEMORY_WRITE_BIT) need &= ~kWriteAccesses;
        if (wide & VK_ACCESS_2_SHADER_READ_BIT) need &= ~(VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
        if (wide & VK_ACCESS_2_SHADER_WRITE_BIT) need &= ~VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        return (wide & need) == need;
    };
    const bool covers = stageCovers(p.srcStage, r.srcStage) && stageCovers(p.dstStage, r.dstStage)
                     && accessCovers(p.srcAccess, r.srcAccess) && accessCovers(p.dstAccess, r.dstAccess);
    const bool differs = p.srcStage != r.srcStage || p.dstStage != r.dstStage
                      || p.srcAccess != r.srcAccess || p.dstAccess != r.dstAccess;
    return covers && differs;
}
} // namespace FRG::FrameGraph
#include <GpuMemory/Sparse.hpp>
#include <Resources/ImageView.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace FRG::GpuMemory
{
namespace
{
std::string Name(const TileCoord& t)
{
    return "tile (" + std::to_string(t.x) + ", " + std::to_string(t.y) + ") of level " + std::to_string(t.level);
}

bool SameTile(const TileCoord& a, const TileCoord& b)
{
    return a.x == b.x && a.y == b.y && a.level == b.level;
}
} // namespace

bool IsInMipTail(const SparseImageLayout& layout, uint32_t level) noexcept
{
    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;
}

VkExtent2D TilesInLevel(const SparseImageLayout& layout, uint32_t level) noexcept
{
    if (level >= layout.mipLevels || IsInMipTail(layout, level) || layout.tile.width == 0u || layout.tile.height == 0u)
        return {0u, 0u};
    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, level);   // halved, never below 1
    return {(texels.width + layout.tile.width - 1u) / layout.tile.width,                         // a part tile is a tile
            (texels.height + layout.tile.height - 1u) / layout.tile.height};
}

uint64_t TileCount(const SparseImageLayout& layout) noexcept
{
    uint64_t count = 0u;
    for (uint32_t level = 0; level < layout.mipLevels; ++level)
    {
        const VkExtent2D tiles = TilesInLevel(layout, level);   // {0, 0} in the tail
        count += uint64_t(tiles.width) * tiles.height;
    }
    return count;
}

VkSparseImageMemoryBind MakeTileBind(const SparseImageLayout& layout, TileCoord tile, VkDeviceMemory memory,
                                     VkDeviceSize memoryOffset) noexcept
{
    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, tile.level);
    const uint32_t x = tile.x * layout.tile.width;
    const uint32_t y = tile.y * layout.tile.height;
    VkSparseImageMemoryBind bind{};
    bind.subresource = {VK_IMAGE_ASPECT_COLOR_BIT, tile.level, 0u};
    bind.offset = {int32_t(x), int32_t(y), 0};
    // A whole tile, or what is left of the level from the tile's corner: the last tile reaches the edge (01108).
    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,
                   y < level.height ? std::min(layout.tile.height, level.height - y) : layout.tile.height, 1u};
    bind.memory = memory;
    bind.memoryOffset = memory == VK_NULL_HANDLE ? 0u : memoryOffset;   // ignored when unbinding
    return bind;
}

VkSparseMemoryBind MakeMipTailBind(const SparseImageLayout& layout, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept
{
    VkSparseMemoryBind bind{};
    bind.resourceOffset = layout.mipTailOffset;   // the tail's place in the image's opaque range
    bind.size = layout.mipTailBytes;
    bind.memory = memory;
    bind.memoryOffset = memoryOffset;
    return bind;
}

std::vector<std::string> ValidateTileBindings(const SparseImageLayout& layout, std::span<const TileBinding> bindings,
                                              VkDeviceSize memoryBytes, bool aliasingEnabled)
{
    std::vector<std::string> problems;
    for (size_t i = 0; i < bindings.size(); ++i)
    {
        const TileBinding& b = bindings[i];
        if (b.tile.level >= layout.mipLevels)
        {
            problems.push_back(Name(b.tile) + ": the image has " + std::to_string(layout.mipLevels) +
                               " levels (VUID-VkSparseImageMemoryBindInfo-subresource-01722)");
            continue;   // nothing else about it means anything
        }
        if (IsInMipTail(layout, b.tile.level))
        {
            problems.push_back(Name(b.tile) + ": level " + std::to_string(b.tile.level) +
                               " is in the mip tail, which is bound as a whole (MakeMipTailBind)");
            continue;
        }
        const VkExtent2D tiles = TilesInLevel(layout, b.tile.level);
        if (b.tile.x >= tiles.width || b.tile.y >= tiles.height)
            problems.push_back(Name(b.tile) + ": outside the level, which is " + std::to_string(tiles.width) + " x " +
                               std::to_string(tiles.height) + " tiles");
        for (size_t j = 0; j < i; ++j)
            if (SameTile(bindings[j].tile, b.tile))
            {
                problems.push_back(Name(b.tile) + ": listed more than once, and one batch must not bind a range more than "
                                   "once (vkQueueBindSparse)");
                break;   // once is enough to say it
            }
        if (!b.memoryOffset) continue;   // an unbinding takes no memory
        const VkDeviceSize at = *b.memoryOffset;
        if (layout.pageBytes != 0u && at % layout.pageBytes != 0u)
            problems.push_back(Name(b.tile) + ": memoryOffset " + std::to_string(at) + " is not a multiple of the page, " +
                               std::to_string(layout.pageBytes) + " bytes (VUID-VkSparseImageMemoryBind-memory-01105)");
        if (at > memoryBytes || memoryBytes - at < layout.pageBytes)   // never at + pageBytes: it could wrap
            problems.push_back(Name(b.tile) + ": its page, at " + std::to_string(at) + ", does not fit in " +
                               std::to_string(memoryBytes) + " bytes of memory");
        if (aliasingEnabled) continue;
        for (size_t j = 0; j < i; ++j)
        {
            const TileBinding& earlier = bindings[j];
            if (SameTile(earlier.tile, b.tile) || !earlier.memoryOffset || *earlier.memoryOffset != at ||
                earlier.tile.level >= layout.mipLevels || IsInMipTail(layout, earlier.tile.level))
                continue;   // the same tile twice is said above, not as aliasing
            problems.push_back(Name(b.tile) + ": memoryOffset " + std::to_string(at) + " is " + Name(earlier.tile) +
                               "'s too, and aliasing is not enabled: the two are not data consistent");
            break;   // once is enough to say it
        }
    }
    return problems;
}

Result<SparseImageLayout> QuerySparseLayout(const Device& device, VkImage image, VkExtent2D extent, uint32_t mipLevels)
{
    VkMemoryRequirements memory{};
    vkGetImageMemoryRequirements(device.Handle(), image, &memory);
    uint32_t count = 0u;
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &count, nullptr);
    std::vector<VkSparseImageMemoryRequirements> all(count);
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &count, all.data());
    for (const VkSparseImageMemoryRequirements& r : all)
    {
        if (!(r.formatProperties.aspectMask & VK_IMAGE_ASPECT_COLOR_BIT)) continue;
        SparseImageLayout layout;
        layout.extent = extent;
        layout.mipLevels = mipLevels;
        layout.tile = {r.formatProperties.imageGranularity.width, r.formatProperties.imageGranularity.height};
        layout.pageBytes = memory.alignment;   // the page: every memoryOffset a multiple of it (01105)
        layout.totalBytes = memory.size;
        layout.memoryTypeBits = memory.memoryTypeBits;
        layout.mipTailFirstLevel = std::min(r.imageMipTailFirstLod, mipLevels);   // the course's GPU: 10 of 10, no tail
        layout.mipTailBytes = layout.mipTailFirstLevel < mipLevels ? r.imageMipTailSize : 0u;
        layout.mipTailOffset = r.imageMipTailOffset;
        return layout;
    }
    return Error(ErrorCode::FeatureUnsupported, "the device reports no sparse memory requirements for the image's colour aspect");
}

Result<void> BindSparse(const Device& device, VkImage image, std::span<const VkSparseImageMemoryBind> tiles,
                        std::span<const VkSparseMemoryBind> mipTail)
{
    if (tiles.empty() && mipTail.empty()) return {};
    const uint32_t family = device.GraphicsQueue().FamilyIndex();
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &count, families.data());
    if (family >= count || !(families[family].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT))
        return Error(ErrorCode::FeatureUnsupported, "queue family " + std::to_string(family) + " cannot bind sparse memory");
    const VkSparseImageMemoryBindInfo imageBinds{image, uint32_t(tiles.size()), tiles.data()};
    const VkSparseImageOpaqueMemoryBindInfo opaqueBinds{image, uint32_t(mipTail.size()), mipTail.data()};
    VkBindSparseInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO;
    info.imageBindCount = tiles.empty() ? 0u : 1u;
    info.pImageBinds = &imageBinds;
    info.imageOpaqueBindCount = mipTail.empty() ? 0u : 1u;
    info.pImageOpaqueBinds = &opaqueBinds;
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    VkFence fence = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateFence(device.Handle(), &fenceInfo, nullptr, &fence); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateFence", r);
    const VkResult bound = vkQueueBindSparse(device.GraphicsQueue().Handle(), 1u, &info, fence);
    constexpr uint64_t fiveSeconds = 5'000'000'000ull;   // a bind takes far less; a fence never signalled would wait forever
    const VkResult waited = bound == VK_SUCCESS ? vkWaitForFences(device.Handle(), 1u, &fence, VK_TRUE, fiveSeconds) : VK_SUCCESS;
    if (waited == VK_TIMEOUT) vkQueueWaitIdle(device.GraphicsQueue().Handle());   // the fence may still be in use
    vkDestroyFence(device.Handle(), fence, nullptr);   // after the wait: the binds are done when this returns
    if (bound != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkQueueBindSparse", bound);
    if (waited == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the binds were not done after 5 seconds", waited);
    if (waited != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkWaitForFences", waited);
    return {};
}

} // namespace FRG::GpuMemory
#include <GpuMemory/Streaming.hpp>

#include <algorithm>
#include <cstring>
#include <vector>

namespace FRG::GpuMemory
{

bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept
{
    return item.lastUsedFrame + framesInFlight > currentFrame;   // used by this frame or one of the frames before it still running
}

uint64_t ResidentBytes(const std::vector<Streamable>& resident) noexcept
{
    uint64_t bytes = 0u;
    for (const Streamable& item : resident) bytes += item.bytes;
    return bytes;
}

uint64_t EvictableBytes(const std::vector<Streamable>& resident, uint64_t currentFrame, uint32_t framesInFlight) noexcept
{
    uint64_t bytes = 0u;
    for (const Streamable& item : resident)
        if (!InFlight(item, currentFrame, framesInFlight)) bytes += item.bytes;
    return bytes;
}

bool CanEverFit(uint64_t bytes, uint64_t budgetBytes) noexcept
{
    return bytes <= budgetBytes;
}

EvictionPlan ChooseEvictions(const std::vector<Streamable>& resident, uint64_t budgetBytes, uint64_t neededBytes,
                             uint64_t currentFrame, uint32_t framesInFlight)
{
    const uint64_t used = ResidentBytes(resident);
    const uint64_t room = budgetBytes > used ? budgetBytes - used : 0u;
    if (room >= neededBytes) return {true, {}};                               // already room: evict nothing
    const uint64_t short_ = used + neededBytes - budgetBytes;   // the overspend too; wraps only for a load CanEverFit refuses next
    if (!CanEverFit(neededBytes, budgetBytes) || EvictableBytes(resident, currentFrame, framesInFlight) < short_)
        return {false, {}};                                                    // decided before anything is chosen
    std::vector<Streamable> candidates;
    for (const Streamable& item : resident)
        if (!InFlight(item, currentFrame, framesInFlight)) candidates.push_back(item);
    std::sort(candidates.begin(), candidates.end(), [](const Streamable& a, const Streamable& b) {
        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame < b.lastUsedFrame;   // least recently used first
        if (a.priority != b.priority) return a.priority < b.priority;                       // then the least wanted
        return a.id < b.id;                                                                 // then always the same order
    });
    EvictionPlan plan{true, {}};
    uint64_t freed = 0u;
    for (const Streamable& item : candidates)
    {
        if (freed >= short_) break;
        plan.evict.push_back(item.id);
        freed += item.bytes;
    }
    return plan;
}

uint32_t DesiredMip(uint32_t screenPixels, uint32_t baseSize, uint32_t mipLevels) noexcept
{
    if (mipLevels == 0u) return 0u;
    uint32_t level = 0u;
    // One level smaller while the next is still at least as wide as the image is seen, and exists.
    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;
    return level;
}

Result<std::vector<HeapBudget>> QueryHeapBudgets(VkPhysicalDevice physical)
{
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    const bool supported = std::any_of(extensions.begin(), extensions.end(), [](const VkExtensionProperties& e) {
        return std::strcmp(e.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) == 0;
    });
    if (!supported) return Error(ErrorCode::FeatureUnsupported, "the device does not have VK_EXT_memory_budget");
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
    budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
    VkPhysicalDeviceMemoryProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
    properties.pNext = &budget;                                   // filled with the budgets and usages of now
    vkGetPhysicalDeviceMemoryProperties2(physical, &properties);
    std::vector<HeapBudget> heaps;
    for (uint32_t h = 0; h < properties.memoryProperties.memoryHeapCount; ++h)
        heaps.push_back({properties.memoryProperties.memoryHeaps[h].size, budget.heapBudget[h], budget.heapUsage[h]});
    return heaps;
}

} // namespace FRG::GpuMemory
// ---- Lesson 80: timestamp queries (Timestamps.hpp) ---------------------------------------------------------------
#include <Profiling/Timestamps.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

#include <optional>
#include <string>
#include <vector>

namespace FRG::Profiling
{

double ElapsedNanoseconds(uint64_t begin, uint64_t end, const TimestampProperties& props) noexcept
{
    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;
    const uint64_t delta = ((end & mask) - (begin & mask)) & mask;   // modulo 2^validBits: a wrap in between still counts
    return double(delta) * double(props.period);
}

Result<TimestampProperties> QueryTimestampProperties(VkPhysicalDevice physical, uint32_t queueFamily)
{
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
    if (queueFamily >= count)
        return Error(ErrorCode::InvalidArgument, "queue family " + std::to_string(queueFamily) + " does not exist");
    if (families[queueFamily].timestampValidBits == 0u)
        return Error(ErrorCode::FeatureUnsupported, "queue family " + std::to_string(queueFamily) + " writes no timestamps");
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    return TimestampProperties{properties.limits.timestampPeriod, families[queueFamily].timestampValidBits};
}

void GpuTimer::PoolDeleter::operator()(VkQueryPool handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);
}

Result<GpuTimer> GpuTimer::Create(const Device& device, uint32_t regions, const TimestampProperties& props)
{
    if (regions == 0u) return Error(ErrorCode::InvalidArgument, "a timer of 0 regions");
    VkQueryPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    info.queryType = VK_QUERY_TYPE_TIMESTAMP;
    info.queryCount = 2u * regions;   // a begin and an end for each region
    VkQueryPool pool = VK_NULL_HANDLE;
    const VkResult r = vkCreateQueryPool(device.Handle(), &info, nullptr, &pool);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateQueryPool", r);
    GpuTimer timer;
    timer.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(pool, PoolDeleter{device.Handle()});
    timer.device_ = device.Handle();
    timer.regions_ = regions;
    timer.props_ = props;
    return timer;
}

VkQueryPool GpuTimer::Handle() const noexcept { return pool_.Get(); }
uint32_t GpuTimer::Regions() const noexcept { return regions_; }

void GpuTimer::Reset(VkCommandBuffer cmd) const
{
    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, 2u * regions_);
}

void GpuTimer::Begin(VkCommandBuffer cmd, uint32_t region) const
{
    FRG_ASSERT(region < regions_, "a region past the timer's last");
    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), 2u * region);
}

void GpuTimer::End(VkCommandBuffer cmd, uint32_t region) const
{
    FRG_ASSERT(region < regions_, "a region past the timer's last");
    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * region + 1u);
}

Result<std::vector<std::optional<double>>> GpuTimer::Read() const
{
    // Each query: its value, then its availability, 64 bits each.
    std::vector<uint64_t> words(4u * regions_);
    const VkResult r = vkGetQueryPoolResults(device_, pool_.Get(), 0u, 2u * regions_, words.size() * sizeof(uint64_t),
                                             words.data(), 2u * sizeof(uint64_t),
                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);
    std::vector<std::optional<double>> times(regions_);
    for (uint32_t k = 0; k < regions_; ++k)
    {
        const uint64_t* begin = &words[4u * k];
        const uint64_t* end = &words[4u * k + 2u];
        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);
    }
    return times;
}

std::vector<std::string> ValidateTimings(const std::vector<TimedRegion>& regions, double frameNanoseconds)
{
    std::vector<std::string> problems;
    for (const TimedRegion& region : regions)
    {
        if (region.nanoseconds <= 0.0)
            problems.push_back(region.name + ": not a duration; the query was probably never written");
        else if (region.nanoseconds > frameNanoseconds)
            problems.push_back(region.name + ": longer than the frame containing it; suspect a counter wrap");
    }
    return problems;
}

double SmoothedEstimate(std::optional<double> previous, double sample, double alpha) noexcept
{
    if (!previous) return sample;   // nothing to blend with
    return *previous + alpha * (sample - *previous);
}

} // namespace FRG::Profiling
#include <Commands/IndirectCommands.hpp>

#include <string>
#include <vector>

namespace FRG::Commands
{

IndirectLimits QueryIndirectLimits(VkPhysicalDevice physical)
{
    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceFeatures(physical, &features);
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    return {features.multiDrawIndirect == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,
            properties.limits.maxDrawIndirectCount};
}

std::vector<std::string> ValidateIndirectDraw(uint64_t bufferSize, VkBufferUsageFlags bufferUsage, uint64_t offset,
                                              uint32_t drawCount, uint32_t stride, uint32_t commandSize,
                                              const IndirectLimits& limits)
{
    // The layer names each rule after its command: a 20-byte command is vkCmdDrawIndexedIndirect's, others vkCmdDrawIndirect's.
    const bool indexed = commandSize == sizeof(VkDrawIndexedIndirectCommand);
    const std::string vuid = indexed ? " (VUID-vkCmdDrawIndexedIndirect-" : " (VUID-vkCmdDrawIndirect-";
    std::vector<std::string> problems;
    if ((bufferUsage & VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid + "offset-02710)");
    if (drawCount > 1u && !limits.multiDrawIndirect)
        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");
    if (drawCount > limits.maxDrawIndirectCount)
        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +
                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");
    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))
        problems.push_back("a stride of " + std::to_string(stride) + ", which must be a multiple of 4 and at least the command's " +
                           std::to_string(commandSize) + " bytes" + vuid + (indexed ? "drawCount-00528)" : "drawCount-00476)"));
    const uint64_t needed = IndirectBytesNeeded(offset, drawCount, stride, commandSize);
    if (drawCount > 0u && bufferSize < needed)   // no draws read nothing: the specification has no size rule for them
        problems.push_back("a buffer of " + std::to_string(bufferSize) + " bytes, " + std::to_string(needed) + " needed" + vuid +
                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")
                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));
    return problems;
}

std::vector<uint32_t> FirstInstanceViolations(const std::vector<VkDrawIndirectCommand>& commands, const IndirectLimits& limits)
{
    std::vector<uint32_t> violations;
    if (limits.drawIndirectFirstInstance) return violations;   // any firstInstance is allowed
    for (uint32_t i = 0; i < commands.size(); ++i)
        if (commands[i].firstInstance != 0u) violations.push_back(i);
    return violations;
}

std::vector<VkDrawIndirectCommand> BuildSelfIdentifyingDraws(uint32_t count, uint32_t vertexCount)
{
    std::vector<VkDrawIndirectCommand> commands(count);
    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i
    return commands;
}

} // namespace FRG::Commands
#include <GpuDriven/GpuScene.hpp>

#include <string>
#include <vector>

namespace FRG::GpuDriven
{

namespace
{
// A member's size and alignment: the same under std430 and std140 for these types.
void SizeAndAlignment(GlslType type, uint32_t& size, uint32_t& alignment)
{
    switch (type)
    {
    case GlslType::Float: case GlslType::Int: case GlslType::Uint: size = 4u; alignment = 4u; return;
    case GlslType::Vec2: size = 8u; alignment = 8u; return;
    case GlslType::Vec3: size = 12u; alignment = 16u; return;   // 12 bytes, aligned as a vec4
    case GlslType::Vec4: size = 16u; alignment = 16u; return;
    case GlslType::Mat4: size = 64u; alignment = 16u; return;   // four vec4 columns
    }
    size = 4u;
    alignment = 4u;
}

uint32_t RoundUp(uint32_t value, uint32_t alignment)
{
    return (value + alignment - 1u) / alignment * alignment;
}
} // namespace

StructLayout LayoutStruct(const std::vector<GlslType>& members, BlockRules rules)
{
    StructLayout layout;
    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;   // std140 rounds a struct up to a vec4's alignment
    uint32_t offset = 0u;
    for (const GlslType type : members)
    {
        uint32_t size = 0u, alignment = 0u;
        SizeAndAlignment(type, size, alignment);
        offset = RoundUp(offset, alignment);
        layout.members.push_back({offset, size, alignment});
        offset += size;
        if (alignment > layout.alignment) layout.alignment = alignment;
    }
    layout.size = RoundUp(offset, layout.alignment);   // the stride of an array of the struct
    return layout;
}

uint64_t RecordsInBuffer(uint64_t bufferBytes, const StructLayout& layout) noexcept
{
    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only
}

std::vector<std::string> CompareLayout(const StructLayout& glsl, const std::vector<uint32_t>& cppOffsets, uint32_t cppSize)
{
    std::vector<std::string> problems;
    if (cppOffsets.size() != glsl.members.size())
        problems.push_back("C++ has " + std::to_string(cppOffsets.size()) + " members, the shader " +
                           std::to_string(glsl.members.size()));
    for (size_t k = 0; k < cppOffsets.size() && k < glsl.members.size(); ++k)
        if (cppOffsets[k] != glsl.members[k].offset)
            problems.push_back("member " + std::to_string(k) + ": C++ puts it at " + std::to_string(cppOffsets[k]) +
                               ", the shader at " + std::to_string(glsl.members[k].offset));
    if (cppSize != glsl.size)
    {
        const uint32_t off = cppSize > glsl.size ? cppSize - glsl.size : glsl.size - cppSize;
        // Element 0 is read right only when nothing above was reported: a member C++ puts elsewhere is wrong there too.
        const std::string first = problems.empty() ? "element 0 is read right, " : "";
        problems.push_back("C++ steps by " + std::to_string(cppSize) + " bytes, the shader by " + std::to_string(glsl.size) +
                           ": " + first + "element 1 from " + std::to_string(off) +
                           " bytes off, and each later one " + std::to_string(off) + " bytes further");
    }
    return problems;
}

} // namespace FRG::GpuDriven
#include <MeshShading/MeshPipeline.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::MeshShading
{

MeshSupport QueryMeshSupport(VkPhysicalDevice physical)
{
    MeshSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_MESH_SHADER_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;   // the structures below are the extension's
    VkPhysicalDeviceMeshShaderFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    support.meshShader = features.meshShader == VK_TRUE;
    support.taskShader = features.taskShader == VK_TRUE;
    VkPhysicalDeviceMeshShaderPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &properties;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    MeshLimits& l = support.limits;
    for (int k = 0; k < 3; ++k)
    {
        l.maxMeshWorkGroupCount[k] = properties.maxMeshWorkGroupCount[k];
        l.maxTaskWorkGroupCount[k] = properties.maxTaskWorkGroupCount[k];
    }
    l.maxMeshWorkGroupTotalCount = properties.maxMeshWorkGroupTotalCount;
    l.maxTaskWorkGroupTotalCount = properties.maxTaskWorkGroupTotalCount;
    l.maxMeshOutputVertices = properties.maxMeshOutputVertices;
    l.maxMeshOutputPrimitives = properties.maxMeshOutputPrimitives;
    return support;
}

std::vector<std::string> ValidateMeshStages(const MeshPipelineStages& stages)
{
    std::vector<std::string> problems;
    if (stages.vertex && (stages.task || stages.mesh))
        problems.push_back("a vertex shader beside a task or mesh shader (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)");
    if (!stages.mesh && !stages.vertex)
        problems.push_back("no mesh shader and no vertex shader (VUID-VkGraphicsPipelineCreateInfo-stage-02096)");
    return problems;
}

VkShaderStageFlags PushConstantStages(const MeshPipelineStages& stages) noexcept
{
    VkShaderStageFlags flags = 0u;
    if (stages.task) flags |= VK_SHADER_STAGE_TASK_BIT_EXT;
    if (stages.mesh) flags |= VK_SHADER_STAGE_MESH_BIT_EXT;
    if (stages.fragment) flags |= VK_SHADER_STAGE_FRAGMENT_BIT;
    return flags;   // never VERTEX: there is no vertex stage to read it
}

GroupCount SplitGroupCount(uint32_t groups, const MeshLimits& limits, bool taskShader) noexcept
{
    if (groups == 0u) return {};
    const uint32_t* count = taskShader ? limits.maxTaskWorkGroupCount : limits.maxMeshWorkGroupCount;
    const uint32_t total = taskShader ? limits.maxTaskWorkGroupTotalCount : limits.maxMeshWorkGroupTotalCount;
    if (count[0] == 0u) return {};   // no limits read: no mesh shaders
    if (groups <= count[0]) return {groups, 1u, 1u};
    const uint64_t rows = (uint64_t(groups) + count[0] - 1u) / count[0];   // 64 bits: the sum can pass 2^32
    const uint64_t columns = (uint64_t(groups) + rows - 1u) / rows;   // as few as cover groups in that many rows
    if (rows > count[1] || columns * rows > total) return {};
    return {uint32_t(columns), uint32_t(rows), 1u};
}

bool NeedsMaintenance4(const std::vector<uint32_t>& spirv) noexcept
{
    size_t i = 5u;   // past the header
    while (i < spirv.size())
    {
        const uint32_t words = spirv[i] >> 16u, opcode = spirv[i] & 0xFFFFu;
        if (words == 0u || i + words > spirv.size()) return false;   // malformed: stop rather than loop or overrun
        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId
        i += words;
    }
    return false;
}

} // namespace FRG::MeshShading
// Reference implementation of Meshlets.hpp and MeshletStats.hpp (Lessons 91, 92).
#include <MeshShading/Meshlets.hpp>
#include <MeshShading/MeshletStats.hpp>
#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>
namespace FRG::MeshShading
{
MeshletBuild BuildMeshlets(const std::vector<uint32_t>& indices, uint32_t maxVertices, uint32_t maxTriangles)
{
    MeshletBuild build;
    if (maxVertices < 3u || maxVertices > 256u || maxTriangles == 0u) return build;   // a triangle needs 3; an index is a byte
    std::unordered_map<uint32_t, uint32_t> local;   // mesh vertex -> its index in the current meshlet
    Meshlet current{};
    for (size_t t = 0; t + 2 < indices.size(); t += 3)
    {
        uint32_t fresh = 0u;   // vertices of this triangle the meshlet does not hold yet, each counted once
        for (int k = 0; k < 3; ++k)
        {
            bool held = local.count(indices[t + k]) > 0u;
            for (int j = 0; j < k; ++j) held = held || indices[t + j] == indices[t + k];
            fresh += held ? 0u : 1u;
        }
        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)
        {
            build.meshlets.push_back(current);   // close it: it cannot take this triangle
            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};
            local.clear();                       // the map belongs to one meshlet
        }
        for (int k = 0; k < 3; ++k)
        {
            const auto found = local.find(indices[t + k]);
            uint32_t index = 0u;
            if (found != local.end())
                index = found->second;
            else
            {
                index = current.vertexCount++;
                local.emplace(indices[t + k], index);
                build.vertices.push_back(indices[t + k]);
            }
            build.triangles.push_back(uint8_t(index));
        }
        ++current.triangleCount;
    }
    if (current.triangleCount > 0u) build.meshlets.push_back(current);
    return build;
}

std::vector<std::string> ValidateMeshlets(const MeshletBuild& build, const std::vector<uint32_t>& indices, uint32_t vertexCount,
                                          uint32_t maxVertices, uint32_t maxTriangles)
{
    std::vector<std::string> problems;
    std::vector<uint32_t> back;   // the triangles, mapped back to mesh vertices
    for (size_t i = 0; i < build.meshlets.size(); ++i)
    {
        const Meshlet& m = build.meshlets[i];
        const std::string name = "meshlet " + std::to_string(i);
        if (m.vertexCount > maxVertices)
            problems.push_back(name + ": " + std::to_string(m.vertexCount) + " vertices, more than " + std::to_string(maxVertices));
        if (m.triangleCount > maxTriangles)
            problems.push_back(name + ": " + std::to_string(m.triangleCount) + " triangles, more than " + std::to_string(maxTriangles));
        const bool verticesPast = uint64_t(m.vertexOffset) + m.vertexCount > build.vertices.size();
        const bool trianglesPast = (uint64_t(m.triangleOffset) + m.triangleCount) * 3u > build.triangles.size();
        if (verticesPast)
            problems.push_back(name + ": " + std::to_string(m.vertexCount) + " vertices from " + std::to_string(m.vertexOffset) +
                               ", past the build's " + std::to_string(build.vertices.size()));
        if (trianglesPast)
            problems.push_back(name + ": " + std::to_string(m.triangleCount) + " triangles from " + std::to_string(m.triangleOffset) +
                               ", past the build's " + std::to_string(build.triangles.size() / 3u));
        if (verticesPast || trianglesPast) continue;   // nothing of it can be read
        for (uint32_t t = 0; t < m.triangleCount; ++t)
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const uint32_t index = build.triangles[(size_t(m.triangleOffset) + t) * 3u + k];
                if (index >= m.vertexCount)
                {
                    problems.push_back(name + ", triangle " + std::to_string(t) + ": local index " + std::to_string(index) +
                                       ", past its " + std::to_string(m.vertexCount) + " vertices");
                    back.push_back(~0u);
                    continue;
                }
                const uint32_t vertex = build.vertices[size_t(m.vertexOffset) + index];
                if (vertex >= vertexCount)
                    problems.push_back(name + ": vertex " + std::to_string(vertex) + ", past the mesh's " + std::to_string(vertexCount));
                back.push_back(vertex);
            }
    }
    if (back.size() != indices.size())
        problems.push_back("the meshlets hold " + std::to_string(back.size() / 3u) + " triangles, the mesh " +
                           std::to_string(indices.size() / 3u));
    else
        for (size_t k = 0; k < back.size(); ++k)
            if (back[k] != indices[k])
            {
                problems.push_back("the meshlets do not give the mesh's triangles back: index " + std::to_string(k) + " is " +
                                   std::to_string(back[k]) + ", not " + std::to_string(indices[k]));
                break;
            }
    return problems;
}

NormalCone ComputeCone(const std::vector<std::array<float, 3>>& normals)
{
    NormalCone cone;   // axis (0, 0, 1), cutoff 1: kept in almost every view (see Meshlets.hpp)
    float sum[3] = {0.0f, 0.0f, 0.0f};
    for (const auto& n : normals)
        for (int k = 0; k < 3; ++k) sum[k] += n[k];
    const float length = std::sqrt(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);
    if (normals.empty() || length < 1e-6f) return cone;   // no axis: nothing to test against
    cone.axis = {sum[0] / length, sum[1] / length, sum[2] / length};
    float smallest = 1.0f;   // the cosine of the half-angle; from 1, never past it, so the root below is of 0 or more
    for (const auto& n : normals)
        smallest = std::min(smallest, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);
    // Past 90 degrees the sine comes back down; the cone holds a hemisphere or more: cutoff 1, the most a dot can be.
    cone.cutoff = smallest > 0.0f ? std::sqrt(1.0f - smallest * smallest) : 1.0f;
    return cone;
}

bool ConeCulled(const NormalCone& cone, const std::array<float, 3>& viewDir) noexcept
{
    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] > cone.cutoff;   // edge-on kept
}
MeshletStats ComputeMeshletStats(const MeshletBuild& build, uint32_t maxTriangles, uint32_t threadsPerGroup)
{
    MeshletStats stats;
    stats.meshlets = uint32_t(build.meshlets.size());
    if (stats.meshlets == 0u) return stats;   // an empty build: every field 0
    // build.vertices holds a vertex once for each meshlet that uses it: the distinct ones are the mesh's.
    stats.uniqueVertices = uint32_t(std::set<uint32_t>(build.vertices.begin(), build.vertices.end()).size());
    uint64_t lanes = 0u;
    for (const Meshlet& m : build.meshlets)
    {
        stats.emittedVertices += m.vertexCount;
        stats.triangles += m.triangleCount;
        if (threadsPerGroup > 0u)   // ceil(n / t) passes, every one of them t lanes
            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits
    }
    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);
    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));
    if (lanes > 0u) stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes);
    return stats;
}
} // namespace FRG::MeshShading
// ---- Lesson 93: DrawGeneration ---------------------------------------------
#include <GpuDriven/DrawGeneration.hpp>
#include <algorithm>
#include <map>
#include <string>
namespace FRG::GpuDriven
{
GeneratedDraws GenerateInstancedDraws(const std::vector<uint32_t>& visibleObjects, const std::vector<uint32_t>& meshOfObject,
                                      const std::vector<MeshRange>& meshes, EmptyMeshes mode)
{
    for (const uint32_t object : visibleObjects)   // every visible object must have a mesh, before anything is counted
        if (object >= meshOfObject.size() || meshOfObject[object] >= meshes.size()) return {};
    // 1. count: the visible objects of each mesh
    std::vector<uint32_t> count(meshes.size(), 0u);
    for (const uint32_t object : visibleObjects) ++count[meshOfObject[object]];
    // 2. prefix sum, exclusive: each mesh's range starts after the counts before it
    std::vector<uint32_t> first(meshes.size(), 0u);
    uint32_t total = 0u;
    for (size_t m = 0; m < meshes.size(); ++m)
    {
        first[m] = total;   // before adding this mesh's own count
        total += count[m];
    }
    GeneratedDraws draws;
    for (size_t m = 0; m < meshes.size(); ++m)
    {
        if (mode == EmptyMeshes::Compact && count[m] == 0u) continue;
        draws.commands.push_back({meshes[m].vertexCount, count[m], meshes[m].firstVertex, first[m]});
    }
    // 3. place: each object into the next slot of its mesh's range, in the order given
    draws.instances.assign(total, 0u);
    std::vector<uint32_t> cursor = first;
    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]++] = object;
    return draws;
}

namespace
{
std::string Slots(const char* one, uint64_t a, uint64_t b)   // "instance 4" or "instances 0 to 9"
{
    return a == b ? std::string(one) + " " + std::to_string(a) : std::string(one) + "s " + std::to_string(a) + " to " + std::to_string(b);
}
} // namespace

std::vector<std::string> ValidateGeneratedDraws(const GeneratedDraws& draws, const std::vector<uint32_t>& visibleObjects,
                                                const std::vector<uint32_t>& meshOfObject, const std::vector<MeshRange>& meshes)
{
    std::vector<std::string> problems;
    std::vector<int64_t> owner(draws.instances.size(), -1);   // the command whose range holds each slot
    for (size_t c = 0; c < draws.commands.size(); ++c)
    {
        const VkDrawIndirectCommand& cmd = draws.commands[c];
        const std::string name = "command " + std::to_string(c);
        size_t mesh = meshes.size();
        for (size_t m = 0; m < meshes.size() && mesh == meshes.size(); ++m)
            if (meshes[m].firstVertex == cmd.firstVertex && meshes[m].vertexCount == cmd.vertexCount) mesh = m;
        if (mesh == meshes.size())
        {
            problems.push_back(name + ": " + std::to_string(cmd.vertexCount) + " vertices from " + std::to_string(cmd.firstVertex) +
                               " are no mesh's");
            continue;
        }
        const uint64_t begin = cmd.firstInstance, end = uint64_t(cmd.firstInstance) + cmd.instanceCount;
        if (end > draws.instances.size())
        {
            problems.push_back(name + ": " + Slots("instance", begin, end - 1u) + ", past the list's " +
                               std::to_string(draws.instances.size()));
            continue;
        }
        for (uint64_t s = begin; s < end; ++s)
        {
            const std::string slot = "instance " + std::to_string(s);
            if (owner[s] >= 0)
                problems.push_back(slot + ": in command " + std::to_string(owner[s]) + "'s range and command " + std::to_string(c) + "'s");
            else
                owner[s] = int64_t(c);
            const uint32_t object = draws.instances[s];
            if (object >= meshOfObject.size())
                problems.push_back(slot + ": object " + std::to_string(object) + ", past the " + std::to_string(meshOfObject.size()) +
                                   " objects");
            else if (meshOfObject[object] != mesh)
                problems.push_back(slot + ": object " + std::to_string(object) + " is mesh " + std::to_string(meshOfObject[object]) +
                                   "'s, in " + name + "'s range");
        }
    }
    for (size_t s = 0; s < owner.size(); ++s)   // each run of slots in no range, once
    {
        if (owner[s] >= 0) continue;
        size_t e = s;
        while (e + 1u < owner.size() && owner[e + 1u] < 0) ++e;
        problems.push_back(Slots("instance", s, e) + ": in no command's range");
        s = e;
    }
    std::map<uint32_t, int64_t> times;   // by object: in the list, less visible
    for (const uint32_t object : draws.instances) ++times[object];
    for (const uint32_t object : visibleObjects) --times[object];
    for (const auto& [object, extra] : times)
    {
        const bool visible = std::find(visibleObjects.begin(), visibleObjects.end(), object) != visibleObjects.end();
        const std::string name = "object " + std::to_string(object);
        if (!visible && extra > 0) problems.push_back(name + ": in the list, not visible");
        else if (visible && extra < 0) problems.push_back(name + ": visible, not in the list");
        else if (visible && extra > 0) problems.push_back(name + ": in the list " + std::to_string(extra + 1) + " times");
    }
    return problems;
}

std::vector<std::string> CompareGeneratedDraws(const GeneratedDraws& expected, const GeneratedDraws& actual)
{
    std::vector<std::string> problems;
    if (expected.commands.size() != actual.commands.size())
        problems.push_back("the GPU wrote " + std::to_string(actual.commands.size()) + " commands, the reference " +
                           std::to_string(expected.commands.size()));
    const size_t both = std::min(expected.commands.size(), actual.commands.size());
    for (size_t c = 0; c < both; ++c)
    {
        const VkDrawIndirectCommand& e = expected.commands[c];
        const VkDrawIndirectCommand& a = actual.commands[c];
        const std::string name = "command " + std::to_string(c);
        const std::pair<const char*, std::pair<uint32_t, uint32_t>> fields[4] = {{"vertexCount", {a.vertexCount, e.vertexCount}},
                                                                                 {"instanceCount", {a.instanceCount, e.instanceCount}},
                                                                                 {"firstVertex", {a.firstVertex, e.firstVertex}},
                                                                                 {"firstInstance", {a.firstInstance, e.firstInstance}}};
        bool same = true;
        for (const auto& [field, values] : fields)
            if (values.first != values.second)
            {
                problems.push_back(name + ": " + field + " " + std::to_string(values.first) + ", the reference " + std::to_string(values.second));
                same = false;
            }
        if (!same) continue;   // already reported: its objects would say the same again, or add nothing
        const uint64_t end = uint64_t(e.firstInstance) + e.instanceCount;
        bool inside = true;
        for (const auto& [draws, whose] : {std::pair{&actual, "the GPU's"}, std::pair{&expected, "the reference's"}})
            if (end > draws->instances.size())
            {
                problems.push_back(name + ": instances " + std::to_string(e.firstInstance) + " to " + std::to_string(end - 1u) +
                                   ", past " + whose + " list of " + std::to_string(draws->instances.size()));
                inside = false;
            }
        if (!inside) continue;
        std::map<uint32_t, int64_t> times;   // by object: the GPU's range, less the reference's
        for (uint64_t s = e.firstInstance; s < end; ++s)
        {
            ++times[actual.instances[s]];
            --times[expected.instances[s]];
        }
        for (const auto& [object, extra] : times)
            for (int64_t k = 0; k < (extra < 0 ? -extra : extra); ++k)
                problems.push_back(name + ": object " + std::to_string(object) +
                                   (extra > 0 ? " in the GPU's range, not the reference's" : " in the reference's range, not the GPU's"));
    }
    return problems;
}
} // namespace FRG::GpuDriven
// ---- Lesson 94: RenderTargets ----------------------------------------------
#include <FrameGraph/RenderTargets.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

namespace FRG::FrameGraph
{

namespace
{
uint32_t Scaled(uint32_t size, float scale, TargetSize::Rounding rounding)
{
    // In float, as the scale is: 0.1f is a little over 1/10, and 1920 * 0.1f in double is 192.0000029, which rounds up
    // to 193; in float the product is 192 exactly.
    const float exact = float(size) * scale;
    const float rounded = rounding == TargetSize::Rounding::Up ? std::ceil(exact) : std::floor(exact);
    return rounded < 1.0f ? 1u : uint32_t(rounded);   // never below one pixel
}
} // namespace

VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output) noexcept
{
    if (size.mode == TargetSize::Mode::Absolute) return {size.width, size.height};
    return {Scaled(output.width, size.scale, size.rounding), Scaled(output.height, size.scale, size.rounding)};
}

std::vector<uint32_t> TargetsToRecreate(const std::vector<TargetSize>& sizes, VkExtent2D oldOutput, VkExtent2D newOutput)
{
    std::vector<uint32_t> recreate;
    for (uint32_t i = 0; i < sizes.size(); ++i)
    {
        const VkExtent2D before = ResolveExtent(sizes[i], oldOutput), after = ResolveExtent(sizes[i], newOutput);
        if (before.width != after.width || before.height != after.height) recreate.push_back(i);   // only a real change
    }
    return recreate;
}

VkImageUsageFlags RequiredUsage(const std::vector<TargetUse>& uses) noexcept
{
    VkImageUsageFlags flags = 0u;
    for (const TargetUse use : uses)
        switch (use)
        {
            case TargetUse::ColourWrite: flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; break;
            case TargetUse::DepthWrite: flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT; break;
            case TargetUse::Sampled: flags |= VK_IMAGE_USAGE_SAMPLED_BIT; break;
            case TargetUse::Storage: flags |= VK_IMAGE_USAGE_STORAGE_BIT; break;
            case TargetUse::CopySource: flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT; break;
        }
    return flags;
}

std::vector<std::string> ValidateUses(const std::vector<TargetUse>& uses)
{
    std::vector<std::string> problems;
    if (uses.empty()) problems.push_back("no use: an image's usage cannot be 0");
    const bool colour = std::find(uses.begin(), uses.end(), TargetUse::ColourWrite) != uses.end();
    const bool depth = std::find(uses.begin(), uses.end(), TargetUse::DepthWrite) != uses.end();
    if (colour && depth) problems.push_back("written as both a colour and a depth attachment: a format is one or the other");
    return problems;
}

AliasPlan PlanAliases(const std::vector<TargetLifetime>& targets)
{
    AliasPlan plan;
    plan.slotOf.assign(targets.size(), 0u);
    std::vector<uint32_t> order(targets.size());
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(),   // by first use; the same first use in the order given
                     [&](uint32_t a, uint32_t b) { return targets[a].firstPass < targets[b].firstPass; });
    std::vector<uint32_t> busyUntil;   // per slot: its last occupant's last pass
    std::vector<bool> own;             // per slot: a target that loads its contents is in it, alone for good
    for (const uint32_t i : order)
    {
        const TargetLifetime& t = targets[i];
        size_t slot = busyUntil.size();
        if (!t.loadsPreviousContents)
            for (size_t s = 0; s < busyUntil.size() && slot == busyUntil.size(); ++s)
                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;   // strictly before: one pass is live together
        if (slot == busyUntil.size())
        {
            busyUntil.push_back(0u);
            own.push_back(t.loadsPreviousContents);
            plan.slotBytes.push_back(0u);
        }
        busyUntil[slot] = t.lastPass;
        plan.slotBytes[slot] = std::max(plan.slotBytes[slot], t.bytes);   // the slot grows to its largest occupant
        plan.slotOf[i] = uint32_t(slot);
    }
    for (const VkDeviceSize bytes : plan.slotBytes) plan.totalBytes += bytes;
    return plan;
}

std::vector<std::string> ValidateAliases(const std::vector<TargetLifetime>& targets, const AliasPlan& plan)
{
    std::vector<std::string> problems;
    if (plan.slotOf.size() != targets.size())
    {
        problems.push_back("the plan places " + std::to_string(plan.slotOf.size()) + " targets, the frame has " + std::to_string(targets.size()));
        return problems;
    }
    bool placed = true;
    for (size_t i = 0; i < targets.size(); ++i)
    {
        const uint32_t s = plan.slotOf[i];
        if (s >= plan.slotBytes.size())
        {
            problems.push_back("target " + std::to_string(i) + " is in slot " + std::to_string(s) + ", the plan has " +
                               std::to_string(plan.slotBytes.size()));
            placed = false;
        }
        else if (plan.slotBytes[s] < targets[i].bytes)
            problems.push_back("slot " + std::to_string(s) + " holds " + std::to_string(plan.slotBytes[s]) + " bytes, target " +
                               std::to_string(i) + " needs " + std::to_string(targets[i].bytes));
    }
    VkDeviceSize sum = 0u;
    for (const VkDeviceSize bytes : plan.slotBytes) sum += bytes;
    if (sum != plan.totalBytes)
        problems.push_back("the plan's total is " + std::to_string(plan.totalBytes) + " bytes, its slots add to " + std::to_string(sum));
    if (!placed) return problems;
    for (size_t a = 0; a < targets.size(); ++a)
        for (size_t b = a + 1; b < targets.size(); ++b)
        {
            if (plan.slotOf[a] != plan.slotOf[b]) continue;
            const uint32_t from = std::max(targets[a].firstPass, targets[b].firstPass);
            const uint32_t to = std::min(targets[a].lastPass, targets[b].lastPass);
            if (from <= to)
                problems.push_back("targets " + std::to_string(a) + " and " + std::to_string(b) + " share slot " +
                                   std::to_string(plan.slotOf[a]) + " and are both live in pass " + std::to_string(from));
        }
    for (size_t a = 0; a < targets.size(); ++a)
    {
        if (!targets[a].loadsPreviousContents) continue;
        for (size_t b = 0; b < targets.size(); ++b)
            if (b != a && plan.slotOf[b] == plan.slotOf[a])
                problems.push_back("target " + std::to_string(a) + " loads what it held last frame, and slot " +
                                   std::to_string(plan.slotOf[a]) + " holds target " + std::to_string(b) + " too");
    }
    return problems;
}

} // namespace FRG::FrameGraph
// ---- Lesson 98: FramePlan ---------------------------------------------------
#include <FrameGraph/FramePlan.hpp>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace FRG::FrameGraph
{

std::vector<uint32_t> LivePasses(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs,
                                 const std::vector<uint32_t>& sideEffectPasses)
{
    std::set<uint32_t> needed(outputs.begin(), outputs.end());   // resources whose value is still needed
    std::vector<bool> live(passes.size(), false);
    for (size_t i = passes.size(); i-- > 0;)                     // from the last pass back
    {
        bool isLive = std::find(sideEffectPasses.begin(), sideEffectPasses.end(), uint32_t(i)) != sideEffectPasses.end();
        for (const ResourceUse& u : passes[i].uses)
            if (u.access != Access::Read && needed.count(u.resource)) isLive = true;
        if (!isLive) continue;
        live[i] = true;
        for (const ResourceUse& u : passes[i].uses)   // first what it overwrites: no longer needed from before it
            if (u.access == Access::Write) needed.erase(u.resource);
        for (const ResourceUse& u : passes[i].uses)   // then what it reads: needed from before it
            if (u.access != Access::Write) needed.insert(u.resource);
    }
    std::vector<uint32_t> order;
    for (uint32_t i = 0; i < passes.size(); ++i)
        if (live[i]) order.push_back(i);
    return order;
}

FramePlan PlanFrame(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& outputs,
                    const std::vector<uint32_t>& sideEffectPasses, const std::vector<uint32_t>& history,
                    const std::vector<VkDeviceSize>& bytes)
{
    FramePlan plan;
    plan.order = LivePasses(passes, outputs, sideEffectPasses);
    const std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, plan.order);
    const size_t n = bytes.size();
    plan.used.assign(n, false);
    plan.lifetimes.assign(n, TargetLifetime{});
    plan.slotOf.assign(n, UINT32_MAX);
    const uint32_t end = plan.order.empty() ? 0u : uint32_t(plan.order.size() - 1u);
    std::vector<TargetLifetime> targets;   // the used resources only, for PlanAliases
    std::vector<uint32_t> which;
    for (uint32_t r = 0; r < n; ++r)
    {
        if (r >= lives.size() || !lives[r]) continue;
        plan.used[r] = true;
        TargetLifetime t{lives[r]->first, lives[r]->last, bytes[r], false};
        if (std::find(outputs.begin(), outputs.end(), r) != outputs.end()) t.lastPass = end;   // read after the frame
        if (std::find(history.begin(), history.end(), r) != history.end()) t.loadsPreviousContents = true;
        plan.lifetimes[r] = t;
        targets.push_back(t);
        which.push_back(r);
    }
    const AliasPlan aliases = PlanAliases(targets);
    for (size_t k = 0; k < which.size(); ++k) plan.slotOf[which[k]] = aliases.slotOf[k];
    plan.slotBytes = aliases.slotBytes;
    plan.totalBytes = aliases.totalBytes;
    return plan;
}

std::vector<std::string> ValidateFrame(const std::vector<PassDescription>& passes, const FramePlan& plan,
                                       const std::vector<uint32_t>& outputs, const std::vector<uint32_t>& history)
{
    std::vector<std::string> problems;
    // The plan's shape first: everything after reads it resource by resource and pass by pass.
    if (plan.slotOf.size() != plan.used.size())
        problems.push_back("the plan has " + std::to_string(plan.slotOf.size()) + " resources' slots, used for " +
                           std::to_string(plan.used.size()));
    if (plan.lifetimes.size() != plan.used.size())
        problems.push_back("the plan has " + std::to_string(plan.lifetimes.size()) + " resources' lifetimes, used for " +
                           std::to_string(plan.used.size()));
    for (const uint32_t p : plan.order)
        if (p >= passes.size())
            problems.push_back("the plan runs pass " + std::to_string(p) + ", the frame has " + std::to_string(passes.size()));
    if (!problems.empty()) return problems;
    // Each used resource in a slot the plan has, and one large enough for it.
    for (size_t r = 0; r < plan.used.size(); ++r)
    {
        if (!plan.used[r]) continue;
        const uint32_t s = plan.slotOf[r];
        if (s >= plan.slotBytes.size())
            problems.push_back("resource " + std::to_string(r) + " is in slot " + std::to_string(s) + ", the plan has " +
                               std::to_string(plan.slotBytes.size()));
        else if (plan.slotBytes[s] < plan.lifetimes[r].bytes)
            problems.push_back("slot " + std::to_string(s) + " holds " + std::to_string(plan.slotBytes[s]) + " bytes, resource " +
                               std::to_string(r) + " needs " + std::to_string(plan.lifetimes[r].bytes));
    }
    std::set<uint32_t> written(history.begin(), history.end());   // history was written last frame
    for (const uint32_t p : plan.order)
    {
        for (const ResourceUse& u : passes[p].uses)
            if (u.access != Access::Write && !written.count(u.resource))
                problems.push_back("pass '" + passes[p].name + "' reads resource " + std::to_string(u.resource) +
                                   ", which no live pass before it writes");
        for (const ResourceUse& u : passes[p].uses)
            if (u.access != Access::Read) written.insert(u.resource);
    }
    for (const uint32_t o : outputs)
        if (!written.count(o))
            problems.push_back("output " + std::to_string(o) + " is written by no live pass");
    // The lives derived again, never the plan's: a planning mistake is in the plan's own.
    const std::vector<std::optional<Lifetime>> lives = ResourceLifetimes(passes, plan.order);
    const uint32_t end = plan.order.empty() ? 0u : uint32_t(plan.order.size() - 1u);
    const size_t n = plan.used.size();
    std::vector<TargetLifetime> t(n);
    std::vector<bool> known(n, false);
    for (size_t r = 0; r < n; ++r)
    {
        if (!plan.used[r] || r >= lives.size() || !lives[r]) continue;
        known[r] = true;
        t[r] = TargetLifetime{lives[r]->first, lives[r]->last, 0u, false};
        if (std::find(outputs.begin(), outputs.end(), uint32_t(r)) != outputs.end()) t[r].lastPass = end;
        if (std::find(history.begin(), history.end(), uint32_t(r)) != history.end()) t[r].loadsPreviousContents = true;
    }
    for (size_t x = 0; x < n; ++x)
        for (size_t y = x + 1; y < n; ++y)
        {
            if (!known[x] || !known[y] || plan.slotOf[x] != plan.slotOf[y]) continue;
            const uint32_t from = std::max(t[x].firstPass, t[y].firstPass), to = std::min(t[x].lastPass, t[y].lastPass);
            if (from <= to)
                problems.push_back("resources " + std::to_string(x) + " and " + std::to_string(y) + " share slot " +
                                   std::to_string(plan.slotOf[x]) + " and are both live in pass '" + passes[plan.order[from]].name + "'");
        }
    for (size_t x = 0; x < n; ++x)
    {
        if (!known[x] || !t[x].loadsPreviousContents) continue;
        for (size_t y = 0; y < n; ++y)
            if (y != x && known[y] && plan.slotOf[y] == plan.slotOf[x])
                problems.push_back("history resource " + std::to_string(x) + " shares slot " + std::to_string(plan.slotOf[x]) +
                                   " with resource " + std::to_string(y) + ": what it held last frame is lost");
    }
    return problems;
}

} // namespace FRG::FrameGraph
// ---- Lesson 99: PipelineVariants ---------------------------------------------
#include <Shaders/PipelineVariants.hpp>
namespace FRG::Shaders
{
namespace
{
bool FeatureOn(uint32_t key, uint32_t i) noexcept { return ((key >> i) & 1u) != 0u; }

// The bits of key at or past the number of features: they name no feature.
uint32_t StrayBits(size_t featureCount, uint32_t key) noexcept
{
    return featureCount >= 32u ? 0u : key & ~((1u << featureCount) - 1u);
}
} // namespace

bool IsValidKey(const std::vector<Feature>& features, uint32_t key) noexcept
{
    if (StrayBits(features.size(), key) != 0u) return false;
    for (uint32_t i = 0; i < features.size(); ++i)
    {
        if (!FeatureOn(key, i)) continue;
        if ((key & features[i].needs) != features[i].needs) return false;   // something it needs is off
        if ((key & features[i].excludes) != 0u) return false;               // something it excludes is on
    }
    return true;
}

std::vector<std::string> ExplainInvalid(const std::vector<Feature>& features, uint32_t key)
{
    std::vector<std::string> why;
    const uint32_t n = static_cast<uint32_t>(features.size());
    for (uint32_t i = 0; i < n; ++i)
    {
        if (!FeatureOn(key, i)) continue;
        for (uint32_t j = 0; j < n; ++j)
        {
            const uint32_t bit = 1u << j;
            if ((features[i].needs & bit) != 0u && !FeatureOn(key, j))
                why.push_back(features[i].name + " needs " + features[j].name + ", which is off");
            // A pair that excludes each other both ways is said once, under the earlier feature.
            const bool both = (features[j].excludes & (1u << i)) != 0u;
            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))
                why.push_back(features[i].name + " and " + features[j].name + " cannot both be on");
        }
    }
    for (uint32_t b = n; b < 32u; ++b)
        if (FeatureOn(key, b)) why.push_back("bit " + std::to_string(b) + " names no feature; there are " + std::to_string(n));
    return why;
}

uint32_t Canonical(const std::vector<Feature>& features, uint32_t key) noexcept
{
    for (bool changed = true; changed;)   // until a pass clears nothing
    {
        changed = false;
        for (uint32_t i = 0; i < features.size(); ++i)
        {
            const uint32_t with = features[i].onlyWith;
            if (FeatureOn(key, i) && with != 0u && (key & with) != with)
            {
                key &= ~(1u << i);
                changed = true;
            }
        }
    }
    return key;
}

uint64_t CountValid(const std::vector<Feature>& features)
{
    uint64_t valid = 0u;
    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)
        if (IsValidKey(features, static_cast<uint32_t>(key))) ++valid;
    return valid;
}

std::vector<uint32_t> VariantsToBuild(const std::vector<Feature>& features, const std::vector<uint32_t>& used)
{
    std::vector<uint32_t> build;
    for (const uint32_t key : used)
        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));
    std::sort(build.begin(), build.end());
    build.erase(std::unique(build.begin(), build.end()), build.end());
    return build;
}

uint64_t CountDistinct(const std::vector<Feature>& features)
{
    std::vector<uint32_t> every;
    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)
        every.push_back(static_cast<uint32_t>(key));
    return VariantsToBuild(features, every).size();
}

Specialization SpecializationFor(const std::vector<Feature>& features, uint32_t key)
{
    Specialization s;
    for (uint32_t i = 0; i < features.size(); ++i)
    {
        // constant_id i, at byte 4 * i, four bytes: a SPIR-V boolean's data is a VkBool32.
        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});
        s.data.push_back(FeatureOn(key, i) ? VK_TRUE : VK_FALSE);
    }
    return s;
}
VkSpecializationInfo Specialization::Info() const noexcept {
    return {uint32_t(entries.size()), entries.data(), data.size() * sizeof(VkBool32), data.data()};
}
} // namespace FRG::Shaders
// ---- Lesson 106: SceneUpdate --------------------------------------------------
#include <GpuDriven/SceneUpdate.hpp>
namespace FRG::GpuDriven
{
DirtyTracker::DirtyTracker(uint32_t objectCount, uint32_t framesInFlight)
    : objectCount_{objectCount}, framesInFlight_{std::clamp(framesInFlight, 1u, 32u)}, staleSlots_(objectCount, 0u)
{
}

bool DirtyTracker::MarkDirty(uint32_t object)
{
    if (object >= objectCount_) return false;
    // Every slot's copy is missing it now: one bit for each slot, all of them set.
    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;
    return true;
}

bool DirtyTracker::IsStale(uint32_t object, uint32_t slot) const
{
    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;
}

std::vector<CopyRange> DirtyTracker::TakeUploads(uint32_t slot, VkDeviceSize objectSize, uint32_t maxGap)
{
    std::vector<CopyRange> ranges;
    if (slot >= framesInFlight_) return ranges;
    int64_t lastStale = -1;                                  // the last stale object taken, for the gap
    for (uint32_t o = 0; o < objectCount_; ++o)
    {
        if (((staleSlots_[o] >> slot) & 1u) == 0u) continue;
        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= int64_t(maxGap))
            ranges.back().size = (VkDeviceSize(o) + 1u) * objectSize - ranges.back().offset;   // to this object's end
        else
            ranges.push_back({VkDeviceSize(o) * objectSize, objectSize});
        lastStale = o;
        staleSlots_[o] &= ~(1u << slot);                     // this slot's copy has it now; the others still do not
    }
    return ranges;
}

VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept
{
    VkDeviceSize bytes = 0u;
    for (const CopyRange& r : ranges) bytes += r.size;
    return bytes;
}

namespace
{
// offset + size as text. The sum can pass 2^64 - 1, and wrap; the true end is then 2^64 plus the wrapped sum, and 2^64 is
// 1844674407370955161 x 10 + 6, so the end is written as its tens, which fit in 64 bits, and then its last digit.
std::string RangeEnd(VkDeviceSize offset, VkDeviceSize size)
{
    const VkDeviceSize sum = offset + size;
    if (sum >= offset) return std::to_string(sum);                  // no wrap
    const VkDeviceSize last = 6u + sum % 10u;                       // 6 to 15: 2^64's last digit plus the sum's
    return std::to_string(1844674407370955161u + sum / 10u + last / 10u) + char('0' + last % 10u);
}
} // namespace

std::vector<std::string> ValidateRanges(const std::vector<CopyRange>& ranges, VkDeviceSize bufferSize)
{
    std::vector<std::string> problems;
    for (size_t i = 0; i < ranges.size(); ++i)
    {
        const CopyRange& r = ranges[i];
        if (r.size == 0u) problems.push_back("range " + std::to_string(i) + " is empty");
        if (r.size > bufferSize || r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap
            problems.push_back("range " + std::to_string(i) + ", bytes " + std::to_string(r.offset) + " to " +
                               RangeEnd(r.offset, r.size) + ", runs past the buffer's " + std::to_string(bufferSize));
    }
    for (size_t i = 0; i < ranges.size(); ++i)
        for (size_t j = i + 1; j < ranges.size(); ++j)
        {
            const CopyRange& a = ranges[i];
            const CopyRange& b = ranges[j];
            const VkDeviceSize from = std::max(a.offset, b.offset);
            // Both still run at `from`: from < offset + size for each, asked as from - offset < size, which cannot wrap.
            if (from - a.offset < a.size && from - b.offset < b.size)
            {
                // The shared bytes stop where the first of the two ends: `from` plus the smaller of what each has left.
                const VkDeviceSize shared = std::min(a.size - (from - a.offset), b.size - (from - b.offset));
                problems.push_back("ranges " + std::to_string(i) + " and " + std::to_string(j) + " both write bytes " +
                                   std::to_string(from) + " to " + RangeEnd(from, shared));
            }
        }
    return problems;
}

} // namespace FRG::GpuDriven
// ---- Lesson 110: CommandTally --------------------------------------------------
#include <Profiling/CommandTally.hpp>
namespace FRG::Profiling
{
CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept
{
    CommandTally t;
    for (const RecordedCmd& c : cmds)
    {
        ++t.commands;
        switch (c.op)
        {
            case CmdOp::BindPipeline: ++t.pipelineBinds; break;
            case CmdOp::BindDescriptors: ++t.descriptorBinds; break;
            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;   // bytes, not calls
            case CmdOp::Draw: ++t.draws; break;
            case CmdOp::Dispatch: ++t.dispatches; break;
            case CmdOp::DrawIndirect: ++t.indirectDraws; break;               // calls; arg is the draws in each
        }
    }
    return t;
}

std::vector<RecordedCmd> RecordCpuDriven(const std::vector<ObjectDraw>& visible, uint32_t pushBytes)
{
    std::vector<RecordedCmd> cmds;
    bool anyBound = false;                                       // nothing is bound before the first object
    uint32_t bound = 0u;
    for (const ObjectDraw& o : visible)
    {
        if (!anyBound || o.material != bound)
        {
            cmds.push_back({CmdOp::BindPipeline, o.material});
            cmds.push_back({CmdOp::BindDescriptors, o.material});
            bound = o.material;
            anyBound = true;
        }
        cmds.push_back({CmdOp::PushConstants, pushBytes});
        cmds.push_back({CmdOp::Draw, 1u});
    }
    return cmds;
}

std::vector<ObjectDraw> SortForState(std::vector<ObjectDraw> objects)
{
    std::stable_sort(objects.begin(), objects.end(), [](const ObjectDraw& a, const ObjectDraw& b) {
        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;
    });
    return objects;
}

std::vector<RecordedCmd> RecordGpuDriven(uint32_t materialCount, uint32_t meshCount)
{
    std::vector<RecordedCmd> cmds{{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u}};
    for (uint32_t m = 0; m < materialCount; ++m)
    {
        cmds.push_back({CmdOp::BindPipeline, m});
        cmds.push_back({CmdOp::BindDescriptors, m});
        cmds.push_back({CmdOp::DrawIndirect, meshCount});
    }
    return cmds;
}

} // namespace FRG::Profiling
// ---- Lesson 114: AccelerationInputs ------------------------------------------------
#include <RayTracing/AccelerationInputs.hpp>

namespace FRG::RayTracing
{

BlasGeometry DescribeTriangles(const TriangleMeshDesc& mesh)
{
    BlasGeometry g;
    g.geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    g.geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    g.geometry.flags = mesh.opaque ? VkGeometryFlagsKHR(VK_GEOMETRY_OPAQUE_BIT_KHR) : VkGeometryFlagsKHR(0u);
    VkAccelerationStructureGeometryTrianglesDataKHR& t = g.geometry.geometry.triangles;
    t = VkAccelerationStructureGeometryTrianglesDataKHR{};
    t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
    t.vertexFormat = mesh.vertexFormat;
    t.vertexData.deviceAddress = mesh.vertexAddress;
    t.vertexStride = mesh.vertexStride;
    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;   // the last vertex's index, not the count
    t.indexType = mesh.indexType;
    t.indexData.deviceAddress = mesh.indexAddress;
    g.range.primitiveCount = mesh.indexCount / 3u;                      // triangles, not indices
    return g;
}

std::vector<std::string> ValidateTriangles(const TriangleMeshDesc& mesh)
{
    std::vector<std::string> problems;
    if (mesh.vertexCount == 0u) problems.push_back("the mesh has no vertices");
    if (mesh.indexCount % 3u != 0u)
        problems.push_back("the index count " + std::to_string(mesh.indexCount) + " is not a multiple of three");
    if (mesh.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && mesh.vertexStride < 12u)
        problems.push_back("the stride " + std::to_string(mesh.vertexStride) + " is shorter than one vertex, 12 bytes");
    if (mesh.vertexAddress == 0u) problems.push_back("the vertex address is zero");
    if (mesh.indexAddress == 0u) problems.push_back("the index address is zero");
    if (mesh.indexType != VK_INDEX_TYPE_UINT16 && mesh.indexType != VK_INDEX_TYPE_UINT32)
        problems.push_back("the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32");
    return problems;
}

VkTransformMatrixKHR ToTransformMatrix(const std::array<float, 16>& columnMajor)
{
    VkTransformMatrixKHR t{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) t.matrix[r][c] = columnMajor[c * 4 + r];   // row r, column c
    return t;
}

std::optional<VkAccelerationStructureInstanceKHR> MakeInstance(const AsInstanceDesc& desc)
{
    if (desc.blas == 0u || desc.customIndex >= (1u << 24) || desc.sbtOffset >= (1u << 24) || desc.flags > 0xFFu)
        return std::nullopt;
    VkAccelerationStructureInstanceKHR i{};
    i.transform = ToTransformMatrix(desc.transform);
    i.instanceCustomIndex = desc.customIndex;
    i.mask = desc.mask;
    i.instanceShaderBindingTableRecordOffset = desc.sbtOffset;
    i.flags = desc.flags;
    i.accelerationStructureReference = desc.blas;
    return i;
}

} // namespace FRG::RayTracing
// ---- Lesson 118: AsMemory ----------------------------------------------------------
#include <RayTracing/AsMemory.hpp>

namespace FRG::RayTracing
{

namespace
{
// value rounded up to a multiple of alignment; an alignment of 0 taken as 1.
VkDeviceSize AsRoundUp(VkDeviceSize value, VkDeviceSize alignment)
{
    if (alignment == 0u) return value;
    return (value + alignment - 1u) / alignment * alignment;
}
} // namespace

AsMemoryPlan PlanAsMemory(const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment, BuildRecording recording)
{
    AsMemoryPlan plan;
    VkDeviceSize storage = 0u, scratch = 0u;
    for (const AsSizes& b : builds)
    {
        storage = AsRoundUp(storage, kAsOffsetAlignment);               // 256, whatever the last structure's size
        plan.structureOffsets.push_back(storage);
        storage += b.structure;
        plan.storageBytes = storage;
        if (recording == BuildRecording::Batched)                      // a region each, one after another
        {
            scratch = AsRoundUp(scratch, scratchAlignment);
            plan.scratchOffsets.push_back(scratch);
            scratch += b.buildScratch;
            plan.scratchBytes = scratch;
        }
        else                                                           // one region, the largest, for every build
        {
            plan.scratchOffsets.push_back(0u);
            plan.scratchBytes = std::max(plan.scratchBytes, b.buildScratch);
        }
    }
    return plan;
}

std::vector<std::string> ValidateAsPlan(const AsMemoryPlan& plan, const std::vector<AsSizes>& builds, VkDeviceSize scratchAlignment,
                                        BuildRecording recording)
{
    std::vector<std::string> problems;
    const size_t n = builds.size();
    if (plan.structureOffsets.size() != n || plan.scratchOffsets.size() != n)
    {
        problems.push_back("the plan has " + std::to_string(plan.structureOffsets.size()) + " structure offsets and " +
                           std::to_string(plan.scratchOffsets.size()) + " scratch offsets for " + std::to_string(n) + " builds");
        return problems;                                               // nothing else can be checked
    }
    const VkDeviceSize align = scratchAlignment == 0u ? 1u : scratchAlignment;
    auto bytes = [](VkDeviceSize from, VkDeviceSize to) { return "bytes " + std::to_string(from) + " to " + std::to_string(to); };
    for (size_t i = 0; i < n; ++i)
    {
        const std::string s = std::to_string(i);
        const VkDeviceSize at = plan.structureOffsets[i], end = at + builds[i].structure;
        const VkDeviceSize sat = plan.scratchOffsets[i], send = sat + builds[i].buildScratch;
        if (at % kAsOffsetAlignment != 0u) problems.push_back("structure " + s + " is at " + std::to_string(at) + ", not a multiple of 256");
        if (end > plan.storageBytes)
            problems.push_back("structure " + s + ", " + bytes(at, end) + ", runs past the storage buffer's " + std::to_string(plan.storageBytes));
        if (sat % align != 0u)
            problems.push_back("scratch " + s + " is at " + std::to_string(sat) + ", not a multiple of " + std::to_string(align));
        if (send > plan.scratchBytes)
            problems.push_back("scratch " + s + ", " + bytes(sat, send) + ", runs past the scratch buffer's " + std::to_string(plan.scratchBytes));
    }
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i + 1; j < n; ++j)
        {
            const std::string pair = std::to_string(i) + " and " + std::to_string(j);
            const VkDeviceSize from = std::max(plan.structureOffsets[i], plan.structureOffsets[j]);
            const VkDeviceSize to = std::min(plan.structureOffsets[i] + builds[i].structure, plan.structureOffsets[j] + builds[j].structure);
            if (from < to) problems.push_back("structures " + pair + " both use " + bytes(from, to));
            if (recording != BuildRecording::Batched) continue;       // one at a time, sharing is the plan
            const VkDeviceSize sfrom = std::max(plan.scratchOffsets[i], plan.scratchOffsets[j]);
            const VkDeviceSize sto = std::min(plan.scratchOffsets[i] + builds[i].buildScratch, plan.scratchOffsets[j] + builds[j].buildScratch);
            if (sfrom < sto) problems.push_back("scratch regions " + pair + " both use " + bytes(sfrom, sto) + " in one build command");
        }
    return problems;
}

} // namespace FRG::RayTracing
// ---- Lesson 119: RtPipelineBuilder -------------------------------------------------
#include <RayTracing/RtPipelineBuilder.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/ShaderModule.hpp>
#include <cctype>
#include <initializer_list>
namespace FRG::RayTracing
{

bool IsRayTracingStage(ShaderStage stage) noexcept
{
    return stage == ShaderStage::RayGeneration || stage == ShaderStage::Miss || stage == ShaderStage::ClosestHit ||
           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection || stage == ShaderStage::Callable;
}

uint32_t RtPipelineBuilder::AddStage(ShaderStageDesc stage)
{
    if (!IsRayTracingStage(stage.stage))
    {
        AssertionFailed("IsRayTracingStage(stage)", std::string("a ") + std::string(NameOf(stage.stage)) + " shader is not a ray tracing stage");
        return VK_SHADER_UNUSED_KHR;                                // nothing added, and the index says so
    }
    desc_.stages.push_back(std::move(stage));
    return uint32_t(desc_.stages.size() - 1u);
}

uint32_t RtPipelineBuilder::AddShader(const std::filesystem::path& file)
{
    const std::optional<ShaderStage> stage = StageFromExtension(file);
    if (!stage)
    {
        AssertionFailed("StageFromExtension(file)", file.generic_string() + ": the extension names no shader stage: give the stage");
        return VK_SHADER_UNUSED_KHR;
    }
    return AddShader(file, *stage);
}

uint32_t RtPipelineBuilder::AddShader(const std::filesystem::path& file, ShaderStage stage, std::vector<ShaderDefine> defines)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.file = file;
    s.defines = std::move(defines);
    return AddStage(std::move(s));
}

uint32_t RtPipelineBuilder::AddShader(const ShaderCode& code)
{
    ShaderStageDesc s;
    s.stage = code.stage;
    s.spirv = code.spirv;
    return AddStage(std::move(s));
}

uint32_t RtPipelineBuilder::AddShader(VkShaderModule module, ShaderStage stage, std::string entryPoint)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.module = module;
    s.entryPoint = std::move(entryPoint);                          // copied: the builder owns the name
    return AddStage(std::move(s));
}

namespace
{
// A group of the type given with every stage field VK_SHADER_UNUSED_KHR: the caller sets the ones it uses.
VkRayTracingShaderGroupCreateInfoKHR RtUnusedGroup(VkRayTracingShaderGroupTypeKHR type)
{
    VkRayTracingShaderGroupCreateInfoKHR g{};
    g.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
    g.type = type;
    g.generalShader = VK_SHADER_UNUSED_KHR;
    g.closestHitShader = VK_SHADER_UNUSED_KHR;
    g.anyHitShader = VK_SHADER_UNUSED_KHR;
    g.intersectionShader = VK_SHADER_UNUSED_KHR;
    return g;
}
} // namespace

uint32_t RtPipelineBuilder::AddGeneralGroup(uint32_t stage)
{
    VkRayTracingShaderGroupCreateInfoKHR g = RtUnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);
    g.generalShader = stage;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}

uint32_t RtPipelineBuilder::AddTriangleHitGroup(uint32_t closestHit, uint32_t anyHit)
{
    VkRayTracingShaderGroupCreateInfoKHR g = RtUnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR);
    g.closestHitShader = closestHit;
    g.anyHitShader = anyHit;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}

uint32_t RtPipelineBuilder::AddProceduralHitGroup(uint32_t intersection, uint32_t closestHit, uint32_t anyHit)
{
    VkRayTracingShaderGroupCreateInfoKHR g = RtUnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR);
    g.intersectionShader = intersection;
    g.closestHitShader = closestHit;
    g.anyHitShader = anyHit;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}

RtPipelineBuilder& RtPipelineBuilder::SetMaxRecursionDepth(uint32_t depth)
{
    desc_.maxRecursionDepth = depth;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout layout)
{
    desc_.setLayouts.push_back(layout);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size)
{
    VkPushConstantRange r{};
    r.stageFlags = stages;
    r.offset = offset;
    r.size = size;
    desc_.pushConstants.push_back(r);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetLayout(VkPipelineLayout layout)
{
    desc_.layout = layout;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddDynamicState(VkDynamicState state)
{
    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), state) == desc_.dynamicStates.end())
        desc_.dynamicStates.push_back(state);                       // once: Vulkan forbids a state listed twice
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddFlags(VkPipelineCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetCache(VkPipelineCache cache)
{
    desc_.cache = cache;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

void AssembleRayTracingPipeline(const RayTracingPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout,
                                RtPipelineAssembly& out)
{
    out.stages.clear();
    for (size_t i = 0; i < desc.stages.size(); ++i)
    {
        VkPipelineShaderStageCreateInfo s{};
        s.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        s.stage = ToVulkan(desc.stages[i].stage);
        s.module = i < modules.size() && modules[i] != VK_NULL_HANDLE ? modules[i] : desc.stages[i].module;
        s.pName = desc.stages[i].entryPoint.c_str();               // points into desc: it must outlive out
        out.stages.push_back(s);
    }
    out.groups = desc.groups;
    out.dynamic = {};
    out.dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    out.dynamic.dynamicStateCount = uint32_t(desc.dynamicStates.size());
    out.dynamic.pDynamicStates = desc.dynamicStates.data();
    out.info = {};
    out.info.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR;
    out.info.pNext = LinkExtensionStructs(desc.extensionStructs);
    out.info.flags = desc.flags;
    out.info.stageCount = uint32_t(out.stages.size());
    out.info.pStages = out.stages.data();
    out.info.groupCount = uint32_t(out.groups.size());
    out.info.pGroups = out.groups.data();
    out.info.maxPipelineRayRecursionDepth = desc.maxRecursionDepth;
    out.info.pDynamicState = desc.dynamicStates.empty() ? nullptr : &out.dynamic;
    out.info.layout = layout;
    out.info.basePipelineIndex = -1;
}

namespace
{
// "a miss stage", "an any-hit stage": the stage's name, lower case, with its article.
std::string RtKindOf(ShaderStage stage)
{
    std::string name(NameOf(stage));
    name[0] = char(std::tolower(static_cast<unsigned char>(name[0])));
    const bool vowel = std::string("aeiou").find(name[0]) != std::string::npos;
    return (vowel ? "an " : "a ") + name + " stage";
}
} // namespace

std::vector<std::string> RtPipelineBuilder::Validate(uint32_t deviceMaxRecursion) const
{
    std::vector<std::string> problems;
    const uint32_t count = uint32_t(desc_.stages.size());
    bool rayGeneration = false;
    for (size_t n = 0; n < desc_.groups.size(); ++n)
    {
        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];
        const std::string at = "group " + std::to_string(n) + ": ";
        // A stage index that names nothing; true when it names a stage that can be looked at.
        auto exists = [&](uint32_t index) {
            if (index < count) return true;
            problems.push_back(at + "stage " + std::to_string(index) + " does not exist; there are " + std::to_string(count));
            return false;
        };
        // A hit group's stage of the wrong kind, said with the slot it is in.
        auto wantKind = [&](uint32_t index, ShaderStage kind, const char* slot) {
            if (index == VK_SHADER_UNUSED_KHR || !exists(index)) return;
            if (desc_.stages[index].stage != kind)
                problems.push_back(at + "its " + slot + ", stage " + std::to_string(index) + ", is " + RtKindOf(desc_.stages[index].stage));
        };
        if (g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR)
        {
            if (!exists(g.generalShader)) continue;
            const ShaderStage kind = desc_.stages[g.generalShader].stage;
            if (kind == ShaderStage::RayGeneration) rayGeneration = true;
            else if (kind != ShaderStage::Miss && kind != ShaderStage::Callable)
                problems.push_back(at + "a general group's stage must be ray generation, miss or callable; stage " +
                                   std::to_string(g.generalShader) + " is " + RtKindOf(kind));
            continue;
        }
        wantKind(g.closestHitShader, ShaderStage::ClosestHit, "closest hit");
        wantKind(g.anyHitShader, ShaderStage::AnyHit, "any hit");
        if (g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR)
        {
            if (g.intersectionShader == VK_SHADER_UNUSED_KHR) problems.push_back(at + "a procedural hit group needs an intersection stage");
            else wantKind(g.intersectionShader, ShaderStage::Intersection, "intersection");
        }
    }
    if (!rayGeneration) problems.push_back("no ray generation group: nothing can start a ray");
    if (desc_.maxRecursionDepth > deviceMaxRecursion)
        problems.push_back("recursion depth " + std::to_string(desc_.maxRecursionDepth) + " exceeds the device's " + std::to_string(deviceMaxRecursion));
    return problems;
}

Result<Pipeline> RtPipelineBuilder::Build(const Device& device) const
{
    auto fail = [](Error e) {
        e.Context("Could not build the ray tracing pipeline");
        LogError() << LogCategory() << e << End();
        return e;
    };
    // First the function: without the extension there is no pipeline to build, and no limit worth checking against.
    auto create = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(vkGetDeviceProcAddr(device.Handle(), "vkCreateRayTracingPipelinesKHR"));
    if (!create) return fail(Error(ErrorCode::ExtensionMissing, "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline"));
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{};
    rt.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &rt;
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);
    if (const std::vector<std::string> problems = Validate(rt.maxRayRecursionDepth); !problems.empty())
    {
        std::string all;
        for (const std::string& p : problems) all += "\n  " + p;
        return fail(Error(ErrorCode::InvalidArgument, "the ray tracing pipeline description is not valid:" + all));
    }

    // Each stage's module: yours, or made here from its code or file and destroyed when Build returns.
    std::vector<ShaderModule> owned;
    std::vector<VkShaderModule> modules;
    for (const ShaderStageDesc& s : desc_.stages)
    {
        if (s.module) { modules.push_back(s.module); continue; }
        Result<ShaderModule> m = [&]() -> Result<ShaderModule> {
            if (!s.spirv.empty()) return ShaderModule::Create(device, s.spirv, s.stage);
            Result<ShaderCode> code = LoadShaderCode(s.file, s.stage, s.defines);   // a .spv, or GLSL compiled
            if (!code) return code.GetError();
            return ShaderModule::Create(device, *code);
        }();
        if (!m)
        {
            // Logged already, where it happened (LoadShaderCode, CompileGlsl or Create): the context only, not a second record.
            Error e = m.GetError();
            e.Context("Could not build the ray tracing pipeline");
            return e;
        }
        modules.push_back(m->Handle());
        owned.push_back(std::move(m).Value());
    }

    Pipeline out;
    out.bindPoint_ = VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR;
    VkPipelineLayout layout = desc_.layout;
    if (layout) out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});
    else
    {
        VkPipelineLayoutCreateInfo li{};
        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        li.setLayoutCount = uint32_t(desc_.setLayouts.size());
        li.pSetLayouts = desc_.setLayouts.data();
        li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size());
        li.pPushConstantRanges = desc_.pushConstants.data();
        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));
        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});
    }

    // The create-info as AssembleRayTracingPipeline makes it, the modules made here in place of the files and code.
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(desc_, modules, layout, a);
    VkPipeline pipe = VK_NULL_HANDLE;
    if (const VkResult r = create(device.Handle(), VK_NULL_HANDLE, desc_.cache, 1u, &a.info, nullptr, &pipe); r < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateRayTracingPipelinesKHR", r));
    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});
    device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, uint64_t(pipe), desc_.debugName);
    LogInfo() << LogCategory() << "Ray tracing pipeline built: " << uint64_t(a.stages.size()) << " stages, " << uint64_t(desc_.groups.size())
              << " groups" << End();
    return out;
}

} // namespace FRG::RayTracing
namespace FRG::Pipelines
{
VkPipelineCacheCreateInfo MakePipelineCacheCreateInfo(std::span<const std::byte> data, VkPipelineCacheCreateFlags flags) noexcept {
    VkPipelineCacheCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO; i.flags = flags; i.initialDataSize = data.size(); i.pInitialData = data.data(); return i;
}
} // namespace FRG::Pipelines
// ---- Lesson 123: ShaderBindingTable ------------------------------------------------
#include <RayTracing/ShaderBindingTable.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::RayTracing
{

namespace
{
// v rounded up to a multiple of a; an alignment of 0 is taken as 1.
VkDeviceSize SbtAlign(VkDeviceSize v, VkDeviceSize a) noexcept
{
    return a > 1u ? (v + a - 1u) / a * a : v;
}
} // namespace

SbtLimits QuerySbtLimits(VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{};
    rt.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &rt;
    vkGetPhysicalDeviceProperties2(physicalDevice, &p2);
    SbtLimits l;
    l.handleSize = rt.shaderGroupHandleSize;
    l.handleAlignment = rt.shaderGroupHandleAlignment;
    l.baseAlignment = rt.shaderGroupBaseAlignment;
    l.maxStride = rt.maxShaderGroupStride;
    return l;
}

VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept
{
    if (region.size == 0u) return {0u, 0u, 0u};
    return {tableAddress + region.offset, region.stride, region.size};
}

SbtLayout PlanSbt(const SbtLimits& limits, uint32_t missCount, uint32_t hitCount, uint32_t callableCount,
                  uint32_t recordDataBytes) noexcept
{
    SbtLayout layout;
    const VkDeviceSize stride = SbtAlign(VkDeviceSize(limits.handleSize) + recordDataBytes, limits.handleAlignment);
    const VkDeviceSize first = SbtAlign(stride, limits.baseAlignment);
    layout.raygen = {0u, first, first};
    VkDeviceSize end = first;
    // Each region on the base alignment after the one before; a region of no records keeps size 0.
    auto place = [&](SbtRegion& region, uint32_t count) {
        region.offset = SbtAlign(end, limits.baseAlignment);
        region.stride = stride;
        region.size = VkDeviceSize(count) * stride;
        if (count > 0u) end = region.offset + region.size;
    };
    place(layout.miss, missCount);
    place(layout.hit, hitCount);
    place(layout.callable, callableCount);
    layout.totalSize = end;
    return layout;
}

std::vector<std::string> ValidateSbt(const SbtLayout& layout, const SbtLimits& limits, VkDeviceAddress tableAddress)
{
    if (limits.handleSize == 0u) return {"shaderGroupHandleSize is 0: the limits were never read"};
    std::vector<std::string> problems;
    struct Rules { const SbtRegion& region; const char* name; const char* address; const char* multiple; const char* most; };
    const Rules regions[] = {
        {layout.raygen, "ray generation", "pRayGenShaderBindingTable-03682", nullptr, nullptr},
        {layout.miss, "miss", "pMissShaderBindingTable-03685", "stride-03686", "stride-04029"},
        {layout.hit, "hit", "pHitShaderBindingTable-03689", "stride-03690", "stride-04035"},
        {layout.callable, "callable", "pCallableShaderBindingTable-03693", "stride-03694", "stride-04041"}};
    for (const Rules& r : regions)
    {
        if (r.region.size == 0u) continue;
        const std::string name = r.name, stride = std::to_string(r.region.stride);
        const VkDeviceSize past = limits.baseAlignment > 1u ? (tableAddress + r.region.offset) % limits.baseAlignment : 0u;
        if (past != 0u)
            problems.push_back("the " + name + " region starts " + std::to_string(past) + " bytes past a multiple of "
                               "shaderGroupBaseAlignment, " + std::to_string(limits.baseAlignment) + " (VUID-vkCmdTraceRaysKHR-" +
                               r.address + ")");
        if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)
            problems.push_back("the " + name + " stride " + stride + " is not a multiple of shaderGroupHandleAlignment, " +
                               std::to_string(limits.handleAlignment) + " (VUID-vkCmdTraceRaysKHR-" + r.multiple + ")");
        if (r.most && r.region.stride > limits.maxStride)
            problems.push_back("the " + name + " stride " + stride + " exceeds maxShaderGroupStride, " +
                               std::to_string(limits.maxStride) + " (VUID-vkCmdTraceRaysKHR-" + r.most + ")");
        const VkDeviceSize end = r.region.offset + r.region.size;
        if (end > layout.totalSize)
            problems.push_back("the " + name + " region ends at byte " + std::to_string(end) + ", past the table's " +
                               std::to_string(layout.totalSize) + " (VUID-VkStridedDeviceAddressRegionKHR-size-04631)");
    }
    if (layout.raygen.size == 0u)
        problems.push_back("the ray generation region is empty: a trace reads its one record from it");
    else if (layout.raygen.size != layout.raygen.stride)
        problems.push_back("the ray generation region's size " + std::to_string(layout.raygen.size) + " is not its stride " +
                           std::to_string(layout.raygen.stride) + " (VUID-vkCmdTraceRaysKHR-size-04023)");
    return problems;
}

bool FillSbt(std::span<std::byte> table, const SbtLayout& layout, const SbtLimits& limits, std::span<const std::byte> handles,
             uint32_t raygen, std::span<const uint32_t> miss, std::span<const uint32_t> hit, std::span<const uint32_t> callable)
{
    if (limits.handleSize == 0u) return false;
    const size_t groups = handles.size() / limits.handleSize;
    const uint32_t first[] = {raygen};
    struct Part { const SbtRegion& region; std::span<const uint32_t> ids; };
    const Part parts[] = {{layout.raygen, first}, {layout.miss, miss}, {layout.hit, hit}, {layout.callable, callable}};
    // Every check first, so that a refusal writes nothing.
    for (const Part& p : parts)
    {
        if (p.ids.size() > 1u && p.region.stride < limits.handleSize) return false;
        for (size_t k = 0; k < p.ids.size(); ++k)
        {
            if (p.ids[k] >= groups) return false;
            const VkDeviceSize end = k * p.region.stride + limits.handleSize;
            if (end > p.region.size || p.region.offset + end > table.size()) return false;
        }
    }
    for (const Part& p : parts)
        for (size_t k = 0; k < p.ids.size(); ++k)
            std::memcpy(&table[p.region.offset + k * p.region.stride], &handles[size_t(p.ids[k]) * limits.handleSize],
                        limits.handleSize);
    return true;
}

} // namespace FRG::RayTracing

// ---- Lesson 124: HitRecordPlan --------------------------------------------------------
#include <RayTracing/HitRecordPlan.hpp>

#include <map>
#include <set>
#include <string>
#include <vector>

namespace FRG::RayTracing
{

HitRecordPlan PlanHitRecords(const std::vector<InstanceHitRequest>& instances, uint32_t rayTypes)
{
    HitRecordPlan plan;
    plan.rayTypes = rayTypes;
    std::map<uint32_t, uint32_t> shared;                         // each key's offset, from the first instance with it
    for (const InstanceHitRequest& instance : instances)
    {
        if (instance.shareKey != kUniqueBlock)
        {
            const auto found = shared.find(instance.shareKey);
            if (found != shared.end())
            {
                plan.instanceOffsets.push_back(found->second);
                continue;
            }
            shared.emplace(instance.shareKey, plan.recordCount);
        }
        plan.instanceOffsets.push_back(plan.recordCount);
        plan.recordCount += instance.geometryCount * rayTypes;
    }
    return plan;
}

uint32_t RecordFor(const HitRecordPlan& plan, uint32_t instance, uint32_t geometry, uint32_t rayType)
{
    if (instance >= plan.instanceOffsets.size()) return kNoRecord;
    return HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, rayType);
}

std::vector<std::string> ValidateHitPlan(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances)
{
    std::vector<std::string> problems;
    if (plan.rayTypes == 0u) problems.push_back("rayTypes is 0: every trace needs at least one ray type");
    if (plan.rayTypes > kMaxRayTypes)
        problems.push_back(std::to_string(plan.rayTypes) + " ray types: only 4 bits of sbtRecordOffset and sbtRecordStride "
                           "are used, so the stride " + std::to_string(plan.rayTypes) + " would be read as " +
                           std::to_string(plan.rayTypes & 0xFu));
    if (plan.instanceOffsets.size() != instances.size())
    {
        problems.push_back("the plan has " + std::to_string(plan.instanceOffsets.size()) + " offsets for " +
                           std::to_string(instances.size()) + " instances");
        return problems;
    }
    std::map<uint32_t, uint32_t> keyGeometries;                  // each key's geometry count, from its first instance
    std::map<uint32_t, uint32_t> keyOffsets;                     // and its offset
    for (size_t i = 0; i < instances.size(); ++i)
    {
        const InstanceHitRequest& instance = instances[i];
        const std::string name = std::to_string(i);
        const uint64_t begin = plan.instanceOffsets[i], end = begin + uint64_t(instance.geometryCount) * plan.rayTypes;
        if (instance.geometryCount == 0u) problems.push_back("instance " + name + " has no geometries");
        if (begin > kMaxInstanceRecordOffset)
            problems.push_back("instance " + name + ": offset " + std::to_string(begin) +
                               " does not fit the 24-bit instanceShaderBindingTableRecordOffset");
        if (end > plan.recordCount)
            problems.push_back("instance " + name + ": records " + std::to_string(begin) + " to " + std::to_string(end - 1u) +
                               " run past the table's " + std::to_string(plan.recordCount) + " records");
        if (instance.shareKey != kUniqueBlock)
        {
            const auto [first, fresh] = keyGeometries.emplace(instance.shareKey, instance.geometryCount);
            if (!fresh && first->second != instance.geometryCount)
                problems.push_back("instance " + name + " shares key " + std::to_string(instance.shareKey) + " with " +
                                   std::to_string(first->second) + " geometries but has " +
                                   std::to_string(instance.geometryCount));
            const auto [at, firstAt] = keyOffsets.emplace(instance.shareKey, plan.instanceOffsets[i]);
            if (!firstAt && at->second != plan.instanceOffsets[i])
                problems.push_back("instance " + name + " shares key " + std::to_string(instance.shareKey) + " at offset " +
                                   std::to_string(plan.instanceOffsets[i]) + ", not the key's " + std::to_string(at->second));
        }
        for (size_t j = 0; j < i; ++j)
        {
            const InstanceHitRequest& other = instances[j];
            if (instance.shareKey != kUniqueBlock && instance.shareKey == other.shareKey) continue;   // shared on purpose
            const uint64_t otherBegin = plan.instanceOffsets[j];
            const uint64_t otherEnd = otherBegin + uint64_t(other.geometryCount) * plan.rayTypes;
            if (begin < end && otherBegin < otherEnd && begin < otherEnd && otherBegin < end)   // two blocks with records
                problems.push_back("instances " + std::to_string(j) + " and " + name + ": their records overlap");
        }
    }
    return problems;
}

std::vector<uint32_t> HitGroupsFor(const HitRecordPlan& plan, const std::vector<InstanceHitRequest>& instances,
                                   const std::function<uint32_t(uint32_t, uint32_t, uint32_t)>& groupOf)
{
    std::vector<uint32_t> groups(plan.recordCount, 0u);
    std::set<uint32_t> filled;                                   // the keys whose block is written already
    for (uint32_t i = 0; i < instances.size(); ++i)
    {
        if (instances[i].shareKey != kUniqueBlock && !filled.insert(instances[i].shareKey).second) continue;
        for (uint32_t g = 0; g < instances[i].geometryCount; ++g)
            for (uint32_t r = 0; r < plan.rayTypes; ++r)
            {
                const uint32_t record = RecordFor(plan, i, g, r);
                if (record < groups.size()) groups[record] = groupOf(i, g, r);
            }
    }
    return groups;
}

} // namespace FRG::RayTracing

// ---- Lesson 128: HybridFrame ----------------------------------------------------------
#include <RayTracing/HybridFrame.hpp>

#include <algorithm>
#include <string>
#include <vector>

namespace FRG::RayTracing
{

namespace
{
constexpr VkPipelineStageFlags2 kAsBuild = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;

// The stage a trace's shader runs in; 0 for a step that is not a trace.
VkPipelineStageFlags2 TraceStage(HybridStep step)
{
    switch (step)
    {
    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    case HybridStep::TraceFromCompute: return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    case HybridStep::TraceFromPipeline: return VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    default: return 0u;
    }
}
} // namespace

SyncScope ReadScope(HybridStep step, AsResource resource) noexcept
{
    switch (step)
    {
    case HybridStep::BuildTlas:
        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};
        if (resource == AsResource::Blas) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
        return {};
    case HybridStep::UpdateTlas:
        if (resource == AsResource::Instances) return {kAsBuild, VK_ACCESS_2_SHADER_READ_BIT};
        return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};      // the bottom levels, and the top level it refits
    case HybridStep::TraceFromFragment:
    case HybridStep::TraceFromCompute:
    case HybridStep::TraceFromPipeline:
        if (resource == AsResource::Instances) return {};
        return {TraceStage(step), VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR};
    default: return {};
    }
}

SyncScope WriteScope(HybridStep step, AsResource resource) noexcept
{
    if (step == HybridStep::WriteInstances && resource == AsResource::Instances)
        return {VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT};
    if (step == HybridStep::BuildBlas && resource == AsResource::Blas) return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
    if ((step == HybridStep::BuildTlas || step == HybridStep::UpdateTlas) && resource == AsResource::Tlas)
        return {kAsBuild, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR};
    return {};
}

namespace
{
// The top level first, so a trace's barrier is the one its top level gets.
constexpr AsResource kOrder[] = {AsResource::Tlas, AsResource::Blas, AsResource::Instances};
} // namespace

std::vector<HybridBarrier> PlanHybridBarriers(const std::vector<HybridStep>& steps)
{
    std::vector<HybridBarrier> barriers;
    struct Track { int lastWrite = -1; SyncScope written; VkPipelineStageFlags2 readStages = 0u; };
    Track tracks[3];
    // The barrier recorded before step, made if there is none.
    auto before = [&](uint32_t step) -> HybridBarrier& {
        for (HybridBarrier& b : barriers)
            if (b.beforeStep == step) return b;
        barriers.push_back(HybridBarrier{step, {}, {}});
        return barriers.back();
    };
    // The latest barrier after step `after` and no later than `upTo`, if any: a reader shares its writer's first one.
    auto latestSince = [&](int after, uint32_t upTo) -> HybridBarrier* {
        HybridBarrier* best = nullptr;
        for (HybridBarrier& b : barriers)
            if (int(b.beforeStep) > after && b.beforeStep <= upTo && (!best || b.beforeStep > best->beforeStep)) best = &b;
        return best;
    };
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        for (AsResource r : kOrder)                               // reads: made visible after the last write
        {
            const SyncScope read = ReadScope(steps[i], r);
            Track& t = tracks[size_t(r)];
            if (!read.stage || t.lastWrite < 0) continue;
            HybridBarrier* b = latestSince(t.lastWrite, i);
            if (!b) b = &before(i);
            b->src.stage |= t.written.stage;
            b->src.access |= t.written.access;
            b->dst.stage |= read.stage;
            b->dst.access |= read.access;
        }
        for (AsResource r : kOrder)                               // writes: wait for the reads since, and the write before
        {
            const SyncScope write = WriteScope(steps[i], r);
            Track& t = tracks[size_t(r)];
            if (!write.stage || (!t.readStages && t.lastWrite < 0)) continue;
            HybridBarrier& b = before(i);
            b.src.stage |= t.readStages;
            if (t.lastWrite >= 0)
            {
                b.src.stage |= t.written.stage;
                b.src.access |= t.written.access;
            }
            b.dst.stage |= write.stage;
            b.dst.access |= write.access;
        }
        for (AsResource r : kOrder)                               // then this step's own write, or reads, become history
        {
            Track& t = tracks[size_t(r)];
            const SyncScope write = WriteScope(steps[i], r), read = ReadScope(steps[i], r);
            if (write.stage)
            {
                t.lastWrite = int(i);
                t.written = write;
                t.readStages = 0u;
            }
            else if (read.stage) t.readStages |= read.stage;
        }
    }
    return barriers;
}

namespace
{
const char* StepName(HybridStep s)
{
    static const char* names[] = {"WriteInstances", "BuildBlas", "BuildTlas", "UpdateTlas", "TraceFromFragment", "TraceFromCompute",
                                  "TraceFromPipeline"};
    return names[size_t(s)];
}
const char* ResourceName(AsResource r)
{
    return r == AsResource::Instances ? "instance buffer" : r == AsResource::Blas ? "bottom levels" : "top level";
}
// The names of the bits in a mask, joined by |; "none" for none.
std::string StageNames(VkPipelineStageFlags2 f)
{
    std::string s;
    auto add = [&](VkPipelineStageFlags2 bit, const char* name) {
        if (f & bit) s += (s.empty() ? "" : "|") + std::string(name);
    };
    add(VK_PIPELINE_STAGE_2_TRANSFER_BIT, "TRANSFER");
    add(kAsBuild, "ACCELERATION_STRUCTURE_BUILD");
    add(VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, "FRAGMENT_SHADER");
    add(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, "COMPUTE_SHADER");
    add(VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, "RAY_TRACING_SHADER");
    return s.empty() ? "none" : s;
}
std::string AccessNames(VkAccessFlags2 f)
{
    std::string s;
    auto add = [&](VkAccessFlags2 bit, const char* name) {
        if (f & bit) s += (s.empty() ? "" : "|") + std::string(name);
    };
    add(VK_ACCESS_2_TRANSFER_WRITE_BIT, "TRANSFER_WRITE");
    add(VK_ACCESS_2_SHADER_READ_BIT, "SHADER_READ");
    add(VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR, "ACCELERATION_STRUCTURE_READ");
    add(VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, "ACCELERATION_STRUCTURE_WRITE");
    return s.empty() ? "none" : s;
}
bool Covers(VkFlags64 have, VkFlags64 need) { return (have & need) == need; }
} // namespace

std::vector<std::string> ValidateHybridBarriers(const std::vector<HybridStep>& steps, const std::vector<HybridBarrier>& barriers)
{
    std::vector<std::string> problems;
    auto name = [&](uint32_t i) { return "step " + std::to_string(i) + " (" + StepName(steps[i]) + ")"; };
    // One hazard: some single barrier recorded after step a, and before step b or at it, must cover src to dst.
    auto check = [&](uint32_t a, uint32_t b, SyncScope src, SyncScope dst, bool accessMatters, AsResource r, const char* what) {
        bool any = false, stages = false;
        for (const HybridBarrier& h : barriers)
        {
            if (h.beforeStep <= a || h.beforeStep > b) continue;
            any = true;
            const bool both = Covers(h.src.stage, src.stage) && Covers(h.dst.stage, dst.stage);
            stages = stages || both;
            if (both && (!accessMatters || (Covers(h.src.access, src.access) && Covers(h.dst.access, dst.access)))) return;
        }
        const std::string head = name(b) + " " + what + " the " + ResourceName(r) + " after " + name(a);
        if (!any)
        {
            problems.push_back(head + ", with no barrier between them");
            return;
        }
        if (!stages)
        {
            bool reader = false;
            for (const HybridBarrier& h : barriers)
                if (h.beforeStep > a && h.beforeStep <= b && Covers(h.dst.stage, dst.stage)) reader = true;
            problems.push_back(reader ? head + ", but no barrier between them waits for " + StageNames(src.stage)
                                      : head + ": it runs in " + StageNames(dst.stage) + ", which no barrier between them names");
            return;
        }
        problems.push_back(head + ": the barrier has the stages but not the access, " + AccessNames(src.access) + " to " +
                           AccessNames(dst.access));
    };
    struct Track { int lastWrite = -1; std::vector<uint32_t> readersSince; };
    Track tracks[3];
    for (uint32_t i = 0; i < steps.size(); ++i)
    {
        for (AsResource r : kOrder)                               // read after write
        {
            const SyncScope read = ReadScope(steps[i], r);
            const Track& t = tracks[size_t(r)];
            if (read.stage && t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), read, true, r, "reads");
        }
        for (AsResource r : kOrder)                               // write after read, an execution dependency; write after write
        {
            const SyncScope write = WriteScope(steps[i], r);
            const Track& t = tracks[size_t(r)];
            if (!write.stage) continue;
            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");
            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");
        }
        for (AsResource r : kOrder)
        {
            Track& t = tracks[size_t(r)];
            if (WriteScope(steps[i], r).stage)
            {
                t.lastWrite = int(i);
                t.readersSince.clear();
            }
            else if (ReadScope(steps[i], r).stage) t.readersSince.push_back(i);
        }
    }
    return problems;
}

} // namespace FRG::RayTracing

// ---- Lesson 129: ShadowRays ----------------------------------------------------------
#include <RayTracing/ShadowRays.hpp>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>
namespace FRG::RayTracing
{
Vec3 OffsetRayOrigin(Vec3 p, Vec3 n) noexcept
{
    Vec3 r{};
    for (int k = 0; k < 3; ++k)
    {
        const int32_t of = int32_t(kOffsetIntScale * n[k]);   // float steps: 256 for a normal component of 1
        // Adding to the bits of a negative float moves it away from zero, so the step's sign follows the coordinate's.
        // Added as uint32_t, where wrapping is defined: the bits of -0.0f less 256 do not fit an int32_t.
        const float stepped = std::bit_cast<float>(std::bit_cast<uint32_t>(p[k]) + uint32_t(p[k] < 0.0f ? -of : of));
        r[k] = std::fabs(p[k]) < kOffsetOrigin ? p[k] + kOffsetFloatScale * n[k] : stepped;
    }
    return r;
}

float OffsetLift(float magnitude) noexcept
{
    const float m = std::fabs(magnitude);
    if (m < kOffsetOrigin) return kOffsetFloatScale;
    // 256 steps away from zero, across into the next power of two if they reach it; as uint32_t, as in OffsetRayOrigin.
    return std::bit_cast<float>(std::bit_cast<uint32_t>(m) + uint32_t(kOffsetIntScale)) - m;
}

float LargestMagnitudeFor(float gap) noexcept
{
    if (!(kOffsetFloatScale < gap)) return 0.0f;
    // The lift only grows from kOffsetOrigin up, so below a power of two P it is largest just under P.
    float p = kOffsetOrigin;
    while (p < 1e30f && OffsetLift(std::nextafter(2.0f * p, 0.0f)) < gap) p *= 2.0f;
    return p;
}

ShadowRay MakeShadowRay(Vec3 p, Vec3 n, Vec3 light) noexcept
{
    const Vec3 toLight{light[0] - p[0], light[1] - p[1], light[2] - p[2]};
    if (n[0] * toLight[0] + n[1] * toLight[1] + n[2] * toLight[2] < 0.0f) n = {-n[0], -n[1], -n[2]};   // lit from behind
    ShadowRay ray;
    ray.origin = OffsetRayOrigin(p, n);
    const Vec3 d{light[0] - ray.origin[0], light[1] - ray.origin[1], light[2] - ray.origin[2]};
    const float distance = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    ray.direction = distance > 0.0f ? Vec3{d[0] / distance, d[1] / distance, d[2] / distance} : n;
    ray.tmin = 0.0f;
    ray.tmax = distance * (1.0f - 1e-4f);
    return ray;
}

std::vector<uint32_t> ChooseShadowedLights(const std::vector<LightCandidate>& lights, Vec3 point, uint32_t budget)
{
    std::vector<std::pair<float, uint32_t>> scored;               // intensity / distance², and the light's index
    for (uint32_t i = 0; i < lights.size(); ++i)
    {
        const Vec3& q = lights[i].position;
        const float d2 = (q[0] - point[0]) * (q[0] - point[0]) + (q[1] - point[1]) * (q[1] - point[1]) +
                         (q[2] - point[2]) * (q[2] - point[2]);
        scored.push_back({d2 > 0.0f ? lights[i].intensity / d2 : std::numeric_limits<float>::infinity(), i});
    }
    std::stable_sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<uint32_t> chosen;
    for (uint32_t k = 0; k < scored.size() && k < budget; ++k) chosen.push_back(scored[k].second);
    return chosen;
}
} // namespace FRG::RayTracing

// ---- Lesson 133: TraceBudget ---------------------------------------------------------
#include <RayTracing/TraceBudget.hpp>
#include <cmath>
#include <optional>
#include <vector>
namespace FRG::RayTracing
{
std::optional<LinearCost> FitLinearCost(const std::vector<CostSample>& samples)
{
    // Two different ray counts at least, compared as given: the spread below would come out a hair above 0 for equal
    // counts that are not exact in binary, 0.1 million three times, and the slope would be noise over noise.
    bool twoCounts = false;
    for (const CostSample& s : samples) twoCounts = twoCounts || s.rays != samples.front().rays;
    if (!twoCounts) return std::nullopt;                              // no samples, or all at one ray count
    // In millions of rays, so the slope comes out in milliseconds per million.
    double meanX = 0.0, meanY = 0.0;
    for (const CostSample& s : samples)
    {
        meanX += s.rays / 1e6;
        meanY += s.milliseconds;
    }
    meanX /= double(samples.size());
    meanY /= double(samples.size());
    double sxx = 0.0, sxy = 0.0;
    for (const CostSample& s : samples)
    {
        const double dx = s.rays / 1e6 - meanX;
        sxx += dx * dx;
        sxy += dx * (s.milliseconds - meanY);
    }
    LinearCost cost;
    cost.msPerMillionRays = sxy / sxx;
    cost.fixedMs = meanY - cost.msPerMillionRays * meanX;
    return cost;
}

double PredictMs(const LinearCost& cost, double rays) noexcept
{
    const double ms = cost.fixedMs + cost.msPerMillionRays * rays / 1e6;
    return ms > 0.0 ? ms : 0.0;
}

uint64_t RaysFor(const EffectOption& option, uint32_t width, uint32_t height) noexcept
{
    const double scale = option.resolutionScale > 0.0f ? double(option.resolutionScale) : 0.0;
    const uint64_t w = uint64_t(double(width) * scale), h = uint64_t(double(height) * scale);
    return w * h * option.raysPerPixel;
}

double OptionMs(const EffectOption& option, const LinearCost& cost, uint32_t width, uint32_t height) noexcept
{
    const uint64_t rays = RaysFor(option, width, height);
    return (rays > 0u ? PredictMs(cost, double(rays)) : 0.0) + option.extraMs;
}

std::optional<std::vector<uint32_t>> ChooseEffects(const std::vector<std::vector<EffectOption>>& effects, const LinearCost& cost,
                                                   uint32_t width, uint32_t height, double budgetMs)
{
    for (const std::vector<EffectOption>& e : effects)
        if (e.empty()) return std::nullopt;
    const double eps = 1e-9;                                          // sums of the same terms in another order
    std::vector<uint32_t> at(effects.size(), 0u), best;
    bool found = false;
    double bestQuality = 0.0, bestMs = 0.0;
    for (;;)
    {
        double quality = 0.0, ms = 0.0;
        for (size_t k = 0; k < effects.size(); ++k)
        {
            quality += effects[k][at[k]].quality;
            ms += OptionMs(effects[k][at[k]], cost, width, height);
        }
        const bool sameQuality = std::fabs(quality - bestQuality) <= eps, sameMs = std::fabs(ms - bestMs) <= eps;
        if (ms <= budgetMs + eps &&
            (!found || quality > bestQuality + eps || (sameQuality && ms < bestMs - eps) || (sameQuality && sameMs && at < best)))
        {
            best = at;
            bestQuality = quality;
            bestMs = ms;
            found = true;
        }
        size_t k = 0;                                                 // the next combination, the first index fastest
        while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;
        if (k == at.size()) break;
    }
    if (!found) return std::nullopt;
    return best;
}
} // namespace FRG::RayTracing

// ---- Lesson 05: Log ------------------------------------------------------------------
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
namespace FRG::Core
{
namespace {
struct LogState {
    std::mutex mutex;
    LogLevel level = LogLevel::Info;
    std::map<std::string, LogLevel, std::less<>> perCategory;
    std::vector<std::shared_ptr<LogSink>> sinks;
};
LogState& State() { static LogState s; return s; }
thread_local uint64_t t_validationErrors = 0;
thread_local std::string t_lastValidationError;
uint32_t MillisecondsOfDayNow() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
    localtime_s(&local, &t);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    return uint32_t(((local.tm_hour * 60 + local.tm_min) * 60 + local.tm_sec) * 1000 + ms);
}
std::string Padded(std::string_view text, size_t width) {
    std::string s(text);
    if (s.size() >= width) return s + "  ";
    s.append(width - s.size(), ' ');
    return s;
}
} // namespace

std::string_view NameOf(LogLevel level) noexcept {
    switch (level) {
    case LogLevel::Debug: return "DEBUG"; case LogLevel::Info: return "INFO"; case LogLevel::Warning: return "WARNING";
    case LogLevel::Error: return "ERROR"; case LogLevel::Critical: return "CRITICAL"; default: return "OFF";
    }
}
std::string FormatLogRecord(const LogRecord& r) {
    char time[16];
    const uint32_t ms = r.millisecondsOfDay;
    std::snprintf(time, sizeof time, "%02u:%02u:%02u.%03u", ms / 3600000u, ms / 60000u % 60u, ms / 1000u % 60u, ms % 1000u);
    const std::string_view msg = r.message;
    const size_t nl = msg.find('\n');
    const std::string_view first = msg.substr(0, nl);
    const std::string file = std::filesystem::path(r.file).filename().string();
    std::string out = std::string(time) + "  " + Padded(NameOf(r.level), 9) + Padded(r.category, 18) + Padded(first, 60) + file + ":" + std::to_string(r.line);
    if (nl != std::string_view::npos) {
        std::string_view rest = msg.substr(nl + 1);
        while (true) {
            const size_t k = rest.find('\n');
            out += "\n" + std::string(41, ' ') + std::string(rest.substr(0, k));
            if (k == std::string_view::npos) break;
            rest = rest.substr(k + 1);
        }
    }
    return out;
}
void ConsoleSink::Write(const LogRecord& record) { std::fputs((FormatLogRecord(record) + "\n").c_str(), stderr); }
struct FileSink::State { std::ofstream out; };
FileSink::FileSink(const std::filesystem::path& path) : state_(std::make_unique<State>()) { state_->out.open(path, std::ios::app); }
FileSink::~FileSink() = default;
bool FileSink::IsOpen() const noexcept { return state_ && state_->out.is_open(); }
void FileSink::Write(const LogRecord& record) { if (IsOpen()) state_->out << FormatLogRecord(record) << '\n' << std::flush; }
void MemorySink::Write(const LogRecord& record) { std::lock_guard lock(mutex_); records_.push_back(record); }
std::vector<LogRecord> MemorySink::Records() const { std::lock_guard lock(mutex_); return records_; }
void MemorySink::Clear() { std::lock_guard lock(mutex_); records_.clear(); }

// The Log namespace's functions, defined by their qualified names (so a tool can find each one by name).
void Log::SetLevel(LogLevel level) noexcept { std::lock_guard lock(State().mutex); State().level = level; }
void Log::SetLevel(std::string_view category, LogLevel level) { std::lock_guard lock(State().mutex); State().perCategory[std::string(category)] = level; }
LogLevel Log::LevelFor(std::string_view category) {
    std::lock_guard lock(State().mutex);
    const auto it = State().perCategory.find(category);
    return it != State().perCategory.end() ? it->second : State().level;
}
void Log::AddSink(std::shared_ptr<LogSink> sink) { std::lock_guard lock(State().mutex); State().sinks.push_back(std::move(sink)); }
void Log::ClearSinks() { std::lock_guard lock(State().mutex); State().sinks.clear(); }
void Log::Dispatch(const LogRecord& record) {
    std::lock_guard lock(State().mutex);
    if (State().sinks.empty()) { static ConsoleSink console; console.Write(record); return; }
    for (const auto& s : State().sinks) s->Write(record);
}
void Log::Reset() { std::lock_guard lock(State().mutex); State().level = LogLevel::Info; State().perCategory.clear(); State().sinks.clear(); }
 // namespace Log

LogMessage::LogMessage(LogLevel level, std::source_location where) {
    record_.level = level; record_.file = where.file_name(); record_.line = where.line(); record_.function = where.function_name();
    record_.millisecondsOfDay = MillisecondsOfDayNow();
}
LogMessage::~LogMessage() { try { *this << End(); } catch (...) {} }
bool LogMessage::Enabled() const {
    const LogLevel need = Log::LevelFor(categorySet_ ? std::string_view(record_.category) : std::string_view("General"));
    return record_.level != LogLevel::Off && need != LogLevel::Off && record_.level >= need;
}
LogMessage& LogMessage::operator<<(LogCategoryName category) { record_.category = std::string(category.name); categorySet_ = true; return *this; }
LogMessage& LogMessage::operator<<(LogEnd) {
    if (written_) return *this;
    written_ = true;
    if (!categorySet_) { record_.category = "General"; categorySet_ = true; }
    if (Enabled()) Log::Dispatch(record_);
    return *this;
}
LogMessage& LogMessage::operator<<(std::string_view text) { record_.message.append(text); return *this; }
LogMessage& LogMessage::operator<<(const char* text) { return *this << std::string_view(text ? text : "(null)"); }
LogMessage& LogMessage::operator<<(char c) { record_.message.push_back(c); return *this; }
LogMessage& LogMessage::operator<<(bool value) { return *this << std::string_view(value ? "true" : "false"); }
LogMessage& LogMessage::operator<<(long long value) { char b[32]; auto r = std::to_chars(b, b + 32, value); record_.message.append(b, r.ptr); return *this; }
LogMessage& LogMessage::operator<<(unsigned long long value) { char b[32]; auto r = std::to_chars(b, b + 32, value); record_.message.append(b, r.ptr); return *this; }
LogMessage& LogMessage::operator<<(double value) { char b[64]; auto r = std::to_chars(b, b + 64, value); record_.message.append(b, r.ptr); return *this; }
LogMessage& LogMessage::operator<<(float value) { char b[64]; auto r = std::to_chars(b, b + 64, value); record_.message.append(b, r.ptr); return *this; }
LogMessage& LogMessage::operator<<(const std::filesystem::path& path) { return *this << path.generic_string(); }
LogMessage& LogMessage::operator<<(VkResult value) { const auto n = NameOf(value); return n.empty() ? (*this << "VkResult(" << (long long)value << ')') : (*this << n); }
LogMessage& LogMessage::operator<<(VkFormat value) { const auto n = NameOf(value); return n.empty() ? (*this << "VkFormat(" << (long long)value << ')') : (*this << n); }
LogMessage& LogMessage::operator<<(VkPresentModeKHR value) { const auto n = NameOf(value); return n.empty() ? (*this << "VkPresentModeKHR(" << (long long)value << ')') : (*this << n); }
LogMessage& LogMessage::operator<<(VkExtent2D e) { return *this << e.width << " x " << e.height; }
LogMessage LogDebug(std::source_location where) { return LogMessage(LogLevel::Debug, where); }
LogMessage LogInfo(std::source_location where) { return LogMessage(LogLevel::Info, where); }
LogMessage LogWarning(std::source_location where) { return LogMessage(LogLevel::Warning, where); }
LogMessage LogError(std::source_location where) { return LogMessage(LogLevel::Error, where); }
LogMessage LogCritical(std::source_location where) { return LogMessage(LogLevel::Critical, where); }
void LogValidationMessage(LogLevel level, std::string_view message, std::source_location where) {
    LogMessage(level, where) << LogCategoryName{"Validation"} << message << End();
    if (level >= LogLevel::Error && level != LogLevel::Off) { ++t_validationErrors; t_lastValidationError = std::string(message); }
}
uint64_t ValidationErrorsOnThisThread() noexcept { return t_validationErrors; }
std::string LastValidationErrorOnThisThread() { return t_lastValidationError; }
} // namespace FRG::Core

// ---- Lesson 05: the messenger's log level ----------------------------------------------
#include <Devices/Instance.hpp>
namespace FRG::Devices
{
LogLevel LogLevelFor(MessageSeverity severity) noexcept {
    switch (severity) {
    case MessageSeverity::Verbose: return LogLevel::Debug;
    case MessageSeverity::Info:    return LogLevel::Info;
    case MessageSeverity::Warning: return LogLevel::Warning;
    default:                       return LogLevel::Error;
    }
}
} // namespace FRG::Devices

// ---- Lesson 10: Errors ---------------------------------------------------------------
#include <Core/Result.hpp>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <intrin.h>
extern "C" __declspec(dllimport) int __stdcall IsDebuggerPresent();
namespace FRG::Core
{
namespace {
std::string Place(const std::source_location& where) {
    return std::filesystem::path(where.file_name()).filename().string() + ":" + std::to_string(where.line());
}
std::mutex g_assertMutex;
std::function<void(const AssertionInfo&)> g_assertHandler;
bool DebuggerAttached() {
    return IsDebuggerPresent() != 0;
}
} // namespace
std::string_view NameOf(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::None: return "None"; case ErrorCode::LoaderTooOld: return "LoaderTooOld"; case ErrorCode::VariantMismatch: return "VariantMismatch";
    case ErrorCode::ExtensionMissing: return "ExtensionMissing"; case ErrorCode::LayerMissing: return "LayerMissing";
    case ErrorCode::NoSuitableDevice: return "NoSuitableDevice"; case ErrorCode::FeatureUnsupported: return "FeatureUnsupported";
    case ErrorCode::OutOfMemory: return "OutOfMemory"; case ErrorCode::FileNotFound: return "FileNotFound"; case ErrorCode::InvalidSpirv: return "InvalidSpirv";
    case ErrorCode::VulkanCallFailed: return "VulkanCallFailed"; case ErrorCode::DeviceLostDuringWait: return "DeviceLostDuringWait";
    case ErrorCode::InvalidArgument: return "InvalidArgument"; case ErrorCode::NotSupported: return "NotSupported";
    case ErrorCode::ValidationFailed: return "ValidationFailed";
    case ErrorCode::ShaderCompileFailed: return "ShaderCompileFailed";
    case ErrorCode::WindowMinimized: return "WindowMinimized";
    case ErrorCode::Timeout: return "Timeout";
    case ErrorCode::StepFailed: return "StepFailed";
    }
    return "Unknown";
}
Error& Error::Context(std::string what, std::source_location where) & { frames_.push_back({std::move(what), where}); return *this; }
Error&& Error::Context(std::string what, std::source_location where) && { frames_.push_back({std::move(what), where}); return std::move(*this); }
std::string Error::ToString() const {
    std::string self = std::string(NameOf(code_)) + ": " + detail_;
    if (vk_ != VK_SUCCESS) { const auto n = NameOf(vk_); self += " -> " + (n.empty() ? "VkResult(" + std::to_string(int(vk_)) + ")" : std::string(n)); }
    self += "  (" + Place(where_) + ")";
    if (frames_.empty()) return self;
    std::string out = frames_.back().what + "  (" + Place(frames_.back().where) + ")";
    for (size_t i = frames_.size() - 1; i-- > 0;) out += "\n<- " + frames_[i].what + "  (" + Place(frames_[i].where) + ")";
    return out + "\n<- " + self;
}
LogMessage& operator<<(LogMessage& message, const Error& error) { return message << error.ToString(); }
LogMessage& operator<<(LogMessage&& message, const Error& error) { return message << error.ToString(); }
Result<void> Ok() noexcept { return {}; }
Result<void>::Result(bool succeeded, std::source_location where) {
    if (!succeeded) error_ = Error{ErrorCode::StepFailed, "an earlier step failed: its error was logged where it happened", where};
}
Result<void> Failed(ErrorCode code, std::string detail, std::source_location where) {
    Error error{code, std::move(detail), where};
    LogError(where) << LogCategoryName{"Failed"} << error << End();
    return error;
}
void SetAssertHandler(std::function<void(const AssertionInfo&)> handler) { std::lock_guard lock(g_assertMutex); g_assertHandler = std::move(handler); }
void AssertionFailed(std::string_view condition, std::string_view message, std::source_location where) {
    {
        LogMessage m(LogLevel::Critical, where);
        m << LogCategoryName{"Assert"} << "Assertion failed: " << condition;
        if (!message.empty()) m << " — " << message;
        m << End();
    }
    std::function<void(const AssertionInfo&)> handler;
    { std::lock_guard lock(g_assertMutex); handler = g_assertHandler; }
    if (handler) { handler(AssertionInfo{condition, std::string(message), where}); return; }
    if (DebuggerAttached()) __debugbreak();
    std::abort();
}
} // namespace FRG::Core

// ---- Lesson 10: Arguments ------------------------------------------------------------
#include <Core/Arguments.hpp>
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <limits>
namespace FRG::Core
{
namespace {
bool IsNumeric(ArgumentType t) { return t == ArgumentType::Int32 || t == ArgumentType::Int64 || t == ArgumentType::UInt32 || t == ArgumentType::UInt64 || t == ArgumentType::Float || t == ArgumentType::Double; }
bool TakesValue(ArgumentType t) { return t != ArgumentType::Flag && t != ArgumentType::Positional; }
std::string Shortest(double v) { char b[64]; auto r = std::to_chars(b, b + 64, v); return std::string(b, r.ptr); }
std::string Shortest(float v) { char b[64]; auto r = std::to_chars(b, b + 64, v); return std::string(b, r.ptr); }
size_t EditDistance(std::string_view a, std::string_view b) {
    std::vector<size_t> row(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) row[j] = j;
    for (size_t i = 1; i <= a.size(); ++i) {
        size_t diag = row[0]; row[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) { const size_t up = row[j]; row[j] = std::min({row[j] + 1, row[j - 1] + 1, diag + (a[i - 1] == b[j - 1] ? 0u : 1u)}); diag = up; }
    }
    return row[b.size()];
}
std::string ChoiceList(const std::vector<std::string>& c) {
    std::string s;
    for (size_t i = 0; i < c.size(); ++i) s += (i == 0 ? "" : (i + 1 == c.size() ? " or " : ", ")) + c[i];
    return s;
}
// Parse @p text for @p spec, reporting as @p who ("--frames" or "$FRG_FRAMES").
Result<ArgumentValue> ParseValue(const ArgumentSpec& spec, const std::string& text, const std::string& who) {
    const auto bad = [&](std::string_view expects) { return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + " expects " + std::string(expects) + ", got \"" + text + "\""); };
    const auto whole = [&](auto& out) { const auto r = std::from_chars(text.data(), text.data() + text.size(), out); return r.ec == std::errc{} && r.ptr == text.data() + text.size(); };
    const auto ranged = [&](double v) -> Result<void> {
        if (spec.hasRange && (v < spec.rangeMin || v > spec.rangeMax))
            return Error{ErrorCode::InvalidArgument, who + " must be from " + Shortest(spec.rangeMin) + " to " + Shortest(spec.rangeMax) + ", got " + text};
        return {}; };
    switch (spec.type) {
    case ArgumentType::Text: case ArgumentType::Positional: return ArgumentValue{text};
    case ArgumentType::Path: return ArgumentValue{std::filesystem::path(text)};
    case ArgumentType::Choice:
        if (std::find(spec.choices.begin(), spec.choices.end(), text) == spec.choices.end())
            return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + " must be one of " + ChoiceList(spec.choices) + ", got \"" + text + "\"");
        return ArgumentValue{text};
    case ArgumentType::Boolean:
    case ArgumentType::Flag:                   // a flag's environment variable takes the same words
        if (text == "true" || text == "on" || text == "1" || text == "yes") return ArgumentValue{true};
        if (text == "false" || text == "off" || text == "0" || text == "no") return ArgumentValue{false};
        return bad("true or false");
    case ArgumentType::Int32: case ArgumentType::Int64: {
        int64_t v{};
        if (!whole(v)) {
            const bool digits = !text.empty() && std::all_of(text.begin() + (text[0] == '-' ? 1 : 0), text.end(), [](char c) { return c >= '0' && c <= '9'; });
            if (digits && text.size() > (text[0] == '-' ? 1u : 0u)) return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for a 64-bit whole number");
            return bad("a whole number");
        }
        if (spec.type == ArgumentType::Int32 && (v < std::numeric_limits<int32_t>::min() || v > std::numeric_limits<int32_t>::max()))
            return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for a 32-bit whole number");
        if (auto r = ranged(double(v)); !r) return std::move(r).GetError();
        return ArgumentValue{v};
    }
    case ArgumentType::UInt32: case ArgumentType::UInt64: {
        uint64_t v{};
        if (!text.empty() && text[0] == '-') return bad("a whole number of 0 or more");
        if (!whole(v)) {
            const bool digits = !text.empty() && std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
            if (digits) return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for a 64-bit whole number of 0 or more");
            return bad("a whole number of 0 or more");
        }
        if (spec.type == ArgumentType::UInt32 && v > std::numeric_limits<uint32_t>::max())
            return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for a 32-bit whole number of 0 or more");
        if (auto r = ranged(double(v)); !r) return std::move(r).GetError();
        return ArgumentValue{v};
    }
    case ArgumentType::Float: case ArgumentType::Double: {
        double v{};
        if (!whole(v)) return bad("a number");
        if (spec.type == ArgumentType::Float && std::abs(v) > std::numeric_limits<float>::max())
            return Fail<ArgumentValue>(ErrorCode::InvalidArgument, who + ": " + text + " is out of range for a 32-bit number");
        if (auto r = ranged(v); !r) return std::move(r).GetError();
        return ArgumentValue{v};
    }
    default: return bad("a value");
    }
}
std::string ValueText(const ArgumentValue& v) {
    if (auto* b = std::get_if<bool>(&v)) return *b ? "true" : "false";
    if (auto* s = std::get_if<std::string>(&v)) return *s;
    if (auto* p = std::get_if<std::filesystem::path>(&v)) return p->generic_string();
    if (auto* i = std::get_if<int64_t>(&v)) return std::to_string(*i);
    if (auto* u = std::get_if<uint64_t>(&v)) return std::to_string(*u);
    if (auto* d = std::get_if<double>(&v)) return Shortest(*d);
    return {};
}
std::string Quoted(const std::string& s) { return s.find(' ') == std::string::npos ? s : "\"" + s + "\""; }
std::string_view TypeWord(ArgumentType t) {
    switch (t) {
    case ArgumentType::Path: return "a path"; case ArgumentType::Text: return "text"; case ArgumentType::Choice: return "a choice";
    case ArgumentType::Flag: return "a flag"; case ArgumentType::Boolean: return "a boolean"; case ArgumentType::List: return "a list";
    case ArgumentType::Int32: return "int"; case ArgumentType::Int64: return "int64_t"; case ArgumentType::UInt32: return "uint32_t";
    case ArgumentType::UInt64: return "uint64_t"; case ArgumentType::Float: return "float"; case ArgumentType::Double: return "double";
    case ArgumentType::Positional: return "a positional";
    }
    return "?";
}
} // namespace

std::string_view ValueNameOf(ArgumentType type) noexcept {
    switch (type) {
    case ArgumentType::Path: return "path"; case ArgumentType::Boolean: return "true|false"; case ArgumentType::Choice: return "choice";
    case ArgumentType::Int32: case ArgumentType::Int64: case ArgumentType::UInt32: case ArgumentType::UInt64:
    case ArgumentType::Float: case ArgumentType::Double: return "number";
    default: return "text";
    }
}

// ---- declaring ----
Arguments::Arguments(std::string program, std::string description) : program_(std::move(program)), description_(std::move(description)) {}
ArgumentSpec& Arguments::Last(std::string_view what) {
    static ArgumentSpec scratch;
    if (specs_.empty()) { AssertionFailed("!specs_.empty()", std::string(what) + " called before any option was declared"); scratch = {}; return scratch; }
    return specs_.back();
}
Arguments& Arguments::Add(ArgumentSpec spec) {
    const bool reserved = spec.name == "help";
    const bool twice = std::any_of(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == spec.name; });
    if (reserved || twice) { AssertionFailed("unique option name", "option " + spec.name + (reserved ? " is reserved for the help" : " declared twice")); return *this; }
    specs_.push_back(std::move(spec));
    return *this;
}
namespace {
ArgumentSpec Spec(std::string name, std::string help, ArgumentType type, std::string def, bool hasDefault) {
    ArgumentSpec s; s.name = std::move(name); s.help = std::move(help); s.type = type; s.defaultText = std::move(def); s.hasDefault = hasDefault; return s;
}
}
Arguments& Arguments::AddFlag(std::string n, std::string h, bool on) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Flag, on ? "true" : "false", true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, const char* d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Text, d ? d : "", true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, std::string d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Text, std::move(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, std::filesystem::path d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Path, d.generic_string(), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, int d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Int32, std::to_string(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, int64_t d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Int64, std::to_string(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, uint32_t d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::UInt32, std::to_string(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, uint64_t d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::UInt64, std::to_string(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, float d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Float, Shortest(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, double d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Double, Shortest(d), true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, bool d) { return Add(Spec(std::move(n), std::move(h), ArgumentType::Boolean, d ? "true" : "false", true)); }
Arguments& Arguments::AddOption(std::string n, std::string h, ArgumentType t) { return Add(Spec(std::move(n), std::move(h), t, "", false)); }
Arguments& Arguments::AddChoice(std::string n, std::string h, std::vector<std::string> choices, std::string d) {
    if (std::find(choices.begin(), choices.end(), d) == choices.end()) { AssertionFailed("default among the choices", "the default " + d + " of " + n + " is not one of its choices"); return *this; }
    ArgumentSpec s = Spec(std::move(n), std::move(h), ArgumentType::Choice, std::move(d), true); s.choices = std::move(choices); return Add(std::move(s));
}
Arguments& Arguments::AddList(std::string n, std::string h) { return Add(Spec(std::move(n), std::move(h), ArgumentType::List, "", false)); }
Arguments& Arguments::AddPositional(std::string n, std::string h) { ArgumentSpec s = Spec(std::move(n), std::move(h), ArgumentType::Positional, "", false); s.required = true; return Add(std::move(s)); }
Arguments& Arguments::SetShortName(char letter) {
    ArgumentSpec& s = Last("SetShortName");
    if (letter == 'h' || std::any_of(specs_.begin(), specs_.end(), [&](const ArgumentSpec& o) { return o.shortName == letter; })) {
        AssertionFailed("unique short name", std::string("short name -") + letter + (letter == 'h' ? " is reserved for the help" : " declared twice")); return *this; }
    s.shortName = letter; return *this;
}
Arguments& Arguments::SetRequired() { ArgumentSpec& s = Last("SetRequired"); s.required = true; s.hasDefault = false; return *this; }
Arguments& Arguments::SetOptional() { ArgumentSpec& s = Last("SetOptional"); s.required = false; return *this; }
Arguments& Arguments::SetRange(double min, double max) {
    ArgumentSpec& s = Last("SetRange");
    if (!IsNumeric(s.type)) { AssertionFailed("IsNumeric(type)", "SetRange on " + s.name + ", which is not a number"); return *this; }
    if (s.hasDefault) {                                    // the default is the program's: outside its own range, a bug
        double v = 0.0; std::from_chars(s.defaultText.data(), s.defaultText.data() + s.defaultText.size(), v);
        if (v < min || v > max) { AssertionFailed("default in range", "the default " + s.defaultText + " of " + s.name + " is outside its range, "
                                                  + Shortest(min) + " to " + Shortest(max)); return *this; }
    }
    s.hasRange = true; s.rangeMin = min; s.rangeMax = max; return *this;
}
Arguments& Arguments::SetValueName(std::string name) { Last("SetValueName").valueName = std::move(name); return *this; }
Arguments& Arguments::SetEnvironment(std::string variable) { Last("SetEnvironment").environment = std::move(variable); return *this; }

// ---- parsing ----
Result<ParsedArguments> Arguments::Parse(int argc, const char* const* argv) const {
    std::vector<std::string> words;
    for (int i = 1; i < argc; ++i) words.emplace_back(argv[i]);
    return Parse(std::span<const std::string>(words));
}
Result<ParsedArguments> Arguments::Parse(std::span<const std::string> words) const {
    ParsedArguments out; out.specs_ = specs_;
    const auto fail = [&](std::string why) -> Result<ParsedArguments> {
        Error e{ErrorCode::InvalidArgument, std::move(why)};
        LogError() << LogCategory() << e << End();
        return e; };
    bool afterDashes = false;
    for (const auto& w : words) { if (w == "--") break; if (w == "--help" || w == "-h") { out.helpRequested_ = true; return out; } }
    const auto byLong = [&](std::string_view n) -> const ArgumentSpec* { for (const auto& s : specs_) if (s.type != ArgumentType::Positional && s.name == n) return &s; return nullptr; };
    const auto byShort = [&](char c) -> const ArgumentSpec* { for (const auto& s : specs_) if (s.shortName == c) return &s; return nullptr; };
    const auto unknown = [&](std::string shown, std::string_view name) {
        std::string best; size_t bestD = 3;
        for (const auto& s : specs_) if (s.type != ArgumentType::Positional) { const size_t d = EditDistance(name, s.name); if (d < bestD) { bestD = d; best = s.name; } }
        return fail("unknown option " + shown + (best.empty() ? "" : " (did you mean --" + best + "?)")); };
    const auto assign = [&](const ArgumentSpec& s, const std::string& text) -> Result<void> {
        if (s.type == ArgumentType::List) {
            auto& v = out.values_[s.name]; if (!std::holds_alternative<std::vector<std::string>>(v)) v = std::vector<std::string>{};
            std::get<std::vector<std::string>>(v).push_back(text); out.given_[s.name] = true; return {};
        }
        if (out.given_.count(s.name)) return Error{ErrorCode::InvalidArgument, "--" + s.name + " given more than once"};
        auto parsed = ParseValue(s, text, "--" + s.name);
        if (!parsed) return std::move(parsed).GetError();
        out.values_[s.name] = std::move(parsed).Value(); out.given_[s.name] = true; return {}; };
    size_t positional = 0;
    std::vector<const ArgumentSpec*> positionals;
    for (const auto& s : specs_) if (s.type == ArgumentType::Positional) positionals.push_back(&s);
    for (size_t i = 0; i < words.size(); ++i) {
        const std::string& w = words[i];
        if (!afterDashes && w == "--") { afterDashes = true; continue; }
        if (!afterDashes && w.size() > 2 && w.rfind("--", 0) == 0) {
            std::string name = w.substr(2), value; bool hasValue = false;
            if (const auto eq = name.find('='); eq != std::string::npos) { value = name.substr(eq + 1); name = name.substr(0, eq); hasValue = true; }
            const ArgumentSpec* s = byLong(name);
            if (!s && name.rfind("no-", 0) == 0) {
                if (const ArgumentSpec* f = byLong(name.substr(3)); f && f->type == ArgumentType::Flag) {
                    if (hasValue) return fail("--" + f->name + " takes no value");
                    if (out.given_.count(f->name)) return fail("--" + f->name + " given more than once");
                    out.values_[f->name] = false; out.given_[f->name] = true; continue;
                }
            }
            if (!s) return unknown("--" + name, name);
            if (s->type == ArgumentType::Flag) {
                if (hasValue) return fail("--" + s->name + " takes no value");
                if (out.given_.count(s->name)) return fail("--" + s->name + " given more than once");
                out.values_[s->name] = true; out.given_[s->name] = true; continue;
            }
            if (!hasValue) { if (i + 1 >= words.size()) return fail("--" + s->name + " expects a value"); value = words[++i]; }
            if (auto r = assign(*s, value); !r) return fail(r.GetError().Detail());
            continue;
        }
        if (!afterDashes && w.size() >= 2 && w[0] == '-' && w[1] != '-' && !(w[1] >= '0' && w[1] <= '9')) {
            for (size_t k = 1; k < w.size(); ++k) {
                const ArgumentSpec* s = byShort(w[k]);
                if (!s) return fail(std::string("unknown option -") + w[k]);
                if (s->type == ArgumentType::Flag) {
                    if (out.given_.count(s->name)) return fail("--" + s->name + " given more than once");
                    out.values_[s->name] = true; out.given_[s->name] = true; continue;
                }
                if (k + 1 != w.size() || i + 1 >= words.size()) return fail("--" + s->name + " expects a value");
                if (auto r = assign(*s, words[++i]); !r) return fail(r.GetError().Detail());
            }
            continue;
        }
        if (positional >= positionals.size()) return fail("unexpected argument \"" + w + "\"");
        out.values_[positionals[positional]->name] = w; out.given_[positionals[positional]->name] = true; out.positionals_.push_back(w); ++positional;
    }
    for (const auto& s : specs_) {
        if (out.given_.count(s.name)) continue;
        if (!s.environment.empty()) {
            if (const char* env = std::getenv(s.environment.c_str()); env && *env) {
                auto parsed = ParseValue(s, env, "$" + s.environment);
                if (!parsed) return fail(parsed.GetError().Detail());
                out.values_[s.name] = std::move(parsed).Value(); continue;
            }
        }
        if (s.required) return fail(s.type == ArgumentType::Positional ? "missing <" + s.name + ">" : "--" + s.name + " is required");
        if (s.type == ArgumentType::List) { out.values_[s.name] = std::vector<std::string>{}; continue; }
        if (s.hasDefault) { auto parsed = ParseValue(s, s.defaultText, "--" + s.name); if (parsed) out.values_[s.name] = std::move(parsed).Value(); }
        if (s.type == ArgumentType::Flag) out.values_[s.name] = s.defaultText == "true";
    }
    LogInfo() << LogCategory() << program_ << " " << out.Describe() << End();
    return out;
}
ParsedArguments Arguments::ParseOrExit(int argc, const char* const* argv) const {
    auto r = Parse(argc, argv);
    if (!r) std::exit(1);
    if (r->HelpRequested()) { std::cout << Help(); std::exit(0); }
    return std::move(r).Value();
}

// ---- the help ----
std::string Arguments::Help() const {
    std::vector<std::pair<std::string, std::string>> args, opts;
    for (const auto& s : specs_) {
        std::string d = s.help;
        if (s.type == ArgumentType::Positional) { args.push_back({std::string("  ") + (s.required ? "<" + s.name + ">" : "[<" + s.name + ">]"), d}); continue; }
        std::string left = std::string("  ") + (s.shortName ? std::string("-") + s.shortName + ", " : "    ")
                         + (s.type == ArgumentType::Flag && s.defaultText == "true" ? "--[no-]" : "--") + s.name;
        if (TakesValue(s.type)) left += " <" + (s.valueName.empty() ? std::string(ValueNameOf(s.type)) : s.valueName) + ">";
        if (s.type == ArgumentType::Choice) d += ": " + ChoiceList(s.choices);
        if (s.hasRange) d += ", " + Shortest(s.rangeMin) + " to " + Shortest(s.rangeMax);
        if (s.type == ArgumentType::List) d += " (repeatable)";
        if (s.required) d += " (required)";
        else if (s.hasDefault && s.type != ArgumentType::Flag) d += " (default: " + s.defaultText + ")";
        else if (s.type == ArgumentType::Flag && s.defaultText == "true") d += " (default: on)";
        if (!s.environment.empty()) d += " (or $" + s.environment + ")";
        opts.push_back({left, d});
    }
    opts.push_back({"  -h, --help", "Show this help and exit"});
    size_t width = 0;
    for (const auto* list : {&args, &opts}) for (const auto& [l, d] : *list) if (l.size() <= 28) width = std::max(width, l.size());
    const size_t column = width + 2;
    const auto row = [&](const std::string& left, const std::string& desc) {
        std::string out = left.size() <= width ? left + std::string(column - left.size(), ' ') : left + "\n" + std::string(column, ' ');
        size_t used = column; bool firstWord = true;
        size_t p = 0;
        while (p <= desc.size()) {
            size_t q = desc.find(' ', p); if (q == std::string::npos) q = desc.size();
            const std::string word = desc.substr(p, q - p);
            if (!firstWord && used + 1 + word.size() > 80) { out += "\n" + std::string(column, ' '); used = column; firstWord = true; }
            if (!firstWord) { out += ' '; ++used; }
            out += word; used += word.size(); firstWord = false;
            p = q + 1;
        }
        return out + "\n"; };
    std::string h = program_ + (description_.empty() ? "" : " — " + description_) + "\n\nUsage: " + program_ + " [options]";
    for (const auto& s : specs_)                       // required options first, as they must be written
        if (s.required && s.type != ArgumentType::Positional)
            h += " --" + s.name + (TakesValue(s.type) ? " <" + (s.valueName.empty() ? std::string(ValueNameOf(s.type)) : s.valueName) + ">" : "");
    for (const auto& s : specs_) if (s.type == ArgumentType::Positional) h += s.required ? " <" + s.name + ">" : " [<" + s.name + ">]";
    h += "\n";
    if (!args.empty()) { h += "\nArguments:\n"; for (const auto& [l, d] : args) h += row(l, d); }
    h += "\nOptions:\n"; for (const auto& [l, d] : opts) h += row(l, d);
    return h;
}

// ---- reading ----
const ArgumentValue* ParsedArguments::Find(std::string_view name, ArgumentType& type) const {
    const auto spec = std::find_if(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == name; });
    if (spec == specs_.end()) { AssertionFailed("declared", "there is no option named " + std::string(name)); return nullptr; }
    type = spec->type;
    const auto it = values_.find(name);
    return it == values_.end() ? nullptr : &it->second;
}
#define FRG_ARGUMENTS_GET_(T, TYPES, READ)                                                                       \
template <> T ParsedArguments::Get<T>(std::string_view name) const {                                           \
    ArgumentType type{}; const ArgumentValue* v = Find(name, type);                                            \
    if (type == ArgumentType{} && !v && std::none_of(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == name; })) return T{}; \
    const ArgumentType allowed[] = TYPES;                                                                      \
    if (std::find(std::begin(allowed), std::end(allowed), type) == std::end(allowed)) {                        \
        AssertionFailed("declared type", std::string(name) + " is declared as " + std::string(TypeWord(type)) + ", not " #T); return T{}; } \
    if (!v) { AssertionFailed("Has(name)", std::string(name) + " has no value: check Has first"); return T{}; } \
    return READ; }
#define FRG_LIST_(...) {__VA_ARGS__}
FRG_ARGUMENTS_GET_(std::string, FRG_LIST_(ArgumentType::Text, ArgumentType::Choice, ArgumentType::Positional), std::get<std::string>(*v))
FRG_ARGUMENTS_GET_(std::filesystem::path, FRG_LIST_(ArgumentType::Path), std::get<std::filesystem::path>(*v))
FRG_ARGUMENTS_GET_(bool, FRG_LIST_(ArgumentType::Flag, ArgumentType::Boolean), std::get<bool>(*v))
FRG_ARGUMENTS_GET_(int, FRG_LIST_(ArgumentType::Int32), static_cast<int>(std::get<int64_t>(*v)))
FRG_ARGUMENTS_GET_(int64_t, FRG_LIST_(ArgumentType::Int64), std::get<int64_t>(*v))
FRG_ARGUMENTS_GET_(uint32_t, FRG_LIST_(ArgumentType::UInt32), static_cast<uint32_t>(std::get<uint64_t>(*v)))
FRG_ARGUMENTS_GET_(uint64_t, FRG_LIST_(ArgumentType::UInt64), std::get<uint64_t>(*v))
FRG_ARGUMENTS_GET_(float, FRG_LIST_(ArgumentType::Float), static_cast<float>(std::get<double>(*v)))
FRG_ARGUMENTS_GET_(double, FRG_LIST_(ArgumentType::Double), std::get<double>(*v))
std::vector<std::string> ParsedArguments::GetList(std::string_view name) const {
    ArgumentType type{}; const ArgumentValue* v = Find(name, type);
    if (type != ArgumentType::List) {
        const bool declared = std::any_of(specs_.begin(), specs_.end(), [&](const ArgumentSpec& s) { return s.name == name; });
        if (declared) AssertionFailed("type == List", std::string(name) + " is declared as " + std::string(TypeWord(type)) + ", not a list");
        return {};                                    // undeclared: Find has already reported it
    }
    return v ? std::get<std::vector<std::string>>(*v) : std::vector<std::string>{};
}
bool ParsedArguments::Has(std::string_view name) const { return values_.find(name) != values_.end(); }
bool ParsedArguments::WasGiven(std::string_view name) const { return given_.find(name) != given_.end(); }
std::string ParsedArguments::Describe() const {
    std::string out;
    const auto add = [&](const std::string& s) { out += (out.empty() ? "" : " ") + s; };
    for (const auto& s : specs_) {
        if (s.type == ArgumentType::Positional) continue;
        const auto it = values_.find(s.name);
        if (it == values_.end()) continue;
        if (s.type == ArgumentType::Flag) { const bool on = std::get<bool>(it->second); if (on) add("--" + s.name); else if (s.defaultText == "true") add("--no-" + s.name); continue; }
        if (s.type == ArgumentType::List) { for (const auto& v : std::get<std::vector<std::string>>(it->second)) add("--" + s.name + "=" + Quoted(v)); continue; }
        add("--" + s.name + "=" + Quoted(ValueText(it->second)));
    }
    for (const auto& p : positionals_) add(Quoted(p));
    return out;
}
} // namespace FRG::Core

// ---- Lesson 05: InstanceBuilder (Build calls Instance::Create, which needs a GPU: not here) -------
namespace FRG::Devices
{
InstanceBuilder& InstanceBuilder::SetApplicationName(std::string name) { desc_.applicationName = std::move(name); return *this; }
InstanceBuilder& InstanceBuilder::SetApplicationVersion(uint32_t ma, uint32_t mi, uint32_t pa) { desc_.applicationVersion = VK_MAKE_API_VERSION(0, ma, mi, pa); return *this; }
InstanceBuilder& InstanceBuilder::SetEngineName(std::string name) { desc_.engineName = std::move(name); return *this; }
InstanceBuilder& InstanceBuilder::SetEngineVersion(uint32_t ma, uint32_t mi, uint32_t pa) { desc_.engineVersion = VK_MAKE_API_VERSION(0, ma, mi, pa); return *this; }
InstanceBuilder& InstanceBuilder::SetDesiredApiVersion(ApiVersion v) { desc_.desiredApiVersion = v; return *this; }
InstanceBuilder& InstanceBuilder::SetMinimumApiVersion(ApiVersion v) { desc_.minimumApiVersion = v; return *this; }
InstanceBuilder& InstanceBuilder::AddRequiredExtension(std::string n) { desc_.requiredExtensions.push_back(std::move(n)); return *this; }
InstanceBuilder& InstanceBuilder::AddOptionalExtension(std::string n) { desc_.optionalExtensions.push_back(std::move(n)); return *this; }
InstanceBuilder& InstanceBuilder::AddRequiredLayer(std::string n) { desc_.requiredLayers.push_back(std::move(n)); return *this; }
InstanceBuilder& InstanceBuilder::AddOptionalLayer(std::string n) { desc_.optionalLayers.push_back(std::move(n)); return *this; }
InstanceBuilder& InstanceBuilder::SetValidation(bool enabled) { desc_.enableValidation = enabled; return *this; }
InstanceBuilder& InstanceBuilder::SetMessageSeverities(VkDebugUtilsMessageSeverityFlagsEXT s) { desc_.messageSeverities = s; return *this; }
InstanceBuilder& InstanceBuilder::SetDebugCallback(DebugCallback c) { desc_.debugCallback = std::move(c); return *this; }
InstanceBuilder& InstanceBuilder::AddFlags(VkInstanceCreateFlags f) { desc_.flags |= f; return *this; }
InstanceBuilder& InstanceBuilder::AddExtensionStruct(void* structure) {
    if (!structure) { AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure"); return *this; }
    const auto type = static_cast<const VkBaseInStructure*>(structure)->sType;
    for (void* s : desc_.extensionStructs)
        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {
            AssertionFailed("unique sType", s == structure ? std::string("the same structure was added twice")
                                : "a structure of type VK_STRUCTURE_TYPE " + std::to_string(int(type)) + " is already in the chain, and Vulkan allows that type only once");
            return *this;
        }
    desc_.extensionStructs.push_back(structure);
    return *this;
}
} // namespace FRG::Devices

// ---- Lesson 06: DeviceBuilder (Build selects and creates on a GPU: not here) ------------------
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
namespace FRG::Devices
{
DeviceBuilder& DeviceBuilder::SetPhysicalDevice(VkPhysicalDevice d) { desc_.physicalDevice = d; physicalChosen_ = true; return *this; }
DeviceBuilder& DeviceBuilder::SetSurface(VkSurfaceKHR s) { surface_ = s; return *this; }
DeviceBuilder& DeviceBuilder::SetQueueFamily(uint32_t i) { desc_.queueFamilyIndex = i; queueChosen_ = true; return *this; }
DeviceBuilder& DeviceBuilder::SetQueuePriority(float p) {
    if (!(p >= 0.0f && p <= 1.0f)) { AssertionFailed("0 <= priority <= 1", "a queue priority must be from 0 to 1, got " + std::to_string(p)); return *this; }
    desc_.queuePriority = p; return *this;
}
DeviceBuilder& DeviceBuilder::SetMinimumApiVersion(ApiVersion v) { requirements_.minimumApiVersion = v; return *this; }
DeviceBuilder& DeviceBuilder::SetPresentRequired(bool r) { requirements_.needsPresent = r; return *this; }
DeviceBuilder& DeviceBuilder::SetComputeRequired(bool r) { requirements_.needsCompute = r; return *this; }
DeviceBuilder& DeviceBuilder::AddRequiredSubgroupOps(SubgroupOps ops) { requirements_.requiredSubgroupOps |= ops; return *this; }
DeviceBuilder& DeviceBuilder::AddRequiredExtension(std::string n) { requirements_.requiredExtensions.push_back(n); desc_.requiredExtensions.push_back(std::move(n)); return *this; }
DeviceBuilder& DeviceBuilder::AddOptionalExtension(std::string n) { desc_.optionalExtensions.push_back(std::move(n)); return *this; }
DeviceBuilder& DeviceBuilder::SetDynamicRendering(bool e) { desc_.features.dynamicRendering = e; return *this; }
DeviceBuilder& DeviceBuilder::SetSynchronization2(bool e) { desc_.features.synchronization2 = e; return *this; }
DeviceBuilder& DeviceBuilder::SetTimelineSemaphores(bool e) { desc_.features.timelineSemaphores = e; return *this; }
DeviceBuilder& DeviceBuilder::SetBufferDeviceAddress(bool e) { desc_.features.bufferDeviceAddress = e; return *this; }
DeviceBuilder& DeviceBuilder::SetShaderFloat16(bool e) { desc_.features.shaderFloat16 = e; return *this; }
DeviceBuilder& DeviceBuilder::SetViewportIndexFromVertex(bool e) { desc_.features.viewportIndexFromVertex = e; return *this; }
DeviceBuilder& DeviceBuilder::SetMultiview(bool e) { desc_.features.multiview = e; return *this; }
DeviceBuilder& DeviceBuilder::SetFillModeNonSolid(bool e) { desc_.features.fillModeNonSolid = e; return *this; }
DeviceBuilder& DeviceBuilder::SetWideLines(bool e) { desc_.features.wideLines = e; return *this; }
DeviceBuilder& DeviceBuilder::SetLargePoints(bool e) { desc_.features.largePoints = e; return *this; }
DeviceBuilder& DeviceBuilder::SetDepthClamp(bool e) { desc_.features.depthClamp = e; return *this; }
DeviceBuilder& DeviceBuilder::SetShaderClipDistance(bool e) { desc_.features.shaderClipDistance = e; return *this; }
DeviceBuilder& DeviceBuilder::SetShaderCullDistance(bool e) { desc_.features.shaderCullDistance = e; return *this; }
DeviceBuilder& DeviceBuilder::SetDepthBiasClamp(bool e) { desc_.features.depthBiasClamp = e; return *this; }
DeviceBuilder& DeviceBuilder::SetSamplerAnisotropy(bool e) { desc_.features.samplerAnisotropy = e; return *this; }
DeviceBuilder& DeviceBuilder::SetImageCubeArray(bool e) { desc_.features.imageCubeArray = e; return *this; }
DeviceBuilder& DeviceBuilder::SetSampleRateShading(bool e) { desc_.features.sampleRateShading = e; return *this; }   // Lesson 45
DeviceBuilder& DeviceBuilder::SetAlphaToOne(bool e) { desc_.features.alphaToOne = e; return *this; }
DeviceBuilder& DeviceBuilder::SetFeatures(const DeviceFeatures& f) { desc_.features = f; return *this; }
DeviceBuilder& DeviceBuilder::AddExtensionStruct(void* structure) { AppendExtensionStruct(desc_.extensionStructs, structure); return *this; }
void AppendExtensionStruct(std::vector<void*>& list, void* structure) {
    if (!structure) { AssertionFailed("structure != nullptr", "AddExtensionStruct was given a null structure"); return; }
    const auto type = static_cast<const VkBaseInStructure*>(structure)->sType;
    for (void* s : list)
        if (s == structure || (static_cast<const VkBaseInStructure*>(s)->sType == type && !MayRepeatInChain(type))) {
            AssertionFailed("unique sType", s == structure ? std::string("the same structure was added twice")
                                : "a structure of type VK_STRUCTURE_TYPE " + std::to_string(int(type)) + " is already in the chain, and Vulkan allows that type only once");
            return;
        }
    list.push_back(structure);
}
void* LinkExtensionStructs(const std::vector<void*>& list, void* tail) noexcept {
    void* next = tail;
    for (size_t i = list.size(); i-- > 0;) { static_cast<VkBaseOutStructure*>(list[i])->pNext = static_cast<VkBaseOutStructure*>(next); next = list[i]; }
    return next;
}
} // namespace FRG::Devices

// ---- Lesson 11: the allocator's description and builder -----------------------------------------
#include <GpuMemory/MemoryAllocator.hpp>
#include <Devices/FeatureChain.hpp>
namespace FRG::GpuMemory
{
VkMemoryAllocateInfo MakeMemoryAllocateInfo(const AllocatorDesc& desc, VkDeviceSize size, uint32_t typeIndex, VkMemoryAllocateFlagsInfo& flags) {
    VkMemoryAllocateInfo info{}; info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; info.allocationSize = size; info.memoryTypeIndex = typeIndex;
    void* rest = LinkExtensionStructs(desc.extensionStructs);
    if (desc.allocateFlags != 0u) {
        flags = VkMemoryAllocateFlagsInfo{}; flags.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO; flags.flags = desc.allocateFlags; flags.pNext = rest;
        info.pNext = &flags;
    } else info.pNext = rest;
    return info;
}
AllocatorBuilder& AllocatorBuilder::SetBlockSize(VkDeviceSize bytes) {
    if (bytes == 0u) { AssertionFailed("bytes > 0", "a memory block of 0 bytes"); return *this; }
    desc_.blockSize = bytes; return *this;
}
AllocatorBuilder& AllocatorBuilder::SetDeviceAddresses(bool on) {
    if (on) desc_.allocateFlags |= VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT; else desc_.allocateFlags &= ~VkMemoryAllocateFlags(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    return *this;
}
AllocatorBuilder& AllocatorBuilder::AddAllocateFlags(VkMemoryAllocateFlags f) { desc_.allocateFlags |= f; return *this; }
AllocatorBuilder& AllocatorBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
} // namespace FRG::GpuMemory

// ---- Lesson 15: the buffer's description and builder ---------------------------------------------
#include <Resources/Buffer.hpp>
#include <algorithm>
namespace FRG::Resources
{
VkBufferCreateInfo MakeBufferCreateInfo(const BufferDesc& d) noexcept {
    VkBufferCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = d.flags; info.size = d.size; info.usage = d.usage;
    if (d.queueFamilies.size() >= 2u) {
        info.sharingMode = VK_SHARING_MODE_CONCURRENT; info.queueFamilyIndexCount = uint32_t(d.queueFamilies.size()); info.pQueueFamilyIndices = d.queueFamilies.data();
    } else info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    return info;
}
BufferBuilder& BufferBuilder::SetSize(VkDeviceSize bytes) { if (bytes == 0u) { AssertionFailed("bytes > 0", "a buffer of 0 bytes"); return *this; } desc_.size = bytes; return *this; }
BufferBuilder& BufferBuilder::AddUsage(VkBufferUsageFlags u) { desc_.usage |= u; return *this; }
BufferBuilder& BufferBuilder::SetMemory(MemoryUsage m) { desc_.memory = m; return *this; }
BufferBuilder& BufferBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
BufferBuilder& BufferBuilder::AddFlags(VkBufferCreateFlags f) { desc_.flags |= f; return *this; }
BufferBuilder& BufferBuilder::AddQueueFamily(uint32_t i) {
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {
        AssertionFailed("unique queue family", "queue family " + std::to_string(i) + " named twice"); return *this; }
    desc_.queueFamilies.push_back(i); return *this;
}
BufferBuilder& BufferBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
} // namespace FRG::Resources

// ---- Lesson 21: shader code — stages, loading, compiling ------------------------------------------
#include <Shaders/ShaderModule.hpp>
#include <chrono>
#include <fstream>
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
#include <shaderc/shaderc.hpp>
#endif
namespace FRG::Shaders
{
namespace {
const LogCategoryName kShaderCategory{"Shader"};
std::filesystem::path Absolute(const std::filesystem::path& p) {
    std::error_code ec; const auto a = std::filesystem::absolute(p, ec); return (ec ? p : a).lexically_normal();
}
std::string Grouped(uint64_t n) {
    std::string d = std::to_string(n), out;
    for (size_t i = 0; i < d.size(); ++i) { if (i && (d.size() - i) % 3 == 0) out += ','; out += d[i]; }
    return out;
}
double MillisecondsSince(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); }
[[maybe_unused]] std::string OneDecimal(double v) { char b[32]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
} // namespace
VkShaderStageFlagBits ToVulkan(ShaderStage s) noexcept {
    switch (s) {
    case ShaderStage::Vertex: return VK_SHADER_STAGE_VERTEX_BIT; case ShaderStage::Fragment: return VK_SHADER_STAGE_FRAGMENT_BIT;
    case ShaderStage::Compute: return VK_SHADER_STAGE_COMPUTE_BIT; case ShaderStage::Geometry: return VK_SHADER_STAGE_GEOMETRY_BIT;
    case ShaderStage::TessControl: return VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT; case ShaderStage::TessEval: return VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
    case ShaderStage::Task: return VK_SHADER_STAGE_TASK_BIT_EXT; case ShaderStage::Mesh: return VK_SHADER_STAGE_MESH_BIT_EXT;
    case ShaderStage::RayGeneration: return VK_SHADER_STAGE_RAYGEN_BIT_KHR; case ShaderStage::AnyHit: return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;
    case ShaderStage::ClosestHit: return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR; case ShaderStage::Miss: return VK_SHADER_STAGE_MISS_BIT_KHR;
    case ShaderStage::Intersection: return VK_SHADER_STAGE_INTERSECTION_BIT_KHR; case ShaderStage::Callable: return VK_SHADER_STAGE_CALLABLE_BIT_KHR;
    }
    return VK_SHADER_STAGE_VERTEX_BIT;
}
std::string_view NameOf(ShaderStage s) noexcept {
    switch (s) {
    case ShaderStage::Vertex: return "Vertex"; case ShaderStage::Fragment: return "Fragment"; case ShaderStage::Compute: return "Compute";
    case ShaderStage::Geometry: return "Geometry"; case ShaderStage::TessControl: return "Tessellation control"; case ShaderStage::TessEval: return "Tessellation evaluation";
    case ShaderStage::Task: return "Task"; case ShaderStage::Mesh: return "Mesh"; case ShaderStage::RayGeneration: return "Ray generation";
    case ShaderStage::AnyHit: return "Any-hit"; case ShaderStage::ClosestHit: return "Closest-hit"; case ShaderStage::Miss: return "Miss";
    case ShaderStage::Intersection: return "Intersection"; case ShaderStage::Callable: return "Callable";
    }
    return "Unknown";
}
std::optional<ShaderStage> StageFromExtension(const std::filesystem::path& path) {
    std::filesystem::path p = path;
    if (p.extension() == ".spv") p = p.stem();
    static const std::pair<const char*, ShaderStage> table[] = {
        {".vert", ShaderStage::Vertex}, {".frag", ShaderStage::Fragment}, {".comp", ShaderStage::Compute}, {".geom", ShaderStage::Geometry},
        {".tesc", ShaderStage::TessControl}, {".tese", ShaderStage::TessEval}, {".task", ShaderStage::Task}, {".mesh", ShaderStage::Mesh},
        {".rgen", ShaderStage::RayGeneration}, {".rahit", ShaderStage::AnyHit}, {".rchit", ShaderStage::ClosestHit}, {".rmiss", ShaderStage::Miss},
        {".rint", ShaderStage::Intersection}, {".rcall", ShaderStage::Callable}};
    const auto ext = p.extension().string();
    for (const auto& [e, s] : table) if (ext == e) return s;
    return std::nullopt;
}
bool ShaderCompilerAvailable() noexcept {
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
    return true;
#else
    return false;
#endif
}
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
namespace {
shaderc_shader_kind KindOf(ShaderStage s) {
    switch (s) {
    case ShaderStage::Vertex: return shaderc_vertex_shader; case ShaderStage::Fragment: return shaderc_fragment_shader;
    case ShaderStage::Compute: return shaderc_compute_shader; case ShaderStage::Geometry: return shaderc_geometry_shader;
    case ShaderStage::TessControl: return shaderc_tess_control_shader; case ShaderStage::TessEval: return shaderc_tess_evaluation_shader;
    case ShaderStage::Task: return shaderc_task_shader; case ShaderStage::Mesh: return shaderc_mesh_shader;
    case ShaderStage::RayGeneration: return shaderc_raygen_shader; case ShaderStage::AnyHit: return shaderc_anyhit_shader;
    case ShaderStage::ClosestHit: return shaderc_closesthit_shader; case ShaderStage::Miss: return shaderc_miss_shader;
    case ShaderStage::Intersection: return shaderc_intersection_shader; case ShaderStage::Callable: return shaderc_callable_shader;
    }
    return shaderc_vertex_shader;
}
// shaderc asks for each #include, and holds what we return until it calls ReleaseInclude.
class FileIncluder final : public shaderc::CompileOptions::IncluderInterface {
    struct Held { std::string name, content; shaderc_include_result result{}; };
public:
    shaderc_include_result* GetInclude(const char* requested, shaderc_include_type type, const char* requesting, size_t) override {
        auto* h = new Held;
        const std::filesystem::path wanted = type == shaderc_include_type_relative
            ? std::filesystem::path(requesting).parent_path() / requested : std::filesystem::path(requested);
        std::ifstream in(wanted, std::ios::binary);
        if (in) { h->name = Absolute(wanted).generic_string(); h->content.assign(std::istreambuf_iterator<char>(in), {}); }
        else h->content = "cannot open " + Absolute(wanted).generic_string();          // an empty name tells shaderc it failed
        h->result = {h->name.data(), h->name.size(), h->content.data(), h->content.size(), h};
        return &h->result;
    }
    void ReleaseInclude(shaderc_include_result* r) override { delete static_cast<Held*>(r->user_data); }
};
} // namespace
#endif
Result<ShaderCode> CompileGlsl(std::string_view source, ShaderStage stage, const std::filesystem::path& name, std::span<const ShaderDefine> defines) {
#if defined(FRG_HAS_SHADERC) && FRG_HAS_SHADERC
    const auto start = std::chrono::steady_clock::now();
    shaderc::Compiler compiler;
    shaderc::CompileOptions options;
    options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    options.SetGenerateDebugInfo();
    for (const auto& d : defines) options.AddMacroDefinition(d.name, d.value);
    options.SetIncluder(std::make_unique<FileIncluder>());
    const std::string label = name.generic_string();
    const auto result = compiler.CompileGlslToSpv(source.data(), source.size(), KindOf(stage), label.c_str(), "main", options);
    if (result.GetCompilationStatus() != shaderc_compilation_status_success) {
        std::string messages = result.GetErrorMessage();
        while (!messages.empty() && messages.back() == '\n') messages.pop_back();
        Error e{ErrorCode::ShaderCompileFailed, messages};
        LogError() << kShaderCategory << NameOf(stage) << " shader failed to compile: " << label << "\n" << messages << End();
        return e;
    }
    ShaderCode code; code.spirv.assign(result.cbegin(), result.cend()); code.stage = stage; code.source = name; code.compiled = true;
    code.milliseconds = MillisecondsSince(start);
    LogInfo() << kShaderCategory << NameOf(stage) << " shader compiled: " << label << " (" << Grouped(code.spirv.size() * 4u)
              << " bytes of SPIR-V, " << OneDecimal(code.milliseconds) << " ms)" << End();
    return code;
#else
    (void)source; (void)defines; (void)stage;
    Error e{ErrorCode::NotSupported, "compiling " + name.generic_string() + " needs shaderc, which this build does not have: load a .spv instead"};
    LogError() << kShaderCategory << e << End();
    return e;
#endif
}
Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, ShaderStage stage, std::span<const ShaderDefine> defines) {
    const auto start = std::chrono::steady_clock::now();
    const std::filesystem::path full = Absolute(path);
    const auto fail = [&](ErrorCode c, std::string why) -> Result<ShaderCode> { Error e{c, std::move(why)}; LogError() << kShaderCategory << e << End(); return e; };
    std::ifstream in(full, std::ios::binary);
    if (!in) return fail(ErrorCode::FileNotFound, full.generic_string() + " (no such file)");
    std::string bytes((std::istreambuf_iterator<char>(in)), {});
    if (full.extension() != ".spv") {
        auto compiled = CompileGlsl(bytes, stage, full, defines);
        if (!compiled) return std::move(compiled).GetError().Context("loading " + full.generic_string());
        return compiled;
    }
    if (bytes.size() % 4u != 0u || bytes.empty())
        return fail(ErrorCode::InvalidSpirv, full.generic_string() + ": " + Grouped(bytes.size()) + " bytes is not a whole number of 4-byte words");
    ShaderCode code; code.spirv.resize(bytes.size() / 4u); std::memcpy(code.spirv.data(), bytes.data(), bytes.size());
    if (code.spirv[0] != 0x07230203u) {
        char b[16]; std::snprintf(b, sizeof b, "0x%08X", code.spirv[0]);
        return fail(ErrorCode::InvalidSpirv, full.generic_string() + ": not SPIR-V (its first word is " + b + ", not 0x07230203)");
    }
    code.stage = stage; code.source = full; code.compiled = false; code.milliseconds = MillisecondsSince(start);
    LogInfo() << kShaderCategory << NameOf(stage) << " shader loaded: " << full.generic_string() << " (" << Grouped(bytes.size()) << " bytes of SPIR-V)" << End();
    return code;
}
Result<ShaderCode> LoadShaderCode(const std::filesystem::path& path, std::span<const ShaderDefine> defines) {
    const auto stage = StageFromExtension(path);
    if (!stage) {
        Error e{ErrorCode::InvalidArgument, Absolute(path).generic_string() + ": the extension names no shader stage (.vert, .frag, .comp, ...): give the stage"};
        LogError() << kShaderCategory << e << End();
        return e;
    }
    return LoadShaderCode(path, *stage, defines);
}
} // namespace FRG::Shaders

// ---- Lesson 21: the graphics and compute pipeline descriptions and builders --------------------
// Build, and the overloads taking a ShaderModule, DescriptorSetLayout or PipelineCache object, need a
// GPU-backed lesson's code: not here.
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <bit>
namespace FRG::Pipelines
{
namespace {
void MixHash(uint64_t& h, uint64_t v) noexcept { h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); }
uint64_t Bits(float f) noexcept { return std::bit_cast<uint32_t>(f); }
uint64_t BytesHash(const void* data, size_t n) noexcept {
    uint64_t h = 0xCBF29CE484222325ull; const auto* b = static_cast<const unsigned char*>(data);
    for (size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 0x100000001B3ull; }
    return h;
}
std::string_view CompareName(VkCompareOp op) noexcept {
    switch (op) {
    case VK_COMPARE_OP_NEVER: return "NEVER"; case VK_COMPARE_OP_LESS: return "LESS"; case VK_COMPARE_OP_EQUAL: return "EQUAL";
    case VK_COMPARE_OP_LESS_OR_EQUAL: return "LESS_OR_EQUAL"; case VK_COMPARE_OP_GREATER: return "GREATER";
    case VK_COMPARE_OP_NOT_EQUAL: return "NOT_EQUAL"; case VK_COMPARE_OP_GREATER_OR_EQUAL: return "GREATER_OR_EQUAL";
    default: return "ALWAYS";
    }
}
} // namespace
VkPipelineColorBlendAttachmentState BlendStateFor(BlendMode mode) noexcept {
    VkPipelineColorBlendAttachmentState b{};
    b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    b.colorBlendOp = b.alphaBlendOp = VK_BLEND_OP_ADD;
    switch (mode) {
    case BlendMode::Opaque: b.srcColorBlendFactor = b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; b.dstColorBlendFactor = b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; break;
    case BlendMode::AlphaBlend: b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; b.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; break;
    case BlendMode::Additive: b.blendEnable = VK_TRUE; b.srcColorBlendFactor = b.dstColorBlendFactor = b.srcAlphaBlendFactor = b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; break;
    case BlendMode::PremultipliedAlpha: b.blendEnable = VK_TRUE; b.srcColorBlendFactor = b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        b.dstColorBlendFactor = b.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; break;
    }
    return b;
}
GraphicsPipelineDesc::GraphicsPipelineDesc() {
    rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL; rasterization.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rasterization.lineWidth = 1.0f;
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT; multisample.minSampleShading = 1.0f;
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthWriteEnable = VK_TRUE; depthStencil.depthCompareOp = VK_COMPARE_OP_LESS; depthStencil.maxDepthBounds = 1.0f;
    for (VkStencilOpState* f : {&depthStencil.front, &depthStencil.back}) { f->compareMask = 0xFFu; f->writeMask = 0xFFu; f->compareOp = VK_COMPARE_OP_ALWAYS; }
}
void AssembleGraphicsPipeline(const GraphicsPipelineDesc& d, std::span<const VkShaderModule> modules, VkPipelineLayout layout, GraphicsPipelineAssembly& o) {
    o.stages.clear();
    o.specializations.assign(d.stages.size(), VkSpecializationInfo{});          // sized first: the stages point into it
    for (size_t i = 0; i < d.stages.size(); ++i) {
        VkPipelineShaderStageCreateInfo s{}; s.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        s.stage = ToVulkan(d.stages[i].stage); s.module = i < modules.size() ? modules[i] : VK_NULL_HANDLE; s.pName = d.stages[i].entryPoint.c_str();
        s.flags = d.stages[i].flags;
        if (d.stages[i].specialization) { o.specializations[i] = d.stages[i].specialization->Info(); s.pSpecializationInfo = &o.specializations[i]; }
        o.stages.push_back(s);
    }
    o.vertexInput = {}; o.vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    o.vertexInput.vertexBindingDescriptionCount = uint32_t(d.vertexBindings.size()); o.vertexInput.pVertexBindingDescriptions = d.vertexBindings.data();
    o.vertexInput.vertexAttributeDescriptionCount = uint32_t(d.vertexAttributes.size()); o.vertexInput.pVertexAttributeDescriptions = d.vertexAttributes.data();
    o.inputAssembly = {}; o.inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    o.inputAssembly.topology = d.topology; o.inputAssembly.primitiveRestartEnable = d.primitiveRestart ? VK_TRUE : VK_FALSE;
    o.tessellation = {}; o.tessellation.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO; o.tessellation.patchControlPoints = d.patchControlPoints;
    o.viewport = {}; o.viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO; o.viewport.viewportCount = o.viewport.scissorCount = d.viewportCount;
    o.rasterization = d.rasterization;
    o.multisample = d.multisample; o.multisample.pSampleMask = &d.sampleMask;
    o.depthStencil = d.depthStencil;
    o.blendAttachments.clear(); o.colorFormats.clear();
    for (const auto& c : d.colorAttachments) { o.blendAttachments.push_back(c.blend); o.colorFormats.push_back(c.format); }
    o.colorBlend = {}; o.colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    o.colorBlend.logicOpEnable = d.logicOpEnable ? VK_TRUE : VK_FALSE; o.colorBlend.logicOp = d.logicOp;
    o.colorBlend.attachmentCount = uint32_t(o.blendAttachments.size()); o.colorBlend.pAttachments = o.blendAttachments.data();
    for (int i = 0; i < 4; ++i) o.colorBlend.blendConstants[i] = d.blendConstants[i];
    o.dynamic = {}; o.dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    o.dynamic.dynamicStateCount = uint32_t(d.dynamicStates.size()); o.dynamic.pDynamicStates = d.dynamicStates.data();
    o.rendering = {}; o.rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    o.rendering.viewMask = d.viewMask; o.rendering.colorAttachmentCount = uint32_t(o.colorFormats.size()); o.rendering.pColorAttachmentFormats = o.colorFormats.data();
    o.rendering.depthAttachmentFormat = d.depthFormat; o.rendering.stencilAttachmentFormat = d.stencilFormat;
    o.rendering.pNext = LinkExtensionStructs(d.extensionStructs);
    o.info = {}; o.info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO; o.info.pNext = &o.rendering;
    if (d.renderPass != VK_NULL_HANDLE) {   // Lesson 67: a render pass says the formats; no rendering structure
        o.info.pNext = o.rendering.pNext; o.info.renderPass = d.renderPass; o.info.subpass = d.subpass;
    }
    o.info.flags = d.flags | (d.basePipeline != VK_NULL_HANDLE ? VkPipelineCreateFlags(VK_PIPELINE_CREATE_DERIVATIVE_BIT) : 0u);
    o.info.stageCount = uint32_t(o.stages.size()); o.info.pStages = o.stages.data();
    o.info.pVertexInputState = &o.vertexInput; o.info.pInputAssemblyState = &o.inputAssembly;
    o.info.pTessellationState = d.patchControlPoints ? &o.tessellation : nullptr;
    o.info.pViewportState = &o.viewport; o.info.pRasterizationState = &o.rasterization; o.info.pMultisampleState = &o.multisample;
    o.info.pDepthStencilState = &o.depthStencil; o.info.pColorBlendState = &o.colorBlend;
    o.info.pDynamicState = d.dynamicStates.empty() ? nullptr : &o.dynamic;
    o.info.layout = layout; o.info.basePipelineHandle = d.basePipeline; o.info.basePipelineIndex = -1;
}
std::string DescribePipeline(const GraphicsPipelineDesc& d) {
    const auto plural = [](size_t n, const char* one, const char* many) { return std::to_string(n) + " " + (n == 1 ? one : many); };
    std::string s = plural(d.stages.size(), "stage", "stages") + ", " + plural(d.colorAttachments.size(), "colour attachment", "colour attachments");
    if (d.depthStencil.depthTestEnable) s += ", depth test " + std::string(CompareName(d.depthStencil.depthCompareOp));
    if (d.depthStencil.stencilTestEnable) s += ", stencil test";
    if (d.multisample.rasterizationSamples > VK_SAMPLE_COUNT_1_BIT) s += ", " + std::to_string(int(d.multisample.rasterizationSamples)) + "x multisampled";
    return s;
}
// ---- the builder ----
ShaderStageDesc* GraphicsPipelineBuilder::LastStage(std::string_view what) {
    if (desc_.stages.empty()) { AssertionFailed("!stages.empty()", std::string(what) + " called before any shader was added"); return nullptr; }
    return &desc_.stages.back();
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddStage(ShaderStageDesc stage) {
    for (const auto& s : desc_.stages)
        if (s.stage == stage.stage) { AssertionFailed("one shader per stage", std::string("a ") + std::string(NameOf(stage.stage)) + " shader was added twice"); return *this; }
    desc_.stages.push_back(std::move(stage)); return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const std::filesystem::path& file) {
    const auto stage = StageFromExtension(file);
    if (!stage) { AssertionFailed("StageFromExtension(file)", file.generic_string() + ": the extension names no shader stage: give the stage"); return *this; }
    return AddShader(file, *stage);
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const std::filesystem::path& file, ShaderStage stage, std::vector<ShaderDefine> defines) {
    ShaderStageDesc s; s.stage = stage; s.file = file; s.defines = std::move(defines); return AddStage(std::move(s));
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const ShaderCode& code) { ShaderStageDesc s; s.stage = code.stage; s.spirv = code.spirv; return AddStage(std::move(s)); }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(std::span<const uint32_t> spirv, ShaderStage stage) {
    ShaderStageDesc s; s.stage = stage; s.spirv.assign(spirv.begin(), spirv.end()); return AddStage(std::move(s));
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(VkShaderModule module, ShaderStage stage) { ShaderStageDesc s; s.stage = stage; s.module = module; return AddStage(std::move(s)); }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetEntryPoint(std::string name) { if (auto* s = LastStage("SetEntryPoint")) s->entryPoint = std::move(name); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPatchControlPoints(uint32_t n) { desc_.patchControlPoints = n; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexBinding(uint32_t b, uint32_t stride, VkVertexInputRate rate) {
    VkVertexInputBindingDescription d{}; d.binding = b; d.stride = stride; d.inputRate = rate; desc_.vertexBindings.push_back(d); return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexAttribute(uint32_t loc, uint32_t bind, VkFormat f, uint32_t off) {
    VkVertexInputAttributeDescription a{}; a.location = loc; a.binding = bind; a.format = f; a.offset = off; desc_.vertexAttributes.push_back(a); return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetTopology(VkPrimitiveTopology t) { desc_.topology = t; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPrimitiveRestart(bool e) { desc_.primitiveRestart = e; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetPolygonMode(PolygonMode m) {
    desc_.rasterization.polygonMode = m == PolygonMode::Line ? VK_POLYGON_MODE_LINE : m == PolygonMode::Point ? VK_POLYGON_MODE_POINT : VK_POLYGON_MODE_FILL; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCullMode(CullMode m) {
    desc_.rasterization.cullMode = m == CullMode::None ? VK_CULL_MODE_NONE : m == CullMode::Front ? VK_CULL_MODE_FRONT_BIT
                                 : m == CullMode::Back ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_FRONT_AND_BACK; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetFrontFace(FrontFace f) { desc_.rasterization.frontFace = f == FrontFace::Clockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLineWidth(float w) { desc_.rasterization.lineWidth = w; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBias(bool e) { desc_.rasterization.depthBiasEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBias(float c, float slope, float clamp) {
    auto& r = desc_.rasterization; r.depthBiasEnable = VK_TRUE; r.depthBiasConstantFactor = c; r.depthBiasSlopeFactor = slope; r.depthBiasClamp = clamp; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthClamp(bool e) { desc_.rasterization.depthClampEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRasterizerDiscard(bool e) { desc_.rasterization.rasterizerDiscardEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetViewportCount(uint32_t n) { desc_.viewportCount = n; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRasterizationState(const VkPipelineRasterizationStateCreateInfo& s) { desc_.rasterization = s; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleCount(VkSampleCountFlagBits s) { desc_.multisample.rasterizationSamples = s; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleShading(bool e, float minimum) { desc_.multisample.sampleShadingEnable = e ? VK_TRUE : VK_FALSE; desc_.multisample.minSampleShading = minimum; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSampleMask(uint32_t m) { desc_.sampleMask = m; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetAlphaToCoverage(bool e) { desc_.multisample.alphaToCoverageEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetAlphaToOne(bool e) { desc_.multisample.alphaToOneEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& s) { desc_.multisample = s; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthTest(bool e, VkCompareOp op) { desc_.depthStencil.depthTestEnable = e ? VK_TRUE : VK_FALSE; desc_.depthStencil.depthCompareOp = op; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthWrite(bool e) { desc_.depthStencil.depthWriteEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthFormat(VkFormat f) { desc_.depthFormat = f; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthBoundsTest(bool e, float mn, float mx) {
    desc_.depthStencil.depthBoundsTestEnable = e ? VK_TRUE : VK_FALSE; desc_.depthStencil.minDepthBounds = mn; desc_.depthStencil.maxDepthBounds = mx; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilTest(bool e) { desc_.depthStencil.stencilTestEnable = e ? VK_TRUE : VK_FALSE; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilOps(const VkStencilOpState& f, const VkStencilOpState& b) {
    // the masks and reference belong to SetStencilMasks: keep them
    auto keep = [](VkStencilOpState ops, const VkStencilOpState& was) { ops.compareMask = was.compareMask; ops.writeMask = was.writeMask; ops.reference = was.reference; return ops; };
    desc_.depthStencil.front = keep(f, desc_.depthStencil.front); desc_.depthStencil.back = keep(b, desc_.depthStencil.back); return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilMasks(uint32_t c, uint32_t w, uint32_t r) {
    for (VkStencilOpState* s : {&desc_.depthStencil.front, &desc_.depthStencil.back}) { s->compareMask = c; s->writeMask = w; s->reference = r; }
    return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetStencilFormat(VkFormat f) { desc_.stencilFormat = f; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDepthStencilState(const VkPipelineDepthStencilStateCreateInfo& s) { desc_.depthStencil = s; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddColorAttachment(VkFormat f, BlendMode m) { desc_.colorAttachments.push_back({f, BlendStateFor(m)}); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddColorAttachment(VkFormat f, const VkPipelineColorBlendAttachmentState& b) { desc_.colorAttachments.push_back({f, b}); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetColorFormat(VkFormat f) { desc_.colorAttachments.assign(1, ColorAttachmentDesc{f, BlendStateFor(BlendMode::Opaque)}); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetColorWriteMask(uint32_t a, VkColorComponentFlags m) {
    if (a >= desc_.colorAttachments.size()) { AssertionFailed("attachment < count", "SetColorWriteMask for attachment " + std::to_string(a) + ", which was not added"); return *this; }
    desc_.colorAttachments[a].blend.colorWriteMask = m; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBlendEquation(uint32_t a, VkBlendFactor sc, VkBlendFactor dc, VkBlendOp co, VkBlendFactor sa, VkBlendFactor da, VkBlendOp ao) {
    if (a >= desc_.colorAttachments.size()) { AssertionFailed("attachment < count", "SetBlendEquation for attachment " + std::to_string(a) + ", which was not added"); return *this; }
    auto& b = desc_.colorAttachments[a].blend; b.blendEnable = VK_TRUE;
    b.srcColorBlendFactor = sc; b.dstColorBlendFactor = dc; b.colorBlendOp = co; b.srcAlphaBlendFactor = sa; b.dstAlphaBlendFactor = da; b.alphaBlendOp = ao; return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLogicOp(bool e, VkLogicOp op) { desc_.logicOpEnable = e; desc_.logicOp = op; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBlendConstants(float r, float g, float b, float a) { desc_.blendConstants[0] = r; desc_.blendConstants[1] = g; desc_.blendConstants[2] = b; desc_.blendConstants[3] = a; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetViewMask(uint32_t m) { desc_.viewMask = m; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { desc_.setLayouts.push_back(l); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddPushConstantRange(VkShaderStageFlags st, uint32_t off, uint32_t size) {
    VkPushConstantRange r{}; r.stageFlags = st; r.offset = off; r.size = size; desc_.pushConstants.push_back(r); return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetLayout(VkPipelineLayout l) { desc_.layout = l; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDynamicState(VkDynamicState s) {
    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), s) == desc_.dynamicStates.end()) {
        desc_.dynamicStates.push_back(s);
    }
    return *this;
}
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddFlags(VkPipelineCreateFlags f) { desc_.flags |= f; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetBasePipeline(VkPipeline p) { desc_.basePipeline = p; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(VkPipelineCache c) { desc_.cache = c; return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::Reset() { desc_ = GraphicsPipelineDesc{}; return *this; }
std::vector<std::string> GraphicsPipelineBuilder::Validate() const {
    std::vector<std::string> p;
    const auto has = [&](ShaderStage s) { return std::any_of(desc_.stages.begin(), desc_.stages.end(), [&](const ShaderStageDesc& x) { return x.stage == s; }); };
    if (!has(ShaderStage::Vertex) && !has(ShaderStage::Mesh)) p.push_back("no vertex shader stage was set");
    if (!has(ShaderStage::Fragment) && !desc_.colorAttachments.empty()) p.push_back("no fragment shader stage was set");   // a depth-only pass needs none
    for (const auto& s : desc_.stages) {
        const int sources = int(!s.file.empty()) + int(!s.spirv.empty()) + int(s.module != VK_NULL_HANDLE);
        if (sources != 1) p.push_back(std::string("the ") + std::string(NameOf(s.stage)) + " shader has " + std::to_string(sources) + " sources: give exactly one");
    }
    const bool tess = has(ShaderStage::TessControl) || has(ShaderStage::TessEval);
    if (tess && desc_.patchControlPoints == 0u) p.push_back("tessellation shaders without patch control points");
    if (!tess && desc_.patchControlPoints != 0u) p.push_back("patch control points without tessellation shaders");
    if ((desc_.flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT) && desc_.basePipeline == VK_NULL_HANDLE)
        p.push_back("the DERIVATIVE flag was given with no base pipeline: SetBasePipeline adds the flag itself");
    // RestartAllowedWithoutFeature (Lesson 22), written out: an earlier lesson's function must not call a later one's.
    const VkPrimitiveTopology t = desc_.topology;
    const bool restartFree = t == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN ||
                             t == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY;
    if (desc_.primitiveRestart && !restartFree)
        p.push_back("primitive restart with a list or patch topology needs a feature the engine does not enable: draw a strip or a fan, or turn restart off");
    if (desc_.colorAttachments.empty() && desc_.depthFormat == VK_FORMAT_UNDEFINED && desc_.stencilFormat == VK_FORMAT_UNDEFINED)
        p.push_back("no colour attachment was added, and no depth or stencil format was set: the pipeline would write nothing");
    if (desc_.depthStencil.depthTestEnable && desc_.depthFormat == VK_FORMAT_UNDEFINED) p.push_back("depth testing is on but no depth format was set");
    if (desc_.depthStencil.stencilTestEnable && desc_.stencilFormat == VK_FORMAT_UNDEFINED) p.push_back("stencil testing is on but no stencil format was set");
    for (const auto& a : desc_.vertexAttributes)
        if (std::none_of(desc_.vertexBindings.begin(), desc_.vertexBindings.end(), [&](const auto& b) { return b.binding == a.binding; }))
            p.push_back("vertex attribute at location " + std::to_string(a.location) + " refers to binding " + std::to_string(a.binding) + ", which was not added");
    for (size_t i = 0; i < desc_.vertexAttributes.size(); ++i)
        for (size_t j = i + 1; j < desc_.vertexAttributes.size(); ++j)
            if (desc_.vertexAttributes[i].location == desc_.vertexAttributes[j].location)
                p.push_back("two vertex attributes share location " + std::to_string(desc_.vertexAttributes[i].location));
    for (const auto& r : desc_.pushConstants)
        if (uint64_t(r.offset) + r.size > 128u) p.push_back("a push-constant range ends at byte " + std::to_string(uint64_t(r.offset) + r.size) + ", beyond the 128 every device guarantees");
    if (desc_.layout != VK_NULL_HANDLE && (!desc_.setLayouts.empty() || !desc_.pushConstants.empty()))
        p.push_back("SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored");
    return p;
}
uint64_t GraphicsPipelineBuilder::Hash() const noexcept {
    const auto& d = desc_;
    uint64_t h = 0xCBF29CE484222325ull;
    std::vector<const ShaderStageDesc*> stages; for (const auto& s : d.stages) stages.push_back(&s);
    std::sort(stages.begin(), stages.end(), [](const ShaderStageDesc* a, const ShaderStageDesc* b) { return a->stage < b->stage; });   // the order added is not the pipeline
    for (const ShaderStageDesc* s : stages) {
        MixHash(h, uint64_t(s->stage)); const std::string f = s->file.generic_string(); MixHash(h, BytesHash(f.data(), f.size()));
        MixHash(h, BytesHash(s->spirv.data(), s->spirv.size() * 4u)); MixHash(h, uint64_t(reinterpret_cast<uintptr_t>(s->module)));
        MixHash(h, BytesHash(s->entryPoint.data(), s->entryPoint.size())); MixHash(h, uint64_t(s->flags));
        for (const auto& def : s->defines) { MixHash(h, BytesHash(def.name.data(), def.name.size())); MixHash(h, BytesHash(def.value.data(), def.value.size())); }
        MixHash(h, uint64_t(s->specialization != nullptr));
        if (s->specialization) {
            for (const auto& e : s->specialization->entries) { MixHash(h, e.constantID); MixHash(h, e.offset); MixHash(h, e.size); }
            MixHash(h, BytesHash(s->specialization->data.data(), s->specialization->data.size() * sizeof(VkBool32)));
        }
    }
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> bs; for (const auto& b : d.vertexBindings) bs.emplace_back(b.binding, b.stride, uint32_t(b.inputRate));
    std::sort(bs.begin(), bs.end()); for (const auto& [x, y, z] : bs) { MixHash(h, x); MixHash(h, y); MixHash(h, z); }
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>> as; for (const auto& a : d.vertexAttributes) as.emplace_back(a.location, a.binding, uint32_t(a.format), a.offset);
    std::sort(as.begin(), as.end()); for (const auto& [x, y, z, w] : as) { MixHash(h, x); MixHash(h, y); MixHash(h, z); MixHash(h, w); }
    std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> ps; for (const auto& p : d.pushConstants) ps.emplace_back(p.stageFlags, p.offset, p.size);
    std::sort(ps.begin(), ps.end()); for (const auto& [x, y, z] : ps) { MixHash(h, x); MixHash(h, y); MixHash(h, z); }
    const auto& r = d.rasterization;
    for (uint64_t x : {uint64_t(d.topology), uint64_t(d.primitiveRestart), uint64_t(d.patchControlPoints), uint64_t(d.viewportCount),
                       uint64_t(r.polygonMode), uint64_t(r.cullMode), uint64_t(r.frontFace), uint64_t(r.depthClampEnable), uint64_t(r.rasterizerDiscardEnable),
                       uint64_t(r.depthBiasEnable), Bits(r.depthBiasConstantFactor), Bits(r.depthBiasSlopeFactor), Bits(r.depthBiasClamp), Bits(r.lineWidth), uint64_t(r.flags)}) MixHash(h, x);
    const auto& m = d.multisample;
    for (uint64_t x : {uint64_t(m.rasterizationSamples), uint64_t(m.sampleShadingEnable), Bits(m.minSampleShading), uint64_t(m.alphaToCoverageEnable),
                       uint64_t(m.alphaToOneEnable), uint64_t(d.sampleMask), uint64_t(m.flags)}) MixHash(h, x);
    const auto& z = d.depthStencil;
    for (uint64_t x : {uint64_t(z.depthTestEnable), uint64_t(z.depthWriteEnable), uint64_t(z.depthCompareOp), uint64_t(z.depthBoundsTestEnable),
                       Bits(z.minDepthBounds), Bits(z.maxDepthBounds), uint64_t(z.stencilTestEnable), uint64_t(z.flags)}) MixHash(h, x);
    for (const VkStencilOpState* s : {&z.front, &z.back})
        for (uint64_t x : {uint64_t(s->failOp), uint64_t(s->passOp), uint64_t(s->depthFailOp), uint64_t(s->compareOp), uint64_t(s->compareMask), uint64_t(s->writeMask), uint64_t(s->reference)}) MixHash(h, x);
    for (const auto& c : d.colorAttachments) {
        const auto& b = c.blend;
        for (uint64_t x : {uint64_t(c.format), uint64_t(b.blendEnable), uint64_t(b.srcColorBlendFactor), uint64_t(b.dstColorBlendFactor), uint64_t(b.colorBlendOp),
                           uint64_t(b.srcAlphaBlendFactor), uint64_t(b.dstAlphaBlendFactor), uint64_t(b.alphaBlendOp), uint64_t(b.colorWriteMask)}) MixHash(h, x);
    }
    for (uint64_t x : {uint64_t(d.logicOpEnable), uint64_t(d.logicOp), Bits(d.blendConstants[0]), Bits(d.blendConstants[1]), Bits(d.blendConstants[2]), Bits(d.blendConstants[3]),
                       uint64_t(d.depthFormat), uint64_t(d.stencilFormat), uint64_t(d.viewMask), uint64_t(d.flags),
                       uint64_t(reinterpret_cast<uintptr_t>(d.layout)), uint64_t(reinterpret_cast<uintptr_t>(d.basePipeline))}) MixHash(h, x);
    for (auto l : d.setLayouts) MixHash(h, uint64_t(reinterpret_cast<uintptr_t>(l)));
    std::vector<uint64_t> v; for (auto s : d.dynamicStates) v.push_back(uint64_t(s)); std::sort(v.begin(), v.end()); for (uint64_t x : v) MixHash(h, x);
    return h;
}
// ---- compute ----
VkComputePipelineCreateInfo MakeComputePipelineCreateInfo(const ComputePipelineDesc& d, VkShaderModule module, VkPipelineLayout layout) {
    VkComputePipelineCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = d.flags;
    info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; info.stage.flags = d.shader.flags; info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    info.stage.module = module; info.stage.pName = d.shader.entryPoint.c_str();
    info.layout = layout; info.basePipelineIndex = -1;
    return info;
}
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const std::filesystem::path& f, std::vector<ShaderDefine> defs) {
    desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.file = f; desc_.shader.defines = std::move(defs); return *this;
}
// Each SetShader written out rather than calling another: they are all Lesson 55's but the file one (Lesson 21's).
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const ShaderCode& c) { desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv = c.spirv; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(std::span<const uint32_t> w) { desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv.assign(w.begin(), w.end()); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(VkShaderModule m) { desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.module = m; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::SetEntryPoint(std::string n) { desc_.shader.entryPoint = std::move(n); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { desc_.setLayouts.push_back(l); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddPushConstantRange(VkShaderStageFlags st, uint32_t off, uint32_t size) {
    VkPushConstantRange r{}; r.stageFlags = st; r.offset = off; r.size = size; desc_.pushConstants.push_back(r); return *this;
}
ComputePipelineBuilder& ComputePipelineBuilder::SetLayout(VkPipelineLayout l) { desc_.layout = l; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddFlags(VkPipelineCreateFlags f) { desc_.flags |= f; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::SetCache(VkPipelineCache c) { desc_.cache = c; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::Reset() { desc_ = ComputePipelineDesc{}; return *this; }
} // namespace FRG::Pipelines

// ---- Lesson 26: images and samplers — descriptions, create-infos, builders -----------------------
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
namespace FRG::Resources
{
VkImageCreateInfo MakeImageCreateInfo(const ImageDesc& d) noexcept {
    VkImageCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; i.pNext = LinkExtensionStructs(d.extensionStructs);
    i.flags = d.flags; i.imageType = d.type; i.format = d.format; i.extent = {d.extent.width, d.extent.height, d.depth};
    i.mipLevels = d.mipLevels; i.arrayLayers = d.arrayLayers; i.samples = d.samples; i.tiling = d.tiling; i.usage = d.usage;
    if (d.queueFamilies.size() >= 2u) { i.sharingMode = VK_SHARING_MODE_CONCURRENT; i.queueFamilyIndexCount = uint32_t(d.queueFamilies.size()); i.pQueueFamilyIndices = d.queueFamilies.data(); }
    else i.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    i.initialLayout = d.initialLayout;
    return i;
}
VkImageViewType ViewTypeFor(const ImageDesc& d) noexcept {
    if (d.viewType != VK_IMAGE_VIEW_TYPE_MAX_ENUM) return d.viewType;
    if (d.type == VK_IMAGE_TYPE_3D) return VK_IMAGE_VIEW_TYPE_3D;
    if (d.type == VK_IMAGE_TYPE_1D) return d.arrayLayers > 1u ? VK_IMAGE_VIEW_TYPE_1D_ARRAY : VK_IMAGE_VIEW_TYPE_1D;
    if ((d.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) && d.arrayLayers >= 6u && d.arrayLayers % 6u == 0u)
        return d.arrayLayers == 6u ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    return d.arrayLayers > 1u ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
}
VkImageViewCreateInfo MakeImageViewCreateInfo(const ImageDesc& d, VkImage image) noexcept {
    VkImageViewCreateInfo v{}; v.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; v.image = image; v.viewType = ViewTypeFor(d);
    v.format = d.format; v.components = d.components;
    v.subresourceRange = {d.aspect, 0u, d.mipLevels, 0u, d.arrayLayers};
    return v;
}
ImageBuilder& ImageBuilder::SetType(VkImageType t) { desc_.type = t; return *this; }
ImageBuilder& ImageBuilder::SetExtent(uint32_t w, uint32_t h, uint32_t dep) {
    if (w == 0u || h == 0u || dep == 0u) { AssertionFailed("extent > 0", "an image extent of " + std::to_string(w) + " x " + std::to_string(h) + " x " + std::to_string(dep)); return *this; }
    desc_.extent = {w, h}; desc_.depth = dep; return *this;
}
ImageBuilder& ImageBuilder::SetFormat(VkFormat f) { desc_.format = f; desc_.aspect = AspectFromFormat(f); return *this; }
ImageBuilder& ImageBuilder::AddUsage(VkImageUsageFlags u) { desc_.usage |= u; return *this; }
ImageBuilder& ImageBuilder::SetAspect(VkImageAspectFlags a) { desc_.aspect = a; return *this; }
ImageBuilder& ImageBuilder::SetMipLevels(uint32_t n) { if (n == 0u) { AssertionFailed("levels > 0", "an image with 0 mip levels"); return *this; } desc_.mipLevels = n; return *this; }
ImageBuilder& ImageBuilder::SetFullMipChain() { desc_.mipLevels = MipLevelCount(desc_.extent); return *this; }
ImageBuilder& ImageBuilder::SetArrayLayers(uint32_t n) { if (n == 0u) { AssertionFailed("layers > 0", "an image with 0 array layers"); return *this; } desc_.arrayLayers = n; return *this; }
ImageBuilder& ImageBuilder::SetSamples(VkSampleCountFlagBits s) { desc_.samples = s; return *this; }
ImageBuilder& ImageBuilder::SetTiling(VkImageTiling t) { desc_.tiling = t; return *this; }
ImageBuilder& ImageBuilder::AddFlags(VkImageCreateFlags f) { desc_.flags |= f; return *this; }
ImageBuilder& ImageBuilder::SetInitialLayout(VkImageLayout l) { desc_.initialLayout = l; return *this; }
ImageBuilder& ImageBuilder::SetMemory(MemoryUsage m) { desc_.memory = m; return *this; }
ImageBuilder& ImageBuilder::AddQueueFamily(uint32_t i) {
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {
        AssertionFailed("unique queue family", "queue family " + std::to_string(i) + " named twice"); return *this; }
    desc_.queueFamilies.push_back(i); return *this;
}
ImageBuilder& ImageBuilder::SetViewType(VkImageViewType t) { desc_.viewType = t; return *this; }
ImageBuilder& ImageBuilder::SetComponents(VkComponentMapping c) { desc_.components = c; return *this; }
ImageBuilder& ImageBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
ImageBuilder& ImageBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
// ---- samplers ----
namespace {
VkFilter ToVk(Filter f) noexcept { return f == Filter::Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR; }
VkSamplerAddressMode ToVk(AddressMode m) noexcept {
    switch (m) {
    case AddressMode::Repeat: return VK_SAMPLER_ADDRESS_MODE_REPEAT; case AddressMode::MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case AddressMode::ClampToEdge: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; default: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    }
}
bool Clamps(AddressMode m) noexcept { return m == AddressMode::ClampToEdge || m == AddressMode::ClampToBorder; }
} // namespace
VkSamplerCreateInfo MakeSamplerCreateInfo(const SamplerDesc& d) noexcept {
    VkSamplerCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO; i.pNext = LinkExtensionStructs(d.extensionStructs); i.flags = d.flags;
    i.magFilter = ToVk(d.magFilter); i.minFilter = ToVk(d.minFilter);
    i.mipmapMode = d.mipmapMode == MipmapMode::Nearest ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR;
    i.addressModeU = ToVk(d.addressU); i.addressModeV = ToVk(d.addressV); i.addressModeW = ToVk(d.addressW);
    i.mipLodBias = d.mipLodBias; i.anisotropyEnable = d.maxAnisotropy > 1.0f ? VK_TRUE : VK_FALSE; i.maxAnisotropy = d.maxAnisotropy;
    i.compareEnable = d.compareEnable ? VK_TRUE : VK_FALSE; i.compareOp = d.compareOp; i.minLod = d.minLod; i.maxLod = d.maxLod;
    i.borderColor = d.borderColor; i.unnormalizedCoordinates = d.unnormalizedCoordinates ? VK_TRUE : VK_FALSE;
    return i;
}
std::vector<std::string> ValidateSampler(const SamplerDesc& d) {
    std::vector<std::string> p;
    if (!d.unnormalizedCoordinates) return p;
    if (d.minFilter != d.magFilter) p.push_back("unnormalised coordinates need the same min and mag filter (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01072)");
    if (d.mipmapMode != MipmapMode::Nearest) p.push_back("unnormalised coordinates need Nearest mipmapping (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01073)");
    if (d.minLod != 0.0f || d.maxLod != 0.0f) p.push_back("unnormalised coordinates need both LODs to be 0 (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01074)");
    if (!Clamps(d.addressU) || !Clamps(d.addressV)) p.push_back("unnormalised coordinates need U and V to clamp, to the edge or the border (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01075)");
    if (d.maxAnisotropy > 1.0f) p.push_back("unnormalised coordinates cannot use anisotropic filtering (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01076)");
    if (d.compareEnable) p.push_back("unnormalised coordinates cannot use comparison (VUID-VkSamplerCreateInfo-unnormalizedCoordinates-01077)");
    return p;
}
std::vector<std::string> MissingSamplerSupport(const SamplerDesc& d, const DeviceFeatures& on, const VkPhysicalDeviceLimits& limits) {
    std::vector<std::string> p;
    if (d.maxAnisotropy <= 1.0f) return p;
    char a[32]; std::snprintf(a, sizeof a, "%g", double(d.maxAnisotropy));
    if (!on.samplerAnisotropy)
        p.push_back(std::string("an anisotropy of ") + a + " needs the samplerAnisotropy feature: DeviceBuilder::SetSamplerAnisotropy(true) (VUID-VkSamplerCreateInfo-anisotropyEnable-01070)");
    if (d.maxAnisotropy > limits.maxSamplerAnisotropy) {
        char l[32]; std::snprintf(l, sizeof l, "%g", double(limits.maxSamplerAnisotropy));
        p.push_back(std::string("an anisotropy of ") + a + " is above the device's maxSamplerAnisotropy, " + l + " (VUID-VkSamplerCreateInfo-anisotropyEnable-01071)");
    }
    return p;
}
SamplerBuilder& SamplerBuilder::SetFilter(Filter f) { desc_.magFilter = desc_.minFilter = f; return *this; }
SamplerBuilder& SamplerBuilder::SetMagFilter(Filter f) { desc_.magFilter = f; return *this; }
SamplerBuilder& SamplerBuilder::SetMinFilter(Filter f) { desc_.minFilter = f; return *this; }
SamplerBuilder& SamplerBuilder::SetMipmapMode(MipmapMode m) { desc_.mipmapMode = m; return *this; }
SamplerBuilder& SamplerBuilder::SetAddressMode(AddressMode m) { desc_.addressU = desc_.addressV = desc_.addressW = m; return *this; }
SamplerBuilder& SamplerBuilder::SetAddressModes(AddressMode u, AddressMode v, AddressMode w) { desc_.addressU = u; desc_.addressV = v; desc_.addressW = w; return *this; }
SamplerBuilder& SamplerBuilder::SetAnisotropy(float a) { if (a < 1.0f) { AssertionFailed("maxAnisotropy >= 1", "an anisotropy below 1"); return *this; } desc_.maxAnisotropy = a; return *this; }
SamplerBuilder& SamplerBuilder::SetLodBias(float b) { desc_.mipLodBias = b; return *this; }
SamplerBuilder& SamplerBuilder::SetLodRange(float mn, float mx) { if (mn > mx) { AssertionFailed("minLod <= maxLod", "a LOD range whose minimum is above its maximum"); return *this; } desc_.minLod = mn; desc_.maxLod = mx; return *this; }
SamplerBuilder& SamplerBuilder::SetCompare(bool e, VkCompareOp op) { desc_.compareEnable = e; desc_.compareOp = op; return *this; }
SamplerBuilder& SamplerBuilder::SetBorderColor(VkBorderColor c) { desc_.borderColor = c; return *this; }
SamplerBuilder& SamplerBuilder::SetUnnormalizedCoordinates(bool e) { desc_.unnormalizedCoordinates = e; return *this; }
SamplerBuilder& SamplerBuilder::AddFlags(VkSamplerCreateFlags f) { desc_.flags |= f; return *this; }
SamplerBuilder& SamplerBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
SamplerBuilder& SamplerBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
} // namespace FRG::Resources

// ---- Lessons 30-31: descriptor layouts, pools and writes ------------------------------------------
#include <Descriptors/DescriptorSetLayout.hpp>
namespace FRG::Descriptors
{
void AssembleDescriptorSetLayout(const DescriptorSetLayoutDesc& d, DescriptorSetLayoutAssembly& o) {
    o.bindings.clear(); o.bindingFlags.clear();
    bool anyFlags = false;
    for (const auto& b : d.bindings) {
        VkDescriptorSetLayoutBinding v{}; v.binding = b.binding; v.descriptorType = b.type; v.descriptorCount = b.count; v.stageFlags = b.stages;
        v.pImmutableSamplers = b.immutableSamplers.empty() ? nullptr : b.immutableSamplers.data();
        o.bindings.push_back(v); o.bindingFlags.push_back(b.flags); anyFlags = anyFlags || b.flags != 0u;
    }
    void* rest = LinkExtensionStructs(d.extensionStructs);
    o.flagsInfo = {}; o.flagsInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
    o.flagsInfo.bindingCount = uint32_t(o.bindingFlags.size()); o.flagsInfo.pBindingFlags = o.bindingFlags.data(); o.flagsInfo.pNext = rest;
    o.info = {}; o.info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO; o.info.flags = d.flags;
    o.info.bindingCount = uint32_t(o.bindings.size()); o.info.pBindings = o.bindings.data();
    o.info.pNext = anyFlags ? static_cast<void*>(&o.flagsInfo) : rest;
}
std::vector<std::string> ValidateDescriptorSetLayout(const DescriptorSetLayoutDesc& d) {
    std::vector<std::string> p;
    uint32_t highest = 0u;
    for (const auto& b : d.bindings) highest = std::max(highest, b.binding);
    for (size_t i = 0; i < d.bindings.size(); ++i) {
        const auto& b = d.bindings[i];
        for (size_t j = i + 1; j < d.bindings.size(); ++j)
            if (d.bindings[j].binding == b.binding) p.push_back("binding " + std::to_string(b.binding) + " is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)");
        if (!b.immutableSamplers.empty()) {
            if (b.type != VK_DESCRIPTOR_TYPE_SAMPLER && b.type != VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                p.push_back("binding " + std::to_string(b.binding) + " has immutable samplers but its type takes no sampler: Vulkan would ignore them");
            else if (b.immutableSamplers.size() != b.count)
                p.push_back("binding " + std::to_string(b.binding) + " needs one immutable sampler per descriptor, and has " + std::to_string(b.immutableSamplers.size()) + " for " + std::to_string(b.count) + " (VUID-VkDescriptorSetLayoutBinding-descriptorType-00282)");
        }
        if ((b.flags & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) && b.binding != highest)
            p.push_back("binding " + std::to_string(b.binding) + " has a variable descriptor count but is not the highest-numbered binding (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004)");
        if ((b.flags & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) && !(d.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT))
            p.push_back("binding " + std::to_string(b.binding) + " is update-after-bind but the layout lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)");
    }
    return p;
}
DescriptorBinding* DescriptorSetLayoutBuilder::Last(std::string_view what) {
    if (desc_.bindings.empty()) { AssertionFailed("!bindings.empty()", std::string(what) + " called before any binding was added"); return nullptr; }
    return &desc_.bindings.back();
}
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddBinding(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages, uint32_t count) {
    DescriptorBinding b; b.binding = binding; b.type = type; b.stages = stages; b.count = count; desc_.bindings.push_back(std::move(b)); return *this;
}
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetBindingFlags(VkDescriptorBindingFlags f) { if (auto* b = Last("SetBindingFlags")) b->flags = f; return *this; }
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetImmutableSamplers(std::vector<VkSampler> s) { if (auto* b = Last("SetImmutableSamplers")) b->immutableSamplers = std::move(s); return *this; }
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFlags(VkDescriptorSetLayoutCreateFlags f) { desc_.flags |= f; return *this; }
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
std::vector<VkDescriptorPoolSize> MakeDescriptorPoolSizes(const DescriptorPoolDesc& d) {
    std::vector<VkDescriptorPoolSize> out;
    for (const auto& r : d.perSet) {
        if (r.count == 0u) continue;
        auto it = std::find_if(out.begin(), out.end(), [&](const VkDescriptorPoolSize& s) { return s.type == r.type; });
        if (it != out.end()) it->descriptorCount += r.count * d.setsPerPool; else out.push_back({r.type, r.count * d.setsPerPool});
    }
    return out;
}
DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::SetSetsPerPool(uint32_t n) { if (n == 0u) { AssertionFailed("sets > 0", "a descriptor pool of 0 sets"); return *this; } desc_.setsPerPool = n; return *this; }
DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::SetDescriptorsPerSet(VkDescriptorType t, uint32_t n) {
    if (!replacedDefaults_) { desc_.perSet.clear(); replacedDefaults_ = true; }
    for (auto& r : desc_.perSet) if (r.type == t) { r.count = n; return *this; }
    desc_.perSet.push_back({t, n}); return *this;
}
DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddFlags(VkDescriptorPoolCreateFlags f) { desc_.flags |= f; return *this; }
DescriptorAllocatorBuilder& DescriptorAllocatorBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
// ---- the writer ----
DescriptorWriter& DescriptorWriter::WriteImage(uint32_t b, VkImageView v, VkSampler s, VkImageLayout l, VkDescriptorType t, uint32_t e) {
    const VkDescriptorImageInfo info{s, v, l}; return WriteImages(b, std::span<const VkDescriptorImageInfo>(&info, 1u), t, e);
}
DescriptorWriter& DescriptorWriter::WriteImages(uint32_t b, std::span<const VkDescriptorImageInfo> images, VkDescriptorType t, uint32_t e) {
    writes_.push_back({b, t, e, uint32_t(images.size()), Kind::Image, imageInfos_.size()});
    imageInfos_.insert(imageInfos_.end(), images.begin(), images.end()); return *this;
}
DescriptorWriter& DescriptorWriter::WriteBuffer(uint32_t b, VkBuffer buf, VkDeviceSize off, VkDeviceSize range, VkDescriptorType t, uint32_t e) {
    const VkDescriptorBufferInfo info{buf, off, range}; return WriteBuffers(b, std::span<const VkDescriptorBufferInfo>(&info, 1u), t, e);
}
DescriptorWriter& DescriptorWriter::WriteBuffers(uint32_t b, std::span<const VkDescriptorBufferInfo> bufs, VkDescriptorType t, uint32_t e) {
    writes_.push_back({b, t, e, uint32_t(bufs.size()), Kind::Buffer, bufferInfos_.size()});
    bufferInfos_.insert(bufferInfos_.end(), bufs.begin(), bufs.end()); return *this;
}
DescriptorWriter& DescriptorWriter::WriteTexelBuffer(uint32_t b, VkBufferView v, VkDescriptorType t, uint32_t e) {
    writes_.push_back({b, t, e, 1u, Kind::TexelBuffer, texelViews_.size()}); texelViews_.push_back(v); return *this;
}
DescriptorWriter& DescriptorWriter::WriteAccelerationStructure(uint32_t b, VkAccelerationStructureKHR a, uint32_t e) {
    writes_.push_back({b, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, e, 1u, Kind::AccelerationStructure, structures_.size()}); structures_.push_back(a); return *this;
}
std::vector<VkWriteDescriptorSet> DescriptorWriter::MakeWrites(VkDescriptorSet set) const & {
    size_t asCount = 0; for (const auto& w : writes_) if (w.kind == Kind::AccelerationStructure) ++asCount;
    structureWrites_.assign(asCount, VkWriteDescriptorSetAccelerationStructureKHR{});      // sized before any pointer into it is taken
    std::vector<VkWriteDescriptorSet> out; size_t k = 0;
    for (const auto& w : writes_) {
        VkWriteDescriptorSet v{}; v.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; v.dstSet = set; v.dstBinding = w.binding;
        v.dstArrayElement = w.arrayElement; v.descriptorCount = w.count; v.descriptorType = w.type;
        switch (w.kind) {
        case Kind::Image: v.pImageInfo = imageInfos_.data() + w.first; break;
        case Kind::Buffer: v.pBufferInfo = bufferInfos_.data() + w.first; break;
        case Kind::TexelBuffer: v.pTexelBufferView = texelViews_.data() + w.first; break;
        case Kind::AccelerationStructure: {
            auto& a = structureWrites_[k++]; a.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
            a.accelerationStructureCount = 1u; a.pAccelerationStructures = structures_.data() + w.first; v.pNext = &a; break; }
        }
        out.push_back(v);
    }
    return out;
}
std::vector<PlannedWrite> DescriptorWriter::Planned() const {
    std::vector<PlannedWrite> out;
    for (const auto& w : writes_) out.push_back(PlannedWrite{w.binding, w.type, w.count, w.arrayElement});
    return out;
}
DescriptorWriter& DescriptorWriter::Reset() noexcept { imageInfos_.clear(); bufferInfos_.clear(); texelViews_.clear(); structures_.clear(); structureWrites_.clear(); writes_.clear(); return *this; }
} // namespace FRG::Descriptors

// ---- Lesson 36: the swapchain's choices, plan, create-info and builder ---------------------------
#include <Presentation/Swapchain.hpp>
namespace FRG::Presentation
{
VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& av, VkFormat want, VkColorSpaceKHR space) noexcept {
    for (const auto& f : av) if (f.format == want && f.colorSpace == space) return f;
    return ChooseSurfaceFormat(av, want);
}
VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& av, std::span<const VkPresentModeKHR> prefs) noexcept {
    for (auto want : prefs) for (auto m : av) if (m == want) return m;
    return VK_PRESENT_MODE_FIFO_KHR;
}
VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported, VkCompositeAlphaFlagBitsKHR want) noexcept {
    if (supported & want) return want;
    for (auto a : {VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR})
        if (supported & a) return a;
    return VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
}
namespace {
std::string UsageNames(VkImageUsageFlags u) {
    static const std::pair<VkImageUsageFlagBits, const char*> names[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC"}, {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST"}, {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED"},
        {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE"}, {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"}, {VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, "INPUT_ATTACHMENT"}};
    std::string out;
    for (const auto& [bit, name] : names) if (u & bit) { out += (out.empty() ? "" : " | ") + std::string(name); u &= ~VkImageUsageFlags(bit); }
    if (u) { char b[24]; std::snprintf(b, sizeof b, "0x%X", u); out += (out.empty() ? "" : " | ") + std::string(b); }
    return out;
}
} // namespace
Result<SwapchainPlan> PlanSwapchain(const SurfaceCapabilities& c, const SwapchainDesc& d) {
    if (c.formats.empty()) return Fail<SwapchainPlan>(ErrorCode::NotSupported, "the surface offers no formats");
    SwapchainPlan p;
    p.format = ChooseSurfaceFormat(c.formats, d.preferredFormat, d.preferredColorSpace);
    p.formatFellBack = p.format.format != d.preferredFormat || p.format.colorSpace != d.preferredColorSpace;
    p.presentMode = ChoosePresentMode(c.presentModes, d.presentModes);
    p.presentModeFellBack = !d.presentModes.empty() && p.presentMode != d.presentModes.front();
    p.imageCount = ChooseImageCount(c, d.preferredImageCount);
    p.extent = ChooseExtent(c, d.preferredExtent);
    if (p.extent.width == 0u || p.extent.height == 0u)
        return Fail<SwapchainPlan>(ErrorCode::WindowMinimized, "the window is minimised (" + std::to_string(p.extent.width) + " x " + std::to_string(p.extent.height) + "): wait until it has a size");
    if (const VkImageUsageFlags missing = d.imageUsage & ~c.supportedUsage)
        return Fail<SwapchainPlan>(ErrorCode::NotSupported, "the surface cannot be used as " + UsageNames(missing));
    p.transform = d.preTransform == VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR ? c.currentTransform : d.preTransform;
    if (!(c.supportedTransforms & p.transform)) {
        char b[24]; std::snprintf(b, sizeof b, "0x%X", unsigned(p.transform));
        return Fail<SwapchainPlan>(ErrorCode::NotSupported, std::string("the surface does not support the transform ") + b);
    }
    if (c.supportedCompositeAlpha == 0u) return Fail<SwapchainPlan>(ErrorCode::NotSupported, "the surface supports no composite alpha mode");
    p.compositeAlpha = ChooseCompositeAlpha(c.supportedCompositeAlpha, d.compositeAlpha);
    if (d.arrayLayers > c.maxImageArrayLayers)
        return Fail<SwapchainPlan>(ErrorCode::NotSupported, std::to_string(d.arrayLayers) + " array layers asked for; the surface allows " + std::to_string(c.maxImageArrayLayers));
    return p;
}
VkSwapchainCreateInfoKHR MakeSwapchainCreateInfo(const SwapchainDesc& d, const SwapchainPlan& p, VkSurfaceKHR surface, VkSwapchainKHR old) noexcept {
    VkSwapchainCreateInfoKHR i{}; i.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR; i.pNext = LinkExtensionStructs(d.extensionStructs);
    i.flags = d.flags; i.surface = surface; i.minImageCount = p.imageCount; i.imageFormat = p.format.format; i.imageColorSpace = p.format.colorSpace;
    i.imageExtent = p.extent; i.imageArrayLayers = d.arrayLayers; i.imageUsage = d.imageUsage;
    if (d.queueFamilies.size() >= 2u) { i.imageSharingMode = VK_SHARING_MODE_CONCURRENT; i.queueFamilyIndexCount = uint32_t(d.queueFamilies.size()); i.pQueueFamilyIndices = d.queueFamilies.data(); }
    else i.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    i.preTransform = p.transform; i.compositeAlpha = p.compositeAlpha; i.presentMode = p.presentMode; i.clipped = d.clipped ? VK_TRUE : VK_FALSE; i.oldSwapchain = old;
    return i;
}
std::string DescribeSwapchain(const SwapchainPlan& p) {
    const auto fmt = NameOf(p.format.format), mode = NameOf(p.presentMode);
    return std::to_string(p.extent.width) + " x " + std::to_string(p.extent.height) + ", "
         + (fmt.empty() ? "VkFormat(" + std::to_string(int(p.format.format)) + ")" : std::string(fmt)) + ", "
         + (mode.empty() ? "VkPresentModeKHR(" + std::to_string(int(p.presentMode)) + ")" : std::string(mode)) + ", "
         + std::to_string(p.imageCount) + (p.imageCount == 1u ? " image" : " images");
}
SwapchainBuilder& SwapchainBuilder::SetExtent(uint32_t w, uint32_t h) { desc_.preferredExtent = {w, h}; return *this; }
SwapchainBuilder& SwapchainBuilder::SetFormat(VkFormat f, VkColorSpaceKHR c) { desc_.preferredFormat = f; desc_.preferredColorSpace = c; return *this; }
SwapchainBuilder& SwapchainBuilder::AddPresentMode(VkPresentModeKHR m) {
    if (!presentModesSet_) { desc_.presentModes.clear(); presentModesSet_ = true; }
    desc_.presentModes.push_back(m); return *this;
}
SwapchainBuilder& SwapchainBuilder::SetImageCount(uint32_t n) { if (n == 0u) { AssertionFailed("count > 0", "a swapchain of 0 images"); return *this; } desc_.preferredImageCount = n; return *this; }
SwapchainBuilder& SwapchainBuilder::SetFramesInFlight(uint32_t n) { if (n == 0u) { AssertionFailed("frames > 0", "0 frames in flight"); return *this; } desc_.framesInFlight = n; return *this; }
SwapchainBuilder& SwapchainBuilder::SetDepth(bool e) { desc_.enableDepth = e; return *this; }
SwapchainBuilder& SwapchainBuilder::AddDepthFormat(VkFormat f) {
    if (!depthFormatsSet_) { desc_.depthFormats.clear(); depthFormatsSet_ = true; }
    desc_.depthFormats.push_back(f); return *this;
}
SwapchainBuilder& SwapchainBuilder::AddUsage(VkImageUsageFlags u) { desc_.imageUsage |= u; return *this; }
SwapchainBuilder& SwapchainBuilder::SetCompositeAlpha(VkCompositeAlphaFlagBitsKHR a) { desc_.compositeAlpha = a; return *this; }
SwapchainBuilder& SwapchainBuilder::SetPreTransform(VkSurfaceTransformFlagBitsKHR t) { desc_.preTransform = t; return *this; }
SwapchainBuilder& SwapchainBuilder::SetClipped(bool c) { desc_.clipped = c; return *this; }
SwapchainBuilder& SwapchainBuilder::SetArrayLayers(uint32_t n) { if (n == 0u) { AssertionFailed("layers > 0", "a swapchain of 0 array layers"); return *this; } desc_.arrayLayers = n; return *this; }
SwapchainBuilder& SwapchainBuilder::AddFlags(VkSwapchainCreateFlagsKHR f) { desc_.flags |= f; return *this; }
SwapchainBuilder& SwapchainBuilder::AddQueueFamily(uint32_t i) {
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), i) != desc_.queueFamilies.end()) {
        AssertionFailed("unique queue family", "queue family " + std::to_string(i) + " named twice"); return *this; }
    desc_.queueFamilies.push_back(i); return *this;
}
SwapchainBuilder& SwapchainBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
SwapchainBuilder& SwapchainBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
} // namespace FRG::Presentation

// ---- Lesson 59: pools, command buffers, fences, semaphores, submissions ----------------------------
#include <Commands/Command.hpp>
#include <Sync/Sync.hpp>
namespace FRG::Commands
{
VkCommandPoolCreateInfo MakeCommandPoolCreateInfo(const CommandPoolDesc& d) noexcept {
    VkCommandPoolCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; i.pNext = LinkExtensionStructs(d.extensionStructs);
    i.flags = d.flags; i.queueFamilyIndex = d.queueFamily; return i;
}
VkCommandBufferAllocateInfo MakeCommandBufferAllocateInfo(VkCommandPool pool, VkCommandBufferLevel level, uint32_t count) noexcept {
    VkCommandBufferAllocateInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; i.commandPool = pool; i.level = level; i.commandBufferCount = count; return i;
}
VkCommandBufferBeginInfo MakeCommandBufferBeginInfo(VkCommandBufferUsageFlags usage, const VkCommandBufferInheritanceInfo* inheritance) noexcept {
    VkCommandBufferBeginInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; i.flags = usage; i.pInheritanceInfo = inheritance; return i;
}
namespace {
void SetBit(VkCommandPoolCreateFlags& flags, VkCommandPoolCreateFlagBits bit, bool on) { if (on) flags |= bit; else flags &= ~VkCommandPoolCreateFlags(bit); }
}
CommandPoolBuilder& CommandPoolBuilder::SetQueueFamily(uint32_t i) { desc_.queueFamily = i; return *this; }
CommandPoolBuilder& CommandPoolBuilder::SetResettable(bool on) { SetBit(desc_.flags, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, on); return *this; }
CommandPoolBuilder& CommandPoolBuilder::SetTransient(bool on) { SetBit(desc_.flags, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT, on); return *this; }
CommandPoolBuilder& CommandPoolBuilder::SetProtected(bool on) { SetBit(desc_.flags, VK_COMMAND_POOL_CREATE_PROTECTED_BIT, on); return *this; }
CommandPoolBuilder& CommandPoolBuilder::AddFlags(VkCommandPoolCreateFlags f) { desc_.flags |= f; return *this; }
CommandPoolBuilder& CommandPoolBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
CommandPoolBuilder& CommandPoolBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
} // namespace FRG::Commands
namespace FRG::Sync
{
VkFenceCreateInfo MakeFenceCreateInfo(const FenceDesc& d) noexcept {
    VkFenceCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO; i.pNext = LinkExtensionStructs(d.extensionStructs);
    i.flags = d.signalled ? VkFenceCreateFlags(VK_FENCE_CREATE_SIGNALED_BIT) : VkFenceCreateFlags(0u); return i;
}
VkSemaphoreCreateInfo MakeSemaphoreCreateInfo(const SemaphoreDesc& d, VkSemaphoreTypeCreateInfo& type) noexcept {
    VkSemaphoreCreateInfo i{}; i.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    void* rest = LinkExtensionStructs(d.extensionStructs);
    if (d.timeline) {
        type = VkSemaphoreTypeCreateInfo{}; type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = d.initialValue; type.pNext = rest; i.pNext = &type;
    } else i.pNext = rest;
    return i;
}
FenceBuilder& FenceBuilder::SetSignalled(bool s) { desc_.signalled = s; return *this; }
FenceBuilder& FenceBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
FenceBuilder& FenceBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
SemaphoreBuilder& SemaphoreBuilder::SetTimeline(uint64_t v) { desc_.timeline = true; desc_.initialValue = v; return *this; }
SemaphoreBuilder& SemaphoreBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
SemaphoreBuilder& SemaphoreBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }
VkSubmitInfo2 MakeSubmitInfo(const SubmitDesc& d) noexcept {
    VkSubmitInfo2 i{}; i.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; i.pNext = LinkExtensionStructs(d.extensionStructs); i.flags = d.flags;
    i.waitSemaphoreInfoCount = uint32_t(d.waits.size()); i.pWaitSemaphoreInfos = d.waits.data();
    i.commandBufferInfoCount = uint32_t(d.commandBuffers.size()); i.pCommandBufferInfos = d.commandBuffers.data();
    i.signalSemaphoreInfoCount = uint32_t(d.signals.size()); i.pSignalSemaphoreInfos = d.signals.data();
    return i;
}
SubmitBuilder& SubmitBuilder::AddWait(VkSemaphore s, VkPipelineStageFlags2 stages, uint64_t value) {
    for (const auto& w : desc_.waits)
        if (w.semaphore == s) { AssertionFailed("wait once per semaphore", "a submission waits on the same semaphore twice"); return *this; }
    VkSemaphoreSubmitInfo w{}; w.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; w.semaphore = s; w.stageMask = stages; w.value = value;
    desc_.waits.push_back(w); return *this;
}
SubmitBuilder& SubmitBuilder::AddCommandBuffer(VkCommandBuffer c) {
    VkCommandBufferSubmitInfo b{}; b.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO; b.commandBuffer = c; desc_.commandBuffers.push_back(b); return *this;
}
SubmitBuilder& SubmitBuilder::AddSignal(VkSemaphore s, VkPipelineStageFlags2 stages, uint64_t value) {
    VkSemaphoreSubmitInfo w{}; w.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; w.semaphore = s; w.stageMask = stages; w.value = value;
    desc_.signals.push_back(w); return *this;
}
SubmitBuilder& SubmitBuilder::AddFlags(VkSubmitFlags f) { desc_.flags |= f; return *this; }
SubmitBuilder& SubmitBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }
} // namespace FRG::Sync
// ---- Lesson 134: PathTracer ----------------------------------------------------------
// Path tracer scaffolding: a camera, a bounce loop, the furnace's exact answer, and the plan of a frame.
#include <PathTracing/PathTracer.hpp>

#include <algorithm>
#include <cmath>
#include <span>

namespace FRG::PathTracing
{

namespace
{
Vec3 Add(Vec3 a, Vec3 b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
Vec3 Scale(Vec3 a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
Vec3 Multiply(Vec3 a, Vec3 b) { return {a[0] * b[0], a[1] * b[1], a[2] * b[2]}; }
Vec3 Cross(Vec3 a, Vec3 b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 Normalize(Vec3 a) { return Scale(a, 1.0f / std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])); }
} // namespace

Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY) noexcept
{
    const Vec3 right = Normalize(Cross(camera.forward, camera.up));
    const Vec3 trueUp = Cross(right, camera.forward);                  // at right angles to both, whatever up was
    const float t = std::tan(camera.verticalFovDegrees * 3.14159265358979f / 360.0f);   // tan of half the field
    const float u = (2.0f * (float(x) + jitterX) / float(extent.width) - 1.0f) * t * float(extent.width) / float(extent.height);
    const float v = (1.0f - 2.0f * (float(y) + jitterY) / float(extent.height)) * t;     // row 0 at the top
    return {camera.position, Normalize(Add(camera.forward, Add(Scale(right, u), Scale(trueUp, v))))};
}

Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces) noexcept
{
    Vec3 throughput{1.0f, 1.0f, 1.0f}, radiance{0.0f, 0.0f, 0.0f};
    const size_t count = std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);
    for (size_t i = 0; i < count; ++i)
    {
        if (!steps[i].hit)
        {
            radiance = Add(radiance, Multiply(throughput, sky));        // the path escapes: the sky, and it is over
            break;
        }
        radiance = Add(radiance, Multiply(throughput, steps[i].emission));
        throughput = Multiply(throughput, steps[i].albedo);
    }
    return radiance;
}

Vec3 FurnaceRadiance(Vec3 emission, Vec3 albedo, uint32_t maxBounces) noexcept
{
    Vec3 r{};
    const float steps = float(maxBounces) + 1.0f;                        // in float: maxBounces + 1u would wrap at 2^32 - 1
    for (int k = 0; k < 3; ++k)
        r[k] = albedo[k] == 1.0f ? emission[k] * steps
                                 : emission[k] * (1.0f - std::pow(albedo[k], steps)) / (1.0f - albedo[k]);
    return r;
}

PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local) noexcept
{
    PathTracerPlan plan;
    plan.extent = extent;
    plan.samplesPerPixel = samplesPerPixel;
    plan.maxBounces = maxBounces;
    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);
    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;
    plan.groups = DispatchFor({extent.width, extent.height, 1u}, local);
    return plan;
}

} // namespace FRG::PathTracing
#include <PathTracing/Accumulation.hpp>
namespace FRG::PathTracing
{
bool AccumulationStillValid(const AccumulationKey& a, const AccumulationKey& b) noexcept {
    return a.viewProjection == b.viewProjection && a.sceneVersion == b.sceneVersion && a.extent.width == b.extent.width &&
           a.extent.height == b.extent.height && a.maxBounces == b.maxBounces;
}
AccumulationStep NextAccumulationFrame(AccumulationState& s, const AccumulationKey& now, uint32_t spp) noexcept {
    AccumulationStep step;
    step.reset = s.frames == 0u || !AccumulationStillValid(s.key, now);
    if (step.reset) { s.frames = 0u; s.samples = 0u; s.key = now; }
    step.frame = s.frames;
    step.weight = float(double(spp) / double(s.samples + spp));
    s.frames += 1u; s.samples += spp;
    return step;
}
Vec3 Accumulate(Vec3 a, Vec3 x, float w) noexcept { return {a[0] + (x[0] - a[0]) * w, a[1] + (x[1] - a[1]) * w, a[2] + (x[2] - a[2]) * w}; }
double ExpectedNoise(double sigma, uint32_t spp, uint64_t frames) noexcept {
    if (frames == 0u || spp == 0u) return std::numeric_limits<double>::infinity();
    return sigma / std::sqrt(double(frames) * double(spp));
}
uint64_t FramesToReach(double sigma, uint32_t spp, double target) noexcept {
    const double r = (sigma / target) * (sigma / target) / double(spp);
    uint64_t n = r <= 1.0 ? 1u : uint64_t(std::ceil(r));
    while (n > 1u && ExpectedNoise(sigma, spp, n - 1u) <= target * (1.0 + 1e-12)) --n;
    return n;
}
double MovingAverageNoiseFloor(double sigma, double alpha) noexcept { return sigma * std::sqrt(alpha / (2.0 - alpha)); }
} // namespace FRG::PathTracing
#include <PathTracing/Random.hpp>
#include <algorithm>
namespace FRG::PathTracing
{
uint32_t PcgHash(uint32_t input) noexcept {
    const uint32_t state = input * 747796405u + 2891336453u;
    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
uint32_t NextUint(Rng& rng) noexcept {
    rng.state = rng.state * 747796405u + 2891336453u;
    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;
    return (word >> 22u) ^ word;
}
float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 8u) * (1.0f / 16777216.0f); }
float NextFloat(Rng& rng) noexcept { return ToUnitFloat(NextUint(rng)); }
Rng PixelRng(uint32_t x, uint32_t y, uint32_t width, uint32_t frame) noexcept { return Rng{PcgHash((y * width + x) ^ PcgHash(frame))}; }
uint64_t CountRepeatedSeeds(std::span<const uint32_t> seeds) {
    std::vector<uint32_t> s(seeds.begin(), seeds.end());
    std::sort(s.begin(), s.end());
    uint64_t repeated = 0;
    for (size_t i = 1; i < s.size(); ++i) repeated += s[i] == s[i - 1];
    return repeated;
}
} // namespace FRG::PathTracing
#include <PathTracing/LowDiscrepancy.hpp>   // ---- Lesson 144: LowDiscrepancy (a heading on the include line: no line moves)
#include <set>
namespace FRG::PathTracing
{
uint32_t ReverseBits(uint32_t x) noexcept {
    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1); x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);
    x = ((x >> 4) & 0x0F0F0F0Fu) | ((x & 0x0F0F0F0Fu) << 4); x = ((x >> 8) & 0x00FF00FFu) | ((x & 0x00FF00FFu) << 8);
    return (x >> 16) | (x << 16);
}
uint32_t SobolDimension0(uint32_t i) noexcept { return ReverseBits(i); }
uint32_t SobolDimension1(uint32_t i) noexcept {
    uint32_t r = 0u, v = 1u << 31;
    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;
    return r;
}
uint32_t OwenScramble(uint32_t x, uint32_t seed) noexcept {
    x = ReverseBits(x);
    x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u;
    return ReverseBits(x);
}
Point2 ScrambledSobol(uint32_t i, uint32_t sx, uint32_t sy) noexcept {
    return {ToUnitFloat(OwenScramble(SobolDimension0(i), sx)), ToUnitFloat(OwenScramble(SobolDimension1(i), sy))};
}
bool IsStratified(std::span<const Point2> points) {
    const size_t n = points.size();
    if (n == 0 || (n & (n - 1)) != 0) return false;
    uint32_t k = 0; while ((size_t(1) << k) < n) ++k;
    for (uint32_t a = 0; a <= k; ++a) {
        std::set<uint64_t> cells;
        for (const Point2& p : points) {
            const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << (k - a)));
            cells.insert(cx << 32 | cy);
        }
        if (cells.size() != n) return false;
    }
    return true;
}
} // namespace FRG::PathTracing
#include <PathTracing/Reservoir.hpp>   // ---- Lesson 145: Reservoir (a heading on the include line: no line moves)
namespace FRG::PathTracing
{
bool UpdateReservoir(Reservoir& r, uint32_t candidate, float weight, float targetPdf, float u) noexcept {
    r.weightSum += weight; r.count += 1u;
    if (u * r.weightSum < weight) { r.sample = candidate; r.targetPdf = targetPdf; return true; }
    return false;
}
void FinalizeReservoir(Reservoir& r) noexcept {
    r.contributionWeight = (r.count == 0u || r.targetPdf <= 0.0f) ? 0.0f : r.weightSum / (float(r.count) * r.targetPdf);
}
bool CombineReservoirs(Reservoir& into, const Reservoir& other, float targetPdfHere, float u) noexcept {
    const uint32_t before = into.count;
    const bool kept = UpdateReservoir(into, other.sample, targetPdfHere * other.contributionWeight * float(other.count), targetPdfHere, u);
    into.count = before + other.count;
    return kept;
}
GpuReservoir ToGpu(const Reservoir& r) noexcept { return {r.sample, r.weightSum, r.count, r.contributionWeight}; }
ReservoirPlan PlanReservoirBuffers(VkExtent2D e) noexcept {
    ReservoirPlan p; p.bytesPerBuffer = uint64_t(e.width) * e.height * sizeof(GpuReservoir); p.totalBytes = p.bytesPerBuffer * p.buffers; return p;
}
} // namespace FRG::PathTracing
#include <PathTracing/ReservoirValidation.hpp>
namespace FRG::PathTracing
{
ReservoirHealth ValidateReservoirs(std::span<const GpuReservoir> rs, uint32_t lightCount, uint32_t cap) {
    ReservoirHealth h;
    for (size_t i = 0; i < rs.size(); ++i) {
        const GpuReservoir& r = rs[i]; bool bad = false;
        if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)) { ++h.notFinite; bad = true; }
        if (r.contributionWeight < 0.0f || r.weightSum < 0.0f) { ++h.negative; bad = true; }
        if (r.contributionWeight > 0.0f && r.sample >= lightCount) { ++h.lightOutOfRange; bad = true; }
        if (r.count > cap) { ++h.countOverCap; bad = true; }
        if (r.contributionWeight > 0.0f && r.count == 0u) { ++h.weightWithoutCount; bad = true; }
        if (bad) { if (h.bad == 0u) h.firstBad = i; ++h.bad; }
        ++h.checked;
    }
    return h;
}
BiasEstimate EstimateBias(std::span<const double> v, double exact, double threshold) {
    BiasEstimate e; e.renders = uint32_t(v.size());
    if (v.empty()) { e.standardError = std::numeric_limits<double>::infinity(); return e; }
    double s = 0; for (double x : v) s += x; e.mean = s / double(v.size()); e.bias = e.mean - exact;
    if (v.size() < 2) { e.standardError = std::numeric_limits<double>::infinity(); return e; }
    double q = 0; for (double x : v) q += (x - e.mean) * (x - e.mean);
    e.standardError = std::sqrt(q / double(v.size() - 1)) / std::sqrt(double(v.size()));
    const double tiny = 1e-12 * std::max(1.0, std::fabs(e.mean));
    if (e.standardError <= tiny) e.z = std::fabs(e.bias) <= tiny ? 0.0 : std::numeric_limits<double>::infinity() * (e.bias > 0 ? 1 : -1);
    else e.z = e.bias / e.standardError;
    e.significant = std::fabs(e.z) > threshold;
    return e;
}
uint32_t RendersToDetect(double bias, double spread, double threshold) noexcept {
    if (bias == 0.0) return UINT32_MAX;
    const double x = (threshold * spread / std::fabs(bias)) * (threshold * spread / std::fabs(bias));
    if (x >= 4294967295.0) return UINT32_MAX;
    uint32_t n = uint32_t(std::ceil(x));
    while (n > 2u && double(n - 1u) >= x * (1.0 - 1e-12)) --n;
    return std::max(n, 2u);
}
} // namespace FRG::PathTracing
#include <PathTracing/Denoiser.hpp>
namespace FRG::PathTracing
{
uint32_t ATrousStepWidth(uint32_t iteration) noexcept { return 1u << iteration; }
float ATrousWeight(int dx, int dy) noexcept {
    if (dx < -2 || dx > 2 || dy < -2 || dy > 2) return 0.0f;
    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];
}
float DepthWeight(float zp, float zq, float gradient, float distance, float sigma) noexcept {
    return std::exp(-std::fabs(zp - zq) / (sigma * std::max(std::fabs(gradient) * distance, 1e-4f)));
}
float NormalWeight(Vec3 a, Vec3 b, float sigma) noexcept {
    return std::pow(std::max(0.0f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2]), sigma);
}
void ATrousIteration(std::span<const float> in, std::span<float> out, uint32_t w, uint32_t h, uint32_t iteration, const DenoiserGuides* g) noexcept {
    const int step = int(ATrousStepWidth(iteration));
    for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x) {
        const size_t p = size_t(y) * w + x; float sum = 0.0f, weights = 0.0f;
        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {
            const int qx = int(x) + dx * step, qy = int(y) + dy * step;
            if (qx < 0 || qy < 0 || qx >= int(w) || qy >= int(h)) continue;
            const size_t q = size_t(qy) * w + size_t(qx);
            float wt = ATrousWeight(dx, dy);
            if (g) wt *= DepthWeight(g->depth[p], g->depth[q], g->depthGradient[p], std::sqrt(float(dx * dx + dy * dy)) * float(step), g->sigmaDepth)
                       * NormalWeight(g->normal[p], g->normal[q], g->sigmaNormal);
            sum += wt * in[q]; weights += wt;
        }
        out[p] = sum / weights;
    }
}
DenoiserPlan PlanDenoiser(VkExtent2D e, uint32_t iterations) noexcept {
    DenoiserPlan d; d.extent = e; d.iterations = std::min(iterations, 8u);
    for (uint32_t i = 0; i < d.iterations; ++i) d.stepWidths[i] = ATrousStepWidth(i);
    const uint64_t px = uint64_t(e.width) * e.height;
    d.pingPongBytes = px * 16u; d.historyBytes = px * 8u; d.momentsBytes = px * 8u; d.historyLengthBytes = px * 2u; d.guideBytes = px * 8u;
    d.totalBytes = d.pingPongBytes + d.historyBytes + d.momentsBytes + d.historyLengthBytes + d.guideBytes;
    return d;
}
} // namespace FRG::PathTracing

// =====================================================================================================================
// THE OBJECT LAYER — added 28 September. Until then the reference engine implemented only what the tests called, and the
// tests never created a Vulkan object; the first reference app (Lesson 134) found every one of these missing. Each follows
// its header's "What must hold" and "What to log".
// =====================================================================================================================
#include <list>
#include <mutex>
namespace FRG::Devices
{
// ---- Lesson 10: the instance ----------------------------------------------------------------------------------------
FRG_LOG_CATEGORY_FILE(Instance)

namespace {
MessageSeverity ToSeverity(VkDebugUtilsMessageSeverityFlagBitsEXT s) noexcept {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Error;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return MessageSeverity::Warning;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) return MessageSeverity::Info;
    return MessageSeverity::Verbose;
}
VKAPI_ATTR VkBool32 VKAPI_CALL MessengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                                 const VkDebugUtilsMessengerCallbackDataEXT* data, void* user) {
    const char* message = data && data->pMessage ? data->pMessage : "";
    if (user) (*static_cast<DebugCallback*>(user))(ToSeverity(severity), message);
    else LogValidationMessage(LogLevelFor(ToSeverity(severity)), message);
    return VK_FALSE;
}
} // namespace

void Instance::InstanceDeleter::operator()(VkInstance h) const noexcept { if (h) vkDestroyInstance(h, nullptr); }
void Instance::MessengerDeleter::operator()(VkDebugUtilsMessengerEXT h) const noexcept {
    if (!h || !owner) return;
    if (auto f = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(owner, "vkDestroyDebugUtilsMessengerEXT"))) f(owner, h, nullptr);
}
VkInstance Instance::Handle() const noexcept { return instance_.Get(); }
ApiVersion Instance::NegotiatedVersion() const noexcept { return negotiatedVersion_; }
bool Instance::HasExtension(const std::string& name) const noexcept {
    return std::find(enabledExtensions_.begin(), enabledExtensions_.end(), name) != enabledExtensions_.end();
}
std::vector<VkPhysicalDevice> Instance::EnumeratePhysicalDevices() const {
    uint32_t n = 0; if (vkEnumeratePhysicalDevices(instance_.Get(), &n, nullptr) != VK_SUCCESS) return {};
    std::vector<VkPhysicalDevice> d(n); if (vkEnumeratePhysicalDevices(instance_.Get(), &n, d.data()) < 0) return {}; d.resize(n); return d;
}

Result<Instance> Instance::Create(const InstanceDesc& desc) {
    auto fail = [](Error e) { LogError() << LogCategory() << e << End(); return e; };
    // The loader's version, negotiated against what was asked for.
    uint32_t loaderPacked = VK_API_VERSION_1_0;
    if (auto f = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(vkGetInstanceProcAddr(nullptr, "vkEnumerateInstanceVersion"))) f(&loaderPacked);
    const ApiVersion loader = ApiVersion::FromPacked(loaderPacked).WithoutPatch();
    const ApiVersion negotiated = desc.desiredApiVersion.WithoutPatch() < loader ? desc.desiredApiVersion.WithoutPatch() : loader;
    if (desc.desiredApiVersion.WithoutPatch() < desc.minimumApiVersion.WithoutPatch())   // the caller's own two disagree
        return fail(Error(ErrorCode::InvalidArgument, "the desired Vulkan " + std::to_string(desc.desiredApiVersion.Major()) + "." + std::to_string(desc.desiredApiVersion.Minor())
                          + " is below the minimum " + std::to_string(desc.minimumApiVersion.Major()) + "." + std::to_string(desc.minimumApiVersion.Minor())));
    if (negotiated < desc.minimumApiVersion.WithoutPatch())
        return fail(Error(ErrorCode::LoaderTooOld, "the loader offers Vulkan " + std::to_string(loader.Major()) + "." + std::to_string(loader.Minor()) +
                          "; at least " + std::to_string(desc.minimumApiVersion.Major()) + "." + std::to_string(desc.minimumApiVersion.Minor()) + " is required"));
    // Extensions and layers: validation adds its layer and the debug-utils extension, both optional — an app still runs without them.
    std::vector<std::string> optExt = desc.optionalExtensions, optLayers = desc.optionalLayers;
    if (desc.enableValidation) { optLayers.push_back("VK_LAYER_KHRONOS_validation"); optExt.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); }
    const ExtensionPlan lay = PlanLayers(EnumerateInstanceLayers(), desc.requiredLayers, optLayers);
    std::vector<std::string> offered = EnumerateInstanceExtensions();        // and what each layer to be enabled offers
    for (const auto& l : lay.enable) for (auto& e : EnumerateInstanceExtensions(l.c_str())) offered.push_back(std::move(e));
    const ExtensionPlan ext = PlanExtensions(offered, desc.requiredExtensions, optExt);
    // A missing layer first: its own extensions are missing too, and the layer is what to name.
    if (!lay.missingRequired.empty()) {
        std::string all; for (const auto& m : lay.missingRequired) all += (all.empty() ? "" : ", ") + m;
        return fail(Error(ErrorCode::LayerMissing, "required layers missing: " + all));
    }
    if (!ext.missingRequired.empty()) {
        std::string all; for (const auto& m : ext.missingRequired) all += (all.empty() ? "" : ", ") + m;
        return fail(Error(ErrorCode::ExtensionMissing, "required instance extensions missing: " + all));
    }
    std::vector<const char*> extNames, layerNames;
    for (const auto& e : ext.enable) extNames.push_back(e.c_str());
    for (const auto& l : lay.enable) layerNames.push_back(l.c_str());
    VkApplicationInfo app{}; app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName = desc.applicationName.c_str(); app.applicationVersion = desc.applicationVersion;
    app.pEngineName = desc.engineName.c_str(); app.engineVersion = desc.engineVersion; app.apiVersion = negotiated.Packed();
    VkInstanceCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.flags = desc.flags; ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = uint32_t(extNames.size()); ci.ppEnabledExtensionNames = extNames.data();
    ci.enabledLayerCount = uint32_t(layerNames.size()); ci.ppEnabledLayerNames = layerNames.data();
    Instance out;
    // Validating: the callback onto the heap now, and a messenger's create info chained into this call too. What happens inside
    // vkCreateInstance and vkDestroyInstance is reported only through it: the persistent messenger does not exist yet at creation,
    // and is already gone at destruction - where a device never destroyed is reported (found 28 September, by a mutation run).
    const bool planUtils = std::find(ext.enable.begin(), ext.enable.end(), VK_EXT_DEBUG_UTILS_EXTENSION_NAME) != ext.enable.end();
    const bool planLayer = std::find(lay.enable.begin(), lay.enable.end(), "VK_LAYER_KHRONOS_validation") != lay.enable.end();
    const bool validating = desc.enableValidation && planUtils && planLayer;
    void* user = nullptr;
    if (validating && desc.debugCallback) { out.callback_ = std::make_unique<DebugCallback>(desc.debugCallback); user = out.callback_.get(); }
    VkDebugUtilsMessengerCreateInfoEXT mi{}; mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = desc.messageSeverities;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    mi.pfnUserCallback = MessengerCallback; mi.pUserData = user;
    // The caller's structures in order (Lesson 06's LinkExtensionStructs), then the messenger's when validating. A
    // messenger of the caller's own is no reason to leave it out: Vulkan allows several, and each hears everything.
    ci.pNext = LinkExtensionStructs(desc.extensionStructs, validating ? static_cast<void*>(&mi) : nullptr);
    VkInstance handle = VK_NULL_HANDLE;
    const VkResult r = vkCreateInstance(&ci, nullptr, &handle);
    if (r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateInstance", r));
    out.instance_.Reset(handle);
    out.negotiatedVersion_ = negotiated;
    out.enabledExtensions_ = ext.enable;
    // The persistent messenger, for everything between creation and destruction; the same create info, unchained.
    if (validating) {
        mi.pNext = nullptr;
        auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(handle, "vkCreateDebugUtilsMessengerEXT"));
        VkDebugUtilsMessengerEXT m = VK_NULL_HANDLE;
        if (!create) return fail(Error(ErrorCode::VulkanCallFailed, "vkGetInstanceProcAddr(vkCreateDebugUtilsMessengerEXT)"));
        const VkResult mr = create(handle, &mi, nullptr, &m);
        if (mr < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", mr));
        out.messenger_ = UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(m, MessengerDeleter{handle});
    }
    LogInfo() << LogCategory() << "Instance created: Vulkan " << negotiated.Major() << "." << negotiated.Minor() << ", "
              << uint64_t(ext.enable.size()) << (ext.enable.size() == 1 ? " extension" : " extensions") << ", validation " << (validating ? "on" : "off") << End();
    return out;
}
Result<Instance> InstanceBuilder::Build() const { return Instance::Create(desc_); }
} // namespace FRG::Devices

namespace FRG::Devices
{
// ---- Lesson 10: what the loader offers ------------------------------------------------------------------------------
std::vector<std::string> EnumerateInstanceExtensions(const char* layerName) {
    uint32_t n = 0; if (vkEnumerateInstanceExtensionProperties(layerName, &n, nullptr) != VK_SUCCESS) return {};
    std::vector<VkExtensionProperties> p(n); if (vkEnumerateInstanceExtensionProperties(layerName, &n, p.data()) < 0) return {};
    std::vector<std::string> names; for (uint32_t i = 0; i < n; ++i) names.emplace_back(p[i].extensionName); return names;
}
std::vector<std::string> EnumerateInstanceLayers() {
    uint32_t n = 0; if (vkEnumerateInstanceLayerProperties(&n, nullptr) != VK_SUCCESS) return {};
    std::vector<VkLayerProperties> p(n); if (vkEnumerateInstanceLayerProperties(&n, p.data()) < 0) return {};
    std::vector<std::string> names; for (uint32_t i = 0; i < n; ++i) names.emplace_back(p[i].layerName); return names;
}
} // namespace FRG::Devices

namespace FRG::Devices
{
// ---- Lesson 10: the physical device and the device ------------------------------------------------------------------
DeviceDescription DescribePhysicalDevice(VkPhysicalDevice device, VkSurfaceKHR surface) {
    DeviceDescription d; d.handle = device;
    VkPhysicalDeviceSubgroupProperties sub{}; sub.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
    VkPhysicalDeviceProperties2 p2{}; p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &sub;
    vkGetPhysicalDeviceProperties2(device, &p2);
    const VkPhysicalDeviceProperties& p = p2.properties;
    d.name = p.deviceName;
    d.type = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? DeviceType::DiscreteGpu : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? DeviceType::IntegratedGpu
           : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU ? DeviceType::VirtualGpu : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? DeviceType::Cpu : DeviceType::Other;
    d.apiVersion = ApiVersion::FromPacked(p.apiVersion);
    d.subgroupSize = sub.subgroupSize;
    d.subgroupOps = SubgroupOps::FromMask(sub.supportedOperations);
    VkPhysicalDeviceMemoryProperties mem{}; vkGetPhysicalDeviceMemoryProperties(device, &mem);
    for (uint32_t i = 0; i < mem.memoryHeapCount; ++i) if (mem.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) d.deviceLocalBytes += mem.memoryHeaps[i].size;
    uint32_t n = 0; if (vkEnumerateDeviceExtensionProperties(device, nullptr, &n, nullptr) != VK_SUCCESS) n = 0;
    std::vector<VkExtensionProperties> ext(n); if (n && vkEnumerateDeviceExtensionProperties(device, nullptr, &n, ext.data()) < 0) n = 0;
    for (uint32_t i = 0; i < n; ++i) d.extensions.emplace_back(ext[i].extensionName);
    uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(device, &qn, nullptr);
    std::vector<VkQueueFamilyProperties> q(qn); vkGetPhysicalDeviceQueueFamilyProperties(device, &qn, q.data());
    for (uint32_t i = 0; i < qn; ++i) {
        QueueFamilyDescription f;
        f.graphics = q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT; f.compute = q[i].queueFlags & VK_QUEUE_COMPUTE_BIT;
        f.transfer = (q[i].queueFlags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) != 0;   // graphics and compute imply transfer
        VkBool32 present = VK_FALSE;
        if (surface) vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);
        f.present = present == VK_TRUE; f.queueCount = q[i].queueCount;
        d.queueFamilies.push_back(f);
    }
    return d;
}

// ---- Lesson 15: naming an object, submitting to a queue -------------------------------------------------------------
void Device::SetObjectName(VkObjectType type, uint64_t handle, std::string_view name) const noexcept {
    if (name.empty() || !handle) return;
    const auto setName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(Handle(), "vkSetDebugUtilsObjectNameEXT"));
    if (!setName) return;                                    // no VK_EXT_debug_utils on the instance: nothing to name with
    const std::string terminated(name);                      // the name must end in a zero byte; a string_view need not
    VkDebugUtilsObjectNameInfoEXT info{}; info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType = type; info.objectHandle = handle; info.pObjectName = terminated.c_str();
    setName(Handle(), &info);
}
Result<void> Queue::Submit(const VkSubmitInfo2& submit, VkFence fence) const {
    FRG_CHECK(vkQueueSubmit2(handle_, 1, &submit, fence));
    return {};
}
// ---- Lesson 10: the device (continued) ------------------------------------------------------------------------------
Result<void> Queue::WaitIdle() const { FRG_CHECK(vkQueueWaitIdle(handle_)); return {}; }

void Device::DeviceDeleter::operator()(VkDevice h) const noexcept { if (h) vkDestroyDevice(h, nullptr); }
VkDevice Device::Handle() const noexcept { return device_.Get(); }
VkPhysicalDevice Device::PhysicalHandle() const noexcept { return physical_; }
const Queue& Device::GraphicsQueue() const noexcept { return graphicsQueue_; }
// Lesson 59: the compute queue, a queue of its own where Create made one, the graphics queue where it did not.
const Queue& Device::ComputeQueue() const noexcept { return computeQueue_.Handle() != VK_NULL_HANDLE ? computeQueue_ : graphicsQueue_; }
bool Device::HasAsyncComputeQueue() const noexcept { return computeQueue_.Handle() != VK_NULL_HANDLE; }
// Lesson 59: the queue create-infos, one per family (Create writes the same out: it is Lesson 10's).
std::vector<VkDeviceQueueCreateInfo> MakeQueueCreateInfos(const DeviceDesc& desc, std::optional<uint32_t> computeFamily) {
    VkDeviceQueueCreateInfo q{}; q.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    q.queueFamilyIndex = desc.queueFamilyIndex; q.queueCount = 1; q.pQueuePriorities = &desc.queuePriority;
    std::vector<VkDeviceQueueCreateInfo> out{q};
    if (computeFamily && *computeFamily != desc.queueFamilyIndex) { q.queueFamilyIndex = *computeFamily; out.push_back(q); }   // each family once (02802)
    return out;
}
const DeviceFeatures& Device::EnabledFeatures() const noexcept { return enabledFeatures_; }
const VkPhysicalDeviceProperties& Device::Properties() const noexcept { return properties_; }
Result<void> Device::WaitIdle() const { FRG_CHECK(vkDeviceWaitIdle(device_.Get())); return {}; }
Result<uint32_t> Device::FindMemoryType(uint32_t typeBits, VkMemoryPropertyFlags properties) const {
    VkPhysicalDeviceMemoryProperties mem{}; vkGetPhysicalDeviceMemoryProperties(physical_, &mem);
    for (uint32_t i = 0; i < mem.memoryTypeCount; ++i)
        if ((typeBits >> i & 1u) && (mem.memoryTypes[i].propertyFlags & properties) == properties) return i;
    char text[96];   // 75 characters at most
    std::snprintf(text, sizeof text, "no memory type allowed by typeBits 0x%x has the properties 0x%x", typeBits, properties);
    return Error(ErrorCode::NotSupported, text);
}
Result<VkFormat> Device::FindSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features) const {
    std::string tried;
    for (VkFormat f : candidates) {
        VkFormatProperties p{}; vkGetPhysicalDeviceFormatProperties(physical_, f, &p);
        const VkFormatFeatureFlags have = tiling == VK_IMAGE_TILING_LINEAR ? p.linearTilingFeatures : p.optimalTilingFeatures;
        if ((have & features) == features) return f;
        const std::string_view name = NameOf(f);
        tried += (tried.empty() ? "" : ", ") + (name.empty() ? "VkFormat " + std::to_string(int(f)) : std::string(name));
    }
    return Error(ErrorCode::NotSupported, "no candidate format supports the features asked for; tried " + tried);
}
Result<VkFormat> Device::FindSupportedDepthFormat() const {
    return FindSupportedFormat({VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT}, VK_IMAGE_TILING_OPTIMAL,
                               VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}
VkSampleCountFlagBits Device::MaxUsableSampleCount() const noexcept {
    const VkSampleCountFlags both = properties_.limits.framebufferColorSampleCounts & properties_.limits.framebufferDepthSampleCounts;
    for (VkSampleCountFlagBits s : {VK_SAMPLE_COUNT_64_BIT, VK_SAMPLE_COUNT_32_BIT, VK_SAMPLE_COUNT_16_BIT, VK_SAMPLE_COUNT_8_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_2_BIT})
        if (both & s) return s;
    return VK_SAMPLE_COUNT_1_BIT;
}

Result<Device> Device::Create(const Instance& instance, const DeviceDesc& desc) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"Device"} << e << End(); return e; };
    (void)instance;
    VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(desc.physicalDevice, &props);
    const ApiVersion version = ApiVersion::FromPacked(props.apiVersion);
    const DeviceFeatures& want = desc.features;
    // What the device supports, to refuse a feature it lacks rather than let vkCreateDevice fail vaguely.
    // Each structure only where the device's version knows it (Lesson 06's gates); one it does not know stays all false.
    const bool v11 = CanChainVulkan11Features(version), v12 = CanChainVulkan12Features(version), v13 = CanChainVulkan13Features(version);
    VkPhysicalDeviceVulkan11Features h11{}; h11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES;
    VkPhysicalDeviceVulkan12Features h12{}; h12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    VkPhysicalDeviceVulkan13Features h13{}; h13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    FeatureChain query;
    if (v11) query.Add(reinterpret_cast<ChainNode*>(&h11));
    if (v12) query.Add(reinterpret_cast<ChainNode*>(&h12));
    if (v13) query.Add(reinterpret_cast<ChainNode*>(&h13));
    VkPhysicalDeviceFeatures2 have{}; have.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; have.pNext = query.Head();
    vkGetPhysicalDeviceFeatures2(desc.physicalDevice, &have);
    std::string lacking;
    auto need = [&](bool wanted, VkBool32 available, const char* name) { if (wanted && !available) lacking += (lacking.empty() ? "" : ", ") + std::string(name); };
    need(want.dynamicRendering, v13 && h13.dynamicRendering, "dynamicRendering"); need(want.synchronization2, v13 && h13.synchronization2, "synchronization2");
    need(want.shaderDemoteToHelperInvocation, v13 && h13.shaderDemoteToHelperInvocation, "shaderDemoteToHelperInvocation");
    need(want.timelineSemaphores, h12.timelineSemaphore, "timelineSemaphores"); need(want.bufferDeviceAddress, h12.bufferDeviceAddress, "bufferDeviceAddress");
    need(want.shaderFloat16, h12.shaderFloat16, "shaderFloat16"); need(want.multiview, h11.multiview, "multiview");
    need(want.descriptorIndexing, h12.descriptorIndexing && h12.runtimeDescriptorArray && h12.descriptorBindingPartiallyBound && h12.descriptorBindingSampledImageUpdateAfterBind
                                  && h12.descriptorBindingUpdateUnusedWhilePending && h12.descriptorBindingVariableDescriptorCount && h12.shaderSampledImageArrayNonUniformIndexing, "descriptorIndexing");
    need(want.viewportIndexFromVertex, h12.shaderOutputViewportIndex && h12.shaderOutputLayer, "viewportIndexFromVertex");
    // Lesson 23: Vulkan 1.0's features, in their own structure.
    const VkPhysicalDeviceFeatures& h10 = have.features;
    need(want.fillModeNonSolid, h10.fillModeNonSolid, "fillModeNonSolid"); need(want.wideLines, h10.wideLines, "wideLines");
    need(want.largePoints, h10.largePoints, "largePoints");
    need(want.depthClamp, h10.depthClamp, "depthClamp"); need(want.shaderClipDistance, h10.shaderClipDistance, "shaderClipDistance");
    need(want.shaderCullDistance, h10.shaderCullDistance, "shaderCullDistance");
    need(want.depthBiasClamp, h10.depthBiasClamp, "depthBiasClamp");                       // Lesson 25
    need(want.samplerAnisotropy, h10.samplerAnisotropy, "samplerAnisotropy");              // Lesson 26
    need(want.imageCubeArray, h10.imageCubeArray, "imageCubeArray");
    need(want.sampleRateShading, h10.sampleRateShading, "sampleRateShading");                // Lesson 45
    need(want.alphaToOne, h10.alphaToOne, "alphaToOne");
    if (!lacking.empty()) return fail(Error(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + lacking));
    // Only what was asked for, each structure only if something in it was, and only where the version has it.
    VkPhysicalDeviceVulkan11Features e11{}; e11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES; e11.multiview = want.multiview;
    VkPhysicalDeviceVulkan12Features e12{}; e12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    e12.timelineSemaphore = want.timelineSemaphores; e12.bufferDeviceAddress = want.bufferDeviceAddress; e12.shaderFloat16 = want.shaderFloat16;
    e12.shaderOutputViewportIndex = want.viewportIndexFromVertex; e12.shaderOutputLayer = want.viewportIndexFromVertex;
    if (want.descriptorIndexing) { e12.descriptorIndexing = e12.runtimeDescriptorArray = e12.descriptorBindingPartiallyBound = e12.descriptorBindingSampledImageUpdateAfterBind
                                     = e12.descriptorBindingUpdateUnusedWhilePending = e12.descriptorBindingVariableDescriptorCount = e12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE; }
    VkPhysicalDeviceVulkan13Features e13{}; e13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    e13.dynamicRendering = want.dynamicRendering; e13.synchronization2 = want.synchronization2;
    e13.shaderDemoteToHelperInvocation = want.shaderDemoteToHelperInvocation;   // glslang 15.4+ compiles discard to OpDemoteToHelperInvocation for SPIR-V 1.6
    VkPhysicalDeviceFeatures2 e10{}; e10.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    e10.features.fillModeNonSolid = want.fillModeNonSolid; e10.features.wideLines = want.wideLines; e10.features.largePoints = want.largePoints;
    e10.features.depthClamp = want.depthClamp; e10.features.shaderClipDistance = want.shaderClipDistance; e10.features.shaderCullDistance = want.shaderCullDistance;
    e10.features.depthBiasClamp = want.depthBiasClamp;
    e10.features.samplerAnisotropy = want.samplerAnisotropy;
    e10.features.imageCubeArray = want.imageCubeArray;
    e10.features.sampleRateShading = want.sampleRateShading;
    e10.features.alphaToOne = want.alphaToOne;
    // A caller's Vulkan 1.1, 1.2 or 1.3 feature structure is merged into the engine's own: after the header, those three are
    // nothing but VkBool32 fields, so each request is ORed in by position and checked against what the device offers.
    bool merged10 = false, merged11 = false, merged12 = false, merged13 = false; std::vector<void*> others;
    // [first, end) are the structure's VkBool32 fields: end is just past the last one, not sizeof, which counts padding.
    auto merge = [](void* into, const void* from, const void* have, size_t first, size_t end, const char* which, std::string& lack) {
        VkBool32* d = reinterpret_cast<VkBool32*>(static_cast<char*>(into) + first);
        const VkBool32* f = reinterpret_cast<const VkBool32*>(static_cast<const char*>(from) + first);
        const VkBool32* h = reinterpret_cast<const VkBool32*>(static_cast<const char*>(have) + first);
        for (size_t k = 0; k < (end - first) / sizeof(VkBool32); ++k) {
            if (!f[k]) continue;
            d[k] = VK_TRUE;
            if (!h[k]) lack += (lack.empty() ? "" : ", ") + std::string("feature ") + std::to_string(k) + " of " + which;
        }
    };
    for (void* x : desc.extensionStructs) {
        const VkStructureType t = static_cast<VkBaseOutStructure*>(x)->sType;
        // Lesson 23: a merged structure's own chain would be lost: refused.
        if ((t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES ||
             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) &&
            static_cast<VkBaseOutStructure*>(x)->pNext != nullptr)
            return fail(Error(ErrorCode::InvalidArgument, "a feature structure of yours (VK_STRUCTURE_TYPE " + std::to_string(int(t)) +
                              ") points at more structures through pNext; the engine merges it into its own, so they would never "
                              "reach the device: give each to AddExtensionStruct on its own"));
        if (t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) { const size_t f = offsetof(VkPhysicalDeviceFeatures2, features);
            merge(&e10, x, &have, f + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess), f + offsetof(VkPhysicalDeviceFeatures, inheritedQueries) + sizeof(VkBool32), "Vulkan 1.0 (0 is robustBufferAccess)", lacking); merged10 = true; }
        else if (t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES) { merge(&e11, x, &h11, offsetof(VkPhysicalDeviceVulkan11Features, storageBuffer16BitAccess), offsetof(VkPhysicalDeviceVulkan11Features, shaderDrawParameters) + sizeof(VkBool32), "Vulkan 1.1 (0 is storageBuffer16BitAccess)", lacking); merged11 = true; }
        else if (t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES) { merge(&e12, x, &h12, offsetof(VkPhysicalDeviceVulkan12Features, samplerMirrorClampToEdge), offsetof(VkPhysicalDeviceVulkan12Features, subgroupBroadcastDynamicId) + sizeof(VkBool32), "Vulkan 1.2 (0 is samplerMirrorClampToEdge)", lacking); merged12 = true; }
        else if (t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) {
            if (!v13) lacking += (lacking.empty() ? "" : ", ") + std::string("Vulkan 1.3 features on a Vulkan ") + std::to_string(version.Major()) + "." + std::to_string(version.Minor()) + " device";
            else { merge(&e13, x, &h13, offsetof(VkPhysicalDeviceVulkan13Features, robustImageAccess), offsetof(VkPhysicalDeviceVulkan13Features, maintenance4) + sizeof(VkBool32), "Vulkan 1.3 (0 is robustImageAccess)", lacking); merged13 = true; }
        }
        else others.push_back(x);
    }
    if (!lacking.empty()) return fail(Error(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + lacking));
    // A DeviceDesc filled by hand skips AppendExtensionStruct's checks, so the one that matters is repeated here.
    for (size_t i = 0; i < others.size(); ++i)
        for (size_t j = 0; j < i; ++j) {
            const VkStructureType t = static_cast<VkBaseOutStructure*>(others[i])->sType;
            if (others[i] == others[j] || (t == static_cast<VkBaseOutStructure*>(others[j])->sType && !MayRepeatInChain(t)))
                return fail(Error(ErrorCode::InvalidArgument, "desc.extensionStructs holds a structure of type VK_STRUCTURE_TYPE " + std::to_string(int(t))
                                  + " twice, and Vulkan allows that type only once"));
        }
    // The engine's own feature structures, each only if something in it was asked for: a FeatureChain, one of each type.
    FeatureChain chain;
    if (want.fillModeNonSolid || want.wideLines || want.largePoints || want.depthClamp || want.shaderClipDistance || want.shaderCullDistance || want.depthBiasClamp || want.samplerAnisotropy || want.imageCubeArray || want.sampleRateShading || want.alphaToOne || merged10)
        chain.Add(reinterpret_cast<ChainNode*>(&e10));
    if (v11 && (want.multiview || merged11)) chain.Add(reinterpret_cast<ChainNode*>(&e11));
    if (v12 && (want.timelineSemaphores || want.bufferDeviceAddress || want.shaderFloat16 || want.viewportIndexFromVertex || want.descriptorIndexing || merged12)) chain.Add(reinterpret_cast<ChainNode*>(&e12));
    if (v13 && (want.dynamicRendering || want.synchronization2 || want.shaderDemoteToHelperInvocation || merged13)) chain.Add(reinterpret_cast<ChainNode*>(&e13));
    // Extensions.
    uint32_t n = 0; if (vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &n, nullptr) != VK_SUCCESS) n = 0;
    std::vector<VkExtensionProperties> ext(n); if (n && vkEnumerateDeviceExtensionProperties(desc.physicalDevice, nullptr, &n, ext.data()) < 0) n = 0;
    std::vector<std::string> available; for (uint32_t i = 0; i < n; ++i) available.emplace_back(ext[i].extensionName);
    const ExtensionPlan plan = PlanExtensions(available, desc.requiredExtensions, desc.optionalExtensions);
    if (!plan.missingRequired.empty()) {
        std::string all; for (const auto& m : plan.missingRequired) all += (all.empty() ? "" : ", ") + m;
        return fail(Error(ErrorCode::ExtensionMissing, std::string(props.deviceName) + " lacks required extensions: " + all));
    }
    std::vector<const char*> names; for (const auto& e : plan.enable) names.push_back(e.c_str());
    // Lesson 59: with desc.asyncCompute, a second queue, for compute, of another family where the GPU has one. The choice
    // is FindSeparateComputeFamily's, written out: Create is Lesson 10's, and may not call a Lesson 59 function here.
    std::optional<uint32_t> computeFamily;
    if (desc.asyncCompute) {
        uint32_t fc = 0; vkGetPhysicalDeviceQueueFamilyProperties(desc.physicalDevice, &fc, nullptr);
        std::vector<VkQueueFamilyProperties> fp(fc); vkGetPhysicalDeviceQueueFamilyProperties(desc.physicalDevice, &fc, fp.data());
        for (const bool dedicated : {true, false})            // first a family without GRAPHICS, then any other with COMPUTE
            for (uint32_t i = 0; i < fc && !computeFamily; ++i)
                if (i != desc.queueFamilyIndex && (fp[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && !(dedicated && (fp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)))
                    computeFamily = i;
    }
    VkDeviceQueueCreateInfo qi{}; qi.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qi.queueFamilyIndex = desc.queueFamilyIndex; qi.queueCount = 1; qi.pQueuePriorities = &desc.queuePriority;
    VkDeviceCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    ci.pNext = LinkExtensionStructs(others, chain.Head());   // yours first, then the engine's: the chain is the tail
    ci.queueCreateInfoCount = 1; ci.pQueueCreateInfos = &qi;
    VkDeviceQueueCreateInfo both[2] = {qi, qi};               // Lesson 59: each family in one create-info at most (02802)
    if (computeFamily) { both[1].queueFamilyIndex = *computeFamily; ci.queueCreateInfoCount = 2; ci.pQueueCreateInfos = both; }
    ci.enabledExtensionCount = uint32_t(names.size()); ci.ppEnabledExtensionNames = names.data();
    VkDevice handle = VK_NULL_HANDLE;
    const VkResult r = vkCreateDevice(desc.physicalDevice, &ci, nullptr, &handle);
    if (r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDevice", r));
    Device out;
    out.device_.Reset(handle);
    out.physical_ = desc.physicalDevice;
    out.enabledFeatures_ = desc.features;
    if (v12) { out.enabledVulkan12_ = e12; out.enabledVulkan12_.pNext = nullptr; }   // Lesson 42: what BindlessTable reads
    out.enabledFeatures_.fillModeNonSolid = e10.features.fillModeNonSolid == VK_TRUE;   // a VkPhysicalDeviceFeatures2 of yours merged in too
    out.enabledFeatures_.wideLines = e10.features.wideLines == VK_TRUE;
    out.enabledFeatures_.largePoints = e10.features.largePoints == VK_TRUE;
    out.enabledFeatures_.depthClamp = e10.features.depthClamp == VK_TRUE;
    out.enabledFeatures_.shaderClipDistance = e10.features.shaderClipDistance == VK_TRUE;
    out.enabledFeatures_.shaderCullDistance = e10.features.shaderCullDistance == VK_TRUE;
    out.enabledFeatures_.depthBiasClamp = e10.features.depthBiasClamp == VK_TRUE;
    out.enabledFeatures_.samplerAnisotropy = e10.features.samplerAnisotropy == VK_TRUE;
    out.enabledFeatures_.imageCubeArray = e10.features.imageCubeArray == VK_TRUE;
    out.enabledFeatures_.sampleRateShading = e10.features.sampleRateShading == VK_TRUE;
    out.enabledFeatures_.alphaToOne = e10.features.alphaToOne == VK_TRUE;
    out.properties_ = props;
    VkQueue q = VK_NULL_HANDLE; vkGetDeviceQueue(handle, desc.queueFamilyIndex, 0, &q);
    out.graphicsQueue_ = Queue(q, desc.queueFamilyIndex);
    if (computeFamily) { VkQueue c = VK_NULL_HANDLE; vkGetDeviceQueue(handle, *computeFamily, 0, &c); out.computeQueue_ = Queue(c, *computeFamily); }
    LogInfo() << LogCategoryName{"Device"} << "Device created: " << props.deviceName << ", " << uint64_t(plan.enable.size())
              << (plan.enable.size() == 1 ? " extension" : " extensions") << ", queue family " << desc.queueFamilyIndex
              << (computeFamily ? ", compute queue family " + std::to_string(*computeFamily) : std::string()) << End();
    return out;
}

Result<Device> DeviceBuilder::Build(const Instance& instance) const {
    DeviceDesc desc = desc_;
    if (!physicalChosen_) {                                   // select with Lesson 06's functions: the best suitable, ties to the first
        std::vector<DeviceDescription> all;
        for (VkPhysicalDevice pd : instance.EnumeratePhysicalDevices()) all.push_back(DescribePhysicalDevice(pd, surface_));
        const std::optional<size_t> best = SelectBestDevice(all, requirements_);
        if (!best) {
            std::string reasons = all.empty() ? std::string("no GPU found\n") : DescribeRejections(all, requirements_);
            reasons.pop_back();
            Error e(ErrorCode::NoSuitableDevice, "no physical device meets the requirements:\n" + reasons);
            LogError() << LogCategoryName{"Device"} << e << End(); return e;
        }
        const DeviceDescription& chosen = all[*best];
        desc.physicalDevice = chosen.handle;
        if (!queueChosen_) desc.queueFamilyIndex = ScoreDevice(chosen, requirements_).queueFamily.value_or(0u);
        // The contract's Info line: which GPU, and why - on a machine with two, the first thing anyone asks.
        static const char* const kTypes[] = {"other", "integrated", "discrete", "virtual", "cpu"};
        LogInfo() << LogCategoryName{"Device"} << "Selected " << chosen.name << ": " << kTypes[int(chosen.type)] << ", Vulkan "
                  << chosen.apiVersion.Major() << "." << chosen.apiVersion.Minor() << ", queue family " << desc.queueFamilyIndex << End();
    } else if (!queueChosen_) {                               // a device given, its family still to find
        const DeviceVerdict v = ScoreDevice(DescribePhysicalDevice(desc.physicalDevice, surface_), requirements_);
        if (!v.suitable || !v.queueFamily) {
            Error e(ErrorCode::NoSuitableDevice, "the chosen physical device does not meet the requirements: " + v.rejectReason);
            LogError() << LogCategoryName{"Device"} << e << End(); return e;
        }
        desc.queueFamilyIndex = *v.queueFamily;
    }
    return Device::Create(instance, desc);
}
} // namespace FRG::Devices

namespace FRG::GpuMemory
{
// ---- Lessons 11, 15 and 26: memory, buffers, images ------------------------------------------------------------------
namespace {
// What each MemoryUsage prefers, best first: the first memory type found with all of a set's properties is taken.
std::vector<VkMemoryPropertyFlags> Preferences(MemoryUsage usage) {
    switch (usage) {
    case MemoryUsage::HostVisible: return {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
    case MemoryUsage::HostCached:  return {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
    default:                       return {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 0u};
    }
}
const char* NameOfUsage(MemoryUsage u) { return u == MemoryUsage::HostVisible ? "host visible" : u == MemoryUsage::HostCached ? "host cached" : "device local"; }
void NameObject(VkDevice device, VkObjectType type, uint64_t handle, const std::string& name) {
    if (name.empty()) return;
    if (auto f = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetDeviceProcAddr(device, "vkSetDebugUtilsObjectNameEXT"))) {
        VkDebugUtilsObjectNameInfoEXT info{}; info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
        info.objectType = type; info.objectHandle = handle; info.pObjectName = name.c_str(); f(device, &info);
    }
}
} // namespace

Result<MemoryAllocator> MemoryAllocator::Create(const Device& device, const AllocatorDesc& desc) {
    MemoryAllocator a; a.device_ = &device; a.desc_ = desc;
    LogInfo() << LogCategory() << "Memory allocator created: " << uint64_t(desc.blockSize >> 20) << " MiB blocks, device addresses "
              << ((desc.allocateFlags & VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT) ? "on" : "off") << End();
    return a;
}
MemoryAllocator::~MemoryAllocator() {
    if (!device_) return;
    for (Block& b : blocks_) if (b.memory) { if (b.mapped) vkUnmapMemory(device_->Handle(), b.memory); vkFreeMemory(device_->Handle(), b.memory, nullptr); }
}
MemoryAllocator::MemoryAllocator(MemoryAllocator&& o) noexcept : device_(o.device_), desc_(std::move(o.desc_)), blocks_(std::move(o.blocks_)) { o.blocks_.clear(); o.device_ = nullptr; }
MemoryAllocator& MemoryAllocator::operator=(MemoryAllocator&& o) noexcept {
    if (this != &o) {
        MemoryAllocator old(std::move(*this));           // takes this one's blocks; its destructor frees them at the end
        device_ = o.device_; desc_ = std::move(o.desc_); blocks_ = std::move(o.blocks_); o.blocks_.clear(); o.device_ = nullptr;
    }
    return *this;
}
Result<Allocation> MemoryAllocator::Allocate(VkDeviceSize size, VkDeviceSize alignment, uint32_t typeBits, MemoryUsage usage) {
    if (size == 0u) { AssertionFailed("size > 0", "an allocation of 0 bytes"); return Error(ErrorCode::InvalidArgument, "an allocation of 0 bytes"); }
    VkDeviceSize align = alignment ? alignment : 1u;
    std::optional<uint32_t> typeIndex;
    for (VkMemoryPropertyFlags want : Preferences(usage)) { auto t = device_->FindMemoryType(typeBits, want); if (t) { typeIndex = *t; break; } }
    if (!typeIndex) { Error e(ErrorCode::NotSupported, std::string("no memory type suits ") + NameOfUsage(usage)); LogError() << LogCategory() << e << End(); return e; }
    VkPhysicalDeviceMemoryProperties typeProps{}; vkGetPhysicalDeviceMemoryProperties(device_->PhysicalHandle(), &typeProps);
    {   // Lesson 16: allocations in host-visible, non-coherent memory start on an atom. Written out here, not as a call to
        // MappedAlignment (Lesson 16's), so that the lessons before 16 link against this reference.
        const VkMemoryPropertyFlags f = typeProps.memoryTypes[*typeIndex].propertyFlags;
        if ((f & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && !(f & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
            align = std::max(align, device_->Properties().limits.nonCoherentAtomSize);
    }
    auto carve = [&](uint32_t bi) -> std::optional<Allocation> {
        Block& b = blocks_[bi];
        const std::optional<VkDeviceSize> start = b.ranges.Take(size, align);   // aligning consumes bytes: Take counts them
        if (!start) return std::nullopt;
        ++b.liveCount;
        Allocation a; a.memory = b.memory; a.offset = *start; a.size = size; a.blockIndex = bi;
        a.mapped = b.mapped ? static_cast<char*>(b.mapped) + *start : nullptr;
        return a;
    };
    for (uint32_t bi = 0; bi < blocks_.size(); ++bi)
        if (blocks_[bi].memory && blocks_[bi].memoryTypeIndex == *typeIndex) if (auto a = carve(bi)) return *a;
    // A new block: the block size, or the allocation's own size if it is larger.
    const VkDeviceSize blockSize = std::max(desc_.blockSize, size);
    if (size > desc_.blockSize)
        LogWarning() << LogCategory() << "an allocation of " << uint64_t(size) << " bytes is larger than a block (" << uint64_t(desc_.blockSize)
                     << "): it gets a block of its own" << End();
    // Everything that can throw comes first: a bad_alloc after vkAllocateMemory would leave memory no one holds.
    // A slot TrimEmptyBlocks emptied is reused, so block indices already handed out stay valid.
    uint32_t slot = uint32_t(blocks_.size());
    for (uint32_t i = 0; i < blocks_.size(); ++i) if (!blocks_[i].memory) { slot = i; break; }
    if (slot == blocks_.size()) blocks_.reserve(blocks_.size() + 1u);
    Block b; b.size = blockSize; b.memoryTypeIndex = *typeIndex; b.ranges = FreeList(blockSize);
    VkMemoryAllocateFlagsInfo flags{};
    const VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(desc_, blockSize, *typeIndex, flags);
    const VkResult r = vkAllocateMemory(device_->Handle(), &info, nullptr, &b.memory);
    if (r < 0) { Error e(ErrorCode::OutOfMemory, "vkAllocateMemory", r); LogError() << LogCategory() << e << End(); return e; }
    VkPhysicalDeviceMemoryProperties mem{}; vkGetPhysicalDeviceMemoryProperties(device_->PhysicalHandle(), &mem);
    b.properties = mem.memoryTypes[*typeIndex].propertyFlags;      // kept, so IsCoherent asks no one (Lesson 16)
    if (mem.memoryTypes[*typeIndex].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
        const VkResult mr = vkMapMemory(device_->Handle(), b.memory, 0, VK_WHOLE_SIZE, 0, &b.mapped);
        if (mr < 0) { vkFreeMemory(device_->Handle(), b.memory, nullptr); Error e(ErrorCode::VulkanCallFailed, "vkMapMemory", mr); LogError() << LogCategory() << e << End(); return e; }
    }
    if (slot == blocks_.size()) blocks_.push_back(std::move(b)); else blocks_[slot] = std::move(b);
    LogDebug() << LogCategory() << "new block: " << uint64_t(blockSize) << " bytes, memory type " << *typeIndex << ", " << NameOfUsage(usage) << End();
    return *carve(slot);                                     // a new block of at least size bytes: aligned at 0, it always fits
}
VkDeviceSize MappedAlignment(VkDeviceSize alignment, VkMemoryPropertyFlags properties, VkDeviceSize atomSize) noexcept {
    const bool needsAtoms = (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && !(properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    return needsAtoms ? std::max(alignment, atomSize) : alignment;
}
VkMappedMemoryRange MakeMappedRange(VkDeviceMemory memory, VkDeviceSize memorySize, VkDeviceSize offset, VkDeviceSize size, VkDeviceSize atomSize) noexcept {
    const VkDeviceSize atom = atomSize ? atomSize : 1u;
    VkMappedMemoryRange r{}; r.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE; r.memory = memory;
    r.offset = offset / atom * atom;                                            // down to an atom
    if (offset >= memorySize) { r.size = 0u; return r; }                        // nothing of the memory is in range
    if (size == VK_WHOLE_SIZE) { r.size = VK_WHOLE_SIZE; return r; }
    const VkDeviceSize end = size > memorySize - offset ? memorySize : offset + size;
    VkDeviceSize roundedEnd = end;                                              // up to an atom, or the memory's end
    if (const VkDeviceSize rest = end % atom; rest != 0u) roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);
    r.size = roundedEnd - r.offset;
    return r;
}
bool MemoryAllocator::IsCoherent(const Allocation& a) const noexcept {
    if (!device_ || a.blockIndex >= blocks_.size() || !a.memory || blocks_[a.blockIndex].memory != a.memory) return false;
    return (blocks_[a.blockIndex].properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0u;
}
Result<void> MemoryAllocator::Flush(const Allocation& a, VkDeviceSize offset, VkDeviceSize size) const {
    if (!device_ || a.blockIndex >= blocks_.size() || !a.memory || blocks_[a.blockIndex].memory != a.memory)
        return Error(ErrorCode::InvalidArgument, "the allocation is not one of this allocator's");
    const Block& blk = blocks_[a.blockIndex];
    if (!a.mapped) return Error(ErrorCode::InvalidArgument, "the allocation is not mapped: there is nothing to flush or invalidate");
    if (offset > a.size || (size != VK_WHOLE_SIZE && size > a.size - offset))
        return Error(ErrorCode::InvalidArgument, "the range runs past the allocation's end");
    const VkDeviceSize bytes = size == VK_WHOLE_SIZE ? a.size - offset : size;
    if (IsCoherent(a) || bytes == 0u) return {};          // nothing to do, and no call
    const VkMappedMemoryRange range = MakeMappedRange(blk.memory, blk.size, a.offset + offset, bytes, device_->Properties().limits.nonCoherentAtomSize);
    FRG_CHECK(vkFlushMappedMemoryRanges(device_->Handle(), 1u, &range));
    return {};
}
Result<void> MemoryAllocator::Invalidate(const Allocation& a, VkDeviceSize offset, VkDeviceSize size) const {
    if (!device_ || a.blockIndex >= blocks_.size() || !a.memory || blocks_[a.blockIndex].memory != a.memory)
        return Error(ErrorCode::InvalidArgument, "the allocation is not one of this allocator's");
    const Block& blk = blocks_[a.blockIndex];
    if (!a.mapped) return Error(ErrorCode::InvalidArgument, "the allocation is not mapped: there is nothing to flush or invalidate");
    if (offset > a.size || (size != VK_WHOLE_SIZE && size > a.size - offset))
        return Error(ErrorCode::InvalidArgument, "the range runs past the allocation's end");
    const VkDeviceSize bytes = size == VK_WHOLE_SIZE ? a.size - offset : size;
    if (IsCoherent(a) || bytes == 0u) return {};          // nothing to do, and no call
    const VkMappedMemoryRange range = MakeMappedRange(blk.memory, blk.size, a.offset + offset, bytes, device_->Properties().limits.nonCoherentAtomSize);
    FRG_CHECK(vkInvalidateMappedMemoryRanges(device_->Handle(), 1u, &range));
    return {};
}
void MemoryAllocator::Free(const Allocation& a) noexcept {
    if (a.blockIndex >= blocks_.size() || !a.memory) return;
    Block& b = blocks_[a.blockIndex];
    if (b.memory != a.memory) return;
    b.ranges.Give(a.offset, a.size);                         // merged with its neighbours: without that, free memory fragments
    if (b.liveCount) --b.liveCount;
}
AllocatorStats MemoryAllocator::Stats() const noexcept {
    AllocatorStats s;
    for (const Block& b : blocks_) {
        if (!b.memory) continue;
        ++s.blockCount; s.totalBytes += b.size; s.liveAllocations += b.liveCount;
        s.usedBytes += b.size - b.ranges.TotalFree();
        s.largestFreeRange = std::max<uint64_t>(s.largestFreeRange, b.ranges.LargestFree());
    }
    return s;
}
void MemoryAllocator::TrimEmptyBlocks() {
    for (Block& b : blocks_)
        if (b.memory && b.liveCount == 0u) {
            if (b.mapped) vkUnmapMemory(device_->Handle(), b.memory);
            vkFreeMemory(device_->Handle(), b.memory, nullptr);
            b = Block{};                                       // the slot stays, so other blocks' indices do not move
        }
}
Result<MemoryAllocator> AllocatorBuilder::Build(const Device& device) const { return MemoryAllocator::Create(device, desc_); }
} // namespace FRG::GpuMemory
namespace FRG::Resources
{
void Buffer::BufferDeleter::operator()(VkBuffer h) const noexcept { if (h && owner) vkDestroyBuffer(owner, h, nullptr); }
Buffer::~Buffer() { buffer_.Reset(); if (allocator_) allocator_->Free(allocation_); }
Buffer::Buffer(Buffer&& o) noexcept : buffer_(std::move(o.buffer_)), allocator_(o.allocator_), allocation_(o.allocation_), size_(o.size_), device_(o.device_), usage_(o.usage_) { o.allocator_ = nullptr; o.allocation_ = {}; o.size_ = 0; o.usage_ = 0u; }
Buffer& Buffer::operator=(Buffer&& o) noexcept {
    if (this != &o) { buffer_.Reset(); if (allocator_) allocator_->Free(allocation_);
        buffer_ = std::move(o.buffer_); allocator_ = o.allocator_; allocation_ = o.allocation_; size_ = o.size_; device_ = o.device_; usage_ = o.usage_; o.allocator_ = nullptr; o.allocation_ = {}; o.size_ = 0; o.usage_ = 0u; }
    return *this;
}
VkBuffer Buffer::Handle() const noexcept { return buffer_.Get(); }
VkDeviceSize Buffer::Size() const noexcept { return size_; }
bool Buffer::IsHostVisible() const noexcept { return allocation_.mapped != nullptr; }
VkBufferUsageFlags Buffer::Usage() const noexcept { return usage_; }
void* Buffer::MappedData() const noexcept { return allocation_.mapped; }
Result<void> Buffer::Write(std::span<const std::byte> data, VkDeviceSize offset) {
    if (offset > size_ || data.size() > size_ - offset) return Error(ErrorCode::InvalidArgument, "the write runs past the buffer's end");
    if (data.empty()) return {};                            // nothing to write: fine whatever the memory, as ChooseUploadPath's Direct says
    if (!allocation_.mapped) return Error(ErrorCode::InvalidArgument, "this buffer is not host visible: write it with a staging copy");
    std::memcpy(static_cast<std::byte*>(allocation_.mapped) + offset, data.data(), data.size());
    return {};
}
Result<void> Buffer::Flush(VkDeviceSize offset, VkDeviceSize size) const {
    if (!allocator_) return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");
    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset)) return Error(ErrorCode::InvalidArgument, "the range runs past the buffer's end");
    return allocator_->Flush(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);   // the buffer's bytes, not the allocation's
}
Result<void> Buffer::Invalidate(VkDeviceSize offset, VkDeviceSize size) const {
    if (!allocator_) return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");
    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset)) return Error(ErrorCode::InvalidArgument, "the range runs past the buffer's end");
    return allocator_->Invalidate(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);
}
Result<VkDeviceAddress> Buffer::DeviceAddress() const {
    // Asking for the address of a buffer made without the usage is invalid Vulkan (VUID-VkBufferDeviceAddressInfo-buffer-02601),
    // and what a driver answers then is undefined (lavapipe answers a number, not 0: renders/make.out of Lesson 15): refuse first.
    if (!(usage_ & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT))
        return Error(ErrorCode::InvalidArgument, "this buffer was made without VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, so it has no device address");
    VkBufferDeviceAddressInfo info{}; info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO; info.buffer = buffer_.Get();
    const VkDeviceAddress a = vkGetBufferDeviceAddress(device_, &info);
    if (!a) return Error(ErrorCode::FeatureUnsupported, "vkGetBufferDeviceAddress returned 0: enable bufferDeviceAddress and SHADER_DEVICE_ADDRESS usage");
    return a;
}
Result<Buffer> Buffer::Create(const Device& device, MemoryAllocator& allocator, const BufferDesc& desc) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"Buffer"} << e << End(); return e; };
    const VkBufferCreateInfo ci = MakeBufferCreateInfo(desc);
    VkBuffer handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateBuffer(device.Handle(), &ci, nullptr, &handle); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateBuffer", r));
    Buffer out; out.buffer_ = UniqueHandle<VkBuffer, BufferDeleter>(handle, BufferDeleter{device.Handle()}); out.size_ = desc.size; out.device_ = device.Handle(); out.usage_ = desc.usage;
    VkMemoryRequirements req{}; vkGetBufferMemoryRequirements(device.Handle(), handle, &req);
    auto a = allocator.Allocate(req.size, req.alignment, req.memoryTypeBits, desc.memory);
    if (!a) return std::move(a).GetError().Context("allocating the buffer's memory");   // Allocate has logged it: a frame, not a second record
    out.allocator_ = &allocator; out.allocation_ = *a;
    if (const VkResult r = vkBindBufferMemory(device.Handle(), handle, a->memory, a->offset); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkBindBufferMemory", r));
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, uint64_t(handle), desc.debugName);
    LogDebug() << LogCategoryName{"Buffer"} << "Buffer '" << desc.debugName << "': " << uint64_t(desc.size) << " bytes, " << NameOfUsage(desc.memory)
               << (a->mapped ? ", mapped" : ", not mapped") << End();      // asked for, then got: they can differ
    return out;
}
Result<Buffer> BufferBuilder::Build(const Device& device, MemoryAllocator& allocator) const { return Buffer::Create(device, allocator, desc_); }

void Image::ImageDeleter::operator()(VkImage h) const noexcept { if (h && owner && !borrowed) vkDestroyImage(owner, h, nullptr); }
void Image::ViewDeleter::operator()(VkImageView h) const noexcept { if (h && owner) vkDestroyImageView(owner, h, nullptr); }
Image::~Image() { view_.Reset(); image_.Reset(); if (allocator_) allocator_->Free(allocation_); }
Image::Image(Image&& o) noexcept : image_(std::move(o.image_)), view_(std::move(o.view_)), allocator_(o.allocator_), allocation_(o.allocation_), format_(o.format_), extent_(o.extent_), usage_(o.usage_), samples_(o.samples_), borrowed_(o.borrowed_) { o.allocator_ = nullptr; o.allocation_ = {}; }
Image& Image::operator=(Image&& o) noexcept {
    if (this != &o) { view_.Reset(); image_.Reset(); if (allocator_) allocator_->Free(allocation_);
        image_ = std::move(o.image_); view_ = std::move(o.view_); allocator_ = o.allocator_; allocation_ = o.allocation_; format_ = o.format_; extent_ = o.extent_; usage_ = o.usage_; samples_ = o.samples_; borrowed_ = o.borrowed_;
        o.allocator_ = nullptr; o.allocation_ = {}; }
    return *this;
}
VkImage Image::Handle() const noexcept { return image_.Get(); }
VkImageView Image::View() const noexcept { return view_.Get(); }
VkFormat Image::Format() const noexcept { return format_; }
VkExtent2D Image::Extent() const noexcept { return extent_; }
VkImageUsageFlags Image::Usage() const noexcept { return usage_; }
VkSampleCountFlagBits Image::Samples() const noexcept { return samples_; }
bool Image::IsBorrowed() const noexcept { return borrowed_; }
// The usages a view can serve; an image with none of them can have no view.
static bool ImageUsageAllowsView(VkImageUsageFlags usage) {
    return (usage & (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
                     | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT)) != 0u;
}
Result<Image> Image::Create(const Device& device, MemoryAllocator& allocator, const ImageDesc& desc) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"Image"} << e << End(); return e; };
    const VkImageCreateInfo ci = MakeImageCreateInfo(desc);
    VkImage handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateImage(device.Handle(), &ci, nullptr, &handle); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateImage", r));
    Image out; out.image_ = UniqueHandle<VkImage, ImageDeleter>(handle, ImageDeleter{device.Handle(), false}); out.format_ = desc.format; out.extent_ = desc.extent; out.usage_ = desc.usage; out.samples_ = desc.samples;
    VkMemoryRequirements req{}; vkGetImageMemoryRequirements(device.Handle(), handle, &req);
    const MemoryShape shape = ImageMemoryShape(req, device.Properties().limits.bufferImageGranularity, desc.tiling);   // Lesson 26
    auto a = allocator.Allocate(shape.size, shape.alignment, req.memoryTypeBits, desc.memory);
    if (!a) return std::move(a).GetError().Context("allocating the image's memory");   // Allocate has logged it: a frame, not a second record
    out.allocator_ = &allocator; out.allocation_ = *a;
    if (const VkResult r = vkBindImageMemory(device.Handle(), handle, a->memory, a->offset); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkBindImageMemory", r));
    const VkImageViewCreateInfo vi = MakeImageViewCreateInfo(desc, handle);
    VkImageView view = VK_NULL_HANDLE;
    // A view only where the usage allows one: a transfer-only image cannot have a view (VUID-VkImageViewCreateInfo-image-04441;
    // found 28 September, by Lesson 26's tests). View() is then null.
    if (ImageUsageAllowsView(desc.usage))
        if (const VkResult r = vkCreateImageView(device.Handle(), &vi, nullptr, &view); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateImageView", r));
    out.view_ = UniqueHandle<VkImageView, ViewDeleter>(view, ViewDeleter{device.Handle()});
    NameObject(device.Handle(), VK_OBJECT_TYPE_IMAGE, uint64_t(handle), desc.debugName);
    return out;
}
Result<Image> Image::Wrap(const Device& device, VkImage existing, const ImageDesc& desc) {
    Image out; out.image_ = UniqueHandle<VkImage, ImageDeleter>(existing, ImageDeleter{device.Handle(), true}); out.format_ = desc.format; out.extent_ = desc.extent; out.usage_ = desc.usage; out.samples_ = desc.samples; out.borrowed_ = true;
    const VkImageViewCreateInfo vi = MakeImageViewCreateInfo(desc, existing);
    VkImageView view = VK_NULL_HANDLE;
    if (ImageUsageAllowsView(desc.usage))
    if (const VkResult r = vkCreateImageView(device.Handle(), &vi, nullptr, &view); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateImageView", r); LogError() << LogCategoryName{"Image"} << e << End(); return e; }
    out.view_ = UniqueHandle<VkImageView, ViewDeleter>(view, ViewDeleter{device.Handle()});
    return out;
}
Result<Image> ImageBuilder::Build(const Device& device, MemoryAllocator& allocator) const {
    // A CUBE_ARRAY view needs imageCubeArray (VUID-VkImageViewCreateInfo-viewType-01004; found by the Lesson 26 review).
    if (ImageUsageAllowsView(desc_.usage) && ViewTypeFor(desc_) == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !device.EnabledFeatures().imageCubeArray) {
        Error e(ErrorCode::FeatureUnsupported, "a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) "
                                               "(VUID-VkImageViewCreateInfo-viewType-01004)");
        LogError() << LogCategoryName{"Image"} << e << End(); return e; }
    return Image::Create(device, allocator, desc_);
}

MemoryShape ImageMemoryShape(const VkMemoryRequirements& req, VkDeviceSize granularity, VkImageTiling tiling) noexcept {
    if (tiling == VK_IMAGE_TILING_LINEAR || granularity <= 1u) return MemoryShape{req.size, req.alignment};
    const VkDeviceSize alignment = std::max(req.alignment, granularity);
    return MemoryShape{(req.size + granularity - 1u) / granularity * granularity, alignment};
}
VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, const VkImageSubresourceRange& range, VkImageLayout oldLayout, VkImageLayout newLayout) noexcept {
    const BarrierMasks m = ComputeBarrierMasks(oldLayout, newLayout);
    VkImageMemoryBarrier2 b{}; b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    b.srcStageMask = m.srcStage; b.srcAccessMask = m.srcAccess; b.dstStageMask = m.dstStage; b.dstAccessMask = m.dstAccess;
    b.oldLayout = oldLayout; b.newLayout = newLayout;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = image;
    b.subresourceRange = range;
    return b;
}
VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout) noexcept {
    return MakeImageBarrier(image, VkImageSubresourceRange{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS}, oldLayout, newLayout);
}
void TransitionImage(VkCommandBuffer cb, VkImage image, const VkImageSubresourceRange& range, VkImageLayout oldLayout, VkImageLayout newLayout) {
    if (!ComputeBarrierMasks(oldLayout, newLayout).valid) { AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED"); return; }
    const VkImageMemoryBarrier2 b = MakeImageBarrier(image, range, oldLayout, newLayout);
    VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.imageMemoryBarrierCount = 1u; d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
void TransitionImage(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout, VkImageLayout newLayout) {
    TransitionImage(cb, image, VkImageSubresourceRange{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS}, oldLayout, newLayout);
}
VkMemoryBarrier2 MakeHostReadBarrier(VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess) noexcept {
    VkMemoryBarrier2 b{}; b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    b.srcStageMask = writeStage; b.srcAccessMask = writeAccess; b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; b.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    return b;
}
void RecordHostReadBarrier(VkCommandBuffer cb, VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess) {
    const VkMemoryBarrier2 b = MakeHostReadBarrier(writeStage, writeAccess);
    VkDependencyInfo d{}; d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}
} // namespace FRG::Resources

namespace FRG::Commands
{
// ---- Lessons 30 and 31: command pools, one-off submissions, fences ---------------------------------------------------
void CommandPool::PoolDeleter::operator()(VkCommandPool h) const noexcept { if (h && owner) vkDestroyCommandPool(owner, h, nullptr); }
VkCommandPool CommandPool::Handle() const noexcept { return pool_.Get(); }
Result<CommandPool> CommandPool::Create(const Device& device, const CommandPoolDesc& desc) {
    // Filled in place, as Lesson 15 writes it: MakeCommandPoolCreateInfo is Lesson 59's.
    VkCommandPoolCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; ci.pNext = LinkExtensionStructs(desc.extensionStructs);
    ci.flags = desc.flags; ci.queueFamilyIndex = desc.queueFamily;
    VkCommandPool h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateCommandPool(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateCommandPool", r); LogError() << LogCategoryName{"Command"} << e << End(); return e; }
    CommandPool out; out.pool_ = UniqueHandle<VkCommandPool, PoolDeleter>(h, PoolDeleter{device.Handle()}); out.device_ = &device;
    device.SetObjectName(VK_OBJECT_TYPE_COMMAND_POOL, uint64_t(h), desc.debugName);
    return out;
}
namespace {
Result<std::vector<VkCommandBuffer>> AllocateBuffers(VkDevice device, VkCommandPool pool, VkCommandBufferLevel level, uint32_t count) {
    VkCommandBufferAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = pool; ai.level = level; ai.commandBufferCount = count;
    std::vector<VkCommandBuffer> out(count);
    FRG_CHECK(vkAllocateCommandBuffers(device, &ai, out.data()));
    return out;
}
} // namespace
Result<VkCommandBuffer> CommandPool::AllocatePrimary() {
    auto r = AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1u);
    if (!r) return r.GetError();
    return r->front();
}
Result<std::vector<VkCommandBuffer>> CommandPool::AllocatePrimary(uint32_t count) { return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_PRIMARY, count); }
Result<std::vector<VkCommandBuffer>> CommandPool::AllocateSecondary(uint32_t count) { return AllocateBuffers(device_->Handle(), pool_.Get(), VK_COMMAND_BUFFER_LEVEL_SECONDARY, count); }
Result<void> CommandPool::Reset(VkCommandPoolResetFlags flags) { FRG_CHECK(vkResetCommandPool(device_->Handle(), pool_.Get(), flags)); return {}; }
} // namespace FRG::Commands
namespace FRG::Sync
{
void Fence::FenceDeleter::operator()(VkFence h) const noexcept { if (h && owner) vkDestroyFence(owner, h, nullptr); }
VkFence Fence::Handle() const noexcept { return fence_.Get(); }
Result<Fence> Fence::Create(const Device& device, const FenceDesc& desc) {
    // Filled in place, as Lesson 15 writes it: MakeFenceCreateInfo is Lesson 59's.
    VkFenceCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO; ci.pNext = LinkExtensionStructs(desc.extensionStructs);
    ci.flags = desc.signalled ? VkFenceCreateFlags(VK_FENCE_CREATE_SIGNALED_BIT) : VkFenceCreateFlags(0u);
    VkFence h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateFence(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateFence", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }
    Fence out; out.fence_ = UniqueHandle<VkFence, FenceDeleter>(h, FenceDeleter{device.Handle()}); out.device_ = device.Handle();
    device.SetObjectName(VK_OBJECT_TYPE_FENCE, uint64_t(h), desc.debugName);
    return out;
}
Result<void> Fence::Wait(uint64_t timeoutNanoseconds) const {
    const VkFence f = fence_.Get();
    const VkResult r = vkWaitForFences(device_, 1, &f, VK_TRUE, timeoutNanoseconds);
    if (r == VK_SUCCESS) return {};
    if (r == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the fence was not signalled in time", r);          // not a failure: not logged
    Error e(r == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed, "vkWaitForFences", r);
    LogError() << LogCategoryName{"Sync"} << e << End();
    return e;
}
Result<void> Fence::Reset() const { const VkFence f = fence_.Get(); FRG_CHECK(vkResetFences(device_, 1, &f)); return {}; }
} // namespace FRG::Sync
namespace FRG::Commands
{
Result<void> ImmediateSubmit(const Device& device, CommandPool& pool, const std::function<void(VkCommandBuffer)>& record) {
    auto cb = pool.AllocatePrimary();
    if (!cb) return cb.GetError();
    const VkCommandBuffer buffer = *cb;
    // Every return below frees the buffer: a failed submit still leaves it ours, and one leaked per attempt adds up.
    struct FreeOnExit { VkDevice d; VkCommandPool p; VkCommandBuffer b; ~FreeOnExit() { vkFreeCommandBuffers(d, p, 1, &b); } } freeOnExit{device.Handle(), pool.Handle(), buffer};
    VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    FRG_CHECK(vkBeginCommandBuffer(buffer, &bi));
    record(buffer);
    FRG_CHECK(vkEndCommandBuffer(buffer));
    auto fence = Fence::Create(device);
    if (!fence) return fence.GetError();
    VkCommandBufferSubmitInfo cbi{}; cbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO; cbi.commandBuffer = buffer;
    VkSubmitInfo2 si{}; si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi;
    const auto submitted = device.GraphicsQueue().Submit(si, fence->Handle());
    // ValidationFailed means the driver took the submission and the layer objected: the work is running. Wait for it before
    // this returns and frees the command buffer and fence under it — found by Lesson 154's reference app, whose first
    // submission hit a layout error and then freed both while the GPU still used them.
    if (!submitted && submitted.GetError().Code() != ErrorCode::ValidationFailed) return submitted.GetError();
    const auto waited = fence->Wait();
    if (!submitted) return submitted.GetError();
    return waited;
}
} // namespace FRG::Commands

namespace FRG::Descriptors
{
// ---- Lesson 30: descriptor set layouts and the descriptor allocator --------------------------------------------------
void DescriptorSetLayout::LayoutDeleter::operator()(VkDescriptorSetLayout h) const noexcept { if (h && owner) vkDestroyDescriptorSetLayout(owner, h, nullptr); }
VkDescriptorSetLayout DescriptorSetLayout::Handle() const noexcept { return layout_.Get(); }
const std::vector<DescriptorBinding>& DescriptorSetLayout::Bindings() const noexcept { return bindings_; }
Result<DescriptorSetLayout> DescriptorSetLayoutBuilder::Build(const Device& device) const {
    // Validated first, as the header says (found by the Lesson 30 rewrite: Build did not read the rules' messages).
    if (const auto problems = ValidateDescriptorSetLayout(desc_); !problems.empty()) {
        std::string all; for (const auto& p : problems) all += "\n  " + p;
        Error e(ErrorCode::InvalidArgument, "the descriptor set layout is not valid:" + all); LogError() << LogCategoryName{"DescriptorSetLayout"} << e << End(); return e; }
    DescriptorSetLayoutAssembly a; AssembleDescriptorSetLayout(desc_, a);
    VkDescriptorSetLayout h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateDescriptorSetLayout(device.Handle(), &a.info, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateDescriptorSetLayout", r); LogError() << LogCategoryName{"DescriptorSetLayout"} << e << End(); return e; }
    DescriptorSetLayout out; out.layout_ = UniqueHandle<VkDescriptorSetLayout, DescriptorSetLayout::LayoutDeleter>(h, DescriptorSetLayout::LayoutDeleter{device.Handle()});
    out.bindings_ = desc_.bindings;
    NameObject(device.Handle(), VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, uint64_t(h), desc_.debugName);
    return out;
}

void DescriptorAllocator::PoolDeleter::operator()(VkDescriptorPool h) const noexcept { if (h && owner) vkDestroyDescriptorPool(owner, h, nullptr); }
Result<DescriptorAllocator> DescriptorAllocator::Create(const Device& device, const DescriptorPoolDesc& desc) {
    if (desc.setsPerPool == 0u) {                                           // every pool would hold nothing, and Vulkan allows no 0 (Lesson 30)
        Error e(ErrorCode::InvalidArgument, "a descriptor pool of 0 sets: setsPerPool must be above 0"); LogError() << LogCategoryName{"DescriptorAllocator"} << e << End(); return e; }
    DescriptorAllocator out; out.device_ = &device; out.desc_ = desc;       // pools are made when the first set is allocated
    return out;
}
// A descriptor type's name, for messages: the common ones by name, any other by its number (Lesson 30, Step 18: the same eight).
static std::string DescriptorTypeName(VkDescriptorType t) {
    switch (t) {
    case VK_DESCRIPTOR_TYPE_SAMPLER: return "sampler";
    case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER: return "combined image sampler";
    case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE: return "sampled image";
    case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE: return "storage image";
    case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER: return "uniform buffer";
    case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER: return "storage buffer";
    case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC: return "dynamic uniform buffer";
    case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC: return "dynamic storage buffer";
    default: return "descriptor type " + std::to_string(int(t));
    }
}
Result<VkDescriptorSet> DescriptorAllocator::Allocate(const DescriptorSetLayout& layout, uint32_t variableCount) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"DescriptorAllocator"} << e << End(); return e; };
    const VkDescriptorSetLayout handle = layout.Handle();
    // What one set of this layout takes from a pool, and what a pool can give: counted here, not left to the driver.
    std::map<VkDescriptorType, uint32_t> need;
    for (const DescriptorBinding& b : layout.Bindings()) need[b.type] += b.count;
    std::map<VkDescriptorType, uint32_t> budget;
    for (const VkDescriptorPoolSize& ps : MakeDescriptorPoolSizes(desc_)) budget[ps.type] += ps.descriptorCount;
    // A set no pool of this description could hold: refused before any pool is opened for it (Lesson 30).
    for (const auto& [type, n] : need)
        if (n > budget[type])
            return fail(Error(ErrorCode::OutOfMemory, "one set of this layout needs " + std::to_string(n) + " " + DescriptorTypeName(type)
                              + " descriptors, and a pool holds " + std::to_string(budget[type]) + ": raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"));
    auto fits = [&](size_t pool) {
        if (setsInPool_[pool] + 1u > desc_.setsPerPool) return false;
        for (const auto& [type, n] : need) { const auto it = usedInPool_[pool].find(type); if ((it == usedInPool_[pool].end() ? 0u : it->second) + n > budget[type]) return false; }
        return true;
    };
    for (;;) {
        bool fresh = false;
        if (currentPool_ >= pools_.size()) {                                // a new pool: none yet, or every one is full
            const std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(desc_);
            VkDescriptorPoolCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
            ci.flags = desc_.flags; ci.maxSets = desc_.setsPerPool; ci.poolSizeCount = uint32_t(sizes.size()); ci.pPoolSizes = sizes.data();
            ci.pNext = LinkExtensionStructs(desc_.extensionStructs);
            VkDescriptorPool pool = VK_NULL_HANDLE;
            if (const VkResult r = vkCreateDescriptorPool(device_->Handle(), &ci, nullptr, &pool); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorPool", r));
            pools_.emplace_back(pool, PoolDeleter{device_->Handle()});
            setsInPool_.push_back(0u); usedInPool_.emplace_back();
            currentPool_ = pools_.size() - 1u; fresh = true;
            LogDebug() << LogCategoryName{"DescriptorAllocator"} << "Descriptor pool " << uint64_t(pools_.size()) << " created: " << desc_.setsPerPool << " sets" << End();
        }
        if (!fits(currentPool_)) {
            if (fresh) {                                                   // no pool of this description will ever fit it: say which type is short
                std::string what;
                for (const auto& [type, n] : need)
                    if (n > budget[type]) what += (what.empty() ? "" : ", ") + std::to_string(n) + " " + DescriptorTypeName(type) + " (a pool holds " + std::to_string(budget[type]) + ")";
                if (desc_.setsPerPool == 0u) what = "setsPerPool is 0";
                return fail(Error(ErrorCode::OutOfMemory, "a new, empty descriptor pool cannot hold one set of this layout: it needs " + what
                                  + " - raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"));
            }
            ++currentPool_; continue;                                      // full by our own count: the next pool, or a new one
        }
        VkDescriptorSetVariableDescriptorCountAllocateInfo vc{}; vc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO;
        vc.descriptorSetCount = 1; vc.pDescriptorCounts = &variableCount;
        VkDescriptorSetAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        ai.pNext = variableCount ? &vc : nullptr; ai.descriptorPool = pools_[currentPool_].Get(); ai.descriptorSetCount = 1; ai.pSetLayouts = &handle;
        VkDescriptorSet set = VK_NULL_HANDLE;
        const VkResult r = vkAllocateDescriptorSets(device_->Handle(), &ai, &set);
        if (r == VK_SUCCESS) { ++setsInPool_[currentPool_]; for (const auto& [type, n] : need) usedInPool_[currentPool_][type] += n; return set; }
        if (r != VK_ERROR_OUT_OF_POOL_MEMORY && r != VK_ERROR_FRAGMENTED_POOL) return fail(Error(ErrorCode::VulkanCallFailed, "vkAllocateDescriptorSets", r));
        // A full pool: move on to the next — unless this pool was made for this very set, when no number of new ones would help.
        if (fresh) return fail(Error(ErrorCode::OutOfMemory, "a new, empty descriptor pool cannot hold one set of this layout: its sizes are too small for it"));
        ++currentPool_;
    }
}
// Lesson 30's, as its Step 18 writes it: the sets and descriptors each pool has handed out are counted here, a new pool
// is opened when the next set would not fit, and a negative result from the driver is returned. (The one with a
// variable count, above, is the reference's own: Lesson 42 has the learner copy this one instead.)
Result<VkDescriptorSet> DescriptorAllocator::Allocate(const DescriptorSetLayout& layout) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"DescriptorAllocator"} << e << End(); return e; };
    std::map<VkDescriptorType, uint32_t> need;                              // what one set of this layout takes, by type
    for (const DescriptorBinding& b : layout.Bindings()) need[b.type] += b.count;
    std::map<VkDescriptorType, uint32_t> budget;                            // what one pool holds, by type
    for (const VkDescriptorPoolSize& ps : MakeDescriptorPoolSizes(desc_)) budget[ps.type] += ps.descriptorCount;
    for (const auto& [type, n] : need)                                      // no pool of this description could ever hold it
        if (n > budget[type])
            return fail(Error(ErrorCode::OutOfMemory, "one set of this layout needs " + std::to_string(n) + " " + DescriptorTypeName(type)
                              + " descriptors, and a pool holds " + std::to_string(budget[type]) + ": raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet"));
    auto fits = [&](size_t pool) {
        if (setsInPool_[pool] + 1u > desc_.setsPerPool) return false;
        for (const auto& [type, n] : need) { const auto it = usedInPool_[pool].find(type); if ((it == usedInPool_[pool].end() ? 0u : it->second) + n > budget[type]) return false; }
        return true;
    };
    while (currentPool_ < pools_.size() && !fits(currentPool_)) ++currentPool_;   // full by the engine's own count: the next one
    if (currentPool_ == pools_.size()) {
        const std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(desc_);
        VkDescriptorPoolCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO; ci.pNext = LinkExtensionStructs(desc_.extensionStructs);
        ci.flags = desc_.flags; ci.maxSets = desc_.setsPerPool; ci.poolSizeCount = uint32_t(sizes.size()); ci.pPoolSizes = sizes.data();
        VkDescriptorPool pool = VK_NULL_HANDLE;
        if (const VkResult r = vkCreateDescriptorPool(device_->Handle(), &ci, nullptr, &pool); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorPool", r));
        pools_.emplace_back(pool, PoolDeleter{device_->Handle()});
        setsInPool_.push_back(0u); usedInPool_.emplace_back();
        LogDebug() << LogCategoryName{"DescriptorAllocator"} << "Descriptor pool " << uint64_t(pools_.size()) << " created: " << desc_.setsPerPool << " sets" << End();
    }
    const VkDescriptorSetLayout handle = layout.Handle();
    VkDescriptorSetAllocateInfo ai{}; ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool = pools_[currentPool_].Get(); ai.descriptorSetCount = 1u; ai.pSetLayouts = &handle;
    VkDescriptorSet set = VK_NULL_HANDLE;
    if (const VkResult r = vkAllocateDescriptorSets(device_->Handle(), &ai, &set); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkAllocateDescriptorSets", r));
    ++setsInPool_[currentPool_];
    for (const auto& [type, n] : need) usedInPool_[currentPool_][type] += n;
    return set;
}
void DescriptorAllocator::ResetPools() {
    for (auto& p : pools_) vkResetDescriptorPool(device_->Handle(), p.Get(), 0);
    for (auto& n : setsInPool_) n = 0u;
    for (auto& u : usedInPool_) u.clear();
    currentPool_ = 0u;
}
Result<DescriptorAllocator> DescriptorAllocatorBuilder::Build(const Device& device) const { return DescriptorAllocator::Create(device, desc_); }
} // namespace FRG::Descriptors
namespace FRG::Shaders
{
// ---- Lessons 21 and 41: shader modules, pipelines, the compute pipeline builder --------------------------------------
void ShaderModule::ModuleDeleter::operator()(VkShaderModule h) const noexcept { if (h && owner) vkDestroyShaderModule(owner, h, nullptr); }
VkShaderModule ShaderModule::Handle() const noexcept { return module_.Get(); }
ShaderStage ShaderModule::Stage() const noexcept { return stage_; }
std::span<const uint32_t> ShaderModule::Spirv() const noexcept { return spirv_; }
Result<ShaderModule> ShaderModule::Create(const Device& device, std::span<const uint32_t> spirv, ShaderStage stage) {
    // Not SPIR-V: refused here, before a driver can crash on it (found 28 September, by Lesson 21's tests).
    if (spirv.size() < 5u || spirv[0] != 0x07230203u) {
        char first[16]; std::snprintf(first, sizeof first, "0x%08X", spirv.empty() ? 0u : spirv[0]);
        Error e(ErrorCode::InvalidSpirv, "these words are not SPIR-V: " + (spirv.size() < 5u ? std::to_string(spirv.size()) + " words: fewer than SPIR-V's 5-word header"
                                                                                               : std::string("the first word is ") + first + ", not the magic number 0x07230203"));
        LogError() << LogCategoryName{"Shader"} << e << End(); return e; }
    VkShaderModuleCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; ci.codeSize = spirv.size() * 4u; ci.pCode = spirv.data();
    VkShaderModule h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateShaderModule(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateShaderModule", r); LogError() << LogCategoryName{"Shader"} << e << End(); return e; }
    ShaderModule out; out.module_ = UniqueHandle<VkShaderModule, ModuleDeleter>(h, ModuleDeleter{device.Handle()});
    out.stage_ = stage; out.spirv_.assign(spirv.begin(), spirv.end());
    return out;
}
Result<ShaderModule> ShaderModule::Create(const Device& device, const ShaderCode& code) { return Create(device, code.spirv, code.stage); }
Result<ShaderModule> ShaderModule::FromFile(const Device& device, const std::filesystem::path& path, ShaderStage stage) {
    auto code = LoadShaderCode(path, stage); if (!code) return code.GetError(); return Create(device, *code);
}
Result<ShaderModule> ShaderModule::FromFile(const Device& device, const std::filesystem::path& path) {
    auto code = LoadShaderCode(path); if (!code) return code.GetError(); return Create(device, *code);
}
} // namespace FRG::Shaders
namespace FRG::Pipelines
{
void Pipeline::PipelineDeleter::operator()(VkPipeline h) const noexcept { if (h && owner) vkDestroyPipeline(owner, h, nullptr); }
void Pipeline::LayoutDeleter::operator()(VkPipelineLayout h) const noexcept { if (h && owner) vkDestroyPipelineLayout(owner, h, nullptr); }
VkPipeline Pipeline::Handle() const noexcept { return pipeline_.Get(); }
VkPipelineLayout Pipeline::Layout() const noexcept { return layout_.Get(); }
VkPipelineBindPoint Pipeline::BindPoint() const noexcept { return bindPoint_; }
void Pipeline::Bind(VkCommandBuffer cb) const noexcept { vkCmdBindPipeline(cb, bindPoint_, pipeline_.Get()); }

ComputePipelineBuilder& ComputePipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout) { return AddDescriptorSetLayout(layout.Handle()); }
Result<Pipeline> ComputePipelineBuilder::Build(const Device& device) const {
    const auto start = std::chrono::steady_clock::now();
    auto fail = [](Error e) { LogError() << LogCategoryName{"ComputePipeline"} << e << End(); return e; };
    const ShaderStageDesc& s = desc_.shader;
    std::optional<ShaderModule> owned;                          // a module made here is destroyed here, once the pipeline exists
    VkShaderModule module = s.module;
    std::string what = "a shader module";                       // for the log line: what the shader came from
    if (!module) {
        if (!s.spirv.empty()) {
            auto m = ShaderModule::Create(device, s.spirv, ShaderStage::Compute);
            if (!m) { Error e = m.GetError(); e.Context("Could not build the compute pipeline"); return e; }   // logged where it happened
            owned.emplace(std::move(*m)); what = "SPIR-V, " + std::to_string(s.spirv.size()) + " words";
        } else if (!s.file.empty()) {
            auto code = LoadShaderCode(s.file, ShaderStage::Compute, s.defines);
            if (!code) { Error e = code.GetError(); e.Context("Could not build the compute pipeline"); return e; }
            auto m = ShaderModule::Create(device, *code);
            if (!m) { Error e = m.GetError(); e.Context("Could not build the compute pipeline"); return e; }
            owned.emplace(std::move(*m)); what = s.file.string();
        } else return fail(Error(ErrorCode::InvalidArgument, "the compute pipeline has no shader: SetShader with a file, SPIR-V or a module"));
        module = owned->Handle();
    }
    Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;
    VkPipelineLayout layout = desc_.layout;
    if (layout) out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});   // the caller's: never destroyed here
    else {
        VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        li.setLayoutCount = uint32_t(desc_.setLayouts.size()); li.pSetLayouts = desc_.setLayouts.data();
        li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size()); li.pPushConstantRanges = desc_.pushConstants.data();
        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));
        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});
    }
    VkComputePipelineCreateInfo ci = MakeComputePipelineCreateInfo(desc_, module, layout);   // Lesson 21's: the flags, the entry point, your structures
    VkSpecializationInfo spec{};
    if (s.specialization) { spec = s.specialization->Info(); ci.stage.pSpecializationInfo = &spec; }
    VkPipeline pipe = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateComputePipelines(device.Handle(), desc_.cache, 1, &ci, nullptr, &pipe); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r));
    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});
    NameObject(device.Handle(), VK_OBJECT_TYPE_PIPELINE, uint64_t(pipe), desc_.debugName);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    char took[32]; std::snprintf(took, sizeof took, " (%.1f ms)", ms);
    LogInfo() << LogCategoryName{"ComputePipeline"} << "Compute pipeline built: " << what << took << End();
    return out;
}
} // namespace FRG::Pipelines

namespace FRG::Sync
{
// ---- Lesson 31: the rest of synchronisation ---------------------------------------------------------------------------
bool Fence::IsSignalled() const noexcept { return vkGetFenceStatus(device_, fence_.Get()) == VK_SUCCESS; }
Result<Fence> FenceBuilder::Build(const Device& device) const { return Fence::Create(device, desc_); }

void Semaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { if (h && owner) vkDestroySemaphore(owner, h, nullptr); }
Result<Semaphore> Semaphore::Create(const Device& device) { return Create(device, SemaphoreDesc{}); }
Result<Semaphore> Semaphore::Create(const Device& device, const SemaphoreDesc& desc) {
    // Filled in place, as Lesson 36 writes it: MakeSemaphoreCreateInfo is Lesson 59's.
    void* const yours = LinkExtensionStructs(desc.extensionStructs);
    VkSemaphoreTypeCreateInfo type{};
    VkSemaphoreCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; ci.pNext = yours;
    if (desc.timeline) {
        type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO; type.pNext = yours;
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = desc.initialValue; ci.pNext = &type;
    }
    VkSemaphore h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateSemaphore(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateSemaphore", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }
    Semaphore out; out.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(h, SemaphoreDeleter{device.Handle()}); out.timeline_ = desc.timeline; out.device_ = device.Handle();
    NameObject(device.Handle(), VK_OBJECT_TYPE_SEMAPHORE, uint64_t(h), desc.debugName);
    return out;
}
VkSemaphore Semaphore::Handle() const noexcept { return semaphore_.Get(); }
bool Semaphore::IsTimeline() const noexcept { return timeline_; }
Result<Semaphore> SemaphoreBuilder::Build(const Device& device) const { return Semaphore::Create(device, desc_); }

void TimelineSemaphore::SemaphoreDeleter::operator()(VkSemaphore h) const noexcept { if (h && owner) vkDestroySemaphore(owner, h, nullptr); }
Result<TimelineSemaphore> TimelineSemaphore::Create(const Device& device, uint64_t initialValue) {
    VkSemaphoreTypeCreateInfo type{}; type.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE; type.initialValue = initialValue;
    VkSemaphoreCreateInfo ci{}; ci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO; ci.pNext = &type;
    VkSemaphore h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateSemaphore(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateSemaphore (timeline)", r); LogError() << LogCategoryName{"Sync"} << e << End(); return e; }
    TimelineSemaphore out; out.semaphore_ = UniqueHandle<VkSemaphore, SemaphoreDeleter>(h, SemaphoreDeleter{device.Handle()}); out.device_ = device.Handle();
    return out;
}
VkSemaphore TimelineSemaphore::Handle() const noexcept { return semaphore_.Get(); }
Result<uint64_t> TimelineSemaphore::Value() const {
    uint64_t v = 0; FRG_CHECK(vkGetSemaphoreCounterValue(device_, semaphore_.Get(), &v)); return v;
}
Result<void> TimelineSemaphore::WaitFor(uint64_t value, uint64_t timeoutNanoseconds) const {
    const VkSemaphore s = semaphore_.Get();
    VkSemaphoreWaitInfo wi{}; wi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO; wi.semaphoreCount = 1; wi.pSemaphores = &s; wi.pValues = &value;
    const VkResult r = vkWaitSemaphores(device_, &wi, timeoutNanoseconds);
    if (r == VK_SUCCESS) return {};
    if (r == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", r);   // not logged
    Error e(r == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed, "vkWaitSemaphores", r);
    LogError() << LogCategoryName{"Sync"} << e << End();
    return e;
}
Result<void> TimelineSemaphore::Signal(uint64_t value) {
    auto now = Value();
    if (!now) return now.GetError();
    if (value <= *now)   // Vulkan requires more than the current value; the course's driver lost the device for less
        return Error(ErrorCode::InvalidArgument, "Signal(" + std::to_string(value) + ") on a timeline at " + std::to_string(*now) +
                     ": a timeline only rises");
    VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = semaphore_.Get(); si.value = value;
    FRG_CHECK(vkSignalSemaphore(device_, &si)); return {};
}

Result<void> SubmitBuilder::Submit(const Queue& queue, VkFence fence) const {
    auto sent = queue.Submit(MakeSubmitInfo(desc_), fence);
    if (!sent) LogError() << LogCategoryName{"Sync"} << sent.GetError() << End();
    return sent;
}
} // namespace FRG::Sync

namespace FRG::Resources
{
// ---- Lesson 47: samplers ----------------------------------------------------------------------------------------------
void Sampler::SamplerDeleter::operator()(VkSampler h) const noexcept { if (h && owner) vkDestroySampler(owner, h, nullptr); }
VkSampler Sampler::Handle() const noexcept { return sampler_.Get(); }
Result<Sampler> Sampler::Create(const Device& device, const SamplerDesc& desc) {
    const VkSamplerCreateInfo ci = MakeSamplerCreateInfo(desc);
    VkSampler h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateSampler(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateSampler", r); LogError() << LogCategoryName{"Sampler"} << e << End(); return e; }
    Sampler out; out.sampler_ = UniqueHandle<VkSampler, SamplerDeleter>(h, SamplerDeleter{device.Handle()});
    NameObject(device.Handle(), VK_OBJECT_TYPE_SAMPLER, uint64_t(h), desc.debugName);
    return out;
}
Result<Sampler> SamplerBuilder::Build(const Device& device) const {
    if (const auto problems = ValidateSampler(desc_); !problems.empty()) {
        std::string all; for (const auto& p : problems) all += "\n  " + p;
        Error e(ErrorCode::InvalidArgument, "the sampler is not valid:" + all); LogError() << LogCategoryName{"Sampler"} << e << End(); return e; }
    if (const auto missing = MissingSamplerSupport(desc_, device.EnabledFeatures(), device.Properties().limits); !missing.empty()) {   // Lesson 26
        std::string all; for (const auto& p : missing) all += "\n  " + p;
        Error e(ErrorCode::FeatureUnsupported, "the device cannot make the sampler:" + all); LogError() << LogCategoryName{"Sampler"} << e << End(); return e; }
    return Sampler::Create(device, desc_);
}
} // namespace FRG::Resources
namespace FRG::Pipelines
{
// ---- Lesson 21: the graphics pipeline builder -----------------------------------------------------------------
Result<Pipeline> GraphicsPipelineBuilder::Build(const Device& device) const {
    const auto start = std::chrono::steady_clock::now();
    auto fail = [](Error e) { e.Context("Could not build the pipeline"); LogError() << LogCategoryName{"GraphicsPipeline"} << e << End(); return e; };
    if (const auto problems = Validate(); !problems.empty()) {
        std::string all; for (const auto& p : problems) all += "\n  " + p;
        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));
    }
    // MissingDeviceFeatures (Lesson 23), written out: an earlier lesson's function must not call a later one's.
    {
        const DeviceFeatures& on = device.EnabledFeatures();
        std::string all;
        const VkPolygonMode mode = desc_.rasterization.polygonMode;
        if ((mode == VK_POLYGON_MODE_LINE || mode == VK_POLYGON_MODE_POINT) && !on.fillModeNonSolid)
            all += std::string("\n  polygon mode ") + (mode == VK_POLYGON_MODE_LINE ? "LINE" : "POINT") + " needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)";
        const bool dynamicWidth = std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), VK_DYNAMIC_STATE_LINE_WIDTH) != desc_.dynamicStates.end();
        if (desc_.rasterization.lineWidth != 1.0f && !dynamicWidth && !on.wideLines) {
            char w[32]; std::snprintf(w, sizeof w, "%g", double(desc_.rasterization.lineWidth));
            all += std::string("\n  a line width of ") + w + " needs the wideLines feature: DeviceBuilder::SetWideLines(true)";
        }
        if (desc_.rasterization.depthClampEnable && !on.depthClamp)
            all += "\n  depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)";
        const bool dynamicBias = std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), VK_DYNAMIC_STATE_DEPTH_BIAS) != desc_.dynamicStates.end();
        if (desc_.rasterization.depthBiasEnable && desc_.rasterization.depthBiasClamp != 0.0f && !dynamicBias && !on.depthBiasClamp) {   // Lesson 25
            char c[32]; std::snprintf(c, sizeof c, "%g", double(desc_.rasterization.depthBiasClamp));
            all += std::string("\n  a depth bias clamp of ") + c + " needs the depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)";
        }
        if (desc_.multisample.sampleShadingEnable && !on.sampleRateShading)            // Lesson 45
            all += "\n  sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)";
        if (desc_.multisample.alphaToOneEnable && !on.alphaToOne)
            all += "\n  alpha to one needs the alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)";
        if (!all.empty()) return fail(Error(ErrorCode::FeatureUnsupported, "the device lacks what the pipeline needs:" + all));
    }
    std::vector<ShaderModule> owned;                            // made here, destroyed when Build returns
    std::vector<VkShaderModule> modules;
    for (const ShaderStageDesc& s : desc_.stages) {
        if (s.module) { modules.push_back(s.module); continue; }                     // yours, used as it is
        Result<ShaderModule> m = !s.spirv.empty() ? ShaderModule::Create(device, s.spirv, s.stage)
                               : [&]() -> Result<ShaderModule> { auto code = LoadShaderCode(s.file, s.stage, s.defines); if (!code) return code.GetError(); return ShaderModule::Create(device, *code); }();
        if (!m) { Error e = m.GetError(); e.Context("Could not build the pipeline"); return e; }   // logged where it happened
        modules.push_back(m->Handle()); owned.push_back(std::move(*m));
    }
    Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_GRAPHICS;
    VkPipelineLayout layout = desc_.layout;
    if (layout) out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});   // yours: never destroyed here
    else {
        VkPipelineLayoutCreateInfo li{}; li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        li.setLayoutCount = uint32_t(desc_.setLayouts.size()); li.pSetLayouts = desc_.setLayouts.data();
        li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size()); li.pPushConstantRanges = desc_.pushConstants.data();
        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));
        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});
    }
    GraphicsPipelineAssembly assembly;
    AssembleGraphicsPipeline(desc_, modules, layout, assembly);
    VkPipeline pipe = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateGraphicsPipelines(device.Handle(), desc_.cache, 1, &assembly.info, nullptr, &pipe); r < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateGraphicsPipelines", r));
    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});
    NameObject(device.Handle(), VK_OBJECT_TYPE_PIPELINE, uint64_t(pipe), desc_.debugName);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    char took[32]; std::snprintf(took, sizeof took, " (%.1f ms)", ms);
    LogInfo() << LogCategoryName{"GraphicsPipeline"} << "Pipeline built: " << DescribePipeline(desc_) << took << End();
    return out;
}
} // namespace FRG::Pipelines

namespace FRG::Commands
{
// ---- Lesson 30: the command buffer's recording state -----------------------------------------------------------------
CommandBuffer::CommandBuffer(VkCommandBuffer handle) noexcept : handle_(handle) {}
VkCommandBuffer CommandBuffer::Handle() const noexcept { return handle_; }
RecordingState CommandBuffer::State() const noexcept { return state_; }
namespace {
const char* StateName(RecordingState s) {
    switch (s) {
        case RecordingState::Initial: return "initial"; case RecordingState::Recording: return "recording";
        case RecordingState::Executable: return "executable"; case RecordingState::Pending: return "pending";
        case RecordingState::Invalid: return "invalid";
    }
    return "?";
}
} // namespace
Result<void> CommandBuffer::Begin(VkCommandBufferUsageFlags usage, const VkCommandBufferInheritanceInfo* inheritance) {
    if (!IsLegalTransition(state_, RecordingState::Recording))
        return Error(ErrorCode::InvalidArgument, std::string("Begin on a ") + StateName(state_) + " command buffer: " +
                     (state_ == RecordingState::Executable || state_ == RecordingState::Invalid ? "Reset it first"
                                                                                                  : "only an initial one can begin"));
    const VkCommandBufferBeginInfo bi = MakeCommandBufferBeginInfo(usage, inheritance);
    FRG_CHECK(vkBeginCommandBuffer(handle_, &bi));
    usage_ = usage;
    state_ = RecordingState::Recording;
    return {};
}
Result<void> CommandBuffer::End() {
    if (state_ != RecordingState::Recording)   // Recording to Executable; Pending to Executable is completion, not End
        return Error(ErrorCode::InvalidArgument, std::string("End on a ") + StateName(state_) + " command buffer: only a recording one can end");
    FRG_CHECK(vkEndCommandBuffer(handle_));
    state_ = RecordingState::Executable;
    return {};
}
Result<void> CommandBuffer::Reset(VkCommandBufferResetFlags flags) {
    if (!IsLegalTransition(state_, RecordingState::Initial))
        return Error(ErrorCode::InvalidArgument, "Reset on a pending command buffer: wait for its execution to complete first");
    FRG_CHECK(vkResetCommandBuffer(handle_, flags));
    state_ = RecordingState::Initial;
    return {};
}
void CommandBuffer::MarkSubmitted() noexcept {
    FRG_ASSERT(IsLegalTransition(state_, RecordingState::Pending), "MarkSubmitted on a command buffer that was not executable");
    if (IsLegalTransition(state_, RecordingState::Pending)) state_ = RecordingState::Pending;
}
void CommandBuffer::MarkComplete() noexcept {
    FRG_ASSERT(state_ == RecordingState::Pending, "MarkComplete on a command buffer that was not pending");
    if (state_ == RecordingState::Pending)
        state_ = (usage_ & VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT) ? RecordingState::Invalid : RecordingState::Executable;
}
Result<CommandPool> CommandPoolBuilder::Build(const Device& device) const { return CommandPool::Create(device, desc_); }
} // namespace FRG::Commands
namespace FRG::Pipelines
{
// ---- Lesson 47: the pipeline cache -----------------------------------------------------------------------------------
void PipelineCache::CacheDeleter::operator()(VkPipelineCache h) const noexcept { if (h && owner) vkDestroyPipelineCache(owner, h, nullptr); }
VkPipelineCache PipelineCache::Handle() const noexcept { return cache_.Get(); }
Result<PipelineCache> PipelineCache::Create(const Device& device, VkPipelineCacheCreateFlags flags) {
    const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo({}, flags);
    VkPipelineCache h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreatePipelineCache(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache", r); LogError() << LogCategoryName{"Pipeline"} << e << End(); return e; }
    PipelineCache out; out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(h, CacheDeleter{device.Handle()}); out.device_ = device.Handle();
    return out;
}
Result<PipelineCache> PipelineCache::FromFile(const Device& device, const std::filesystem::path& path) {
    const std::string full = std::filesystem::absolute(path).generic_string();
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        std::error_code ec;
        const char* why = std::filesystem::exists(path, ec) ? "could not be read" : "does not exist yet";
        LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " " << why << ": starting empty" << End();
        return Create(device);
    }
    std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const VkPhysicalDeviceProperties& p = device.Properties();
    CacheHeader mine; mine.headerSize = 32u; mine.headerVersion = VK_PIPELINE_CACHE_HEADER_VERSION_ONE; mine.vendorId = p.vendorID; mine.deviceId = p.deviceID;
    std::memcpy(mine.uuid, p.pipelineCacheUUID, VK_UUID_SIZE);
    const CacheVerdict verdict = InspectCache(std::as_bytes(std::span(bytes)), mine);
    if (verdict != CacheVerdict::Usable) {
        const char* why = verdict == CacheVerdict::WrongUuid ? "was saved by another driver version"
                        : (verdict == CacheVerdict::WrongVendor || verdict == CacheVerdict::WrongDevice) ? "was saved on another GPU"
                        : "is not a pipeline cache this driver can read";
        LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " " << why << ": starting empty" << End();
        return Create(device);
    }
    const VkPipelineCacheCreateInfo ci = MakePipelineCacheCreateInfo(std::as_bytes(std::span(bytes)));
    VkPipelineCache h = VK_NULL_HANDLE;
    if (vkCreatePipelineCache(device.Handle(), &ci, nullptr, &h) < 0) {                  // never a reason to refuse to start
        LogWarning() << LogCategoryName{"Pipeline"} << "Pipeline cache " << full << " was refused by the driver: starting empty" << End();
        return Create(device);
    }
    PipelineCache out; out.cache_ = UniqueHandle<VkPipelineCache, CacheDeleter>(h, CacheDeleter{device.Handle()}); out.device_ = device.Handle();
    LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache loaded: " << full << " (" << uint64_t(bytes.size()) << " bytes)" << End();
    return out;
}
Result<void> PipelineCache::SaveToFile(const std::filesystem::path& path) const {
    auto fail = [](Error e) -> Result<void> { LogError() << LogCategoryName{"Pipeline"} << e << End(); return e; };   // logged once
    size_t size = 0;
    if (const VkResult r = vkGetPipelineCacheData(device_, cache_.Get(), &size, nullptr); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", r));
    std::vector<char> bytes(size);
    if (const VkResult r = vkGetPipelineCacheData(device_, cache_.Get(), &size, bytes.data()); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", r));
    const std::string full = std::filesystem::absolute(path).generic_string();
    std::ofstream out(path, std::ios::binary);
    if (!out || !out.write(bytes.data(), std::streamsize(size))) {
        Error e(ErrorCode::FileNotFound, "could not write the pipeline cache to " + full); LogError() << LogCategoryName{"Pipeline"} << e << End(); return e; }
    LogInfo() << LogCategoryName{"Pipeline"} << "Pipeline cache saved: " << full << " (" << uint64_t(size) << " bytes)" << End();
    return {};
}
} // namespace FRG::Pipelines
namespace FRG::Descriptors
{
// ---- Lesson 31: writing descriptors ------------------------------------------------------------------------------------
void DescriptorWriter::Update(const Device& device, VkDescriptorSet set) {
    const std::vector<VkWriteDescriptorSet> writes = MakeWrites(set);
    vkUpdateDescriptorSets(device.Handle(), uint32_t(writes.size()), writes.data(), 0, nullptr);
}
} // namespace FRG::Descriptors

namespace FRG::Pipelines
{
// Found by the exerciser: the PipelineCache overloads were declared and never written.
ComputePipelineBuilder& ComputePipelineBuilder::SetCache(const PipelineCache& cache) { return SetCache(cache.Handle()); }
} // namespace FRG::Pipelines
namespace FRG::Pipelines
{
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(const PipelineCache& cache) { return SetCache(cache.Handle()); }
} // namespace FRG::Pipelines

namespace FRG::Descriptors
{
// ---- Lesson 55: layouts from reflection ------------------------------------------------------------------------------
DescriptorSetLayoutBuilder& DescriptorSetLayoutBuilder::AddFromReflection(const ReflectionResult& reflection, uint32_t set) {
    const VkShaderStageFlags stage = ToVulkan(reflection.stage);
    for (const ReflectedBinding& b : reflection.bindings) {
        if (b.set != set) continue;
        auto it = std::find_if(desc_.bindings.begin(), desc_.bindings.end(), [&](const DescriptorBinding& d) { return d.binding == b.binding; });
        if (it != desc_.bindings.end()) { it->stages |= stage; continue; }           // another stage reflected it first: one binding, both stages
        AddBinding(b.binding, b.type, stage, b.count);
    }
    return *this;
}
} // namespace FRG::Descriptors
namespace FRG::Pipelines
{
namespace {
// A push block both stages declare the same way becomes one range with both stages: Vulkan refuses two ranges for one stage.
void AddReflectedPushConstants(std::vector<VkPushConstantRange>& ranges, const ReflectionResult& r) {
    if (!r.pushConstantSize) return;
    const VkShaderStageFlags stage = ToVulkan(r.stage);
    for (VkPushConstantRange& x : ranges) if (x.offset == 0u && x.size == r.pushConstantSize) { x.stageFlags |= stage; return; }
    ranges.push_back({stage, 0u, r.pushConstantSize});
}
} // namespace
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddLayoutFromReflection(const ReflectionResult& r) { AddReflectedPushConstants(desc_.pushConstants, r); return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddLayoutFromReflection(const ReflectionResult& r) { AddReflectedPushConstants(desc_.pushConstants, r); return *this; }
} // namespace FRG::Pipelines

namespace FRG::Devices
{
// ---- Lesson 30: the bindless table ------------------------------------------------------------------------------------
DeviceBuilder& DeviceBuilder::SetDescriptorIndexing(bool enabled) { desc_.features.descriptorIndexing = enabled; return *this; }
} // namespace FRG::Devices
namespace FRG::Descriptors
{
std::string MissingDescriptorIndexing(const VkPhysicalDeviceVulkan12Features& enabled) {
    const std::pair<VkBool32, const char*> needed[] = {
        {enabled.runtimeDescriptorArray, "runtimeDescriptorArray"},
        {enabled.descriptorBindingPartiallyBound, "descriptorBindingPartiallyBound"},
        {enabled.descriptorBindingSampledImageUpdateAfterBind, "descriptorBindingSampledImageUpdateAfterBind"},
        {enabled.descriptorBindingUpdateUnusedWhilePending, "descriptorBindingUpdateUnusedWhilePending"},
        {enabled.descriptorBindingVariableDescriptorCount, "descriptorBindingVariableDescriptorCount"},
        {enabled.shaderSampledImageArrayNonUniformIndexing, "shaderSampledImageArrayNonUniformIndexing"},
    };
    std::string missing;
    for (const auto& [on, name] : needed)
        if (on != VK_TRUE) missing += (missing.empty() ? "" : ", ") + std::string(name);
    return missing;
}
Result<BindlessTable> BindlessTable::Create(const Device& device, uint32_t capacity, uint32_t framesInFlight) {
    auto fail = [](Error e) { LogError() << LogCategoryName{"Bindless"} << e << End(); return e; };
    const std::string missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());
    if (!missing.empty())
        return fail(Error(ErrorCode::FeatureUnsupported, "a bindless table needs descriptor indexing; the device was made without " +
                                                         missing + ": DeviceFeatureSet::DescriptorIndexing(), or DeviceBuilder::SetDescriptorIndexing(true)"));
    if (capacity == 0u) return fail(Error(ErrorCode::InvalidArgument, "a bindless table of capacity 0"));
    BindlessTable out; out.device_ = device.Handle(); out.capacity_ = capacity;
    out.slots_ = BindlessIndexAllocator{capacity, framesInFlight};
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_ALL, capacity)
                      .SetBindingFlags(RequiredBindingFlags()).AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(device);
    if (!layout) return layout.GetError();
    out.layout_ = std::move(*layout);
    auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, capacity)
                    .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(device);
    if (!sets) return sets.GetError();
    out.sets_.emplace(std::move(sets).Value());
    auto set = out.sets_->Allocate(out.layout_, capacity);
    if (!set) return set.GetError();
    out.set_ = *set;
    return out;
}
Result<uint32_t> BindlessTable::Add(VkImageView view, VkSampler sampler) {
    const std::optional<uint32_t> index = slots_.Acquire();
    if (!index) {
        Error e(ErrorCode::OutOfMemory, "the bindless table is full: " + std::to_string(capacity_) + " slots, " +
                std::to_string(slots_.InUse()) + " in use and " + std::to_string(slots_.Pending()) + " removed and waiting for the frames in flight");
        LogError() << LogCategoryName{"Bindless"} << e << End();
        return e;
    }
    const VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{}; w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w.dstSet = set_; w.dstBinding = 0; w.dstArrayElement = *index;
    w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii;
    vkUpdateDescriptorSets(device_, 1, &w, 0, nullptr);
    return *index;
}
bool BindlessTable::Remove(uint32_t index) { return slots_.Release(index); }
void BindlessTable::EndFrame() { slots_.EndFrame(); }
VkDescriptorSet BindlessTable::Handle() const noexcept { return set_; }
uint32_t BindlessTable::Capacity() const noexcept { return capacity_; }
uint32_t BindlessTable::Used() const noexcept { return slots_.InUse(); }
uint32_t BindlessTable::Pending() const noexcept { return slots_.Pending(); }
VkDescriptorSetLayout BindlessTable::Layout() const noexcept { return layout_.Handle(); }
} // namespace FRG::Descriptors

namespace FRG::Pipelines
{
// Found by a sweep of builder methods taking engine objects: declared, never written, because no test creates engine objects.
ComputePipelineBuilder& ComputePipelineBuilder::SetShader(const ShaderModule& module) { return SetShader(module.Handle()); }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddShader(const ShaderModule& module) { return AddShader(module.Handle(), module.Stage()); }
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout) { return AddDescriptorSetLayout(layout.Handle()); }
} // namespace FRG::Pipelines

namespace FRG::Core
{
} // namespace FRG::Core

namespace FRG::Presentation
{
// ---- Lesson 36: the surface and the swapchain -------------------------------------------------------------------------
void Surface::SurfaceDeleter::operator()(VkSurfaceKHR h) const noexcept { if (h && owner) vkDestroySurfaceKHR(owner, h, nullptr); }
Result<Surface> Surface::Adopt(const Instance& instance, VkSurfaceKHR surface) {
    if (!surface) return Error(ErrorCode::InvalidArgument, "Surface::Adopt was given a null surface");
    Surface out; out.surface_ = UniqueHandle<VkSurfaceKHR, SurfaceDeleter>(surface, SurfaceDeleter{instance.Handle()});
    return out;
}
VkSurfaceKHR Surface::Handle() const noexcept { return surface_.Get(); }

namespace {
SurfaceCapabilities ReadCapabilities(VkPhysicalDevice pd, VkSurfaceKHR surface) {
    VkSurfaceCapabilitiesKHR c{}; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surface, &c);
    SurfaceCapabilities out;
    out.minImageCount = c.minImageCount; out.maxImageCount = c.maxImageCount; out.currentExtent = c.currentExtent;
    out.minImageExtent = c.minImageExtent; out.maxImageExtent = c.maxImageExtent; out.supportedTransforms = c.supportedTransforms;
    out.currentTransform = c.currentTransform; out.supportedCompositeAlpha = c.supportedCompositeAlpha; out.supportedUsage = c.supportedUsageFlags;
    out.maxImageArrayLayers = c.maxImageArrayLayers;
    uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surface, &n, nullptr); out.formats.resize(n); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surface, &n, out.formats.data());
    n = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surface, &n, nullptr); out.presentModes.resize(n); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surface, &n, out.presentModes.data());
    return out;
}
} // namespace

void Swapchain::SwapchainDeleter::operator()(VkSwapchainKHR h) const noexcept { if (h && owner) vkDestroySwapchainKHR(owner, h, nullptr); }
Swapchain::~Swapchain() { if (device_ && swapchain_.Get()) (void)device_->WaitIdle(); }
VkFormat Swapchain::ColorFormat() const noexcept { return colorFormat_; }
VkFormat Swapchain::DepthFormat() const noexcept { return depthFormat_; }
VkExtent2D Swapchain::Extent() const noexcept { return extent_; }
uint32_t Swapchain::ImageCount() const noexcept { return uint32_t(images_.size()); }

Result<void> Swapchain::Build(VkExtent2D extent, VkSwapchainKHR old) {
    // fail: for an error nothing has logged yet (found here; PlanSwapchain, FindSupportedFormat, AllocatePrimary). One a callee
    // has logged is returned with a frame added: each failure is logged once, where it is found.
    auto fail = [](Error e) { LogError() << LogCategoryName{"Swapchain"} << e << End(); return e; };
    const SurfaceCapabilities caps = ReadCapabilities(device_->PhysicalHandle(), surface_);
    SwapchainDesc d = desc_;
    if (extent.width && extent.height) d.preferredExtent = extent;
    auto plan = PlanSwapchain(caps, d);
    if (!plan) {
        if (plan.GetError().Code() == ErrorCode::WindowMinimized) return plan.GetError();     // not a failure: wait for a size
        return fail(plan.GetError());
    }
    if (plan->presentModeFellBack)
        LogWarning() << LogCategoryName{"Swapchain"} << "Present mode " << d.presentModes.front() << " is not offered: using " << plan->presentMode << End();
    if (plan->formatFellBack)
        LogWarning() << LogCategoryName{"Swapchain"} << "Format " << d.preferredFormat << " is not offered: using " << plan->format.format << End();
    const VkSwapchainCreateInfoKHR ci = MakeSwapchainCreateInfo(d, *plan, surface_, old);
    VkSwapchainKHR handle = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateSwapchainKHR(device_->Handle(), &ci, nullptr, &handle); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateSwapchainKHR", r));
    device_->SetObjectName(VK_OBJECT_TYPE_SWAPCHAIN_KHR, uint64_t(handle), d.debugName);
    // The old images' views and the old depth image go before the old swapchain does.
    images_.clear(); depthImage_.reset(); renderFinished_.clear();
    swapchain_ = UniqueHandle<VkSwapchainKHR, SwapchainDeleter>(handle, SwapchainDeleter{device_->Handle()});
    extent_ = plan->extent; colorFormat_ = plan->format.format;
    uint32_t n = 0; vkGetSwapchainImagesKHR(device_->Handle(), handle, &n, nullptr);
    std::vector<VkImage> raw(n); vkGetSwapchainImagesKHR(device_->Handle(), handle, &n, raw.data());
    for (VkImage img : raw) {
        ImageDesc id; id.extent = extent_; id.format = colorFormat_; id.usage = d.imageUsage | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; id.aspect = VK_IMAGE_ASPECT_COLOR_BIT; id.arrayLayers = d.arrayLayers;
        auto w = Image::Wrap(*device_, img, id); if (!w) return std::move(w).GetError().Context("wrapping a swapchain image");
        images_.push_back(std::move(*w));
        auto sem = Semaphore::Create(*device_); if (!sem) return std::move(sem).GetError().Context("making a render-finished semaphore");
        renderFinished_.push_back(std::move(*sem));
    }
    depthFormat_ = VK_FORMAT_UNDEFINED;
    if (d.enableDepth) {
        auto f = device_->FindSupportedFormat(d.depthFormats, VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
        if (!f) return fail(f.GetError());
        depthFormat_ = *f;
        ImageDesc dd; dd.extent = extent_; dd.format = depthFormat_; dd.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT; dd.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        auto di = Image::Create(*device_, *allocator_, dd); if (!di) return std::move(di).GetError().Context("making the depth image");
        depthImage_.emplace(std::move(*di));
    }
    while (frames_.size() < std::max(1u, d.framesInFlight)) {                   // frame slots outlive a recreate
        CommandPoolDesc pd; pd.queueFamily = device_->GraphicsQueue().FamilyIndex(); pd.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        auto pool = CommandPool::Create(*device_, pd); if (!pool) return std::move(pool).GetError().Context("making a frame slot's command pool");
        auto cb = pool->AllocatePrimary(); if (!cb) return fail(cb.GetError());
        auto sem = Semaphore::Create(*device_); if (!sem) return std::move(sem).GetError().Context("making a frame slot's semaphore");
        FenceDesc fd; fd.signalled = true;                                        // so the first wait on each slot returns at once
        auto fence = Fence::Create(*device_, fd); if (!fence) return std::move(fence).GetError().Context("making a frame slot's fence");
        frames_.push_back(FrameResources{std::move(*pool), *cb, std::move(*sem), std::move(*fence)});
    }
    SwapchainPlan made = *plan; made.imageCount = uint32_t(images_.size());           // what Vulkan made: minImageCount is a minimum
    LogInfo() << LogCategoryName{"Swapchain"} << (old ? "Swapchain recreated: " : "Swapchain created: ") << DescribeSwapchain(made) << End();
    return {};
}
Result<Swapchain> Swapchain::Create(const Device& device, MemoryAllocator& allocator, const Surface& surface, const SwapchainDesc& desc) {
    Swapchain out; out.device_ = &device; out.allocator_ = &allocator; out.surface_ = surface.Handle(); out.desc_ = desc;
    if (auto r = out.Build(desc.preferredExtent, VK_NULL_HANDLE); !r) return r.GetError();
    return out;
}
Result<void> Swapchain::Recreate(VkExtent2D newExtent) {
    if (auto w = device_->WaitIdle(); !w) return w.GetError();
    return Build(newExtent, swapchain_.Get());
}
Result<FrameContext> Swapchain::BeginFrame() {
    FrameResources& f = frames_[frameIndex_];
    if (auto w = f.inFlight.Wait(); !w) return w.GetError();
    uint32_t index = 0;
    const VkResult r = vkAcquireNextImageKHR(device_->Handle(), swapchain_.Get(), UINT64_MAX, f.imageAvailable.Handle(), VK_NULL_HANDLE, &index);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) return Error(ErrorCode::NotSupported, "the swapchain is out of date: Recreate, and skip this frame", r);
    if (r < 0) { Error e(ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", r); LogError() << LogCategoryName{"Swapchain"} << e << End(); return e; }
    // The fence is reset only now. Reset before an acquire that fails, and it is never signalled again: the next BeginFrame waits for ever.
    if (auto rs = f.inFlight.Reset(); !rs) return rs.GetError();
    if (auto rp = f.commandPool.Reset(); !rp) return rp.GetError();
    VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    FRG_CHECK(vkBeginCommandBuffer(f.commandBuffer, &bi));
    // The colour image waits for the presentation engine: its source half is the stage the submit waits on the acquire
    // semaphore at. The depth image waits for the frame before, which may still be writing it.
    VkImageMemoryBarrier2 b[2]{};
    b[0] = MakeImageBarrier(images_[index].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    uint32_t count = 1u;
    if (depthImage_) {
        const VkImageAspectFlags aspect = AspectFromFormat(depthFormat_);
        const bool stencil = (aspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u;
        b[1] = MakeImageBarrier(depthImage_->Handle(), aspect, VK_IMAGE_LAYOUT_UNDEFINED,
                                stencil ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        b[1].srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        b[1].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        count = 2u;
    }
    VkDependencyInfo dep{}; dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; dep.imageMemoryBarrierCount = count; dep.pImageMemoryBarriers = b;
    vkCmdPipelineBarrier2(f.commandBuffer, &dep);
    FrameContext ctx; ctx.commandBuffer = f.commandBuffer; ctx.colorImage = images_[index].Handle(); ctx.colorView = images_[index].View();
    ctx.depthImage = depthImage_ ? depthImage_->Handle() : VK_NULL_HANDLE;
    ctx.depthView = depthImage_ ? depthImage_->View() : VK_NULL_HANDLE; ctx.extent = extent_; ctx.imageIndex = index; ctx.frameIndex = frameIndex_;
    return ctx;                                                                     // VK_SUBOPTIMAL_KHR: the image is usable; recreate afterwards
}
Result<void> Swapchain::EndFrame(const FrameContext& frame) {
    FrameResources& f = frames_[frame.frameIndex];
    TransitionImage(frame.commandBuffer, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    FRG_CHECK(vkEndCommandBuffer(frame.commandBuffer));
    // The wait is per frame slot; the signal per swapchain image. The same index for both is the Lesson 37 bug.
    const VkSemaphore renderFinished = renderFinished_[frame.imageIndex].Handle();
    // Written out, as Lesson 36 writes it: SubmitBuilder is Lesson 59's.
    VkSemaphoreSubmitInfo wait{}; wait.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; wait.semaphore = f.imageAvailable.Handle();
    wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSemaphoreSubmitInfo signal{}; signal.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO; signal.semaphore = renderFinished;
    signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkCommandBufferSubmitInfo commands{}; commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO; commands.commandBuffer = frame.commandBuffer;
    VkSubmitInfo2 submit{}; submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.waitSemaphoreInfoCount = 1u; submit.pWaitSemaphoreInfos = &wait; submit.commandBufferInfoCount = 1u; submit.pCommandBufferInfos = &commands;
    submit.signalSemaphoreInfoCount = 1u; submit.pSignalSemaphoreInfos = &signal;
    if (auto s = device_->GraphicsQueue().Submit(submit, f.inFlight.Handle()); !s) return s.GetError();
    const VkSwapchainKHR sc = swapchain_.Get();
    VkPresentInfoKHR pi{}; pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &renderFinished;
    pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &frame.imageIndex;
    const VkResult r = vkQueuePresentKHR(device_->GraphicsQueue().Handle(), &pi);
    frameIndex_ = (frameIndex_ + 1u) % uint32_t(frames_.size());
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) return Error(ErrorCode::NotSupported, "the swapchain no longer matches the surface: Recreate", r);
    if (r < 0) { Error e(ErrorCode::VulkanCallFailed, "vkQueuePresentKHR", r); LogError() << LogCategoryName{"Swapchain"} << e << End(); return e; }
    return {};
}
Result<Swapchain> SwapchainBuilder::Build(const Device& device, MemoryAllocator& allocator, const Surface& surface) const {
    return Swapchain::Create(device, allocator, surface, desc_);
}
} // namespace FRG::Presentation

namespace FRG::Sync
{
// Found by the scan once it joined declarations spread over several lines.
Result<Semaphore> Semaphore::CreateTimeline(const Device& device, uint64_t initialValue) {
    SemaphoreDesc d; d.timeline = true; d.initialValue = initialValue; return Create(device, d);
}
Result<void> Semaphore::WaitValue(uint64_t value, uint64_t timeoutNanoseconds) const {
    if (!timeline_) return Error(ErrorCode::InvalidArgument, "WaitValue on a binary semaphore: only a timeline has a value to wait for");
    const VkSemaphore s = semaphore_.Get();
    VkSemaphoreWaitInfo wi{}; wi.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO; wi.semaphoreCount = 1; wi.pSemaphores = &s; wi.pValues = &value;
    const VkResult r = vkWaitSemaphores(device_, &wi, timeoutNanoseconds);
    if (r == VK_SUCCESS) return {};
    if (r == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the timeline did not reach " + std::to_string(value) + " in time", r);
    Error e(r == VK_ERROR_DEVICE_LOST ? ErrorCode::DeviceLostDuringWait : ErrorCode::VulkanCallFailed, "vkWaitSemaphores", r);
    LogError() << LogCategoryName{"Sync"} << e << End();
    return e;
}
} // namespace FRG::Sync
namespace FRG::Resources
{
Result<Buffer> StageUpload(const Device& device, MemoryAllocator& allocator, VkCommandBuffer commandBuffer, Buffer& destination, std::span<const std::byte> data) {
    if (!(destination.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT))   // no copy may write it (VUID-vkCmdCopyBuffer-dstBuffer-00120)
        return Error(ErrorCode::InvalidArgument, "the destination was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT, so no copy can write it");
    if (data.size() > destination.Size()) return Error(ErrorCode::InvalidArgument, "the upload is larger than the destination buffer");
    BufferDesc sd; sd.size = std::max<VkDeviceSize>(data.size(), 1u); sd.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT; sd.memory = MemoryUsage::HostVisible; sd.debugName = "staging";
    auto staging = Buffer::Create(device, allocator, sd);
    if (!staging) return staging.GetError();
    if (auto w = staging->Write(data); !w) return w.GetError();
    if (!data.empty()) { const VkBufferCopy region{0, 0, data.size()}; vkCmdCopyBuffer(commandBuffer, staging->Handle(), destination.Handle(), 1, &region); }
    return staging;                                         // alive until the copy has executed: the caller's to keep
}
} // namespace FRG::Resources
namespace FRG::Pipelines
{
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddVertexLayoutFromReflection(const ReflectionResult& reflection, uint32_t binding, uint32_t stride) {
    static const VkFormat kFloats[5] = {VK_FORMAT_UNDEFINED, VK_FORMAT_R32_SFLOAT, VK_FORMAT_R32G32_SFLOAT, VK_FORMAT_R32G32B32_SFLOAT, VK_FORMAT_R32G32B32A32_SFLOAT};
    AddVertexBinding(binding, stride);
    uint32_t offset = 0;
    for (const ReflectedIoVariable& in : reflection.inputs) {              // ReflectSpirv sorts them by location
        const uint32_t n = std::min(std::max(in.componentCount, 1u), 4u);
        AddVertexAttribute(in.location, binding, kFloats[n], offset);
        offset += 4u * n;
    }
    return *this;
}
} // namespace FRG::Pipelines

namespace FRG::Pipelines
{
// ---- Lessons 99 and 153: specialization constants and stage flags through the builders --------------------------------
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetSpecialization(ShaderStage stage, const Specialization& specialization) {
    for (auto it = desc_.stages.rbegin(); it != desc_.stages.rend(); ++it) if (it->stage == stage) { it->specialization = &specialization; return *this; }
    AssertionFailed("a stage of this kind was added", "SetSpecialization for a stage the pipeline does not have");
    return *this;
}
ComputePipelineBuilder& ComputePipelineBuilder::SetSpecialization(const Specialization& specialization) { desc_.shader.specialization = &specialization; return *this; }
ComputePipelineBuilder& ComputePipelineBuilder::AddStageFlags(VkPipelineShaderStageCreateFlags flags) { desc_.shader.flags |= flags; return *this; }
} // namespace FRG::Pipelines

// ---- Lesson 22: primitive assembly -------------------------------------------------------------------------------------
#include <Rasterizer/PrimitiveAssembly.hpp>
#include <Rasterizer/LinesAndPoints.hpp>
#include <Rasterizer/Clipping.hpp>
namespace FRG::Rasterizer
{
uint32_t VerticesPerPrimitive(VkPrimitiveTopology t, uint32_t patch) noexcept {
    switch (t) {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return 1u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return 3u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY: case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY: return 4u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY: case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY: return 6u;
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST: return patch;
    default: return 0u;
    }
}
uint32_t PrimitiveCount(VkPrimitiveTopology t, uint32_t n, uint32_t patch) noexcept {
    switch (t) {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return n;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: return n / 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return n >= 1u ? n - 1u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: return n / 3u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return n >= 2u ? n - 2u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY: return n / 4u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY: return n >= 3u ? n - 3u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY: return n / 6u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY: return n >= 4u ? (n - 4u) / 2u : 0u;
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST: return patch ? n / patch : 0u;
    default: return 0u;
    }
}
std::vector<uint32_t> PrimitiveVertices(VkPrimitiveTopology t, uint32_t n, uint32_t i, uint32_t patch) {
    const uint32_t count = PrimitiveCount(t, n, patch);
    if (i >= count) return {};
    switch (t) {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return {i};
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: return {2u * i, 2u * i + 1u};
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return {i, i + 1u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: return {3u * i, 3u * i + 1u, 3u * i + 2u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: return {i, i + 1u + i % 2u, i + 2u - i % 2u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return {i + 1u, i + 2u, 0u};
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY: return {4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u};
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY: return {i, i + 1u, i + 2u, i + 3u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY: return {6u * i, 6u * i + 1u, 6u * i + 2u, 6u * i + 3u, 6u * i + 4u, 6u * i + 5u};
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY: {
        const uint32_t v = 2u * i;
        if (count == 1u) return {0u, 1u, 2u, 5u, 4u, 3u};
        if (i == 0u) return {v, v + 1u, v + 2u, v + 6u, v + 4u, v + 3u};
        const bool last = i == count - 1u;
        if (i % 2u == 1u) return {v, v + 3u, v + 4u, last ? v + 5u : v + 6u, v + 2u, v - 2u};
        return {v, v - 2u, v + 2u, last ? v + 5u : v + 6u, v + 4u, v + 3u};
    }
    case VK_PRIMITIVE_TOPOLOGY_PATCH_LIST: { std::vector<uint32_t> p; for (uint32_t k = 0; k < patch; ++k) p.push_back(patch * i + k); return p; }
    default: return {};
    }
}
std::optional<uint32_t> ProvokingVertexOf(VkPrimitiveTopology t, uint32_t n, uint32_t i, ProvokingVertex mode, uint32_t patch) {
    if (t == VK_PRIMITIVE_TOPOLOGY_PATCH_LIST || i >= PrimitiveCount(t, n, patch)) return std::nullopt;
    const bool first = mode == ProvokingVertex::First;
    switch (t) {
    case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return i;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: return first ? 2u * i : 2u * i + 1u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return first ? i : i + 1u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST: return first ? 3u * i : 3u * i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP: return first ? i : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return first ? i + 1u : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY: return first ? 4u * i + 1u : 4u * i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY: return first ? i + 1u : i + 2u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY: return first ? 6u * i : 6u * i + 4u;
    case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY: return first ? 2u * i : 2u * i + 4u;
    default: return std::nullopt;
    }
}
uint32_t RestartIndex(VkIndexType type) noexcept {
    switch (type) {
    case VK_INDEX_TYPE_UINT16: return 0xFFFFu;
    case VK_INDEX_TYPE_UINT32: return 0xFFFFFFFFu;
    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFu;
    default: return 0u;
    }
}
std::vector<IndexRun> SplitAtRestart(std::span<const uint32_t> indices, VkIndexType type) {
    const uint32_t restart = RestartIndex(type);
    std::vector<IndexRun> runs;
    size_t start = 0u;
    for (size_t k = 0; k <= indices.size(); ++k) {            // size_t: k reaches the size itself without wrapping
        if (k == indices.size() || (restart != 0u && indices[k] == restart)) {
            if (k > start) runs.push_back({uint32_t(start), uint32_t(k - start)});
            start = k + 1u;
        }
    }
    return runs;
}
bool RestartAllowedWithoutFeature(VkPrimitiveTopology t) noexcept {
    return t == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN ||
           t == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY || t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP_WITH_ADJACENCY;
}
} // namespace FRG::Rasterizer
namespace FRG::Pipelines
{
// ---- Lesson 23: lines, points and polygon mode --------------------------------------------------------------------------
std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const DeviceFeatures& on) {
    std::vector<std::string> missing;
    const VkPolygonMode mode = desc.rasterization.polygonMode;
    if ((mode == VK_POLYGON_MODE_LINE || mode == VK_POLYGON_MODE_POINT) && !on.fillModeNonSolid)
        missing.push_back(std::string("polygon mode ") + (mode == VK_POLYGON_MODE_LINE ? "LINE" : "POINT") + " needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)");
    const bool dynamicWidth = std::find(desc.dynamicStates.begin(), desc.dynamicStates.end(), VK_DYNAMIC_STATE_LINE_WIDTH) != desc.dynamicStates.end();
    if (desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !on.wideLines) {
        char w[32]; std::snprintf(w, sizeof w, "%g", double(desc.rasterization.lineWidth));
        missing.push_back(std::string("a line width of ") + w + " needs the wideLines feature: DeviceBuilder::SetWideLines(true)");
    }
    if (desc.rasterization.depthClampEnable && !on.depthClamp)                     // Lesson 24
        missing.push_back("depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)");
    const bool dynamicBias = std::find(desc.dynamicStates.begin(), desc.dynamicStates.end(), VK_DYNAMIC_STATE_DEPTH_BIAS) != desc.dynamicStates.end();
    if (desc.rasterization.depthBiasEnable && desc.rasterization.depthBiasClamp != 0.0f && !dynamicBias && !on.depthBiasClamp) {   // Lesson 25
        char c[32]; std::snprintf(c, sizeof c, "%g", double(desc.rasterization.depthBiasClamp));
        missing.push_back(std::string("a depth bias clamp of ") + c + " needs the depthBiasClamp feature: DeviceBuilder::SetDepthBiasClamp(true)");
    }
    if (desc.multisample.sampleShadingEnable && !on.sampleRateShading)                 // Lesson 45
        missing.push_back("sample shading needs the sampleRateShading feature: DeviceBuilder::SetSampleRateShading(true)");
    if (desc.multisample.alphaToOneEnable && !on.alphaToOne)
        missing.push_back("alpha to one needs the alphaToOne feature: DeviceBuilder::SetAlphaToOne(true)");
    return missing;
}
} // namespace FRG::Pipelines
namespace FRG::Rasterizer
{
PointCoverage PointCovers(float x, float y, float px, float py, float size) noexcept {
    const float dx = std::fabs(x - px), dy = std::fabs(y - py), half = size * 0.5f;
    if (dx > half || dy > half) return PointCoverage::Outside;
    if (dx == half || dy == half) return PointCoverage::OnEdge;
    return PointCoverage::Inside;
}
PointCoordinate PointCoord(float x, float y, float px, float py, float size) noexcept {
    return PointCoordinate{0.5f + (x - px) / size, 0.5f + (y - py) / size};
}
namespace {
// The nearest whole number to num / den (den > 0), and whether num / den lies exactly halfway between two.
int32_t NearestOf(int64_t num, int64_t den, bool& tie) {
    int64_t q = num / den, r = num % den;
    if (r < 0) { q -= 1; r += den; }                            // floor division: r in [0, den)
    tie = 2 * r == den;
    return int32_t(2 * r > den ? q + 1 : q);                    // a tie rounds down here; the caller decides it
}
}
std::vector<Pixel> BresenhamLine(Pixel from, Pixel to) {
    std::vector<Pixel> out;
    const int64_t dx = int64_t(to.x) - from.x, dy = int64_t(to.y) - from.y;
    if (std::llabs(dy) <= std::llabs(dx)) {
        const int64_t step = dx > 0 ? 1 : -1;
        for (int64_t k = 0; k < std::llabs(dx); ++k) {
            const int64_t x = from.x + k * step;
            // y = from.y + (x - from.x) * dy / dx, exactly, as num / den with den > 0
            int64_t num = int64_t(from.y) * dx + (x - from.x) * dy, den = dx;
            if (den < 0) { num = -num; den = -den; }
            bool tie = false;
            int32_t y = NearestOf(num, den, tie);
            if (tie && dx * dy > 0) y += 1;                     // slope positive: the larger y
            out.push_back(Pixel{int32_t(x), y});
        }
    } else {
        const int64_t step = dy > 0 ? 1 : -1;
        for (int64_t k = 0; k < std::llabs(dy); ++k) {
            const int64_t y = from.y + k * step;
            int64_t num = int64_t(from.x) * dy + (y - from.y) * dx, den = dy;
            if (den < 0) { num = -num; den = -den; }
            bool tie = false;
            const int32_t x = NearestOf(num, den, tie);         // y-major: a tie takes the smaller x
            out.push_back(Pixel{x, int32_t(y)});
        }
    }
    return out;
}
std::vector<std::string> CheckBresenhamLine(Pixel from, Pixel to, std::span<const Pixel> drawn) {
    std::vector<std::string> problems;
    const std::vector<Pixel> ref = BresenhamLine(from, to);
    const bool xMajor = std::llabs(int64_t(to.y) - from.y) <= std::llabs(int64_t(to.x) - from.x);
    const auto major = [&](const Pixel& p) { return xMajor ? p.x : p.y; };
    const char* line = xMajor ? "column" : "row";
    const int64_t diff = int64_t(drawn.size()) - int64_t(ref.size());
    if (diff > 1 || diff < -1)
        problems.push_back(std::to_string(drawn.size()) + " pixels, where the diamond-exit rule makes " + std::to_string(ref.size()) + ": more than one apart");
    for (size_t i = 0; i < drawn.size(); ++i)
        for (size_t j = 0; j < i; ++j)
            if (major(drawn[i]) == major(drawn[j]))
                problems.push_back(std::string("two pixels in ") + line + " " + std::to_string(major(drawn[i])));
    for (const Pixel& p : drawn) {
        bool near = false;                                      // within one unit, in x and in y, of a pixel of the rule's line
        for (const Pixel& r : ref)
            if (std::llabs(int64_t(r.x) - p.x) <= 1 && std::llabs(int64_t(r.y) - p.y) <= 1) near = true;
        if (!near)
            problems.push_back("pixel (" + std::to_string(p.x) + ", " + std::to_string(p.y) + ") is more than one unit from every pixel of the diamond-exit rule's line");
    }
    return problems;
}
uint32_t BresenhamWidth(float width, float rangeMin, float rangeMax) noexcept {
    float w = std::round(width);
    w = std::clamp(w, std::round(rangeMin), std::round(rangeMax));
    return w < 1.0f ? 1u : uint32_t(w);
}
bool StippleKeeps(uint16_t pattern, uint32_t factor, uint32_t counter) noexcept {
    if (factor < 1u || factor > 256u) return false;
    return ((pattern >> ((counter / factor) % 16u)) & 1u) != 0u;
}
// ---- Lesson 24: clipping, depth clamp and the viewport ----------------------------------------------------------------

uint32_t OutsidePlanes(const ClipPosition& p, bool depthClip) noexcept
{
    uint32_t outside = 0u;
    if (p.x < -p.w) outside |= ClipPlane::MinusX;
    if (p.x > p.w)  outside |= ClipPlane::PlusX;
    if (p.y < -p.w) outside |= ClipPlane::MinusY;
    if (p.y > p.w)  outside |= ClipPlane::PlusY;
    if (depthClip)                                              // depth clamp on: no near or far plane
    {
        if (p.z < 0.0f) outside |= ClipPlane::Near;
        if (p.z > p.w)  outside |= ClipPlane::Far;
    }
    return outside;
}

float ClampDepth(float depth, const VkViewport& viewport) noexcept
{
    const float low = std::min(viewport.minDepth, viewport.maxDepth);    // the range may run either way
    const float high = std::max(viewport.minDepth, viewport.maxDepth);
    return std::clamp(depth, low, high);
}

FramebufferPosition ToFramebuffer(const ClipPosition& p, const VkViewport& viewport) noexcept
{
    const float xd = p.x / p.w, yd = p.y / p.w, zd = p.z / p.w;        // normalised device coordinates
    return FramebufferPosition{viewport.width * 0.5f * xd + viewport.x + viewport.width * 0.5f,
                               viewport.height * 0.5f * yd + viewport.y + viewport.height * 0.5f,
                               (viewport.maxDepth - viewport.minDepth) * zd + viewport.minDepth};
}

VkViewport FlippedViewport(float width, float height, float minDepth, float maxDepth) noexcept
{
    return VkViewport{0.0f, height, width, -height, minDepth, maxDepth};
}

namespace
{
// The signed distance of p from one plane of the view volume: 0 or more is inside it.
float ClipDistanceTo(const ClipPosition& p, int plane) noexcept
{
    switch (plane)
    {
    case 0: return p.w + p.x;                                   // -w <= x
    case 1: return p.w - p.x;                                   //  x <= w
    case 2: return p.w + p.y;
    case 3: return p.w - p.y;
    case 4: return p.z;                                         //  0 <= z
    default: return p.w - p.z;                                  //  z <= w
    }
}
} // namespace

std::vector<ClipPosition> ClipPolygon(std::span<const ClipPosition> polygon, bool depthClip)
{
    std::vector<ClipPosition> in(polygon.begin(), polygon.end());
    const int planes = depthClip ? 6 : 4;
    for (int plane = 0; plane < planes && !in.empty(); ++plane)
    {
        std::vector<ClipPosition> out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            const ClipPosition& a = in[i];
            const ClipPosition& b = in[(i + 1) % in.size()];        // the edge from a to the next vertex, the last to the first
            const float da = ClipDistanceTo(a, plane), db = ClipDistanceTo(b, plane);
            if (da >= 0.0f)
                out.push_back(a);
            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))   // the edge crosses the plane: a new vertex on it
            {
                const float t = da / (da - db);
                out.push_back(ClipPosition{a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});
            }
        }
        in = std::move(out);
    }
    return in;
}

std::vector<std::string> ViewportProblems(const VkViewport& v, const VkPhysicalDeviceLimits& limits)
{
    std::vector<std::string> problems;
    const float maxW = static_cast<float>(limits.maxViewportDimensions[0]);
    const float maxH = static_cast<float>(limits.maxViewportDimensions[1]);
    const float lo = limits.viewportBoundsRange[0], hi = limits.viewportBoundsRange[1];
    if (!(v.width > 0.0f)) problems.push_back("the width must be more than 0 (VUID-VkViewport-width-01770)");
    if (v.width > maxW) problems.push_back("the width is more than maxViewportDimensions[0] (VUID-VkViewport-width-01771)");
    if (std::fabs(v.height) > maxH) problems.push_back("the height is more than maxViewportDimensions[1] (VUID-VkViewport-height-01773)");
    if (v.x < lo) problems.push_back("x is below viewportBoundsRange[0] (VUID-VkViewport-x-01774)");
    if (v.x + v.width > hi) problems.push_back("x + width is above viewportBoundsRange[1] (VUID-VkViewport-x-01232)");
    if (v.y < lo) problems.push_back("y is below viewportBoundsRange[0] (VUID-VkViewport-y-01775)");
    if (v.y > hi) problems.push_back("y is above viewportBoundsRange[1] (VUID-VkViewport-y-01776)");
    if (v.y + v.height < lo) problems.push_back("y + height is below viewportBoundsRange[0] (VUID-VkViewport-y-01777)");
    if (v.y + v.height > hi) problems.push_back("y + height is above viewportBoundsRange[1] (VUID-VkViewport-y-01233)");
    if (v.minDepth < 0.0f || v.minDepth > 1.0f) problems.push_back("minDepth is outside 0 to 1 (VUID-VkViewport-minDepth-01234)");
    if (v.maxDepth < 0.0f || v.maxDepth > 1.0f) problems.push_back("maxDepth is outside 0 to 1 (VUID-VkViewport-maxDepth-01235)");
    return problems;
}
} // namespace FRG::Rasterizer

// ---- Lesson 25: rasterisation rules, sample locations and depth bias ---------------------------------------------------
#include <Rasterizer/Rasterization.hpp>
#include <cmath>
namespace FRG::Rasterizer
{
SubpixelPosition SnapToSubpixel(float x, float y, uint32_t bits) noexcept {
    const double scale = std::ldexp(1.0, int(bits));
    return {std::llrint(double(x) * scale), std::llrint(double(y) * scale)};   // to nearest, half-way to even (the default rounding mode)
}
int64_t EdgeFunction(SubpixelPosition a, SubpixelPosition b, SubpixelPosition p) noexcept {
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}
namespace {
// The triangle snapped and turned clockwise on the screen; false for no area.
bool SnappedClockwise(const std::array<FramebufferPosition, 3>& t, uint32_t bits, std::array<SubpixelPosition, 3>& v) noexcept {
    for (size_t i = 0; i < 3; ++i) v[i] = SnapToSubpixel(t[i].x, t[i].y, bits);
    const int64_t area = EdgeFunction(v[0], v[1], v[2]);
    if (area < 0) std::swap(v[1], v[2]);
    return area != 0;
}
} // namespace
SampleCoverage ClassifySample(const std::array<FramebufferPosition, 3>& t, float x, float y, uint32_t bits) noexcept {
    std::array<SubpixelPosition, 3> v;
    if (!SnappedClockwise(t, bits, v)) return SampleCoverage::Outside;
    const SubpixelPosition p = SnapToSubpixel(x, y, bits);
    bool onEdge = false;
    for (size_t i = 0; i < 3; ++i) {
        const int64_t e = EdgeFunction(v[i], v[(i + 1) % 3], p);
        if (e < 0) return SampleCoverage::Outside;
        if (e == 0) onEdge = true;
    }
    return onEdge ? SampleCoverage::OnEdge : SampleCoverage::Inside;
}
bool IsTopLeftEdge(SubpixelPosition from, SubpixelPosition to) noexcept {
    const int64_t dx = to.x - from.x, dy = to.y - from.y;
    return dy < 0 || (dy == 0 && dx > 0);
}
bool TopLeftCovers(const std::array<FramebufferPosition, 3>& t, float x, float y, uint32_t bits) noexcept {
    std::array<SubpixelPosition, 3> v;
    if (!SnappedClockwise(t, bits, v)) return false;
    const SubpixelPosition p = SnapToSubpixel(x, y, bits);
    for (size_t i = 0; i < 3; ++i) {
        const int64_t e = EdgeFunction(v[i], v[(i + 1) % 3], p);
        if (e < 0 || (e == 0 && !IsTopLeftEdge(v[i], v[(i + 1) % 3]))) return false;
    }
    return true;
}
std::span<const SampleLocation> StandardSampleLocations(VkSampleCountFlagBits samples) noexcept {
    static constexpr SampleLocation k1[] = {{0.5f, 0.5f}};
    static constexpr SampleLocation k2[] = {{0.75f, 0.75f}, {0.25f, 0.25f}};
    static constexpr SampleLocation k4[] = {{0.375f, 0.125f}, {0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}};
    static constexpr SampleLocation k8[] = {{0.5625f, 0.3125f}, {0.4375f, 0.6875f}, {0.8125f, 0.5625f}, {0.3125f, 0.1875f},
                                            {0.1875f, 0.8125f}, {0.0625f, 0.4375f}, {0.6875f, 0.9375f}, {0.9375f, 0.0625f}};
    static constexpr SampleLocation k16[] = {{0.5625f, 0.5625f}, {0.4375f, 0.3125f}, {0.3125f, 0.625f}, {0.75f, 0.4375f},
                                             {0.1875f, 0.375f}, {0.625f, 0.8125f}, {0.8125f, 0.6875f}, {0.6875f, 0.1875f},
                                             {0.375f, 0.875f}, {0.5f, 0.0625f}, {0.25f, 0.125f}, {0.125f, 0.75f},
                                             {0.0f, 0.5f}, {0.9375f, 0.25f}, {0.875f, 0.9375f}, {0.0625f, 0.0f}};
    switch (samples) {
    case VK_SAMPLE_COUNT_1_BIT: return k1;
    case VK_SAMPLE_COUNT_2_BIT: return k2;
    case VK_SAMPLE_COUNT_4_BIT: return k4;
    case VK_SAMPLE_COUNT_8_BIT: return k8;
    case VK_SAMPLE_COUNT_16_BIT: return k16;
    default: return {};
    }
}
std::optional<DepthSlope> DepthSlopeOf(const std::array<FramebufferPosition, 3>& t) noexcept {
    const double x1 = double(t[1].x) - t[0].x, y1 = double(t[1].y) - t[0].y, z1 = double(t[1].z) - t[0].z;
    const double x2 = double(t[2].x) - t[0].x, y2 = double(t[2].y) - t[0].y, z2 = double(t[2].z) - t[0].z;
    const double det = x1 * y2 - x2 * y1;
    if (det == 0.0) return std::nullopt;
    return DepthSlope{float((z1 * y2 - z2 * y1) / det), float((x1 * z2 - x2 * z1) / det)};
}
float MaxDepthSlope(const DepthSlope& s, bool approximate) noexcept {
    if (approximate) return std::max(std::fabs(s.dzdx), std::fabs(s.dzdy));
    return float(std::sqrt(double(s.dzdx) * s.dzdx + double(s.dzdy) * s.dzdy));
}
float MinimumResolvableDifference(VkFormat format, float maxDepth) noexcept {
    switch (format) {
    case VK_FORMAT_D16_UNORM: case VK_FORMAT_D16_UNORM_S8_UINT: return std::ldexp(1.0f, -16);
    case VK_FORMAT_X8_D24_UNORM_PACK32: case VK_FORMAT_D24_UNORM_S8_UINT: return std::ldexp(1.0f, -24);
    case VK_FORMAT_D32_SFLOAT: case VK_FORMAT_D32_SFLOAT_S8_UINT:
        if (!std::isnormal(maxDepth)) return 0.0f;
        return std::ldexp(1.0f, std::ilogb(maxDepth) - 23);
    default: return 0.0f;
    }
}
float DepthBias(float maxSlope, float r, float constantFactor, float slopeFactor, float clamp) noexcept {
    const float o = maxSlope * slopeFactor + r * constantFactor;
    if (clamp > 0.0f) return std::min(o, clamp);
    if (clamp < 0.0f) return std::max(o, clamp);
    return o;                                                   // 0 or NaN: not clamped
}
} // namespace FRG::Rasterizer

// ---- Lesson 32: dynamic offsets, push descriptors, descriptor copies --------------------------------------------
#include <Descriptors/DescriptorCommands.hpp>
namespace FRG::Descriptors
{
bool IsDynamicBuffer(VkDescriptorType type) noexcept
{
    return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC || type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
}

uint32_t CountDynamicOffsets(const std::vector<DescriptorBinding>& bindings) noexcept
{
    uint32_t count = 0u;
    for (const DescriptorBinding& b : bindings)
        if (IsDynamicBuffer(b.type))
            count += b.count;                                   // one offset per element of an array binding
    return count;
}

VkDeviceSize DynamicStride(VkDeviceSize size, VkDeviceSize alignment) noexcept
{
    if (alignment <= 1u)
        return size;
    return (size + alignment - 1u) & ~(alignment - 1u);       // alignment is a power of two (Vulkan says so for both)
}

std::vector<std::string> ValidateDynamicOffsets(const std::vector<DescriptorBinding>& bindings,
                                                std::span<const uint32_t> offsets, const VkPhysicalDeviceLimits& limits)
{
    std::vector<std::string> problems;
    const uint32_t expected = CountDynamicOffsets(bindings);
    if (offsets.size() != expected)
    {
        problems.push_back("dynamic offsets: " + std::to_string(offsets.size()) + " given, " + std::to_string(expected) +
                           " needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)");
        return problems;                                        // which offset is whose is unknown: nothing more to check
    }
    std::vector<const DescriptorBinding*> dynamic;
    for (const DescriptorBinding& b : bindings)
        if (IsDynamicBuffer(b.type))
            dynamic.push_back(&b);
    std::sort(dynamic.begin(), dynamic.end(),
              [](const DescriptorBinding* a, const DescriptorBinding* b) { return a->binding < b->binding; });
    size_t next = 0u;
    for (const DescriptorBinding* b : dynamic)
    {
        const bool uniform = b->type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
        const VkDeviceSize alignment = uniform ? limits.minUniformBufferOffsetAlignment : limits.minStorageBufferOffsetAlignment;
        for (uint32_t element = 0u; element < b->count; ++element, ++next)
            if (alignment > 1u && offsets[next] % alignment != 0u)
                problems.push_back("dynamic offset " + std::to_string(next) + " (binding " + std::to_string(b->binding) +
                                   ", element " + std::to_string(element) + ") is " + std::to_string(offsets[next]) +
                                   ", not a multiple of " + std::to_string(alignment) +
                                   (uniform ? " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"
                                            : " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01972)"));
    }
    return problems;
}

void BindDescriptorSet(VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint, VkPipelineLayout layout,
                       uint32_t setIndex, VkDescriptorSet set, std::span<const uint32_t> dynamicOffsets) noexcept
{
    vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, setIndex, 1u, &set,
                            static_cast<uint32_t>(dynamicOffsets.size()), dynamicOffsets.data());
}

uint32_t MaxPushDescriptors(const Device& device)
{
    // The structure may be chained only where the extension is supported (Vulkan's rule for every pNext structure).
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &count, extensions.data());
    extensions.resize(count);
    const bool supported = std::any_of(extensions.begin(), extensions.end(), [](const VkExtensionProperties& e) {
        return std::strcmp(e.extensionName, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME) == 0;
    });
    if (!supported)
        return 0u;
    VkPhysicalDevicePushDescriptorPropertiesKHR push{};
    push.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &push;
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &properties);
    return push.maxPushDescriptors;
}

std::vector<std::string> ValidatePushDescriptorLayout(const DescriptorSetLayoutDesc& desc, uint32_t maxPushDescriptors)
{
    std::vector<std::string> problems;
    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR) == 0u)
        problems.push_back("the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags");
    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT) != 0u)
        problems.push_back("a push set layout cannot also have VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT "
                           "(VUID-VkDescriptorSetLayoutCreateInfo-flags-04590)");
    uint64_t total = 0u;
    for (const DescriptorBinding& b : desc.bindings)
    {
        total += b.count;
        const char* what = IsDynamicBuffer(b.type)                          ? "a dynamic buffer (VUID-VkDescriptorSetLayoutCreateInfo-flags-00280)"
                           : b.type == VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK ? "an inline uniform block (VUID-VkDescriptorSetLayoutCreateInfo-flags-02208)"
                           : b.type == VK_DESCRIPTOR_TYPE_MUTABLE_EXT          ? "a mutable descriptor (VUID-VkDescriptorSetLayoutCreateInfo-flags-04591)"
                                                                               : nullptr;
        if (what != nullptr)
            problems.push_back("binding " + std::to_string(b.binding) + " is " + what + ", which a push set layout cannot hold");
        constexpr VkDescriptorBindingFlags notForPush = VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                                        VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT |
                                                        VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
        if ((b.flags & notForPush) != 0u)
            problems.push_back("binding " + std::to_string(b.binding) + " has an update-after-bind, update-unused-while-"
                               "pending or variable-count flag, which a push set layout cannot have "
                               "(VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003)");
    }
    if (total > maxPushDescriptors)
        problems.push_back("the set layout holds " + std::to_string(total) + " descriptors, and a push set layout at most " +
                           std::to_string(maxPushDescriptors) + " (VUID-VkDescriptorSetLayoutCreateInfo-flags-00281)");
    return problems;
}

Result<void> PushDescriptors(const Device& device, VkCommandBuffer commandBuffer, VkPipelineBindPoint bindPoint,
                             VkPipelineLayout layout, uint32_t set, const DescriptorWriter& writer)
{
    const auto push = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdPushDescriptorSetKHR"));
    if (push == nullptr)
    {
        Error error(ErrorCode::FeatureUnsupported, "vkCmdPushDescriptorSetKHR is not available: the device was made without "
                    "VK_KHR_push_descriptor (DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))");
        LogError() << LogCategoryName{"DescriptorWriter"} << error << End();
        return error;
    }
    const std::vector<VkWriteDescriptorSet> writes = writer.MakeWrites(VK_NULL_HANDLE);   // dstSet is ignored for a push
    if (writes.empty())
    {
        Error error(ErrorCode::InvalidArgument, "the writer holds no writes, and a push needs at least one "
                    "(VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)");
        LogError() << LogCategoryName{"DescriptorWriter"} << error << End();
        return error;
    }
    push(commandBuffer, bindPoint, layout, set, static_cast<uint32_t>(writes.size()), writes.data());
    return {};
}

std::vector<std::string> ValidateDescriptorCopy(const std::vector<DescriptorBinding>& src,
                                                const std::vector<DescriptorBinding>& dst,
                                                const DescriptorCopy& copy, bool sameSet)
{
    std::vector<std::string> problems;
    const auto find = [](const std::vector<DescriptorBinding>& bindings, uint32_t number) -> const DescriptorBinding* {
        for (const DescriptorBinding& b : bindings)
            if (b.binding == number)
                return &b;
        return nullptr;
    };
    const DescriptorBinding* from = find(src, copy.srcBinding);
    const DescriptorBinding* to = find(dst, copy.dstBinding);
    if (from == nullptr)
        problems.push_back("the source set layout has no binding " + std::to_string(copy.srcBinding) +
                           " (VUID-VkCopyDescriptorSet-srcBinding-00345)");
    else if (from->count == 0u)
        problems.push_back("source binding " + std::to_string(copy.srcBinding) +
                           " has no descriptors (VUID-VkCopyDescriptorSet-srcBinding-12533)");
    if (to == nullptr)
        problems.push_back("the destination set layout has no binding " + std::to_string(copy.dstBinding) +
                           " (VUID-VkCopyDescriptorSet-dstBinding-00347)");
    else if (to->count == 0u)
        problems.push_back("destination binding " + std::to_string(copy.dstBinding) +
                           " has no descriptors (VUID-VkCopyDescriptorSet-dstBinding-12534)");
    if (copy.count == 0u)
        problems.push_back("a copy of no descriptors");
    if (from == nullptr || to == nullptr || from->count == 0u || to->count == 0u || copy.count == 0u)
        return problems;                                        // no ranges or types to compare
    if (uint64_t(copy.srcElement) + copy.count > from->count)
        problems.push_back("the copy reads elements " + std::to_string(copy.srcElement) + " to " +
                           std::to_string(uint64_t(copy.srcElement) + copy.count - 1u) + " of source binding " +
                           std::to_string(copy.srcBinding) + ", which has " + std::to_string(from->count) +
                           " (VUID-VkCopyDescriptorSet-srcArrayElement-00346)");
    if (uint64_t(copy.dstElement) + copy.count > to->count)
        problems.push_back("the copy writes elements " + std::to_string(copy.dstElement) + " to " +
                           std::to_string(uint64_t(copy.dstElement) + copy.count - 1u) + " of destination binding " +
                           std::to_string(copy.dstBinding) + ", which has " + std::to_string(to->count) +
                           " (VUID-VkCopyDescriptorSet-dstArrayElement-00348)");
    if (from->type != to->type)
        problems.push_back("source binding " + std::to_string(copy.srcBinding) + " and destination binding " +
                           std::to_string(copy.dstBinding) + " are of different types (VUID-VkCopyDescriptorSet-dstBinding-02632)");
    if (to->type == VK_DESCRIPTOR_TYPE_SAMPLER && !to->immutableSamplers.empty())
        problems.push_back("destination binding " + std::to_string(copy.dstBinding) + " has immutable samplers, which a "
                           "copy may not replace (VUID-VkCopyDescriptorSet-dstBinding-02753)");
    if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement < uint64_t(copy.dstElement) + copy.count &&
        copy.dstElement < uint64_t(copy.srcElement) + copy.count)
        problems.push_back("within one set, the copy's source and destination elements overlap "
                           "(VUID-VkCopyDescriptorSet-srcSet-00349)");
    return problems;
}

VkCopyDescriptorSet MakeDescriptorCopy(VkDescriptorSet src, VkDescriptorSet dst, const DescriptorCopy& copy) noexcept
{
    VkCopyDescriptorSet c{};
    c.sType = VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET;
    c.srcSet = src;
    c.srcBinding = copy.srcBinding;
    c.srcArrayElement = copy.srcElement;
    c.dstSet = dst;
    c.dstBinding = copy.dstBinding;
    c.dstArrayElement = copy.dstElement;
    c.descriptorCount = copy.count;
    return c;
}

void CopyDescriptors(const Device& device, VkDescriptorSet src, VkDescriptorSet dst, std::span<const DescriptorCopy> copies)
{
    std::vector<VkCopyDescriptorSet> made;
    made.reserve(copies.size());
    for (const DescriptorCopy& copy : copies)
        made.push_back(MakeDescriptorCopy(src, dst, copy));
    vkUpdateDescriptorSets(device.Handle(), 0u, nullptr, static_cast<uint32_t>(made.size()), made.data());
}

} // namespace FRG::Descriptors

// =====================================================================================================================
// Lesson 45: multisampling and resolve
// =====================================================================================================================
#include <Rasterizer/Multisample.hpp>
#include <Core/VkNames.hpp>
namespace FRG::Rasterizer
{

MultisampleLimits ReadMultisampleLimits(VkPhysicalDevice physical) noexcept
{
    VkPhysicalDeviceVulkan12Properties p12{};
    p12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES;
    VkPhysicalDeviceProperties2 p{};
    p.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p.pNext = &p12;
    vkGetPhysicalDeviceProperties2(physical, &p);
    MultisampleLimits out;
    out.color = p.properties.limits.framebufferColorSampleCounts;
    out.integerColor = p12.framebufferIntegerColorSampleCounts;
    out.depth = p.properties.limits.framebufferDepthSampleCounts;
    out.stencil = p.properties.limits.framebufferStencilSampleCounts;
    out.depthResolveModes = p12.supportedDepthResolveModes;
    out.stencilResolveModes = p12.supportedStencilResolveModes;
    out.independentResolveNone = p12.independentResolveNone == VK_TRUE;
    out.independentResolve = p12.independentResolve == VK_TRUE;
    return out;
}

VkSampleCountFlagBits HighestSampleCount(VkSampleCountFlags allowed, VkSampleCountFlagBits atMost) noexcept
{
    for (uint32_t bit = VK_SAMPLE_COUNT_64_BIT; bit > VK_SAMPLE_COUNT_1_BIT; bit >>= 1u)
        if (bit <= uint32_t(atMost) && (allowed & bit) != 0u) return VkSampleCountFlagBits(bit);
    return VK_SAMPLE_COUNT_1_BIT;
}

VkSampleCountFlags CommonSampleCounts(std::span<const VkSampleCountFlags> counts) noexcept
{
    VkSampleCountFlags all = ~VkSampleCountFlags(0);
    for (const VkSampleCountFlags c : counts) all &= c;
    return all;
}

bool IsIntegerColorFormat(VkFormat format) noexcept
{
    if ((AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u) return false;
    std::string_view name = NameOf(format);
    if (const size_t pack = name.rfind("_PACK"); pack != std::string_view::npos) name = name.substr(0, pack);
    return name.ends_with("_UINT") || name.ends_with("_SINT");
}

Result<VkSampleCountFlags> ImageSampleCounts(VkPhysicalDevice physical, VkFormat format, VkImageUsageFlags usage)
{
    VkImageFormatProperties p{};
    const VkResult r = vkGetPhysicalDeviceImageFormatProperties(physical, format, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, usage, 0u, &p);
    if (r == VK_ERROR_FORMAT_NOT_SUPPORTED)
        return Error(ErrorCode::NotSupported, "the device cannot make an optimal 2D image of " + std::string(NameOf(format)) + " with that usage");
    if (r < 0) return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties", r);
    return VkSampleCountFlags(p.sampleCounts);
}

Result<VkSampleCountFlagBits> ChooseSampleCount(VkPhysicalDevice physical, std::span<const VkFormat> attachments, VkSampleCountFlagBits wanted)
{
    if (attachments.empty()) return Error(ErrorCode::InvalidArgument, "no attachments to choose a sample count for");
    std::vector<VkSampleCountFlags> each;
    for (const VkFormat f : attachments) {
        const bool depthStencil = (AspectFromFormat(f) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u;
        auto counts = ImageSampleCounts(physical, f, depthStencil ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        if (!counts) return counts.GetError();
        each.push_back(*counts);
    }
    return HighestSampleCount(CommonSampleCounts(each), wanted);
}

namespace {
const char* ResolveModeName(VkResolveModeFlagBits m)
{
    switch (m) {
    case VK_RESOLVE_MODE_NONE: return "NONE";
    case VK_RESOLVE_MODE_SAMPLE_ZERO_BIT: return "SAMPLE_ZERO";
    case VK_RESOLVE_MODE_AVERAGE_BIT: return "AVERAGE";
    case VK_RESOLVE_MODE_MIN_BIT: return "MIN";
    case VK_RESOLVE_MODE_MAX_BIT: return "MAX";
    default: return "an unknown mode";
    }
}
}

std::vector<std::string> ResolveProblems(const ResolveDesc& d, const MultisampleLimits& limits)
{
    std::vector<std::string> out;
    if (d.mode == VK_RESOLVE_MODE_NONE) return out;
    const std::string mode = ResolveModeName(d.mode);
    if (d.samples == VK_SAMPLE_COUNT_1_BIT)
        out.push_back("the attachment has 1 sample, so there is nothing to resolve (VUID-VkRenderingAttachmentInfo-imageView-06861)");
    if (d.resolveSamples != VK_SAMPLE_COUNT_1_BIT)
        out.push_back("the image resolved into has " + std::to_string(uint32_t(d.resolveSamples)) + " samples; it must have 1 (VUID-VkRenderingAttachmentInfo-imageView-06864)");
    if (d.format != d.resolveFormat)
        out.push_back("the attachment is " + std::string(NameOf(d.format)) + " and the image resolved into is " + std::string(NameOf(d.resolveFormat))
                      + "; they must be the same (VUID-VkRenderingAttachmentInfo-imageView-06865)");
    const VkImageAspectFlags aspect = AspectFromFormat(d.format);
    if ((aspect & VK_IMAGE_ASPECT_COLOR_BIT) != 0u) {
        if (IsIntegerColorFormat(d.format)) {
            if (d.mode != VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)
                out.push_back("an integer colour format is resolved with SAMPLE_ZERO, not " + mode + " (VUID-VkRenderingAttachmentInfo-imageView-06130)");
        } else if (d.mode != VK_RESOLVE_MODE_AVERAGE_BIT)
            out.push_back("a colour format that is not integer is resolved with AVERAGE, not " + mode + " (VUID-VkRenderingAttachmentInfo-imageView-06129)");
    }
    if ((aspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u && (limits.depthResolveModes & d.mode) == 0u)
        out.push_back("the device cannot resolve depth with " + mode + ": it is not in supportedDepthResolveModes (VUID-VkRenderingInfo-pDepthAttachment-06102)");
    if ((aspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u && (limits.stencilResolveModes & d.mode) == 0u)
        out.push_back("the device cannot resolve stencil with " + mode + ": it is not in supportedStencilResolveModes (VUID-VkRenderingInfo-pStencilAttachment-06103)");
    return out;
}

VkRenderingAttachmentInfo MakeResolvingColorAttachment(VkImageView multisampled, VkImageView resolved, VkClearColorValue clear, VkResolveModeFlagBits mode) noexcept
{
    VkRenderingAttachmentInfo a{};
    a.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    a.imageView = multisampled;
    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    a.resolveMode = mode;
    a.resolveImageView = resolved;
    a.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    a.clearValue.color = clear;
    return a;
}

VkRenderingAttachmentInfo MakeResolvingDepthAttachment(VkImageView multisampled, VkImageView resolved, float clearDepth, VkResolveModeFlagBits mode) noexcept
{
    VkRenderingAttachmentInfo a{};
    a.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    a.imageView = multisampled;
    a.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    a.resolveMode = mode;
    a.resolveImageView = resolved;
    a.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    a.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    a.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    a.clearValue.depthStencil = {clearDepth, 0u};
    return a;
}

} // namespace FRG::Rasterizer

// ---- Lesson 48: image types in use (ImageView.hpp) --------------------------------------------------------------------
#include <Resources/ImageView.hpp>
namespace FRG::Resources
{
VkExtent3D MipExtent(VkExtent3D e, uint32_t level) noexcept
{
    auto half = [level](uint32_t v) { return level >= 32u ? 1u : std::max(1u, v >> level); };
    return VkExtent3D{half(e.width), half(e.height), half(e.depth)};
}

VkExtent3D ExtentOf(const ImageDesc& d) noexcept { return VkExtent3D{d.extent.width, d.extent.height, d.depth}; }

namespace
{
const char* ViewTypeName(VkImageViewType t)
{
    switch (t)
    {
    case VK_IMAGE_VIEW_TYPE_1D: return "1D";
    case VK_IMAGE_VIEW_TYPE_2D: return "2D";
    case VK_IMAGE_VIEW_TYPE_3D: return "3D";
    case VK_IMAGE_VIEW_TYPE_CUBE: return "CUBE";
    case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return "1D_ARRAY";
    case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return "2D_ARRAY";
    case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY: return "CUBE_ARRAY";
    default: return "unknown";
    }
}
const char* ImageTypeName(VkImageType t)
{
    return t == VK_IMAGE_TYPE_1D ? "1D" : t == VK_IMAGE_TYPE_2D ? "2D" : t == VK_IMAGE_TYPE_3D ? "3D" : "unknown";
}
// The view type compatibility table: which image types each view type can be made of.
bool Compatible(VkImageViewType v, VkImageType i)
{
    switch (v)
    {
    case VK_IMAGE_VIEW_TYPE_1D:
    case VK_IMAGE_VIEW_TYPE_1D_ARRAY: return i == VK_IMAGE_TYPE_1D;
    case VK_IMAGE_VIEW_TYPE_2D:
    case VK_IMAGE_VIEW_TYPE_2D_ARRAY: return i == VK_IMAGE_TYPE_2D || i == VK_IMAGE_TYPE_3D;
    case VK_IMAGE_VIEW_TYPE_CUBE:
    case VK_IMAGE_VIEW_TYPE_CUBE_ARRAY: return i == VK_IMAGE_TYPE_2D;
    case VK_IMAGE_VIEW_TYPE_3D: return i == VK_IMAGE_TYPE_3D;
    default: return false;
    }
}
std::string Range(uint32_t first, uint32_t count) { return std::to_string(first) + " to " + std::to_string(first + count - 1u); }
} // namespace

std::vector<std::string> ImageViewProblems(const ImageDesc& image, const ImageViewDesc& view, const DeviceFeatures& enabled)
{
    std::vector<std::string> p;
    const std::string type = ViewTypeName(view.type);
    if (!Compatible(view.type, image.type))
        p.push_back("a " + type + " view cannot be made of a " + ImageTypeName(image.type) +
                    " image (VUID-VkImageViewCreateInfo-subResourceRange-01021)");
    const bool cube = view.type == VK_IMAGE_VIEW_TYPE_CUBE || view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
    if (cube && (image.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) == 0u)
        p.push_back("a " + type + " view needs an image made with VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-01003)");
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)
        p.push_back("a CUBE_ARRAY view needs the imageCubeArray feature: DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)");
    const bool slices = image.type == VK_IMAGE_TYPE_3D && (view.type == VK_IMAGE_VIEW_TYPE_2D || view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    if (slices && (image.flags & VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT) == 0u)
        p.push_back("a " + type + " view of a 3D image needs an image made with VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT (VUID-VkImageViewCreateInfo-image-" +
                    (view.type == VK_IMAGE_VIEW_TYPE_2D_ARRAY ? "06723)" : "06728)"));
    // Levels.
    const VkImageSubresourceRange& r = view.range;
    if (r.baseMipLevel >= image.mipLevels)
        p.push_back("the view starts at mip level " + std::to_string(r.baseMipLevel) + "; the image has " + std::to_string(image.mipLevels) +
                    " (VUID-VkImageViewCreateInfo-subresourceRange-01478)");
    if (r.levelCount == 0u)
        p.push_back("the view sees no mip levels (VUID-VkImageSubresourceRange-levelCount-01720)");
    if (r.levelCount != VK_REMAINING_MIP_LEVELS && r.levelCount != 0u && r.baseMipLevel + r.levelCount > image.mipLevels)
        p.push_back("the view sees mip levels " + Range(r.baseMipLevel, r.levelCount) + "; the image has " + std::to_string(image.mipLevels) +
                    " (VUID-VkImageViewCreateInfo-subresourceRange-01718)");
    if (slices && r.levelCount != 1u)
        p.push_back("a " + type + " view of a 3D image sees one mip level, not " +
                    (r.levelCount == VK_REMAINING_MIP_LEVELS ? std::string("VK_REMAINING_MIP_LEVELS") : std::to_string(r.levelCount)) +
                    " (VUID-VkImageViewCreateInfo-image-04970)");
    // Layers: a 3D image's slices at the base level for a 2D or 2D_ARRAY view of it, the array layers otherwise.
    const bool asSlices = slices && (image.flags & VK_IMAGE_CREATE_2D_ARRAY_COMPATIBLE_BIT) != 0u;
    const uint32_t have = asSlices ? MipExtent(ExtentOf(image), r.baseMipLevel).depth : image.arrayLayers;
    const std::string what = asSlices ? "slice" : "layer";
    const std::string of = asSlices ? "the 3D image has " + std::to_string(have) + " slices at mip level " + std::to_string(r.baseMipLevel)
                                    : "the image has " + std::to_string(have);
    const uint32_t layers = r.layerCount == VK_REMAINING_ARRAY_LAYERS ? (r.baseArrayLayer < have ? have - r.baseArrayLayer : 0u) : r.layerCount;
    if (r.baseArrayLayer >= have)
        p.push_back("the view starts at " + what + " " + std::to_string(r.baseArrayLayer) + "; " + of +
                    (asSlices ? " (VUID-VkImageViewCreateInfo-image-02724)" : " (VUID-VkImageViewCreateInfo-image-06724)"));
    if (r.layerCount != VK_REMAINING_ARRAY_LAYERS && (r.layerCount == 0u || r.baseArrayLayer + r.layerCount > have))
        p.push_back("the view sees " + what + "s " + (r.layerCount == 0u ? std::string("none") : Range(r.baseArrayLayer, r.layerCount)) + "; " + of +
                    (asSlices ? " (VUID-VkImageViewCreateInfo-subresourceRange-02725)" : " (VUID-VkImageViewCreateInfo-subresourceRange-06725)"));
    const bool remaining = r.layerCount == VK_REMAINING_ARRAY_LAYERS;
    if ((view.type == VK_IMAGE_VIEW_TYPE_1D || view.type == VK_IMAGE_VIEW_TYPE_2D || view.type == VK_IMAGE_VIEW_TYPE_3D) && layers != 1u)
        p.push_back("a " + type + " view sees one layer, not " + std::to_string(layers) +
                    (remaining ? " (VUID-VkImageViewCreateInfo-imageViewType-04974)" : " (VUID-VkImageViewCreateInfo-imageViewType-04973)"));
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE && layers != 6u)
        p.push_back("a CUBE view sees 6 layers, not " + std::to_string(layers) +
                    (remaining ? " (VUID-VkImageViewCreateInfo-viewType-02962)" : " (VUID-VkImageViewCreateInfo-viewType-02960)"));
    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && layers % 6u != 0u)
        p.push_back("a CUBE_ARRAY view sees a multiple of 6 layers, not " + std::to_string(layers) +
                    (remaining ? " (VUID-VkImageViewCreateInfo-viewType-02963)" : " (VUID-VkImageViewCreateInfo-viewType-02961)"));
    if (image.samples != VK_SAMPLE_COUNT_1_BIT && view.type != VK_IMAGE_VIEW_TYPE_2D && view.type != VK_IMAGE_VIEW_TYPE_2D_ARRAY)
        p.push_back("an image of " + std::to_string(uint32_t(image.samples)) + " samples has only 2D and 2D_ARRAY views, not " + type +
                    " (VUID-VkImageViewCreateInfo-image-04972)");
    if (view.format != VK_FORMAT_UNDEFINED && view.format != image.format && (image.flags & VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT) == 0u)
        p.push_back("the view's format " + std::string(NameOf(view.format)) + " is not the image's " + std::string(NameOf(image.format)) +
                    ", and the image was not made with VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT (VUID-VkImageViewCreateInfo-image-12397)");
    return p;
}

VkImageViewCreateInfo MakeViewCreateInfo(VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view) noexcept
{
    VkImageViewCreateInfo i{};
    i.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    i.image = image;
    i.viewType = view.type;
    i.format = view.format == VK_FORMAT_UNDEFINED ? imageDesc.format : view.format;
    i.components = view.components;
    i.subresourceRange = view.range;
    return i;
}

VkBufferImageCopy MakeBufferImageCopy(const ImageDesc& image, uint32_t mipLevel, uint32_t baseLayer, uint32_t layerCount, VkDeviceSize bufferOffset) noexcept
{
    VkBufferImageCopy c{};
    c.bufferOffset = bufferOffset;
    c.bufferRowLength = 0u;
    c.bufferImageHeight = 0u;
    c.imageSubresource = {image.aspect, mipLevel, baseLayer, layerCount};
    c.imageOffset = {0, 0, 0};
    c.imageExtent = MipExtent(ExtentOf(image), mipLevel);
    return c;
}

void RecordBufferToImage(VkCommandBuffer cb, VkBuffer buffer, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout)
{
    if (!ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, finalLayout).valid) { AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED"); return; }
    TransitionImage(cb, image, desc.aspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkBufferImageCopy region = MakeBufferImageCopy(desc, 0u, 0u, desc.arrayLayers);
    vkCmdCopyBufferToImage(cb, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
    if (finalLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        TransitionImage(cb, image, desc.aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, finalLayout);
}

void RecordMipChain(VkCommandBuffer cb, VkImage image, const ImageDesc& desc, VkImageLayout finalLayout)
{
    if (!ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, finalLayout).valid) { AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED"); return; }
    const auto level = [&](uint32_t i) { return VkImageSubresourceRange{desc.aspect, i, 1u, 0u, desc.arrayLayers}; };
    for (uint32_t i = 1u; i < desc.mipLevels; ++i)
    {
        TransitionImage(cb, image, level(i - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        const VkExtent3D from = MipExtent(ExtentOf(desc), i - 1u), to = MipExtent(ExtentOf(desc), i);
        VkImageBlit blit{};
        blit.srcSubresource = {desc.aspect, i - 1u, 0u, desc.arrayLayers};
        blit.srcOffsets[1] = {int32_t(from.width), int32_t(from.height), 1};
        blit.dstSubresource = {desc.aspect, i, 0u, desc.arrayLayers};
        blit.dstOffsets[1] = {int32_t(to.width), int32_t(to.height), 1};
        vkCmdBlitImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit, VK_FILTER_LINEAR);
        TransitionImage(cb, image, level(i - 1u), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, finalLayout);
    }
    if (finalLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        TransitionImage(cb, image, level(desc.mipLevels - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, finalLayout);
}

void ImageView::ViewDeleter::operator()(VkImageView h) const noexcept { if (h != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyImageView(owner, h, nullptr); }
VkImageView ImageView::Handle() const noexcept { return view_.Get(); }

Result<ImageView> ImageView::Create(const Device& device, VkImage image, const ImageDesc& imageDesc, const ImageViewDesc& view)
{
    const std::vector<std::string> problems = ImageViewProblems(imageDesc, view, device.EnabledFeatures());
    if (!problems.empty())
    {
        std::string all = "the image view" + (view.debugName.empty() ? std::string() : " '" + view.debugName + "'") + " breaks " +
                          std::to_string(problems.size()) + (problems.size() == 1u ? " rule:" : " rules:");
        for (const std::string& s : problems) all += "\n  " + s;
        Error e(ErrorCode::InvalidArgument, all);
        LogError() << LogCategoryName{"Image"} << e << End();
        return e;
    }
    const VkImageViewCreateInfo info = MakeViewCreateInfo(image, imageDesc, view);
    VkImageView h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateImageView(device.Handle(), &info, nullptr, &h); r < 0)
    {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateImageView", r);
        LogError() << LogCategoryName{"Image"} << e << End();
        return e;
    }
    ImageView out;
    out.view_ = UniqueHandle<VkImageView, ViewDeleter>(h, ViewDeleter{device.Handle()});
    if (!view.debugName.empty()) device.SetObjectName(VK_OBJECT_TYPE_IMAGE_VIEW, reinterpret_cast<uint64_t>(h), view.debugName);
    return out;
}
} // namespace FRG::Resources

// ---- Lesson 49: formats and their rules (Formats.hpp) -----------------------------------------------------------------
#include <Formats/Formats.hpp>
#include <bit>
#include <cfenv>
#include <cmath>
namespace FRG::Formats
{
float UnormToFloat(uint32_t value, uint32_t bits) noexcept
{
    return float(double(value) / double((uint64_t(1) << bits) - 1u));
}
uint32_t FloatToUnorm(float value, uint32_t bits) noexcept
{
    if (std::isnan(value)) return 0u;
    const double f = std::clamp(double(value), 0.0, 1.0);
    return uint32_t(std::floor(f * double((uint64_t(1) << bits) - 1u) + 0.5));
}
float SnormToFloat(int32_t value, uint32_t bits) noexcept
{
    return float(std::max(double(value) / double((int64_t(1) << (bits - 1u)) - 1), -1.0));
}
int32_t FloatToSnorm(float value, uint32_t bits) noexcept
{
    if (std::isnan(value)) return 0;
    const double r = std::clamp(double(value), -1.0, 1.0) * double((int64_t(1) << (bits - 1u)) - 1);
    return int32_t(r >= 0.0 ? std::floor(r + 0.5) : -std::floor(-r + 0.5));
}
float SmallFloatToFloat(uint32_t bits, uint32_t e, uint32_t m, bool hasSign) noexcept
{
    const uint32_t emax = (1u << e) - 1u;
    const int bias = int(1u << (e - 1u)) - 1;
    const bool negative = hasSign && ((bits >> (e + m)) & 1u) != 0u;
    const uint32_t exponent = (bits >> m) & emax, mantissa = bits & ((1u << m) - 1u);
    double v;
    if (exponent == 0u) v = std::ldexp(double(mantissa) / double(1u << m), 1 - bias);
    else if (exponent == emax) v = mantissa == 0u ? INFINITY : NAN;
    else v = std::ldexp(1.0 + double(mantissa) / double(1u << m), int(exponent) - bias);
    return float(negative ? -v : v);
}
uint32_t FloatToSmallFloat(float value, uint32_t e, uint32_t m, bool hasSign) noexcept
{
    const uint32_t emax = (1u << e) - 1u;
    const int bias = int(1u << (e - 1u)) - 1;
    const uint32_t sign = (hasSign && std::signbit(value)) ? 1u << (e + m) : 0u;
    if (std::isnan(value)) return sign | (emax << m) | (1u << (m - 1u));
    if (!hasSign && (value < 0.0f || std::signbit(value))) return 0u;
    const double a = std::fabs(double(value));
    if (std::isinf(a)) return sign | (emax << m);
    if (a == 0.0) return sign;
    int ex = 0;
    const double fr = std::frexp(a, &ex);               // a = fr * 2^ex, fr in [0.5, 1)
    int biased = ex - 1 + bias;
    uint64_t field;
    if (biased >= 1)
    {
        const double mant = std::nearbyint((fr * 2.0 - 1.0) * double(1u << m));   // to nearest, a tie to even
        field = (uint64_t(biased) << m) + uint64_t(mant);                        // a mantissa of 2^m carries into the exponent
    }
    else
        field = uint64_t(std::nearbyint(a / std::ldexp(1.0, 1 - bias) * double(1u << m)));   // a denormal, or the smallest normal
    if ((field >> m) >= emax) return sign | (emax << m);                                     // too large: infinity
    return sign | uint32_t(field);
}

namespace
{
uint64_t ReadLittle(std::span<const std::byte> b, size_t at, size_t n)
{
    uint64_t v = 0;
    for (size_t i = 0; i < n; ++i) v |= uint64_t(std::to_integer<uint8_t>(b[at + i])) << (8u * i);
    return v;
}
void WriteLittle(std::vector<std::byte>& b, size_t at, size_t n, uint64_t v)
{
    for (size_t i = 0; i < n; ++i) b[at + i] = std::byte(uint8_t(v >> (8u * i)));
}
uint64_t Mask(uint32_t bits) { return bits >= 64u ? ~uint64_t(0) : (uint64_t(1) << bits) - 1u; }
int64_t SignExtend(uint64_t v, uint32_t bits) { return bits >= 64u ? int64_t(v) : int64_t(v << (64u - bits)) >> (64u - bits); }
size_t Slot(char name) { return name == 'G' ? 1u : name == 'B' ? 2u : name == 'A' ? 3u : 0u; }
double DecodeSrgb(double e) { return e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4); }
double EncodeSrgb(double l) { return l <= 0.0031308 ? 12.92 * l : 1.055 * std::pow(l, 1.0 / 2.4) - 0.055; }
// Why a format is not decoded here, or nothing when it is.
std::optional<Error> Unsupported(VkFormat format, const FormatInfo* f)
{
    if (f == nullptr) return Error(ErrorCode::NotSupported, "the format table has no " + std::string(NameOf(format)));
    const std::string name(f->name);
    if (f->compressed) return Error(ErrorCode::NotSupported, name + " is compressed: it is decoded a block at a time, not a texel (Lesson 51)");
    if (f->format == VK_FORMAT_E5B9G9R9_UFLOAT_PACK32) return Error(ErrorCode::NotSupported, name + " shares one exponent between its components, which this does not decode");
    if (f->format == VK_FORMAT_R16G16_S10_5_NV) return Error(ErrorCode::NotSupported, name + " is fixed point, its last 5 bits a fraction, which this does not decode");   // the table, from an older registry (Vulkan 1.3), calls it SINT
    for (size_t i = 0; i + 2 < name.size(); ++i)   // R10X6, R12X4: a component with padding bits beside it (the YCbCr family)
        if ((name[i] == 'R' || name[i] == 'G' || name[i] == 'B' || name[i] == 'A') && std::isdigit(static_cast<unsigned char>(name[i + 1])))
        {
            size_t j = i + 1;
            while (j < name.size() && std::isdigit(static_cast<unsigned char>(name[j]))) ++j;
            if (j < name.size() && name[j] == 'X') return Error(ErrorCode::NotSupported, name + " pads its components with unused bits, whose place the format table does not hold (a YCbCr format), which this does not decode");
        }
    uint32_t depthBits = 0u;
    bool stencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        if (f->components[i].name == 'D') depthBits = f->components[i].bits;
        stencil = stencil || f->components[i].name == 'S';
        const NumericFormat n = f->components[i].numeric;
        if (f->components[i].bits == 64u && n != NumericFormat::Sfloat)
            return Error(ErrorCode::NotSupported, name + " has 64-bit integers, and a double cannot hold every one exactly");
    }
    if (depthBits != 0u && stencil)
        return Error(ErrorCode::NotSupported, name + " holds depth and stencil: a copy moves one aspect at a time (depth as " +
                     (depthBits == 16u ? "VK_FORMAT_D16_UNORM" : depthBits == 24u ? "VK_FORMAT_X8_D24_UNORM_PACK32" : "VK_FORMAT_D32_SFLOAT") + ", stencil as VK_FORMAT_S8_UINT)");
    return std::nullopt;
}
} // namespace

std::array<uint64_t, 4> ExtractComponents(const FormatInfo& f, std::span<const std::byte> texel) noexcept
{
    std::array<uint64_t, 4> out{};
    if (f.compressed || texel.size() < f.blockBytes) return out;
    if (f.packedBits != 0u)
    {
        const uint64_t word = ReadLittle(texel, 0u, f.packedBits / 8u);
        uint32_t shift = 0u;
        for (uint32_t i = f.componentCount; i-- > 0u;)
        {
            out[i] = (word >> shift) & Mask(f.components[i].bits);
            shift += f.components[i].bits;
        }
        return out;
    }
    size_t at = 0u;
    for (uint32_t i = 0; i < f.componentCount; ++i)
    {
        const size_t n = f.components[i].bits / 8u;
        out[i] = ReadLittle(texel, at, n);
        at += n;
    }
    return out;
}

Result<TexelValue> DecodeTexel(VkFormat format, std::span<const std::byte> texel)
{
    const FormatInfo* f = FindFormat(format);
    if (auto e = Unsupported(format, f)) return *e;
    if (texel.size() != f->blockBytes)
        return Error(ErrorCode::InvalidArgument, std::string(f->name) + " has " + std::to_string(f->blockBytes) + " bytes a texel, not " + std::to_string(texel.size()));
    const std::array<uint64_t, 4> raw = ExtractComponents(*f, texel);
    TexelValue t;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const FormatComponent& c = f->components[i];
        const uint64_t v = raw[i];
        double x = 0.0;
        switch (c.numeric)
        {
        case NumericFormat::Unorm: x = double(v) / double(Mask(c.bits)); break;
        case NumericFormat::Srgb: x = double(v) / double(Mask(c.bits)); if (c.name != 'A') x = DecodeSrgb(x); break;
        case NumericFormat::Snorm: x = std::max(double(SignExtend(v, c.bits)) / double(Mask(c.bits - 1u)), -1.0); break;
        case NumericFormat::Uscaled:
        case NumericFormat::Uint: x = double(v); break;
        case NumericFormat::Sscaled:
        case NumericFormat::Sint: x = double(SignExtend(v, c.bits)); break;
        case NumericFormat::Ufloat: x = SmallFloatToFloat(uint32_t(v), 5u, c.bits - 5u, false); break;
        case NumericFormat::Sfloat:
            x = c.bits == 16u ? double(SmallFloatToFloat(uint32_t(v), 5u, 10u, true))
              : c.bits == 32u ? double(std::bit_cast<float>(uint32_t(v)))
                              : std::bit_cast<double>(v);
            break;
        }
        t.rgba[Slot(c.name)] = x;
    }
    return t;
}

Result<std::vector<std::byte>> EncodeTexel(VkFormat format, const TexelValue& value)
{
    const FormatInfo* f = FindFormat(format);
    if (auto e = Unsupported(format, f)) return *e;
    std::array<uint64_t, 4> raw{};
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const FormatComponent& c = f->components[i];
        const double x = value.rgba[Slot(c.name)];
        const double top = double(Mask(c.bits));
        uint64_t v = 0;
        switch (c.numeric)
        {
        case NumericFormat::Unorm: v = std::isnan(x) ? 0u : uint64_t(std::floor(std::clamp(x, 0.0, 1.0) * top + 0.5)); break;
        case NumericFormat::Srgb:
        {
            const double l = std::isnan(x) ? 0.0 : std::clamp(x, 0.0, 1.0);
            v = uint64_t(std::floor((c.name == 'A' ? l : EncodeSrgb(l)) * top + 0.5));
            break;
        }
        case NumericFormat::Snorm:
        {
            const double h = double(Mask(c.bits - 1u));
            const double r = std::isnan(x) ? 0.0 : std::clamp(x, -1.0, 1.0) * h;
            v = uint64_t(int64_t(r >= 0.0 ? std::floor(r + 0.5) : -std::floor(-r + 0.5)));
            break;
        }
        case NumericFormat::Uscaled:
        case NumericFormat::Uint: v = std::isnan(x) ? 0u : uint64_t(std::clamp(std::nearbyint(x), 0.0, top)); break;
        case NumericFormat::Sscaled:
        case NumericFormat::Sint:
        {
            const double lo = -double(uint64_t(1) << (c.bits - 1u)), hi = double(Mask(c.bits - 1u));
            v = uint64_t(int64_t(std::isnan(x) ? 0.0 : std::clamp(std::nearbyint(x), lo, hi)));
            break;
        }
        case NumericFormat::Ufloat: v = FloatToSmallFloat(float(x), 5u, c.bits - 5u, false); break;
        case NumericFormat::Sfloat:
            v = c.bits == 16u ? FloatToSmallFloat(float(x), 5u, 10u, true)
              : c.bits == 32u ? std::bit_cast<uint32_t>(float(x))
                              : std::bit_cast<uint64_t>(x);
            break;
        }
        raw[i] = v;
    }
    std::vector<std::byte> out(f->blockBytes, std::byte{0});
    if (f->packedBits != 0u)
    {
        uint64_t word = 0;
        uint32_t shift = 0u;
        for (uint32_t i = f->componentCount; i-- > 0u;)
        {
            word |= (raw[i] & Mask(f->components[i].bits)) << shift;
            shift += f->components[i].bits;
        }
        WriteLittle(out, 0u, f->packedBits / 8u, word);
        return out;
    }
    size_t at = 0u;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const size_t n = f->components[i].bits / 8u;
        WriteLittle(out, at, n, raw[i]);
        at += n;
    }
    return out;
}
} // namespace FRG::Formats

// ---- Lesson 50: format support (FormatSupport.hpp) -------------------------------------------------------------------
#include <Formats/FormatSupport.hpp>
#include <utility>
namespace FRG::Formats
{
FormatFeatures QueryFormatFeatures(VkPhysicalDevice physical, VkFormat format) noexcept
{
    VkFormatProperties3 three{};
    three.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3;
    VkFormatProperties2 two{};
    two.sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2;
    two.pNext = &three;                          // the 64-bit features come back in here
    vkGetPhysicalDeviceFormatProperties2(physical, format, &two);
    FormatFeatures f;
    f.format = format;
    f.linear = three.linearTilingFeatures;
    f.optimal = three.optimalTilingFeatures;
    f.buffer = three.bufferFeatures;
    return f;
}

VkFormatFeatureFlags2 TilingFeatures(const FormatFeatures& features, VkImageTiling tiling) noexcept
{
    switch (tiling)
    {
    case VK_IMAGE_TILING_OPTIMAL: return features.optimal;
    case VK_IMAGE_TILING_LINEAR: return features.linear;
    default: return 0u;                          // DRM format modifiers have features of their own
    }
}

namespace
{
// Vulkan 1.3's format features, in the order of their bits, without VK_FORMAT_FEATURE_2_ and _BIT.
const std::pair<VkFormatFeatureFlags2, const char*> kFormatFeatureNames50[] = {
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "SAMPLED_IMAGE"},
    {VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "STORAGE_IMAGE"},
    {VK_FORMAT_FEATURE_2_STORAGE_IMAGE_ATOMIC_BIT, "STORAGE_IMAGE_ATOMIC"},
    {VK_FORMAT_FEATURE_2_UNIFORM_TEXEL_BUFFER_BIT, "UNIFORM_TEXEL_BUFFER"},
    {VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_BIT, "STORAGE_TEXEL_BUFFER"},
    {VK_FORMAT_FEATURE_2_STORAGE_TEXEL_BUFFER_ATOMIC_BIT, "STORAGE_TEXEL_BUFFER_ATOMIC"},
    {VK_FORMAT_FEATURE_2_VERTEX_BUFFER_BIT, "VERTEX_BUFFER"},
    {VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"},
    {VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BLEND_BIT, "COLOR_ATTACHMENT_BLEND"},
    {VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT"},
    {VK_FORMAT_FEATURE_2_BLIT_SRC_BIT, "BLIT_SRC"},
    {VK_FORMAT_FEATURE_2_BLIT_DST_BIT, "BLIT_DST"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT, "SAMPLED_IMAGE_FILTER_LINEAR"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_CUBIC_BIT, "SAMPLED_IMAGE_FILTER_CUBIC"},
    {VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "TRANSFER_SRC"},
    {VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "TRANSFER_DST"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_MINMAX_BIT, "SAMPLED_IMAGE_FILTER_MINMAX"},
    {VK_FORMAT_FEATURE_2_MIDPOINT_CHROMA_SAMPLES_BIT, "MIDPOINT_CHROMA_SAMPLES"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER_BIT, "SAMPLED_IMAGE_YCBCR_CONVERSION_LINEAR_FILTER"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_SEPARATE_RECONSTRUCTION_FILTER"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_FORCEABLE_BIT,
     "SAMPLED_IMAGE_YCBCR_CONVERSION_CHROMA_RECONSTRUCTION_EXPLICIT_FORCEABLE"},
    {VK_FORMAT_FEATURE_2_DISJOINT_BIT, "DISJOINT"},
    {VK_FORMAT_FEATURE_2_COSITED_CHROMA_SAMPLES_BIT, "COSITED_CHROMA_SAMPLES"},
    {VK_FORMAT_FEATURE_2_STORAGE_READ_WITHOUT_FORMAT_BIT, "STORAGE_READ_WITHOUT_FORMAT"},
    {VK_FORMAT_FEATURE_2_STORAGE_WRITE_WITHOUT_FORMAT_BIT, "STORAGE_WRITE_WITHOUT_FORMAT"},
    {VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_DEPTH_COMPARISON_BIT, "SAMPLED_IMAGE_DEPTH_COMPARISON"},
};
} // namespace

std::string FormatFeatureNames(VkFormatFeatureFlags2 features)
{
    std::string out;
    for (const auto& [bit, name] : kFormatFeatureNames50)
        if ((features & bit) != 0u)
        {
            out += (out.empty() ? "" : " | ") + std::string(name);
            features &= ~bit;
        }
    if (features != 0u)                          // an extension's bits, together, as one number
    {
        char hex[24];
        std::snprintf(hex, sizeof hex, "0x%llx", static_cast<unsigned long long>(features));
        out += (out.empty() ? "" : " | ") + std::string(hex);
    }
    return out.empty() ? "none" : out;
}

VkFormatFeatureFlags2 FeaturesForImageUsage(VkImageUsageFlags usage) noexcept
{
    VkFormatFeatureFlags2 need = 0u;
    if ((usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT;
    if ((usage & VK_IMAGE_USAGE_TRANSFER_DST_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
    if ((usage & VK_IMAGE_USAGE_SAMPLED_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT;
    if ((usage & VK_IMAGE_USAGE_STORAGE_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT;
    if ((usage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT;
    if ((usage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0u) need |= VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    return need;                                 // INPUT_ATTACHMENT needs one of two: ImageFormatProblems checks it
}

namespace
{
const char* TilingName50(VkImageTiling tiling)
{
    return tiling == VK_IMAGE_TILING_OPTIMAL ? "OPTIMAL" : tiling == VK_IMAGE_TILING_LINEAR ? "LINEAR" : "another";
}
} // namespace

std::vector<std::string> ImageFormatProblems(const ImageDesc& desc, const FormatFeatures& features)
{
    std::vector<std::string> problems;
    const VkFormatFeatureFlags2 have = TilingFeatures(features, desc.tiling);
    const std::string where = std::string(NameOf(desc.format)) + " with " + TilingName50(desc.tiling) + " tiling";
    if (have == 0u)
    {
        problems.push_back(where + " has no features on this device: no image of it can be made "
                                   "(VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
        return problems;
    }
    struct Need { VkImageUsageFlagBits usage; const char* usageName; VkFormatFeatureFlags2 feature; const char* vuid; };
    const Need needs[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC", VK_FORMAT_FEATURE_2_TRANSFER_SRC_BIT, "VUID-vkCmdCopyImageToBuffer-srcImage-01998"},
        {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST", VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT, "VUID-vkCmdCopyBufferToImage-dstImage-01997"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED", VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02274"},
        {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE", VK_FORMAT_FEATURE_2_STORAGE_IMAGE_BIT, "VUID-VkImageViewCreateInfo-usage-02275"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT", VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT, "VUID-VkImageViewCreateInfo-usage-08931"},
        {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT", VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT,
         "VUID-VkImageViewCreateInfo-usage-02277"},
    };
    for (const Need& n : needs)
        if ((desc.usage & n.usage) != 0u && (have & n.feature) == 0u)
            problems.push_back(std::string(n.usageName) + " usage needs the format feature " + FormatFeatureNames(n.feature) + ", which " +
                               where + " does not have (" + n.vuid + ")");
    const VkFormatFeatureFlags2 attachment = VK_FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT | VK_FORMAT_FEATURE_2_DEPTH_STENCIL_ATTACHMENT_BIT;
    if ((desc.usage & VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT) != 0u && (have & attachment) == 0u)
        problems.push_back("INPUT_ATTACHMENT usage needs the format feature COLOR_ATTACHMENT or DEPTH_STENCIL_ATTACHMENT, which " + where +
                           " does not have (the specification's Format Feature Dependent Usage Flags table)");
    return problems;
}

namespace
{
const char* ImageTypeName50(VkImageType type)
{
    return type == VK_IMAGE_TYPE_1D ? "1D" : type == VK_IMAGE_TYPE_2D ? "2D" : type == VK_IMAGE_TYPE_3D ? "3D" : "unknown";
}
// The usage bits of Vulkan 1.0 by name, in bit order, any others as one number: "TRANSFER_DST | SAMPLED".
std::string ImageUsageNames50(VkImageUsageFlags usage)
{
    static const std::pair<VkImageUsageFlags, const char*> names[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC"}, {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED"}, {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"}, {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, "DEPTH_STENCIL_ATTACHMENT"},
        {VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, "TRANSIENT_ATTACHMENT"}, {VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, "INPUT_ATTACHMENT"},
    };
    std::string out;
    for (const auto& [bit, name] : names)
        if ((usage & bit) != 0u)
        {
            out += (out.empty() ? "" : " | ") + std::string(name);
            usage &= ~bit;
        }
    if (usage != 0u)                             // a later version's or an extension's bits, as one number
    {
        char hex[16];
        std::snprintf(hex, sizeof hex, "0x%x", usage);
        out += (out.empty() ? "" : " | ") + std::string(hex);
    }
    return out.empty() ? "none" : out;
}
} // namespace

Result<ImageLimits> QueryImageLimits(VkPhysicalDevice physical, const ImageDesc& desc)
{
    VkPhysicalDeviceImageFormatInfo2 info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2;
    info.format = desc.format;
    info.type = desc.type;
    info.tiling = desc.tiling;
    info.usage = desc.usage;
    info.flags = desc.flags;
    VkImageFormatProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2;
    const VkResult r = vkGetPhysicalDeviceImageFormatProperties2(physical, &info, &properties);
    if (r == VK_ERROR_FORMAT_NOT_SUPPORTED)
    {
        char flags[16];
        std::snprintf(flags, sizeof flags, "0x%x", desc.flags);
        return Error(ErrorCode::NotSupported, "the device makes no " + std::string(ImageTypeName50(desc.type)) + " image of " +
                                                  std::string(NameOf(desc.format)) + " with " + TilingName50(desc.tiling) + " tiling, usage " +
                                                  ImageUsageNames50(desc.usage) + " and flags " + flags +
                                                  " (vkGetPhysicalDeviceImageFormatProperties2: VK_ERROR_FORMAT_NOT_SUPPORTED)");
    }
    if (r < 0)
        return Error(ErrorCode::VulkanCallFailed, "vkGetPhysicalDeviceImageFormatProperties2", r);
    const VkImageFormatProperties& p = properties.imageFormatProperties;
    ImageLimits limits;
    limits.maxExtent = p.maxExtent;
    limits.maxMipLevels = p.maxMipLevels;
    limits.maxArrayLayers = p.maxArrayLayers;
    limits.sampleCounts = p.sampleCounts;
    limits.maxResourceSize = p.maxResourceSize;
    return limits;
}

std::vector<std::string> ImageLimitProblems(const ImageDesc& desc, const ImageLimits& limits)
{
    std::vector<std::string> problems;
    auto over = [&](const char* what, uint32_t value, uint32_t most, const char* vuid) {
        if (value > most)
            problems.push_back(std::string(what) + " " + std::to_string(value) + " is more than this kind of image can have, " +
                               std::to_string(most) + " (VUID-VkImageCreateInfo-" + vuid + ")");
    };
    over("the width", desc.extent.width, limits.maxExtent.width, "extent-02252");
    over("the height", desc.extent.height, limits.maxExtent.height, "extent-02253");
    over("the depth", desc.depth, limits.maxExtent.depth, "extent-02254");
    over("mipLevels", desc.mipLevels, limits.maxMipLevels, "mipLevels-02255");
    over("arrayLayers", desc.arrayLayers, limits.maxArrayLayers, "arrayLayers-02256");
    if ((limits.sampleCounts & desc.samples) == 0u)
    {
        char counts[16];
        std::snprintf(counts, sizeof counts, "0x%x", limits.sampleCounts);
        problems.push_back(std::to_string(static_cast<uint32_t>(desc.samples)) + " samples is not one of the counts this kind of image can have, " +
                           counts + " (VUID-VkImageCreateInfo-samples-02258)");
    }
    return problems;
}

Result<void> CheckImageSupport(VkPhysicalDevice physical, const ImageDesc& desc)
{
    std::vector<std::string> problems = ImageFormatProblems(desc, QueryFormatFeatures(physical, desc.format));
    if (problems.empty())                        // the features allow it: now the limits of this kind of image
    {
        Result<ImageLimits> limits = QueryImageLimits(physical, desc);
        if (!limits && limits.GetError().Code() != ErrorCode::NotSupported)
            return limits.GetError();
        if (!limits)
            problems.push_back(limits.GetError().Detail() + " (VUID-VkImageCreateInfo-imageCreateMaxMipLevels-02251)");
        else
            problems = ImageLimitProblems(desc, *limits);
    }
    if (problems.empty())
        return {};
    std::string all = "the image" + (desc.debugName.empty() ? std::string() : " '" + desc.debugName + "'") + " cannot be made on this device: " +
                      std::to_string(problems.size()) + (problems.size() == 1u ? " reason:" : " reasons:");
    for (const std::string& p : problems)
        all += "\n  " + p;
    return Error(ErrorCode::NotSupported, all);
}
} // namespace FRG::Formats

// ---- Lesson 51: compressed formats (Compressed.hpp) ------------------------------------------------------------------
#include <Formats/Compressed.hpp>
#include <string_view>
namespace FRG::Formats
{
VkExtent3D BlockCount(const FormatInfo& format, VkExtent3D extent) noexcept
{
    auto blocks = [](uint32_t texels, uint32_t block) { return (texels + block - 1u) / block; };   // rounded up
    return VkExtent3D{blocks(extent.width, format.blockExtent.width), blocks(extent.height, format.blockExtent.height),
                      blocks(extent.depth, format.blockExtent.depth)};
}

VkDeviceSize LevelBytes(const FormatInfo& format, VkExtent3D extent) noexcept
{
    const VkExtent3D b = BlockCount(format, extent);
    return VkDeviceSize{b.width} * b.height * b.depth * format.blockBytes;
}

Result<VkDeviceSize> ImageBytes(const ImageDesc& desc)
{
    const FormatInfo* f = FindFormat(desc.format);
    if (f == nullptr)
        return Error(ErrorCode::InvalidArgument, "the format table has no " + std::string(NameOf(desc.format)));
    bool depth = false, stencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        depth = depth || f->components[i].name == 'D';
        stencil = stencil || f->components[i].name == 'S';
    }
    if (depth && stencil)
        return Error(ErrorCode::InvalidArgument, std::string(f->name) + " holds depth and stencil: each aspect is copied apart, in a format of its own");
    VkDeviceSize total = 0u;
    for (uint32_t level = 0; level < desc.mipLevels; ++level)
        total += LevelBytes(*f, MipExtent(ExtentOf(desc), level)) * desc.arrayLayers;
    return total;
}

std::vector<std::string> CopyRegionProblems(const ImageDesc& image, const VkBufferImageCopy& region)
{
    std::vector<std::string> problems;
    const FormatInfo* f = FindFormat(image.format);
    if (f == nullptr)
        return problems;
    const VkExtent3D block = f->blockExtent;
    const VkExtent3D level = MipExtent(ExtentOf(image), region.imageSubresource.mipLevel);
    const std::string blockText = std::to_string(block.width) + " x " + std::to_string(block.height) + " x " + std::to_string(block.depth);
    auto offset = [&](const char* axis, int32_t value, uint32_t size, const char* vuid) {
        if (static_cast<uint32_t>(value) % size != 0u)
            problems.push_back(std::string("imageOffset.") + axis + " " + std::to_string(value) + " is not a multiple of the block, " + blockText +
                               " (VUID-vkCmdCopyBufferToImage-dstImage-" + vuid + ")");
    };
    offset("x", region.imageOffset.x, block.width, "07274");
    offset("y", region.imageOffset.y, block.height, "07275");
    offset("z", region.imageOffset.z, block.depth, "07276");
    auto extent = [&](const char* axis, int32_t start, uint32_t value, uint32_t size, uint32_t edge, const char* vuid) {
        if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)
            problems.push_back(std::string("imageExtent.") + axis + " " + std::to_string(value) + " is not a multiple of the block, " + blockText +
                               ", and does not reach the level's edge, " + std::to_string(edge) + " (VUID-vkCmdCopyBufferToImage-dstImage-" + vuid + ")");
    };
    extent("width", region.imageOffset.x, region.imageExtent.width, block.width, level.width, "00207");
    extent("height", region.imageOffset.y, region.imageExtent.height, block.height, level.height, "00208");
    extent("depth", region.imageOffset.z, region.imageExtent.depth, block.depth, level.depth, "00209");
    if (region.bufferRowLength % block.width != 0u)
        problems.push_back("bufferRowLength " + std::to_string(region.bufferRowLength) + " is not a multiple of the block's width, " +
                           std::to_string(block.width) + " (VUID-vkCmdCopyBufferToImage-bufferRowLength-09106)");
    if (region.bufferImageHeight % block.height != 0u)
        problems.push_back("bufferImageHeight " + std::to_string(region.bufferImageHeight) + " is not a multiple of the block's height, " +
                           std::to_string(block.height) + " (VUID-vkCmdCopyBufferToImage-bufferImageHeight-09107)");
    bool depthOrStencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
        depthOrStencil = depthOrStencil || f->components[i].name == 'D' || f->components[i].name == 'S';
    if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)
        problems.push_back("bufferOffset " + std::to_string(region.bufferOffset) + " is not a multiple of the block's " +
                           std::to_string(f->blockBytes) + " bytes (VUID-vkCmdCopyBufferToImage-dstImage-07975)");
    return problems;
}

namespace
{
bool InCompressionFamily51(std::string_view name, CompressionFamily family)
{
    switch (family)
    {
    case CompressionFamily::Bc: return name.starts_with("VK_FORMAT_BC");
    case CompressionFamily::EtcEac: return name.starts_with("VK_FORMAT_ETC2_") || name.starts_with("VK_FORMAT_EAC_");
    case CompressionFamily::AstcLdr:                                  // the HDR ones, _SFLOAT_BLOCK, are not in the table
        return name.starts_with("VK_FORMAT_ASTC_") && (name.ends_with("_UNORM_BLOCK") || name.ends_with("_SRGB_BLOCK"));
    }
    return false;
}
} // namespace

std::vector<VkFormat> FamilyFormats(CompressionFamily family)
{
    std::vector<VkFormat> formats;
    for (const FormatInfo& f : AllFormats())
        if (f.compressed && InCompressionFamily51(f.name, family))
            formats.push_back(f.format);
    return formats;
}

bool HasFamily(VkPhysicalDevice physical, CompressionFamily family)
{
    const VkFormatFeatureFlags2 need =
        VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_BLIT_SRC_BIT | VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
    for (VkFormat format : FamilyFormats(family))
        if ((QueryFormatFeatures(physical, format).optimal & need) != need)
            return false;                        // the rule is all of the family, or the family is not there
    return true;
}

std::array<std::byte, 8> PackBc1Block(uint16_t color0, uint16_t color1, const std::array<uint8_t, 16>& codes) noexcept
{
    uint32_t bits = 0u;
    for (uint32_t i = 0; i < 16u; ++i)
        bits |= static_cast<uint32_t>(codes[i] & 3u) << (2u * i);   // texel 4y + x in bits 2i and 2i + 1
    return {std::byte(color0 & 0xFFu), std::byte(color0 >> 8), std::byte(color1 & 0xFFu), std::byte(color1 >> 8),
            std::byte(bits & 0xFFu), std::byte((bits >> 8) & 0xFFu), std::byte((bits >> 16) & 0xFFu), std::byte(bits >> 24)};
}

std::array<TexelValue, 16> DecodeBc1Block(std::span<const std::byte, 8> block, bool alpha) noexcept
{
    auto byte = [&](size_t i) { return static_cast<uint32_t>(std::to_integer<uint8_t>(block[i])); };
    const uint32_t c0 = byte(0) | byte(1) << 8, c1 = byte(2) | byte(3) << 8;
    const uint32_t bits = byte(4) | byte(5) << 8 | byte(6) << 16 | byte(7) << 24;
    auto unpack = [](uint32_t c) {                // R5G6B5: red in the top 5 bits
        return std::array<double, 3>{static_cast<double>(c >> 11) / 31.0, static_cast<double>((c >> 5) & 63u) / 63.0,
                                     static_cast<double>(c & 31u) / 31.0};
    };
    const std::array<double, 3> rgb0 = unpack(c0), rgb1 = unpack(c1);
    std::array<TexelValue, 16> texels{};
    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint32_t code = (bits >> (2u * i)) & 3u;
        TexelValue& t = texels[i];
        for (int k = 0; k < 3; ++k)
        {
            const double a = rgb0[k], b = rgb1[k];
            t.rgba[k] = code == 0u ? a : code == 1u ? b
                      : c0 > c1   ? (code == 2u ? (2.0 * a + b) / 3.0 : (a + 2.0 * b) / 3.0)
                                  : (code == 2u ? (a + b) / 2.0 : 0.0);   // 3 with color0 <= color1: black
        }
        t.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;    // BC1_RGBA: that black is transparent
    }
    return texels;
}
} // namespace FRG::Formats

#include <Commands/CommandPoolSet.hpp>
namespace FRG::Commands
{
// ---- Lesson 60: a pool for each thread and frame ----------------------------------------------------------------------
Result<std::vector<CommandPool>> CreateCommandPools(const Device& device, const CommandPoolSet& set, uint32_t queueFamily) {
    std::vector<CommandPool> pools;
    pools.reserve(set.Count());
    for (uint32_t i = 0; i < set.Count(); ++i) {
        auto pool = CommandPoolBuilder().SetQueueFamily(queueFamily).SetTransient(true).SetResettable(false).Build(device);
        if (!pool) return pool.GetError();
        pools.push_back(std::move(pool).Value());
    }
    return pools;
}
Result<void> ResetFramePools(std::vector<CommandPool>& pools, const CommandPoolSet& set, uint32_t frame) {
    if (pools.size() != set.Count())
        return Error(ErrorCode::InvalidArgument, std::to_string(pools.size()) + " pools for a set of " + std::to_string(set.Count()) +
                     ": they were made for another set");
    for (uint32_t thread = 0; thread < set.Threads(); ++thread)
        if (auto reset = pools[set.IndexFor(thread, frame)].Reset(); !reset) return reset;
    return {};
}
} // namespace FRG::Commands

#include <Commands/Secondary.hpp>
#include <Core/VkNames.hpp>
namespace FRG::Commands
{
// ---- Lesson 61: secondary command buffers ------------------------------------------------------------------------------
VkCommandBufferInheritanceRenderingInfo MakeInheritanceRendering(const InheritedRendering& r) noexcept {
    VkCommandBufferInheritanceRenderingInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO;
    i.colorAttachmentCount = uint32_t(r.colorFormats.size()); i.pColorAttachmentFormats = r.colorFormats.data();
    i.depthAttachmentFormat = r.depthFormat; i.stencilAttachmentFormat = r.stencilFormat;
    i.rasterizationSamples = r.samples; i.viewMask = r.viewMask; return i;
}
VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& q, const VkCommandBufferInheritanceRenderingInfo* rendering) noexcept {
    VkCommandBufferInheritanceInfo i{}; i.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO; i.pNext = rendering;
    i.occlusionQueryEnable = q.occlusion ? VK_TRUE : VK_FALSE; i.queryFlags = q.occlusionFlags; i.pipelineStatistics = q.statistics;
    return i;
}
Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRendering* rendering, const InheritedQueries& queries, VkCommandBufferUsageFlags usage) {
    VkCommandBufferInheritanceRenderingInfo r{};
    if (rendering) r = MakeInheritanceRendering(*rendering);
    const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, rendering ? &r : nullptr);
    if (rendering) usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
    return cb.Begin(usage, &info);
}
namespace {
std::string FormatName(VkFormat f) { const std::string_view n = NameOf(f); return n.empty() ? "format " + std::to_string(int(f)) : std::string(n); }
}
std::vector<std::string> ValidateSecondaryInRendering(VkRenderingFlags flags, const InheritedRendering& p, const InheritedRendering& s) {
    std::vector<std::string> m;
    if (!(flags & VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT))
        m.push_back("the rendering was begun without VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT (VUID-vkCmdExecuteCommands-flags-06024)");
    const VkRenderingFlags other = flags & ~VkRenderingFlags(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT);
    if (other != 0u)                                         // every secondary here is told flags 0
        m.push_back("the rendering was begun with flags " + std::to_string(other) +
                    " besides CONTENTS_SECONDARY_COMMAND_BUFFERS, and a secondary is told none (VUID-vkCmdExecuteCommands-flags-06026)");
    if (p.colorFormats.size() != s.colorFormats.size())
        m.push_back("the secondary was told " + std::to_string(s.colorFormats.size()) + " colour attachments, the rendering has " +
                    std::to_string(p.colorFormats.size()) + " (VUID-vkCmdExecuteCommands-colorAttachmentCount-06027)");
    else
        for (size_t i = 0; i < p.colorFormats.size(); ++i)
            if (p.colorFormats[i] != VK_FORMAT_UNDEFINED && p.colorFormats[i] != s.colorFormats[i])
                m.push_back("colour attachment " + std::to_string(i) + ": the secondary was told " + FormatName(s.colorFormats[i]) +
                            ", the rendering has " + FormatName(p.colorFormats[i]) + " (VUID-vkCmdExecuteCommands-imageView-06028)");
    if (p.depthFormat != VK_FORMAT_UNDEFINED && p.depthFormat != s.depthFormat)
        m.push_back("depth: the secondary was told " + FormatName(s.depthFormat) + ", the rendering has " + FormatName(p.depthFormat) +
                    " (VUID-vkCmdExecuteCommands-pDepthAttachment-06029)");
    if (p.stencilFormat != VK_FORMAT_UNDEFINED && p.stencilFormat != s.stencilFormat)
        m.push_back("stencil: the secondary was told " + FormatName(s.stencilFormat) + ", the rendering has " + FormatName(p.stencilFormat) +
                    " (VUID-vkCmdExecuteCommands-pStencilAttachment-06030)");
    bool anyColour = false;
    for (VkFormat f : p.colorFormats) anyColour = anyColour || f != VK_FORMAT_UNDEFINED;
    std::string rules;                                       // the rule of each kind of attachment it has
    if (anyColour) rules = "VUID-vkCmdExecuteCommands-pNext-06035";
    if (p.depthFormat != VK_FORMAT_UNDEFINED) rules += (rules.empty() ? "" : ", ") + std::string("VUID-vkCmdExecuteCommands-pNext-06036");
    if (p.stencilFormat != VK_FORMAT_UNDEFINED) rules += (rules.empty() ? "" : ", ") + std::string("VUID-vkCmdExecuteCommands-pNext-06037");
    if (!rules.empty() && p.samples != s.samples)
        m.push_back("the secondary was told " + std::to_string(int(s.samples)) + " samples, the attachments have " + std::to_string(int(p.samples)) +
                    " (" + rules + ")");
    if (p.viewMask != s.viewMask)
        m.push_back("the secondary was told view mask " + std::to_string(s.viewMask) + ", the rendering has " + std::to_string(p.viewMask) +
                    " (VUID-vkCmdExecuteCommands-viewMask-06031)");
    return m;
}
std::vector<std::string> ValidateInheritedQueries(const ActiveQueries& a, const InheritedQueries& s, bool feature) {
    std::vector<std::string> m;
    if (!a.occlusion && a.statistics == 0u) return m;
    if (!feature) {
        m.push_back("a query is active, and the device has no inheritedQueries (VUID-vkCmdExecuteCommands-commandBuffer-00101)");
        return m;
    }
    if (a.occlusion && !s.occlusion)
        m.push_back("an occlusion query is active, and the secondary was begun without occlusionQueryEnable (VUID-vkCmdExecuteCommands-commandBuffer-00102)");
    if (a.occlusion && (a.occlusionFlags & ~s.occlusionFlags) != 0u)
        m.push_back("the occlusion query's flags are not all in the secondary's queryFlags (VUID-vkCmdExecuteCommands-commandBuffer-00103)");
    if ((a.statistics & ~s.statistics) != 0u)
        m.push_back("the pipeline statistics query's statistics are not all in the secondary's (VUID-vkCmdExecuteCommands-commandBuffer-00104)");
    return m;
}
Result<void> ExecuteSecondaries(VkCommandBuffer primary, std::span<const VkCommandBuffer> secondaries) {
    if (secondaries.empty())
        return Error(ErrorCode::InvalidArgument, "ExecuteSecondaries with no secondaries: Vulkan requires at least one");
    vkCmdExecuteCommands(primary, uint32_t(secondaries.size()), secondaries.data());
    return {};
}
} // namespace FRG::Commands

// ---- Lesson 67: render passes and subpasses -------------------------------------------------------------------
#include <FrameGraph/RenderPass.hpp>
namespace FRG::FrameGraph
{
namespace {
struct UseMasks { VkPipelineStageFlags2 stage; VkAccessFlags2 access; bool writes; };
UseMasks MasksOf(AttachmentUse u) noexcept {
    switch (u) {
    case AttachmentUse::Colour: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};
    case AttachmentUse::Input: return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT, false};
    case AttachmentUse::Depth: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true};
    case AttachmentUse::None: break;
    }
    return {0u, 0u, false};
}
void Merge(std::vector<DependencyDesc>& out, const DependencyDesc& d) {
    for (DependencyDesc& e : out)
        if (e.src == d.src && e.dst == d.dst) {
            e.srcStage |= d.srcStage; e.srcAccess |= d.srcAccess; e.dstStage |= d.dstStage; e.dstAccess |= d.dstAccess;
            e.byRegion = e.byRegion && d.byRegion; return;
        }
    out.push_back(d);
}
std::string Sub(uint32_t s) { return "subpass " + std::to_string(s); }
} // namespace

AttachmentUse UseIn(const SubpassDesc& s, uint32_t a) noexcept {
    for (uint32_t c : s.colour) if (c == a) return AttachmentUse::Colour;
    for (uint32_t i : s.input) if (i == a) return AttachmentUse::Input;
    if (s.depth && *s.depth == a) return AttachmentUse::Depth;
    return AttachmentUse::None;
}

std::vector<DependencyDesc> DeriveDependencies(const RenderPassDesc& desc, Usage after) {
    std::vector<DependencyDesc> out;
    const auto n = uint32_t(desc.subpasses.size());
    for (uint32_t a = 0; a < desc.attachments.size(); ++a) {
        std::optional<uint32_t> lastUse;
        for (uint32_t s = 0; s < n; ++s) if (UseIn(desc.subpasses[s], a) != AttachmentUse::None) lastUse = s;
        const bool stored = desc.attachments[a].store == VK_ATTACHMENT_STORE_OP_STORE;      // kept: read after the pass
        bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_CLEAR || desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        for (uint32_t s = 0; s < n; ++s) { const AttachmentUse u = UseIn(desc.subpasses[s], a); if (u == AttachmentUse::Colour || u == AttachmentUse::Depth) written = true; }
        const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;   // NONE is DONT_CARE once the render pass wrote
        const bool depth = (AspectFromFormat(desc.attachments[a].format) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u;
        const UseMasks store = depth ? UseMasks{VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true}
                                     : UseMasks{VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};
        auto masksAt = [&](uint32_t s) {                         // the use's masks, and the store's at the last use
            UseMasks m = MasksOf(UseIn(desc.subpasses[s], a));
            if (storeWrites && s == *lastUse) { m.stage |= store.stage; m.access |= store.access; m.writes = true; }
            return m;
        };
        std::optional<uint32_t> last;
        for (uint32_t s = 0; s < n; ++s) {
            if (UseIn(desc.subpasses[s], a) == AttachmentUse::None) continue;
            for (uint32_t e = 0; e < s; ++e) {                     // every earlier use: Lesson 65's rule
                if (UseIn(desc.subpasses[e], a) == AttachmentUse::None) continue;
                const UseMasks before = masksAt(e), now = masksAt(s);
                if (before.writes || now.writes)
                    Merge(out, DependencyDesc{e, s, before.stage, before.access & kWriteAccesses, now.stage, now.access, true});
            }
            last = s;
        }
        if (last && stored) {
            const UseMasks before = masksAt(*last);
            const StageAccess next = StageAccessFor(after);
            Merge(out, DependencyDesc{*last, VK_SUBPASS_EXTERNAL, before.stage, before.access & kWriteAccesses, next.stage, next.access, false});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const DependencyDesc& x, const DependencyDesc& y) {
        return x.src != y.src ? x.src < y.src : x.dst < y.dst; });   // VK_SUBPASS_EXTERNAL is ~0u: last
    return out;
}

std::vector<std::string> ValidateRenderPass(const RenderPassDesc& desc) {
    std::vector<std::string> m;
    const auto count = uint32_t(desc.attachments.size());
    auto isDepth = [&](uint32_t a) { return (AspectFromFormat(desc.attachments[a].format) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u; };
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s) {
        const SubpassDesc& sp = desc.subpasses[s];
        auto check = [&](const char* what, uint32_t a, AttachmentUse use) {
            if (a >= count) { m.push_back(Sub(s) + ": " + what + " attachment " + std::to_string(a) + ": there are only " + std::to_string(count) + " attachments"); return; }
            if (use == AttachmentUse::Depth && !isDepth(a)) m.push_back(Sub(s) + ": depth attachment " + std::to_string(a) + " has a format with no depth aspect");
            if (use == AttachmentUse::Colour && isDepth(a)) m.push_back(Sub(s) + ": " + what + " attachment " + std::to_string(a) + " has a depth format");
        };                                                         // an input may be either: depth is read as input too
        for (uint32_t a : sp.colour) check("colour", a, AttachmentUse::Colour);
        for (uint32_t a : sp.input) check("input", a, AttachmentUse::Input);
        if (sp.depth) check("depth", *sp.depth, AttachmentUse::Depth);
    }
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)
        for (uint32_t a : desc.subpasses[s].colour)
            for (uint32_t i : desc.subpasses[s].input)
                if (a == i) m.push_back(Sub(s) + ": attachment " + std::to_string(a) + " is both colour and input: a feedback loop, which this engine does not support");
    auto supports = [](VkPipelineStageFlags2 st, VkAccessFlags2 ac) {
        if (st & (VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) return true;
        if ((ac & VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT) && !(st & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT)) return false;
        if ((ac & (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT)) && !(st & VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)) return false;
        if ((ac & (VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT)) &&
            !(st & (VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT))) return false;
        return true;
    };
    for (size_t k = 0; k < desc.dependencies.size(); ++k) {
        const DependencyDesc& d = desc.dependencies[k];
        const std::string name = "dependency " + std::to_string(k);
        if (d.src != VK_SUBPASS_EXTERNAL && d.dst != VK_SUBPASS_EXTERNAL && d.src > d.dst)
            m.push_back(name + ": from " + Sub(d.src) + " to the earlier " + Sub(d.dst) + " (VUID-VkSubpassDependency2-srcSubpass-03084)");
        if (!supports(d.srcStage, d.srcAccess))
            m.push_back(name + ": a source access its stages cannot do (VUID-VkSubpassDependency2-srcAccessMask-03088)");
        if (!supports(d.dstStage, d.dstAccess))
            m.push_back(name + ": a destination access its stages cannot do (VUID-VkSubpassDependency2-dstAccessMask-03089)");
    }
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)
        for (uint32_t a : desc.subpasses[s].input) {
            if (a >= count) continue;
            std::optional<uint32_t> writer;
            for (uint32_t e = 0; e < s; ++e) {
                const AttachmentUse u = UseIn(desc.subpasses[e], a);
                if (u == AttachmentUse::Colour || u == AttachmentUse::Depth) writer = e;
            }
            if (!writer) continue;
            bool covered = false;
            for (const DependencyDesc& d : desc.dependencies)
                if (d.src == *writer && d.dst == s &&
                    (d.dstStage & (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) &&
                    (d.dstAccess & (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT))) covered = true;
            if (!covered)
                m.push_back(Sub(s) + " reads attachment " + std::to_string(a) + ", which " + Sub(*writer) + " wrote: A dependency between subpasses " +
                            std::to_string(*writer) + " and " + std::to_string(s) + " must exist but one is not specified");
        }
    return m;
}

VkRenderPassCreateInfo2 MakeRenderPassCreateInfo(const RenderPassDesc& desc, RenderPassStorage& st) {
    st = RenderPassStorage{};
    for (const AttachmentDesc& a : desc.attachments) {
        VkAttachmentDescription2 x{};
        x.sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2;
        x.format = a.format; x.samples = a.samples; x.loadOp = a.load; x.storeOp = a.store;
        x.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; x.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        x.initialLayout = a.initialLayout; x.finalLayout = a.finalLayout;
        st.attachments.push_back(x);
    }
    size_t refs = 0;
    for (const SubpassDesc& s : desc.subpasses) refs += s.colour.size() + s.input.size() + (s.depth ? 1u : 0u);
    st.references.reserve(refs);                                   // no growth after the first pointer is taken
    auto ref = [&](uint32_t a, VkImageLayout layout) {
        VkAttachmentReference2 r{};
        r.sType = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2;
        r.attachment = a; r.layout = layout;
        r.aspectMask = a < desc.attachments.size() ? AspectFromFormat(desc.attachments[a].format) : VkImageAspectFlags{VK_IMAGE_ASPECT_COLOR_BIT};
        st.references.push_back(r);
        return &st.references.back();
    };
    for (const SubpassDesc& s : desc.subpasses) {
        VkSubpassDescription2 x{};
        x.sType = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2;
        x.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        x.colorAttachmentCount = uint32_t(s.colour.size());
        for (size_t k = 0; k < s.colour.size(); ++k) { auto* p = ref(s.colour[k], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL); if (k == 0) x.pColorAttachments = p; }
        x.inputAttachmentCount = uint32_t(s.input.size());
        for (size_t k = 0; k < s.input.size(); ++k) { auto* p = ref(s.input[k], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL); if (k == 0) x.pInputAttachments = p; }
        if (s.depth) x.pDepthStencilAttachment = ref(*s.depth, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
        st.subpasses.push_back(x);
    }
    st.barriers.reserve(desc.dependencies.size());
    for (const DependencyDesc& d : desc.dependencies) {
        VkMemoryBarrier2 b{};
        b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
        b.srcStageMask = d.srcStage; b.srcAccessMask = d.srcAccess; b.dstStageMask = d.dstStage; b.dstAccessMask = d.dstAccess;
        st.barriers.push_back(b);
        VkSubpassDependency2 x{};
        x.sType = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2;
        x.pNext = &st.barriers.back();
        x.srcSubpass = d.src; x.dstSubpass = d.dst;
        x.dependencyFlags = d.byRegion ? VkDependencyFlags{VK_DEPENDENCY_BY_REGION_BIT} : 0u;
        st.dependencies.push_back(x);
    }
    VkRenderPassCreateInfo2 ci{};
    ci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2;
    ci.attachmentCount = uint32_t(st.attachments.size()); ci.pAttachments = st.attachments.data();
    ci.subpassCount = uint32_t(st.subpasses.size()); ci.pSubpasses = st.subpasses.data();
    ci.dependencyCount = uint32_t(st.dependencies.size()); ci.pDependencies = st.dependencies.data();
    return ci;
}

void RenderPass::RenderPassDeleter::operator()(VkRenderPass h) const noexcept { if (h && owner) vkDestroyRenderPass(owner, h, nullptr); }
VkRenderPass RenderPass::Handle() const noexcept { return pass_.Get(); }
uint32_t RenderPass::SubpassCount() const noexcept { return subpasses_; }
Result<RenderPass> RenderPass::Create(const Device& device, const RenderPassDesc& desc) {
    if (const auto problems = ValidateRenderPass(desc); !problems.empty()) {
        std::string all; for (const auto& p : problems) all += "\n  " + p;
        Error e(ErrorCode::InvalidArgument, "the render pass is not valid:" + all); LogError() << LogCategoryName{"RenderPass"} << e << End(); return e; }
    RenderPassStorage storage;
    const VkRenderPassCreateInfo2 ci = MakeRenderPassCreateInfo(desc, storage);
    VkRenderPass h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateRenderPass2(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateRenderPass2", r); LogError() << LogCategoryName{"RenderPass"} << e << End(); return e; }
    RenderPass out;
    out.pass_ = UniqueHandle<VkRenderPass, RenderPassDeleter>(h, RenderPassDeleter{device.Handle()});
    out.subpasses_ = uint32_t(desc.subpasses.size());
    return out;
}

void Framebuffer::FramebufferDeleter::operator()(VkFramebuffer h) const noexcept { if (h && owner) vkDestroyFramebuffer(owner, h, nullptr); }
VkFramebuffer Framebuffer::Handle() const noexcept { return framebuffer_.Get(); }
Result<Framebuffer> Framebuffer::Create(const Device& device, const RenderPass& pass, std::span<const VkImageView> views, VkExtent2D extent) {
    VkFramebufferCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    ci.renderPass = pass.Handle();
    ci.attachmentCount = uint32_t(views.size()); ci.pAttachments = views.data();
    ci.width = extent.width; ci.height = extent.height; ci.layers = 1u;
    VkFramebuffer h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateFramebuffer(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateFramebuffer", r); LogError() << LogCategoryName{"RenderPass"} << e << End(); return e; }
    Framebuffer out;
    out.framebuffer_ = UniqueHandle<VkFramebuffer, FramebufferDeleter>(h, FramebufferDeleter{device.Handle()});
    return out;
}
} // namespace FRG::FrameGraph

// ---- Lesson 69: events and split barriers ---------------------------------------------------------------------
#include <Sync/Events.hpp>
namespace FRG::Sync
{
void Event::EventDeleter::operator()(VkEvent h) const noexcept { if (h && owner) vkDestroyEvent(owner, h, nullptr); }
VkEvent Event::Handle() const noexcept { return event_.Get(); }
Result<Event> Event::Create(const Device& device) {
    VkEventCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_EVENT_CREATE_INFO;
    ci.flags = VK_EVENT_CREATE_DEVICE_ONLY_BIT;
    VkEvent h = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateEvent(device.Handle(), &ci, nullptr, &h); r < 0) {
        Error e(ErrorCode::VulkanCallFailed, "vkCreateEvent", r); LogError() << LogCategoryName{"Event"} << e << End(); return e; }
    Event out;
    out.event_ = UniqueHandle<VkEvent, EventDeleter>(h, EventDeleter{device.Handle()});
    return out;
}
VkImageMemoryBarrier2 ImageBarrierFor(const Barrier& b, VkImage image, VkImageAspectFlags aspect) noexcept {
    VkImageMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    m.srcStageMask = b.srcStage; m.srcAccessMask = b.srcAccess; m.dstStageMask = b.dstStage; m.dstAccessMask = b.dstAccess;
    m.oldLayout = b.oldLayout; m.newLayout = b.newLayout;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};
    return m;
}
VkDependencyInfo MakeDependencyInfo(std::span<const VkImageMemoryBarrier2> barriers) noexcept {
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    d.imageMemoryBarrierCount = uint32_t(barriers.size());
    d.pImageMemoryBarriers = barriers.data();
    return d;
}
void RecordSetEvent(VkCommandBuffer cb, const Event& e, const VkDependencyInfo& info) noexcept { vkCmdSetEvent2(cb, e.Handle(), &info); }
void RecordWaitEvent(VkCommandBuffer cb, const Event& e, const VkDependencyInfo& info) noexcept {
    const VkEvent h = e.Handle();
    vkCmdWaitEvents2(cb, 1u, &h, &info);
}
void RecordResetEvent(VkCommandBuffer cb, const Event& e, VkPipelineStageFlags2 stage) noexcept { vkCmdResetEvent2(cb, e.Handle(), stage); }

std::vector<std::string> CheckEventSteps(const std::vector<EventStep>& steps, bool resubmitted) {
    std::vector<std::string> m;
    struct State { bool set = false; uint32_t info = 0u; };
    std::map<uint32_t, State> events;
    for (const EventStep& s : steps) {
        State& e = events[s.event];
        const std::string n = std::to_string(s.event);
        switch (s.command) {
        case EventCommand::Wait:
            if (!e.set) m.push_back("waits for event " + n + ", which nothing set before it: the GPU waits for ever");
            else if (e.info != s.info) m.push_back("waits for event " + n + " with another dependency info than its set's");
            break;
        case EventCommand::Set:
            if (e.set) m.push_back("sets event " + n + " again before a reset");   // and it has no effect: the first set's info stays
            else { e.set = true; e.info = s.info; }
            break;
        case EventCommand::Reset:
            e.set = false;
            break;
        }
    }
    if (resubmitted)
        for (const auto& [id, e] : events)
            if (e.set) m.push_back("event " + std::to_string(id) + " is still set at the end: the next submission's wait finds it set, and waits for nothing");
    return m;
}

std::vector<SplitPoint> PlanSplits(const std::vector<PassDescription>& passes, const std::vector<uint32_t>& order) {
    std::vector<SplitPoint> out;
    std::vector<uint32_t> position(passes.size(), 0u);
    for (uint32_t i = 0; i < order.size(); ++i) position[order[i]] = i;
    for (uint32_t i = 0; i < order.size(); ++i) {
        const uint32_t reader = order[i];
        std::vector<uint32_t> deps = DependenciesOf(passes, reader);
        std::sort(deps.begin(), deps.end(), [&](uint32_t x, uint32_t y) { return position[x] < position[y]; });
        for (uint32_t writer : deps) {
            std::vector<uint32_t> resources;
            for (const ResourceUse& r : passes[reader].uses)
                for (const ResourceUse& w : passes[writer].uses)
                    if (r.resource == w.resource && (r.access != Access::Read || w.access != Access::Read) &&
                        std::find(resources.begin(), resources.end(), r.resource) == resources.end())
                        resources.push_back(r.resource);
            std::sort(resources.begin(), resources.end());
            for (uint32_t res : resources) {
                bool room = position[reader] > position[writer] + 1u;   // a pass between; never, out of order
                for (uint32_t k = position[writer] + 1u; room && k < position[reader]; ++k)
                    for (const ResourceUse& u : passes[order[k]].uses)
                        if (u.resource == res) room = false;              // work between touches what the event guards
                out.push_back(SplitPoint{writer, reader, res, room});
            }
        }
    }
    return out;
}
} // namespace FRG::Sync

// ---- Lesson 78: robustness and null descriptors (Robustness.hpp) ---------------------------------------------------
#include <Descriptors/Robustness.hpp>

#include <Devices/Device.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::Descriptors
{

RobustnessSupport QueryRobustness(VkPhysicalDevice physical)
{
    RobustnessSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME) == 0) support.robustness2 = true;
    VkPhysicalDeviceRobustness2FeaturesEXT features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = support.robustness2 ? &features2 : nullptr;   // the extension's structure only where it is known
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.robustBufferAccess = features.features.robustBufferAccess == VK_TRUE;
    if (!support.robustness2) return support;
    support.robustBufferAccess2 = features2.robustBufferAccess2 == VK_TRUE;
    support.robustImageAccess2 = features2.robustImageAccess2 == VK_TRUE;
    support.nullDescriptor = features2.nullDescriptor == VK_TRUE;
    VkPhysicalDeviceRobustness2PropertiesEXT properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &properties2;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    support.storageAlignment = properties2.robustStorageBufferAccessSizeAlignment;
    support.uniformAlignment = properties2.robustUniformBufferAccessSizeAlignment;
    return support;
}

Result<RobustnessPlan> PlanRobustness(const RobustnessSupport& support, const RobustnessRequest& request)
{
    RobustnessPlan plan;
    plan.robustBufferAccess = request.bufferAccess || request.bufferAccess2;   // robustBufferAccess2 needs it (04000)
    plan.robustBufferAccess2 = request.bufferAccess2;
    plan.robustImageAccess2 = request.imageAccess2;
    plan.nullDescriptor = request.nullDescriptor;
    plan.needsRobustness2 = plan.robustBufferAccess2 || plan.robustImageAccess2 || plan.nullDescriptor;
    std::string lacking;
    auto need = [&](bool wanted, bool supported, const char* name) {
        if (wanted && !supported) lacking += (lacking.empty() ? "" : ", ") + std::string(name);
    };
    need(plan.robustBufferAccess, support.robustBufferAccess, "robustBufferAccess");
    need(plan.robustBufferAccess2, support.robustBufferAccess2, "robustBufferAccess2");
    need(plan.robustImageAccess2, support.robustImageAccess2, "robustImageAccess2");
    need(plan.nullDescriptor, support.nullDescriptor, "nullDescriptor");
    if (!lacking.empty()) return Error(ErrorCode::FeatureUnsupported, "the device lacks " + lacking);
    return plan;
}

void ApplyRobustness(DeviceBuilder& builder, const RobustnessPlan& plan, RobustnessChain& chain)
{
    if (plan.robustBufferAccess)
    {
        chain.core.features.robustBufferAccess = VK_TRUE;
        builder.AddExtensionStruct(&chain.core);
    }
    if (plan.needsRobustness2)
    {
        chain.robustness2.robustBufferAccess2 = plan.robustBufferAccess2 ? VK_TRUE : VK_FALSE;
        chain.robustness2.robustImageAccess2 = plan.robustImageAccess2 ? VK_TRUE : VK_FALSE;
        chain.robustness2.nullDescriptor = plan.nullDescriptor ? VK_TRUE : VK_FALSE;
        builder.AddExtensionStruct(&chain.robustness2);
        builder.AddRequiredExtension(VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
    }
}

VkDeviceSize RobustRangeBytes(VkDeviceSize bufferBytes, VkDeviceSize offset, VkDeviceSize range, VkDeviceSize alignment) noexcept
{
    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes - offset : range;
    return (bytes + alignment - 1u) & ~(alignment - 1u);   // up to the next multiple of a power of two
}

std::vector<std::string> ValidateNullDescriptors(std::span<const VkWriteDescriptorSet> writes, bool nullDescriptorEnabled)
{
    std::vector<std::string> problems;
    for (size_t w = 0; w < writes.size(); ++w)
    {
        const VkWriteDescriptorSet& write = writes[w];
        for (uint32_t e = 0; e < write.descriptorCount; ++e)
        {
            const std::string at = "write " + std::to_string(w) + ", element " + std::to_string(e) + ": ";
            switch (write.descriptorType)
            {
            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:
            {
                if (write.pBufferInfo == nullptr || write.pBufferInfo[e].buffer != VK_NULL_HANDLE) break;
                const VkDescriptorBufferInfo& info = write.pBufferInfo[e];
                if (!nullDescriptorEnabled)
                    problems.push_back(at + "no buffer, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkDescriptorBufferInfo-buffer-02998)");
                if (info.offset != 0u || info.range != VK_WHOLE_SIZE)
                    problems.push_back(at + "no buffer, so offset 0 and range VK_WHOLE_SIZE, not " +
                                       std::to_string(info.offset) + " and " +
                                       (info.range == VK_WHOLE_SIZE ? std::string("VK_WHOLE_SIZE") : std::to_string(info.range)) +
                                       " (VUID-VkDescriptorBufferInfo-buffer-02999)");
                break;
            }
            case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
            case VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
            case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:
                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE && !nullDescriptorEnabled)
                    problems.push_back(at + "no image view, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkWriteDescriptorSet-descriptorType-02997)");
                break;
            case VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
                if (write.pImageInfo != nullptr && write.pImageInfo[e].imageView == VK_NULL_HANDLE)
                    problems.push_back(at + "no image view for an input attachment, which the nullDescriptor feature "
                                            "does not allow (VUID-VkWriteDescriptorSet-descriptorType-07683)");
                break;
            case VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:
            case VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:
                if (write.pTexelBufferView != nullptr && write.pTexelBufferView[e] == VK_NULL_HANDLE && !nullDescriptorEnabled)
                    problems.push_back(at + "no texel buffer view, and the nullDescriptor feature is not enabled "
                                            "(VUID-VkWriteDescriptorSet-descriptorType-02995)");
                break;
            default:
                break;
            }
        }
    }
    return problems;
}

} // namespace FRG::Descriptors

// ---- Lesson 79: external memory (ExternalMemory.hpp) ----------------------------------------------------------------
#include <GpuMemory/ExternalMemory.hpp>

#include <Devices/Device.hpp>

#include <string>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN   // HANDLE and CloseHandle, without the rest of Windows
#endif
#ifndef NOMINMAX
#define NOMINMAX              // and without its min and max macros
#endif
#include <windows.h>
#include <vulkan/vulkan_win32.h>   // vkGetMemoryWin32HandleKHR's types, which vulkan.h leaves out
#undef DrawState                    // <windows.h>'s macro for DrawStateA would rename Pipelines::DrawState below

namespace FRG::GpuMemory
{

ExternalSupport QueryExternalBufferSupport(VkPhysicalDevice physical, VkBufferUsageFlags usage,
                                           VkExternalMemoryHandleTypeFlagBits handleType)
{
    VkPhysicalDeviceExternalBufferInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO;
    info.usage = usage;
    info.handleType = handleType;
    VkExternalBufferProperties properties{};
    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES;
    vkGetPhysicalDeviceExternalBufferProperties(physical, &info, &properties);
    const VkExternalMemoryFeatureFlags f = properties.externalMemoryProperties.externalMemoryFeatures;
    return {(f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u,
            (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u};
}

ExternalSupport QueryExternalSemaphoreSupport(VkPhysicalDevice physical, VkExternalSemaphoreHandleTypeFlagBits handleType)
{
    VkPhysicalDeviceExternalSemaphoreInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO;
    info.handleType = handleType;
    VkExternalSemaphoreProperties properties{};
    properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES;
    vkGetPhysicalDeviceExternalSemaphoreProperties(physical, &info, &properties);
    const VkExternalSemaphoreFeatureFlags f = properties.externalSemaphoreFeatures;
    return {(f & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0u, (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u,
            false};
}

DeviceIds QueryDeviceIds(VkPhysicalDevice physical)
{
    VkPhysicalDeviceIDProperties id{};
    id.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &id;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    DeviceIds ids;
    for (uint32_t k = 0; k < VK_UUID_SIZE; ++k)
    {
        ids.device[k] = id.deviceUUID[k];
        ids.driver[k] = id.driverUUID[k];
    }
    return ids;
}

std::vector<std::string> ValidateMemoryImport(const ExportedMemory& exported, const MemoryImport& import)
{
    std::vector<std::string> problems;
    const bool windows = exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT ||
                         exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;
    if (windows && exported.win32Handle == nullptr)
        problems.push_back("no handle: none was exported, or it was closed");
    if (!windows && exported.fd < 0) problems.push_back("no file descriptor: none was exported, or an import has taken it");
    if (windows || exported.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT)
    {
        // The specification's compatibility table: for OPAQUE_FD and the two OPAQUE_WIN32 types, driverUUID and
        // deviceUUID "Must match"; 01742 holds OPAQUE_FD to the exporter's size and type, 01743 the Windows two.
        const std::string vuid = windows ? "01743" : "01742";
        if (exported.ids.device != import.ids.device)
            problems.push_back("the deviceUUIDs differ: an opaque handle crosses only to the same device");
        if (exported.ids.driver != import.ids.driver)
            problems.push_back("the driverUUIDs differ: an opaque handle crosses only to the same driver build");
        if (import.allocationSize != exported.allocationSize)
            problems.push_back("an allocation size of " + std::to_string(import.allocationSize) + ", not the exporter's " +
                               std::to_string(exported.allocationSize) + " (VUID-VkMemoryAllocateInfo-allocationSize-" +
                               vuid + ")");
        if (import.memoryTypeIndex != exported.memoryTypeIndex)
            problems.push_back("memory type " + std::to_string(import.memoryTypeIndex) + ", not the exporter's " +
                               std::to_string(exported.memoryTypeIndex) + " (VUID-VkMemoryAllocateInfo-allocationSize-" +
                               vuid + ")");
    }
    if ((import.bufferHandleTypes & exported.handleType) == 0u)
        problems.push_back("the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)");
    return problems;
}

Result<ExportableMemory> AllocateExportable(const Device& device, VkBuffer buffer, VkMemoryPropertyFlags properties,
                                            bool dedicated, VkExternalMemoryHandleTypeFlagBits handleType)
{
    VkMemoryRequirements requirements;
    vkGetBufferMemoryRequirements(device.Handle(), buffer, &requirements);
    VkPhysicalDeviceMemoryProperties memory;
    vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &memory);
    uint32_t type = 0u;
    while (type < memory.memoryTypeCount &&
           !(((requirements.memoryTypeBits >> type) & 1u) && (memory.memoryTypes[type].propertyFlags & properties) == properties))
        ++type;
    if (type == memory.memoryTypeCount)
        return Error(ErrorCode::FeatureUnsupported, "no memory type the buffer allows has the properties asked for");
    VkMemoryDedicatedAllocateInfo only{};
    only.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO;
    only.buffer = buffer;
    VkExportMemoryAllocateInfo exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
    exportInfo.pNext = dedicated ? &only : nullptr;
    exportInfo.handleTypes = handleType;
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &exportInfo;
    allocate.allocationSize = requirements.size;
    allocate.memoryTypeIndex = type;
    ExportableMemory out{VK_NULL_HANDLE, requirements.size, type};
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &out.memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory for export", r);
    return out;
}

Result<ExportedMemory> ExportMemoryFd(const Device& device, const ExportableMemory& memory)
{
    const auto getFd = reinterpret_cast<PFN_vkGetMemoryFdKHR>(vkGetDeviceProcAddr(device.Handle(), "vkGetMemoryFdKHR"));
    if (getFd == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd");
    VkMemoryGetFdInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR;
    info.memory = memory.memory;
    info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    ExportedMemory out;
    const VkResult r = getFd(device.Handle(), &info, &out.fd);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryFdKHR", r);
    out.allocationSize = memory.allocationSize;   // what an import must use (01742)
    out.memoryTypeIndex = memory.memoryTypeIndex;
    out.ids = QueryDeviceIds(device.PhysicalHandle());
    return out;
}

Result<VkDeviceMemory> ImportMemoryFd(const Device& device, ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes)
{
    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),
                              bufferHandleTypes};
    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);
    if (!problems.empty())
    {
        std::string detail;
        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;
        return Error(ErrorCode::InvalidArgument, detail);
    }
    VkImportMemoryFdInfoKHR importInfo{};
    importInfo.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR;
    importInfo.handleType = exported.handleType;
    importInfo.fd = exported.fd;
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &importInfo;
    allocate.allocationSize = exported.allocationSize;
    allocate.memoryTypeIndex = exported.memoryTypeIndex;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing a file descriptor", r);
    exported.fd = -1;   // Vulkan's now: "must not perform any operations on the file descriptor after a successful import"
    return memory;
}

Result<ExportedMemory> ExportMemoryWin32(const Device& device, const ExportableMemory& memory)
{
    const auto getHandle = reinterpret_cast<PFN_vkGetMemoryWin32HandleKHR>(
        vkGetDeviceProcAddr(device.Handle(), "vkGetMemoryWin32HandleKHR"));
    if (getHandle == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_win32");
    VkMemoryGetWin32HandleInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR;
    info.memory = memory.memory;
    info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    ExportedMemory out;
    out.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    HANDLE handle = nullptr;
    const VkResult r = getHandle(device.Handle(), &info, &handle);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetMemoryWin32HandleKHR", r);
    out.win32Handle = handle;                      // the caller's, to close with CloseHandle
    out.allocationSize = memory.allocationSize;    // what an import must use (01743)
    out.memoryTypeIndex = memory.memoryTypeIndex;
    out.ids = QueryDeviceIds(device.PhysicalHandle());
    return out;
}

Result<VkDeviceMemory> ImportMemoryWin32(const Device& device, const ExportedMemory& exported,
                                         VkExternalMemoryHandleTypeFlags bufferHandleTypes)
{
    const MemoryImport import{exported.allocationSize, exported.memoryTypeIndex, QueryDeviceIds(device.PhysicalHandle()),
                              bufferHandleTypes};
    const std::vector<std::string> problems = ValidateMemoryImport(exported, import);
    if (!problems.empty())
    {
        std::string detail;
        for (const std::string& p : problems) detail += (detail.empty() ? "" : "; ") + p;
        return Error(ErrorCode::InvalidArgument, detail);
    }
    VkImportMemoryWin32HandleInfoKHR importInfo{};
    importInfo.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR;
    importInfo.handleType = exported.handleType;
    importInfo.handle = static_cast<HANDLE>(exported.win32Handle);
    VkMemoryAllocateInfo allocate{};
    allocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocate.pNext = &importInfo;
    allocate.allocationSize = exported.allocationSize;
    allocate.memoryTypeIndex = exported.memoryTypeIndex;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult r = vkAllocateMemory(device.Handle(), &allocate, nullptr, &memory);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkAllocateMemory importing an NT handle", r);
    return memory;   // the handle is still the caller's: an import from a Windows handle does not take it
}

} // namespace FRG::GpuMemory

// ---- Lesson 81: occlusion and pipeline statistics queries (Queries.hpp) -------------------------------------------
#include <Profiling/Queries.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

#include <bit>
#include <optional>
#include <vector>

namespace FRG::Profiling
{

uint32_t StatisticsCount(VkQueryPipelineStatisticFlags flags) noexcept
{
    return static_cast<uint32_t>(std::popcount(flags));
}

std::optional<uint32_t> StatisticIndex(VkQueryPipelineStatisticFlags flags, VkQueryPipelineStatisticFlagBits statistic) noexcept
{
    if ((flags & statistic) == 0u) return std::nullopt;
    return StatisticsCount(flags & (statistic - 1u));   // the values of the bits below it come first
}

const char* StatisticName(VkQueryPipelineStatisticFlagBits statistic) noexcept
{
    switch (statistic)
    {
    case VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT: return "input assembly vertices";
    case VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT: return "input assembly primitives";
    case VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT: return "vertex shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_INVOCATIONS_BIT: return "geometry shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_PRIMITIVES_BIT: return "geometry shader primitives";
    case VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT: return "clipping invocations";
    case VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT: return "clipping primitives";
    case VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT: return "fragment shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_CONTROL_SHADER_PATCHES_BIT: return "tessellation control shader patches";
    case VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_EVALUATION_SHADER_INVOCATIONS_BIT:
        return "tessellation evaluation shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT: return "compute shader invocations";
    default: return "unknown";
    }
}

void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);
}

namespace
{
Result<VkQueryPool> MakePool(const Device& device, VkQueryType type, uint32_t count, VkQueryPipelineStatisticFlags statistics)
{
    VkQueryPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    info.queryType = type;
    info.queryCount = count;
    info.pipelineStatistics = statistics;
    VkQueryPool pool = VK_NULL_HANDLE;
    const VkResult r = vkCreateQueryPool(device.Handle(), &info, nullptr, &pool);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateQueryPool", r);
    return pool;
}
} // namespace

Result<QueryPool> QueryPool::CreateOcclusion(const Device& device, uint32_t count)
{
    if (count == 0u) return Error(ErrorCode::InvalidArgument, "a pool of 0 queries");
    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_OCCLUSION, count, 0u);
    if (!pool) return pool.GetError();
    QueryPool out;
    out.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(*pool, PoolDeleter{device.Handle()});
    out.device_ = device.Handle();
    out.type_ = VK_QUERY_TYPE_OCCLUSION;
    out.count_ = count;
    out.values_ = 1u;
    return out;
}

Result<QueryPool> QueryPool::CreateStatistics(const Device& device, uint32_t count, VkQueryPipelineStatisticFlags statistics)
{
    if (count == 0u) return Error(ErrorCode::InvalidArgument, "a pool of 0 queries");
    if (statistics == 0u) return Error(ErrorCode::InvalidArgument, "a statistics query of no statistics");
    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceFeatures(device.PhysicalHandle(), &features);
    if (!features.pipelineStatisticsQuery)
        return Error(ErrorCode::FeatureUnsupported, "the GPU does not have the pipelineStatisticsQuery feature");
    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_PIPELINE_STATISTICS, count, statistics);
    if (!pool) return pool.GetError();
    QueryPool out;
    out.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(*pool, PoolDeleter{device.Handle()});
    out.device_ = device.Handle();
    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;
    out.count_ = count;
    out.values_ = StatisticsCount(statistics);
    return out;
}

VkQueryPool QueryPool::Handle() const noexcept { return pool_.Get(); }
uint32_t QueryPool::Count() const noexcept { return count_; }
uint32_t QueryPool::ValuesPerQuery() const noexcept { return values_; }

void QueryPool::Reset(VkCommandBuffer cmd) const
{
    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, count_);
}

void QueryPool::Begin(VkCommandBuffer cmd, uint32_t query, bool precise) const
{
    if (query >= count_)
    {
        FRG_ASSERT(query < count_, "Begin: a query past the pool's last");
        return;   // nothing recorded: Vulkan never sees a query that is not there
    }
    FRG_ASSERT(!precise || type_ == VK_QUERY_TYPE_OCCLUSION, "Begin: PRECISE asked of a statistics query");
    const bool exact = precise && type_ == VK_QUERY_TYPE_OCCLUSION;   // only an occlusion query takes the flag
    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));
}

void QueryPool::End(VkCommandBuffer cmd, uint32_t query) const
{
    if (query >= count_)
    {
        FRG_ASSERT(query < count_, "End: a query past the pool's last");
        return;
    }
    vkCmdEndQuery(cmd, pool_.Get(), query);
}

Result<std::vector<std::optional<std::vector<uint64_t>>>> QueryPool::Read() const
{
    const uint32_t stride = values_ + 1u;   // the values, then the availability
    std::vector<uint64_t> words(size_t(stride) * count_);
    const VkResult r = vkGetQueryPoolResults(device_, pool_.Get(), 0u, count_, words.size() * sizeof(uint64_t), words.data(),
                                             stride * sizeof(uint64_t),
                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);
    std::vector<std::optional<std::vector<uint64_t>>> results(count_);
    for (uint32_t q = 0; q < count_; ++q)
    {
        const uint64_t* at = &words[size_t(stride) * q];
        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);
    }
    return results;
}

VkDeviceSize QueryPool::ResultStride() const noexcept { return VkDeviceSize(values_ + 1u) * sizeof(uint64_t); }

void QueryPool::RecordCopyResults(VkCommandBuffer cmd, const Resources::Buffer& buffer, VkDeviceSize offset,
                                  uint32_t firstQuery, uint32_t count) const
{
    const uint32_t n = (count == kToTheLast && firstQuery < count_) ? count_ - firstQuery : count;
    const bool inPool = firstQuery < count_ && n >= 1u && n <= count_ - firstQuery;
    const bool aligned = offset % 8u == 0u;
    const VkDeviceSize bytes = ResultStride() * n;
    const bool fits = offset <= buffer.Size() && bytes <= buffer.Size() - offset;   // no sum that could wrap
    const bool writable = (buffer.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0u;
    FRG_ASSERT(inPool, "RecordCopyResults: no query, or a query past the pool's last");
    FRG_ASSERT(aligned, "RecordCopyResults: an offset that is not a multiple of 8");
    FRG_ASSERT(!inPool || fits, "RecordCopyResults: the results do not fit in the buffer from the offset");
    FRG_ASSERT(writable, "RecordCopyResults: a buffer made without VK_BUFFER_USAGE_TRANSFER_DST_BIT");
    if (!inPool || !aligned || !fits || !writable) return;   // nothing recorded: Vulkan never sees a broken copy
    // Read's layout and flags, and WAIT: the GPU waits for each answer, as the CPU's Read must not.
    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), firstQuery, n, buffer.Handle(), offset, ResultStride(),
                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);
}

bool IsVisible(const std::optional<uint64_t>& samples, uint64_t threshold) noexcept
{
    if (!samples) return true;   // no answer yet: draw it rather than leave a hole
    return *samples >= threshold;
}

} // namespace FRG::Profiling

// ---- Lesson 84: conditional rendering (ConditionalRendering.hpp) --------------------------------------------------
#include <Commands/ConditionalRendering.hpp>

#include <Devices/Device.hpp>
#include <Core/Log.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::Commands
{

ConditionalSupport QueryConditionalRendering(VkPhysicalDevice physical)
{
    ConditionalSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};
    conditional.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &conditional;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.conditionalRendering = conditional.conditionalRendering == VK_TRUE;
    support.inheritedConditionalRendering = conditional.inheritedConditionalRendering == VK_TRUE;
    return support;
}

bool Executes(uint32_t predicate, bool inverted) noexcept
{
    return (predicate != 0u) != inverted;   // the flag turns the test round
}

std::vector<std::string> ValidatePredicate(VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset,
                                           bool writtenByCopy)
{
    std::vector<std::string> problems;
    if ((usage & VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT "
                           "(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "
                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");
    if (offset > bufferSize || bufferSize - offset < 4u)   // no 32-bit value fits from the offset
        problems.push_back("an offset of " + std::to_string(offset) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes: no 32-bit value fits (VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)");
    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)   // RecordPredicateFromOcclusion copies into it
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_TRANSFER_DST_BIT, which a copy into it needs "
                           "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)");
    return problems;
}

Result<ConditionalRendering> ConditionalRendering::Load(const Device& device)
{
    ConditionalRendering out;
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginConditionalRenderingEXT>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdBeginConditionalRenderingEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndConditionalRenderingEXT>(
        vkGetDeviceProcAddr(device.Handle(), "vkCmdEndConditionalRenderingEXT"));
    if (out.begin_ == nullptr || out.end_ == nullptr)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_conditional_rendering");
    return out;
}

void ConditionalRendering::Begin(VkCommandBuffer cmd, VkBuffer buffer, VkDeviceSize offset, bool inverted) const
{
    if (begin_ == nullptr)
    {
        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");
        return;   // a call through null would end the program here
    }
    VkConditionalRenderingBeginInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_CONDITIONAL_RENDERING_BEGIN_INFO_EXT;
    info.buffer = buffer;
    info.offset = offset;
    info.flags = inverted ? VkConditionalRenderingFlagsEXT(VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT) : 0u;
    begin_(cmd, &info);
}

void ConditionalRendering::End(VkCommandBuffer cmd) const
{
    if (end_ == nullptr)
    {
        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");
        return;
    }
    end_(cmd);
}

void RecordPredicateFromOcclusion(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, VkBuffer predicate, VkDeviceSize offset)
{
    // 32 bits, the predicate's size; WAIT: the copy waits on the GPU for the query's result, not the CPU.
    vkCmdCopyQueryPoolResults(cmd, pool, query, 1u, predicate, offset, 4u, VK_QUERY_RESULT_WAIT_BIT);
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT;
    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

} // namespace FRG::Commands

// ---- Lesson 87: transform feedback (TransformFeedback.hpp) ----------------------------------------------------
#include <Rasterizer/TransformFeedback.hpp>

#include <Devices/Device.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

TransformFeedbackSupport QueryTransformFeedback(VkPhysicalDevice physical)
{
    TransformFeedbackSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceTransformFeedbackFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    VkPhysicalDeviceTransformFeedbackPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &properties;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    support.transformFeedback = features.transformFeedback == VK_TRUE;
    support.geometryStreams = features.geometryStreams == VK_TRUE;
    support.maxBuffers = properties.maxTransformFeedbackBuffers;
    support.maxBufferSize = properties.maxTransformFeedbackBufferSize;
    support.maxBufferDataStride = properties.maxTransformFeedbackBufferDataStride;
    support.queries = properties.transformFeedbackQueries == VK_TRUE;
    support.draw = properties.transformFeedbackDraw == VK_TRUE;
    return support;
}

uint32_t CapturedVerticesPerPrimitive(VkPrimitiveTopology topology) noexcept
{
    switch (topology)
    {
        case VK_PRIMITIVE_TOPOLOGY_POINT_LIST: return 1u;
        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:
        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 2u;
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
        case VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN: return 3u;
        default: return 0u;                                    // adjacency and patches: not captured here
    }
}

VkDeviceSize CapturedBytes(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t stride) noexcept
{
    // Lesson 22's count of the primitives; each written whole, as 1, 2 or 3 vertices, whatever it shared in the draw
    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;
}

uint32_t PrimitivesThatFit(VkPrimitiveTopology topology, VkDeviceSize room, uint32_t stride) noexcept
{
    const VkDeviceSize primitiveBytes = VkDeviceSize(CapturedVerticesPerPrimitive(topology)) * stride;
    if (primitiveBytes == 0u) return 0u;
    const VkDeviceSize fit = room / primitiveBytes;                // whole primitives only
    return fit > 0xFFFFFFFFu ? 0xFFFFFFFFu : uint32_t(fit);
}

uint32_t ByteCountVertices(uint32_t counterValue, uint32_t counterOffset, uint32_t vertexStride) noexcept
{
    if (vertexStride == 0u || counterOffset >= counterValue) return 0u;   // max(0, ...) before the division
    return (counterValue - counterOffset) / vertexStride;
}

std::vector<std::string> ValidateCaptureBuffer(const TransformFeedbackSupport& support, uint32_t binding,
                                               VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset,
                                               VkDeviceSize size)
{
    std::vector<std::string> problems;
    if (binding >= support.maxBuffers)
        problems.push_back("binding " + std::to_string(binding) + ", with maxTransformFeedbackBuffers " +
                           std::to_string(support.maxBuffers) + " (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");
    if ((usage & VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT "
                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pBuffers-02360)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "
                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)");
    if (offset >= bufferSize)
        problems.push_back("an offset of " + std::to_string(offset) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02358)");
    if (size != VK_WHOLE_SIZE && size > bufferSize)
        problems.push_back("a size of " + std::to_string(size) + " in a buffer of " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pSizes-02362)");
    else if (size != VK_WHOLE_SIZE && (offset > bufferSize || size > bufferSize - offset))   // offset + size, without wrapping
        problems.push_back("a size of " + std::to_string(size) + " from offset " + std::to_string(offset) +
                           " runs past the buffer's " + std::to_string(bufferSize) +
                           " bytes (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02363)");
    return problems;
}

Result<TransformFeedback> TransformFeedback::Load(const Device& device)
{
    TransformFeedback out;
    const VkDevice d = device.Handle();
    out.bind_ = reinterpret_cast<PFN_vkCmdBindTransformFeedbackBuffersEXT>(vkGetDeviceProcAddr(d, "vkCmdBindTransformFeedbackBuffersEXT"));
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginTransformFeedbackEXT>(vkGetDeviceProcAddr(d, "vkCmdBeginTransformFeedbackEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndTransformFeedbackEXT>(vkGetDeviceProcAddr(d, "vkCmdEndTransformFeedbackEXT"));
    out.beginQuery_ = reinterpret_cast<PFN_vkCmdBeginQueryIndexedEXT>(vkGetDeviceProcAddr(d, "vkCmdBeginQueryIndexedEXT"));
    out.endQuery_ = reinterpret_cast<PFN_vkCmdEndQueryIndexedEXT>(vkGetDeviceProcAddr(d, "vkCmdEndQueryIndexedEXT"));
    out.drawByteCount_ = reinterpret_cast<PFN_vkCmdDrawIndirectByteCountEXT>(vkGetDeviceProcAddr(d, "vkCmdDrawIndirectByteCountEXT"));
    if (!out.bind_ || !out.begin_ || !out.end_ || !out.beginQuery_ || !out.endQuery_ || !out.drawByteCount_)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_transform_feedback");
    return out;
}

void TransformFeedback::Bind(VkCommandBuffer cmd, uint32_t binding, VkBuffer buffer, VkDeviceSize offset,
                             VkDeviceSize size) const
{
    bind_(cmd, binding, 1u, &buffer, &offset, &size);
}

void TransformFeedback::Begin(VkCommandBuffer cmd, VkBuffer resumeFrom, VkDeviceSize resumeOffset) const
{
    if (resumeFrom == VK_NULL_HANDLE) begin_(cmd, 0u, 0u, nullptr, nullptr);   // binding 0 starts at its offset
    else begin_(cmd, 0u, 1u, &resumeFrom, &resumeOffset);                    // binding 0 continues from the counter
}

void TransformFeedback::End(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset) const
{
    if (counter == VK_NULL_HANDLE) end_(cmd, 0u, 0u, nullptr, nullptr);
    else end_(cmd, 0u, 1u, &counter, &counterOffset);
}

void TransformFeedback::BeginQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream) const
{
    beginQuery_(cmd, pool, query, 0u, stream);
}

void TransformFeedback::EndQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream) const
{
    endQuery_(cmd, pool, query, stream);
}

void TransformFeedback::DrawByteCount(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset,
                                      uint32_t vertexStride, uint32_t bytesBefore) const
{
    drawByteCount_(cmd, 1u, 0u, counter, counterOffset, bytesBefore, vertexStride);
}

void RecordCaptureBarrier(VkCommandBuffer cmd)
{
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                           VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT | VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |
                            VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT |
                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT |
                            VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

} // namespace FRG::Rasterizer

// ---- Lesson 100: dynamic state (DynamicState.hpp) -------------------------------------------------------------
#include <Pipelines/DynamicState.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace FRG::Pipelines
{

DynamicStateSupport QueryDynamicState(VkPhysicalDevice physical)
{
    DynamicStateSupport support;
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    support.core13 = properties.apiVersion >= VK_API_VERSION_1_3;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME) == 0) support.extension3 = true;
    if (!support.extension3) return support;
    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features;
    vkGetPhysicalDeviceFeatures2(physical, &features2);
    VkPhysicalDeviceExtendedDynamicState3PropertiesEXT limits{};
    limits.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties2.pNext = &limits;
    vkGetPhysicalDeviceProperties2(physical, &properties2);
    support.polygonMode = features.extendedDynamicState3PolygonMode == VK_TRUE;
    support.topologyUnrestricted = limits.dynamicPrimitiveTopologyUnrestricted == VK_TRUE;
    return support;
}

bool Mirrors(std::span<const float, 16> m) noexcept
{
    // column-major: element (row r, column c) is m[c * 4 + r]. The upper 3 x 3, a b c its first row, d e f the second,
    // g h i the third; its determinant expanded along the first row
    const float a = m[0], b = m[4], c = m[8];
    const float d = m[1], e = m[5], f = m[9];
    const float g = m[2], h = m[6], i = m[10];
    const float determinant = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    return determinant < 0.0f;
}

VkFrontFace FrontFaceFor(VkFrontFace modelFront, bool mirrors) noexcept
{
    if (!mirrors) return modelFront;
    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
}

namespace
{
bool Has(const std::vector<VkDynamicState>& v, VkDynamicState s)
{
    return std::find(v.begin(), v.end(), s) != v.end();
}

std::string Named(VkDynamicState s)
{
    switch (s)
    {
        case VK_DYNAMIC_STATE_VIEWPORT: return "VK_DYNAMIC_STATE_VIEWPORT";
        case VK_DYNAMIC_STATE_SCISSOR: return "VK_DYNAMIC_STATE_SCISSOR";
        case VK_DYNAMIC_STATE_CULL_MODE: return "VK_DYNAMIC_STATE_CULL_MODE";
        case VK_DYNAMIC_STATE_FRONT_FACE: return "VK_DYNAMIC_STATE_FRONT_FACE";
        case VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY: return "VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY";
        case VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE: return "VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE";
        case VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE: return "VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE";
        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP";
        default: return "dynamic state " + std::to_string(int(s));
    }
}

const char* MissingVuid(VkDynamicState s)   // the VUIDs Lesson 100 measured; others have one too, not measured here
{
    switch (s)
    {
        case VK_DYNAMIC_STATE_VIEWPORT: return " (VUID-vkCmdDraw-None-07831)";
        case VK_DYNAMIC_STATE_SCISSOR: return " (VUID-vkCmdDraw-None-07832)";
        case VK_DYNAMIC_STATE_CULL_MODE: return " (VUID-vkCmdDraw-None-07840)";
        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07841)";
        case VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY: return " (VUID-vkCmdDraw-None-07842)";
        case VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE: return " (VUID-vkCmdDraw-None-07843)";
        case VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE: return " (VUID-vkCmdDraw-None-07844)";
        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return " (VUID-vkCmdDraw-None-07845)";
        default: return "";
    }
}
} // namespace

void DynamicStateTracker::BindPipeline(std::span<const VkDynamicState> dynamicStates)
{
    bound_ = true;
    dynamic_.assign(dynamicStates.begin(), dynamicStates.end());
    // a value set earlier stays valid only for a state this pipeline also leaves dynamic
    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });
    sinceBind_.clear();
}

void DynamicStateTracker::Set(VkDynamicState state)
{
    if (!Has(valid_, state)) valid_.push_back(state);
    if (!Has(sinceBind_, state)) sinceBind_.push_back(state);
}

std::vector<std::string> DynamicStateTracker::CheckDraw() const
{
    std::vector<std::string> problems;
    if (!bound_)
    {
        problems.push_back("no pipeline is bound");
        return problems;
    }
    for (const VkDynamicState s : dynamic_)
        if (!Has(valid_, s))
            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));
    for (const VkDynamicState s : sinceBind_)
        if (!Has(dynamic_, s))
            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");
    return problems;
}

std::array<VkDynamicState, 6> DrawStateDynamics() noexcept
{
    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
            VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP};
}

void RecordDrawState(VkCommandBuffer cmd, const DrawState& state, DynamicStateTracker* tracker)
{
    vkCmdSetCullMode(cmd, state.cullMode);
    vkCmdSetFrontFace(cmd, state.frontFace);
    vkCmdSetPrimitiveTopology(cmd, state.topology);
    vkCmdSetDepthTestEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);
    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);
    vkCmdSetDepthCompareOp(cmd, state.depthCompare);
    if (tracker)
        for (const VkDynamicState s : DrawStateDynamics()) tracker->Set(s);
    if (state.stencil)
        RecordStencilState(cmd, *state.stencil, tracker);
}

} // namespace FRG::Pipelines

// ---- Lesson 101: shader objects and pipeline libraries (ShaderObjects.hpp) ------------------------------------
#include <Shaders/ShaderObjects.hpp>

#include <Devices/Device.hpp>

#include <cstring>
#include <string>
#include <vector>

namespace FRG::Shaders
{

ShaderObjectSupport QueryShaderObjects(VkPhysicalDevice physical)
{
    ShaderObjectSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
    {
        if (std::strcmp(e.extensionName, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) == 0) support.shaderObjectExtension = true;
        if (std::strcmp(e.extensionName, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME) == 0) support.libraryExtension = true;
    }
    VkPhysicalDeviceShaderObjectFeaturesEXT objects{};
    objects.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT;
    VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT library{};
    library.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    void** next = &features.pNext;                       // each structure only for an extension the device has
    if (support.shaderObjectExtension) { *next = &objects; next = &objects.pNext; }
    if (support.libraryExtension) { *next = &library; next = &library.pNext; }
    if (!support.shaderObjectExtension && !support.libraryExtension) return support;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.shaderObject = objects.shaderObject == VK_TRUE;
    support.graphicsPipelineLibrary = library.graphicsPipelineLibrary == VK_TRUE;
    if (support.libraryExtension)
    {
        VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT linking{};
        linking.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT;
        VkPhysicalDeviceProperties2 properties{};
        properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        properties.pNext = &linking;
        vkGetPhysicalDeviceProperties2(physical, &properties);
        support.fastLinking = linking.graphicsPipelineLibraryFastLinking == VK_TRUE;
    }
    return support;
}

LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs) noexcept
{
    LibraryPlan plan;
    if (vertexShaders == 0u || fragmentShaders == 0u || outputs == 0u) return plan;
    plan.parts = 1u + vertexShaders + fragmentShaders + outputs;   // one vertex input serves them all
    plan.links = vertexShaders * fragmentShaders * outputs;
    plan.wholePipelines = plan.links;
    return plan;
}

std::vector<std::string> ValidateLibraryLink(std::span<const VkGraphicsPipelineLibraryFlagsEXT> parts,
                                             bool linkTimeOptimization, bool partsRetainLinkInfo)
{
    struct Part { VkGraphicsPipelineLibraryFlagBitsEXT bit; const char* name; };
    const Part four[4] = {{VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT, "vertex input interface"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT, "pre-rasterization shaders"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT, "fragment shader"},
                          {VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT, "fragment output interface"}};
    std::vector<std::string> problems;
    for (const Part& p : four)
    {
        uint32_t holders = 0u;
        for (const VkGraphicsPipelineLibraryFlagsEXT flags : parts)
            if ((flags & p.bit) != 0u) ++holders;            // a library may hold more than one part
        if (holders == 0u) problems.push_back(std::string("no library holds the ") + p.name + " part");
        if (holders > 1u)
            problems.push_back(std::to_string(holders) + " libraries hold the " + p.name + " part");
    }
    if (linkTimeOptimization && !partsRetainLinkInfo)
        problems.push_back("link-time optimisation of libraries made without "
                           "VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT "
                           "(VUID-VkGraphicsPipelineCreateInfo-flags-06609)");
    return problems;
}

Result<ShaderObjects> ShaderObjects::Load(const Device& device)
{
    ShaderObjects out;
    const VkDevice d = device.Handle();
    auto load = [d](const char* name) { return vkGetDeviceProcAddr(d, name); };
    out.create_ = reinterpret_cast<PFN_vkCreateShadersEXT>(load("vkCreateShadersEXT"));
    out.destroy_ = reinterpret_cast<PFN_vkDestroyShaderEXT>(load("vkDestroyShaderEXT"));
    out.bind_ = reinterpret_cast<PFN_vkCmdBindShadersEXT>(load("vkCmdBindShadersEXT"));
    out.polygonMode_ = reinterpret_cast<PFN_vkCmdSetPolygonModeEXT>(load("vkCmdSetPolygonModeEXT"));
    out.samples_ = reinterpret_cast<PFN_vkCmdSetRasterizationSamplesEXT>(load("vkCmdSetRasterizationSamplesEXT"));
    out.sampleMask_ = reinterpret_cast<PFN_vkCmdSetSampleMaskEXT>(load("vkCmdSetSampleMaskEXT"));
    out.alphaToCoverage_ = reinterpret_cast<PFN_vkCmdSetAlphaToCoverageEnableEXT>(load("vkCmdSetAlphaToCoverageEnableEXT"));
    out.blendEnable_ = reinterpret_cast<PFN_vkCmdSetColorBlendEnableEXT>(load("vkCmdSetColorBlendEnableEXT"));
    out.blendEquation_ = reinterpret_cast<PFN_vkCmdSetColorBlendEquationEXT>(load("vkCmdSetColorBlendEquationEXT"));
    out.writeMask_ = reinterpret_cast<PFN_vkCmdSetColorWriteMaskEXT>(load("vkCmdSetColorWriteMaskEXT"));
    out.vertexInput_ = reinterpret_cast<PFN_vkCmdSetVertexInputEXT>(load("vkCmdSetVertexInputEXT"));
    out.depthClamp_ = reinterpret_cast<PFN_vkCmdSetDepthClampEnableEXT>(load("vkCmdSetDepthClampEnableEXT"));
    out.alphaToOne_ = reinterpret_cast<PFN_vkCmdSetAlphaToOneEnableEXT>(load("vkCmdSetAlphaToOneEnableEXT"));
    if (!out.create_ || !out.destroy_ || !out.bind_ || !out.polygonMode_ || !out.samples_ || !out.sampleMask_ ||
        !out.alphaToCoverage_ || !out.blendEnable_ || !out.blendEquation_ || !out.writeMask_ || !out.vertexInput_ ||
        !out.depthClamp_ || !out.alphaToOne_)
        return Error(ErrorCode::FeatureUnsupported, "the device was made without VK_EXT_shader_object");
    out.depthClampFeature_ = device.EnabledFeatures().depthClamp;   // each adds a state a draw needs
    out.alphaToOneFeature_ = device.EnabledFeatures().alphaToOne;
    return out;
}

Result<ShaderPair> ShaderObjects::CreatePair(VkDevice device, std::span<const uint32_t> vertex, std::span<const uint32_t> fragment,
                                             std::span<const VkPushConstantRange> pushConstants,
                                             std::span<const VkDescriptorSetLayout> setLayouts, bool linked) const
{
    VkShaderCreateInfoEXT info[2]{};
    for (int k = 0; k < 2; ++k)
    {
        const std::span<const uint32_t> code = k == 0 ? vertex : fragment;
        info[k].sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT;
        info[k].flags = linked ? VkShaderCreateFlagsEXT{VK_SHADER_CREATE_LINK_STAGE_BIT_EXT} : 0u;
        info[k].stage = k == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
        info[k].nextStage = k == 0 ? VkShaderStageFlags{VK_SHADER_STAGE_FRAGMENT_BIT} : 0u;   // what may follow it
        info[k].codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT;
        info[k].codeSize = code.size_bytes();
        info[k].pCode = code.data();
        info[k].pName = "main";
        info[k].setLayoutCount = uint32_t(setLayouts.size());
        info[k].pSetLayouts = setLayouts.data();
        info[k].pushConstantRangeCount = uint32_t(pushConstants.size());
        info[k].pPushConstantRanges = pushConstants.data();
    }
    VkShaderEXT made[2]{VK_NULL_HANDLE, VK_NULL_HANDLE};
    const VkResult r = create_(device, 2u, info, nullptr, made);
    if (r != VK_SUCCESS)
    {
        for (const VkShaderEXT s : made)
            if (s != VK_NULL_HANDLE) destroy_(device, s, nullptr);
        return Error(ErrorCode::VulkanCallFailed, "vkCreateShadersEXT failed", r);
    }
    return ShaderPair{made[0], made[1]};
}

void ShaderObjects::Destroy(VkDevice device, const ShaderPair& pair) const
{
    if (pair.vertex != VK_NULL_HANDLE) destroy_(device, pair.vertex, nullptr);
    if (pair.fragment != VK_NULL_HANDLE) destroy_(device, pair.fragment, nullptr);
}

void ShaderObjects::Bind(VkCommandBuffer cmd, const ShaderPair& pair) const
{
    const VkShaderStageFlagBits stages[5] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT,
                                             VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
                                             VK_SHADER_STAGE_GEOMETRY_BIT};
    const VkShaderEXT shaders[5] = {pair.vertex, pair.fragment, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};
    bind_(cmd, 5u, stages, shaders);
}

void ShaderObjects::RecordState(VkCommandBuffer cmd, VkExtent2D extent, const DrawState& draw) const
{
    const VkViewport viewport{0.0f, 0.0f, float(extent.width), float(extent.height), 0.0f, 1.0f};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewportWithCount(cmd, 1u, &viewport);
    vkCmdSetScissorWithCount(cmd, 1u, &scissor);
    vkCmdSetRasterizerDiscardEnable(cmd, VK_FALSE);
    RecordDrawState(cmd, draw);                                   // Lesson 100's six
    vkCmdSetDepthBoundsTestEnable(cmd, VK_FALSE);
    vkCmdSetStencilTestEnable(cmd, VK_FALSE);
    vkCmdSetStencilOp(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP,
                      VK_COMPARE_OP_ALWAYS);
    vkCmdSetDepthBiasEnable(cmd, VK_FALSE);
    vkCmdSetPrimitiveRestartEnable(cmd, VK_FALSE);
    if (depthClampFeature_) depthClamp_(cmd, VK_FALSE);          // asked for only on a device made with the feature
    if (alphaToOneFeature_) alphaToOne_(cmd, VK_FALSE);
    polygonMode_(cmd, VK_POLYGON_MODE_FILL);
    samples_(cmd, VK_SAMPLE_COUNT_1_BIT);
    const VkSampleMask all = 0xFFFFFFFFu;
    sampleMask_(cmd, VK_SAMPLE_COUNT_1_BIT, &all);
    alphaToCoverage_(cmd, VK_FALSE);
    const VkBool32 off = VK_FALSE;
    blendEnable_(cmd, 0u, 1u, &off);
    const VkColorBlendEquationEXT replace{VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD,
                                          VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD};
    blendEquation_(cmd, 0u, 1u, &replace);
    const VkColorComponentFlags rgba = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                       VK_COLOR_COMPONENT_A_BIT;
    writeMask_(cmd, 0u, 1u, &rgba);
    vertexInput_(cmd, 0u, nullptr, 0u, nullptr);
}

} // namespace FRG::Shaders

// ---- Lesson 104: conservative rasterisation, enabled (ConservativeRasterization.hpp) ------------------------------
#include <Rasterizer/ConservativeRasterization.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

ConservativeSupport QueryConservative(VkPhysicalDevice physical)
{
    ConservativeSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};
    c.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONSERVATIVE_RASTERIZATION_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &c;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    support.primitiveOverestimationSize = c.primitiveOverestimationSize;
    support.maxExtraPrimitiveOverestimationSize = c.maxExtraPrimitiveOverestimationSize;
    support.extraPrimitiveOverestimationSizeGranularity = c.extraPrimitiveOverestimationSizeGranularity;
    support.primitiveUnderestimation = c.primitiveUnderestimation == VK_TRUE;
    support.conservativePointAndLineRasterization = c.conservativePointAndLineRasterization == VK_TRUE;
    support.degenerateTrianglesRasterized = c.degenerateTrianglesRasterized == VK_TRUE;
    support.fullyCoveredFragmentShaderInputVariable = c.fullyCoveredFragmentShaderInputVariable == VK_TRUE;
    return support;
}

std::vector<std::string> ValidateConservative(const ConservativeSupport& support, VkConservativeRasterizationModeEXT mode,
                                              float extraSize, VkPrimitiveTopology topology)
{
    std::vector<std::string> problems;
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return problems;   // nothing asked of the device
    if (!support.extension)
        problems.push_back("the device lacks VK_EXT_conservative_rasterization; layer 1.3.275 does not say so");
    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both
        problems.push_back("an extra size of " + std::to_string(extraSize) + ", outside 0 to " +
                           std::to_string(support.maxExtraPrimitiveOverestimationSize) +
                           " (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)");
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT && !support.primitiveUnderestimation)
        problems.push_back("underestimation, which the device does not support (primitiveUnderestimation)");
    const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_POINT_LIST || topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;
    if (pointsOrLines && !support.conservativePointAndLineRasterization)
        problems.push_back("points or lines, which the device rasterizes conservatively only with "
                           "conservativePointAndLineRasterization (VUID-VkGraphicsPipelineCreateInfo-"
                           "conservativePointAndLineRasterization-08892)");
    return problems;
}

VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode,
                                                                        float extraSize) noexcept
{
    VkPipelineRasterizationConservativeStateCreateInfoEXT state{};
    state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT;
    state.conservativeRasterizationMode = mode;
    state.extraPrimitiveOverestimationSize = extraSize;
    return state;
}

namespace
{
// The triangle's and the square's extents along axis (ax, ay); separated when they do not overlap, touching counts.
bool Separated(const double v[6], double x0, double y0, double x1, double y1, double ax, double ay)
{
    double tmin = 1e300, tmax = -1e300;
    for (int k = 0; k < 3; ++k)
    {
        const double p = v[2 * k] * ax + v[2 * k + 1] * ay;
        tmin = std::min(tmin, p);
        tmax = std::max(tmax, p);
    }
    const double corners[4] = {x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay};
    const double smin = *std::min_element(corners, corners + 4), smax = *std::max_element(corners, corners + 4);
    return tmax < smin || smax < tmin;
}
} // namespace

bool OverestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y, float grow) noexcept
{
    const double v[6] = {triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5]};
    const double x0 = double(x) - grow, y0 = double(y) - grow, x1 = double(x) + 1.0 + grow, y1 = double(y) + 1.0 + grow;
    if (Separated(v, x0, y0, x1, y1, 1.0, 0.0) || Separated(v, x0, y0, x1, y1, 0.0, 1.0)) return false;   // the square's axes
    for (int e = 0; e < 3; ++e)                                                                           // each edge's normal
    {
        const double ex = v[(2 * e + 2) % 6] - v[2 * e], ey = v[(2 * e + 3) % 6] - v[2 * e + 1];
        if (Separated(v, x0, y0, x1, y1, -ey, ex)) return false;
    }
    return true;
}

bool UnderestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y) noexcept
{
    const double v[6] = {triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5]};
    auto inside = [&](double qx, double qy) {   // on the same side of all three edges, or on one
        double s[3];
        for (int e = 0; e < 3; ++e)
            s[e] = (v[(2 * e + 2) % 6] - v[2 * e]) * (qy - v[2 * e + 1]) - (v[(2 * e + 3) % 6] - v[2 * e + 1]) * (qx - v[2 * e]);
        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);
    };
    return inside(x, y) && inside(x + 1.0, y) && inside(x, y + 1.0) && inside(x + 1.0, y + 1.0);
}

uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height,
                      VkConservativeRasterizationModeEXT mode, float grow) noexcept
{
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;
    uint32_t covered = 0u;
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x)
            covered += (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT ? OverestimateCovers(triangle, x, y, grow)
                                                                                    : UnderestimateCovers(triangle, x, y))
                           ? 1u : 0u;
    return covered;
}

} // namespace FRG::Rasterizer

// ---- Lesson 108: device lost, device fault and debug labels (Diagnostics.hpp) -------------------------------------
#include <Debug/Diagnostics.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace FRG::Debug
{

Result<DebugUtils> DebugUtils::Load(VkInstance instance)
{
    DebugUtils out;
    auto load = [instance](const char* name) { return vkGetInstanceProcAddr(instance, name); };
    out.name_ = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(load("vkSetDebugUtilsObjectNameEXT"));
    out.begin_ = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(load("vkCmdBeginDebugUtilsLabelEXT"));
    out.end_ = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(load("vkCmdEndDebugUtilsLabelEXT"));
    out.insert_ = reinterpret_cast<PFN_vkCmdInsertDebugUtilsLabelEXT>(load("vkCmdInsertDebugUtilsLabelEXT"));
    out.queueBegin_ = reinterpret_cast<PFN_vkQueueBeginDebugUtilsLabelEXT>(load("vkQueueBeginDebugUtilsLabelEXT"));
    out.queueEnd_ = reinterpret_cast<PFN_vkQueueEndDebugUtilsLabelEXT>(load("vkQueueEndDebugUtilsLabelEXT"));
    if (!out.name_ || !out.begin_ || !out.end_ || !out.insert_ || !out.queueBegin_ || !out.queueEnd_)
        return Error(ErrorCode::FeatureUnsupported, "the instance was made without VK_EXT_debug_utils");
    return out;
}

VkResult DebugUtils::Name(VkDevice device, VkObjectType type, uint64_t handle, const char* name) const
{
    VkDebugUtilsObjectNameInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType = type;
    info.objectHandle = handle;
    info.pObjectName = name;
    return name_(device, &info);
}

void DebugUtils::Begin(VkCommandBuffer cmd, const char* name, std::array<float, 4> colour) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    std::memcpy(label.color, colour.data(), sizeof label.color);
    begin_(cmd, &label);
}

void DebugUtils::End(VkCommandBuffer cmd) const
{
    end_(cmd);
}

void DebugUtils::Insert(VkCommandBuffer cmd, const char* name) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    insert_(cmd, &label);
}

void DebugUtils::BeginQueue(VkQueue queue, const char* name) const
{
    VkDebugUtilsLabelEXT label{};
    label.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    queueBegin_(queue, &label);
}

void DebugUtils::EndQueue(VkQueue queue) const
{
    queueEnd_(queue);
}

std::vector<std::string> QueueLabels::Submit(std::span<const LabelEvent> events)
{
    std::vector<std::string> problems;
    for (const LabelEvent& e : events)
    {
        if (e.begin)
        {
            open_.push_back(e.name);
            continue;
        }
        if (open_.empty())
        {
            problems.push_back("a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)");
            continue;
        }
        open_.pop_back();   // the innermost
    }
    return problems;
}

std::string QueueLabels::Where() const
{
    std::string where;
    for (const std::string& name : open_) where += (where.empty() ? "" : " > ") + name;
    return where;
}

bool IsDeviceLost(VkResult result) noexcept
{
    return result == VK_ERROR_DEVICE_LOST;
}

DeviceFaultSupport QueryDeviceFault(VkPhysicalDevice physical)
{
    DeviceFaultSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceFaultFeaturesEXT fault{};
    fault.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT;
    VkPhysicalDeviceFeatures2 features{};
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &fault;
    vkGetPhysicalDeviceFeatures2(physical, &features);
    support.deviceFault = fault.deviceFault == VK_TRUE;
    support.deviceFaultVendorBinary = fault.deviceFaultVendorBinary == VK_TRUE;
    return support;
}

AddressRange FaultAddressRange(VkDeviceAddress reported, VkDeviceSize precision) noexcept
{
    const VkDeviceSize p = precision == 0u ? 1u : precision;
    return AddressRange{reported & ~(p - 1u), reported | (p - 1u)};
}

namespace
{
const char* AddressTypeName(VkDeviceFaultAddressTypeEXT type)
{
    switch (type)
    {
        case VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT";
        case VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT: return "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT";
        default: return "an address type this framework does not know";
    }
}

std::string Hex(uint64_t value)
{
    char text[24];
    std::snprintf(text, sizeof text, "0x%llx", static_cast<unsigned long long>(value));
    return text;
}
} // namespace

std::vector<std::string> DescribeFault(std::string_view description, std::span<const VkDeviceFaultAddressInfoEXT> addresses,
                                       std::span<const VkDeviceFaultVendorInfoEXT> vendor, std::span<const KnownRegion> regions)
{
    std::vector<std::string> lines;
    lines.push_back("device fault: " + std::string(description));
    for (const VkDeviceFaultAddressInfoEXT& a : addresses)
    {
        const AddressRange r = FaultAddressRange(a.reportedAddress, a.addressPrecision);
        std::string line = std::string(AddressTypeName(a.addressType)) + " " + Hex(r.lower) + " to " + Hex(r.upper);
        std::string in;
        for (const KnownRegion& k : regions)
            if (k.size > 0u && r.lower <= k.address + (k.size - 1u) && k.address <= r.upper)   // the two ranges overlap
                in += (in.empty() ? "" : ", ") + ("'" + k.name + "'");
        line += in.empty() ? ", in no known buffer" : ", in " + in;
        lines.push_back(line);
    }
    for (const VkDeviceFaultVendorInfoEXT& v : vendor)
        lines.push_back("vendor fault: " + std::string(v.description) + ", code " + Hex(v.vendorFaultCode) + ", data " +
                        Hex(v.vendorFaultData));
    return lines;
}

} // namespace FRG::Debug

// ---- Lesson 109: the validation layer's other tools (LayerTools.hpp) ----------------------------------------------
#include <Debug/LayerTools.hpp>

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace FRG::Debug
{

LayerToolPlan PlanLayerTools(std::span<const LayerTool> tools)
{
    auto asked = [&](LayerTool t) { return std::find(tools.begin(), tools.end(), t) != tools.end(); };
    LayerToolPlan plan;
    if (asked(LayerTool::Synchronization)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT);
    if (asked(LayerTool::GpuAssisted)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT);
    if (asked(LayerTool::DebugPrintf))
    {
        if (asked(LayerTool::GpuAssisted))   // layer 1.3.275 turns printf off itself; say so, and leave it out
            plan.problems.push_back("debug printf left out: layer 1.3.275 turns it off with GPU-assisted validation "
                                    "(VUID-VkValidationFeaturesEXT-pEnabledValidationFeatures-02968, in its specification)");
        else
            plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT);
    }
    if (asked(LayerTool::BestPractices)) plan.enables.push_back(VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT);
    return plan;
}

std::string LayerToolEnables(const LayerToolPlan& plan)
{
    std::string text;
    for (const VkValidationFeatureEnableEXT e : plan.enables)
    {
        const char* name = e == VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT ? "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT"
                           : e == VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT              ? "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT"
                           : e == VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT              ? "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT"
                                                                                             : "VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT";
        text += (text.empty() ? "" : ",") + std::string(name);
    }
    return text;
}

Result<void> RequestLayerTools(const LayerToolPlan& plan)
{
    if (!plan.problems.empty()) return Error(ErrorCode::InvalidArgument, plan.problems.front());
    const std::string enables = LayerToolEnables(plan);
    const char* manifest = std::getenv("VK_LAYER_ENABLES");   // read by the layer in place of this framework's variable
    if (!enables.empty() && manifest != nullptr && *manifest != '\0' && enables != manifest)
        return Error(ErrorCode::NotSupported, "VK_LAYER_ENABLES is set to " + std::string(manifest) +
                                                  ", which the layer reads in place of VK_KHRONOS_VALIDATION_ENABLES: "
                                                  "the tools asked for would not run");
    _putenv_s("VK_KHRONOS_VALIDATION_ENABLES", enables.c_str());          // an empty value removes it
    return {};
}

namespace
{
MessageSeverity SeverityOf(VkDebugUtilsMessageSeverityFlagBitsEXT s) noexcept
{
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) return MessageSeverity::Error;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return MessageSeverity::Warning;
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) return MessageSeverity::Info;
    return MessageSeverity::Verbose;
}

VKAPI_ATTR VkBool32 VKAPI_CALL OnLayerMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                              const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
{
    LayerMessage m;
    m.severity = SeverityOf(severity);
    if (data && data->pMessageIdName) m.id = data->pMessageIdName;
    if (data && data->pMessage) m.text = data->pMessage;
    (*static_cast<LayerMessageCallback*>(user))(m);
    return VK_FALSE;   // what the specification asks of an application: the call goes on
}
} // namespace

void LayerListener::MessengerDeleter::operator()(VkDebugUtilsMessengerEXT handle) const noexcept
{
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(owner, "vkDestroyDebugUtilsMessengerEXT"));
    if (destroy) destroy(owner, handle, nullptr);
}

Result<LayerListener> LayerListener::Create(const Instance& instance, VkDebugUtilsMessageSeverityFlagsEXT severities,
                                            LayerMessageCallback callback)
{
    if (!callback) return Error(ErrorCode::InvalidArgument, "a listener needs a callback");
    if (severities == 0u) return Error(ErrorCode::InvalidArgument, "a listener needs at least one severity");
    // NULL for a command of an extension the instance did not enable: the specification's table for vkGetInstanceProcAddr.
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (!create) return Error(ErrorCode::NotSupported, "the instance has no VK_EXT_debug_utils: it was made without validation");
    LayerListener out;
    out.callback_ = std::make_unique<LayerMessageCallback>(std::move(callback));
    VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    info.messageSeverity = severities;
    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = OnLayerMessage;
    info.pUserData = out.callback_.get();
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    const VkResult r = create(instance.Handle(), &info, nullptr, &messenger);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", r);
    out.messenger_ = UniqueHandle<VkDebugUtilsMessengerEXT, MessengerDeleter>(messenger, MessengerDeleter{instance.Handle()});
    return out;
}

std::optional<LayerTool> ToolOf(std::string_view messageId) noexcept
{
    if (messageId.starts_with("SYNC-")) return LayerTool::Synchronization;
    if (messageId.find("BestPractices") != std::string_view::npos) return LayerTool::BestPractices;
    if (messageId.find("DEBUG-PRINTF") != std::string_view::npos) return LayerTool::DebugPrintf;
    return std::nullopt;   // a VUID: the core checks', or GPU-assisted validation's
}

std::string PrintfText(const LayerMessage& message)
{
    if (message.id != "WARNING-DEBUG-PRINTF" && message.id != "VVL-DEBUG-PRINTF") return {};   // not printf's setup error
    const std::string_view all = message.text;
    const size_t header = all.find("DebugPrintf:\n");   // layer 1.4.357: the call, then this line, then the words
    if (header != std::string_view::npos) return std::string(all.substr(header + 13u));
    const size_t id = all.find("MessageID = ");   // layer 1.3.275: one line, the words after the bar that follows the ID
    if (id == std::string_view::npos) return {};
    const size_t bar = all.find("| ", id);
    if (bar == std::string_view::npos) return {};
    std::string_view text = all.substr(bar + 2u);
    const size_t call = text.find("(): ");
    if (text.starts_with("vk") && call != std::string_view::npos) text.remove_prefix(call + 4u);   // the call it came from
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1u);
    return std::string(text);
}

} // namespace FRG::Debug

// ---- FRG additions (12 November): DeviceFeatureSet (Lessons 06 and 10), DeviceFunctions (Lesson 10) ----
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/DeviceFunctions.hpp>
#include <cstring>
namespace FRG::Devices
{
namespace
{
const FeatureStructInfo* FindFeatureStruct(VkStructureType sType) noexcept {
    for (const FeatureStructInfo& s : kFeatureStructs) if (s.sType == sType) return &s;
    return nullptr;
}
const FeatureMember* FindFeatureMember(const FeatureStructInfo& s, size_t offset) noexcept {
    for (const FeatureMember& m : s.members) if (m.offset == offset) return &m;
    return nullptr;
}
ApiVersion VersionOfStruct(const FeatureStructInfo& s) {
    const auto dot = s.version.find('.');
    return ApiVersion{static_cast<uint32_t>(std::stoul(std::string(s.version.substr(0, dot)))), static_cast<uint32_t>(std::stoul(std::string(s.version.substr(dot + 1)))), 0u};
}
std::vector<std::string> DeviceExtensionNames(VkPhysicalDevice gpu) {
    uint32_t n = 0u; if (vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, nullptr) != VK_SUCCESS) return {};
    std::vector<VkExtensionProperties> props(n); if (vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, props.data()) < 0) return {};
    std::vector<std::string> out; for (uint32_t i = 0; i < n; ++i) out.emplace_back(props[i].extensionName);
    return out;
}
bool Listed(const std::vector<std::string>& v, std::string_view s) { return std::find(v.begin(), v.end(), s) != v.end(); }
} // namespace
void* FeatureStructures::Find(VkStructureType sType) const noexcept {
    for (const Owned& o : structures_) if (o.sType == sType) return o.bytes.get();
    return nullptr;
}
std::vector<void*> FeatureStructures::Pointers() const {
    std::vector<void*> out; for (const Owned& o : structures_) out.push_back(o.bytes.get());
    return out;
}
DeviceFeatureSet& DeviceFeatureSet::GraphicsOperations() & { graphics_ = true; return *this; }
DeviceFeatureSet& DeviceFeatureSet::ComputeOperations() & { compute_ = true; return *this; }
DeviceFeatureSet& DeviceFeatureSet::DescriptorIndexing() & {
    return Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing);
}
DeviceFeatureSet& DeviceFeatureSet::RequireExtension(std::string name) & {
    std::erase(optionalExtensions_, name);
    if (!Listed(requiredExtensions_, name)) requiredExtensions_.push_back(std::move(name));
    return *this;
}
DeviceFeatureSet& DeviceFeatureSet::OptionalExtension(std::string name) & {
    if (!Listed(requiredExtensions_, name) && !Listed(optionalExtensions_, name)) optionalExtensions_.push_back(std::move(name));
    return *this;
}
DeviceFeatureSet& DeviceFeatureSet::AddFeature(VkStructureType sType, size_t offset, bool required) {
    const FeatureStructInfo* s = FindFeatureStruct(sType);
    if (s == nullptr || FindFeatureMember(*s, offset) == nullptr) {
        AssertionFailed("a feature member", "structure type " + std::to_string(int(sType)) + ", offset " + std::to_string(offset) + " is not a feature");
        return *this;
    }
    for (FeatureRequest& f : features_)
        if (f.sType == sType && f.offset == offset) { f.required = f.required || required; return *this; }
    features_.push_back(FeatureRequest{sType, offset, required});
    return *this;
}
std::string DeviceFeatureSet::NameOf(const FeatureRequest& request) {
    const FeatureStructInfo* s = FindFeatureStruct(request.sType);
    const FeatureMember* m = s ? FindFeatureMember(*s, request.offset) : nullptr;
    if (m == nullptr) return "unknown feature";
    return std::string(m->name) + " (" + (s->extension.empty() ? "Vulkan " + std::string(s->version) : std::string(s->extension)) + ")";
}
FeatureStructures DeviceFeatureSet::MakeStructures(std::span<const FeatureRequest> features) {
    FeatureStructures out;
    for (const FeatureRequest& r : features) {
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        if (s == nullptr || FindFeatureMember(*s, r.offset) == nullptr) continue;
        void* p = out.Find(r.sType);
        if (p == nullptr) {
            auto bytes = std::make_unique<std::byte[]>(s->size);                       // value-initialised: all zero
            reinterpret_cast<VkBaseOutStructure*>(bytes.get())->sType = r.sType;
            p = bytes.get();
            out.structures_.push_back(FeatureStructures::Owned{r.sType, std::move(bytes)});
        }
        const VkBool32 on = VK_TRUE;
        std::memcpy(static_cast<std::byte*>(p) + r.offset, &on, sizeof on);
    }
    return out;
}
std::vector<std::string> DeviceFeatureSet::Missing(VkPhysicalDevice gpu) const {
    std::vector<std::string> out;
    const std::vector<std::string> have = DeviceExtensionNames(gpu);
    for (const std::string& e : requiredExtensions_) if (!Listed(have, e)) out.push_back("extension " + e);
    VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(gpu, &props);
    const ApiVersion version = ApiVersion::FromPacked(props.apiVersion);
    auto askable = [&](const FeatureStructInfo& s) { return s.extension.empty() ? VersionOfStruct(s) <= version : Listed(have, s.extension); };
    // One zeroed structure of each askable type asked for; VkPhysicalDeviceFeatures2 heads the chain.
    std::vector<FeatureRequest> zeroOnly;
    for (const FeatureRequest& r : features_) {
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        if (s && askable(*s) && r.sType != VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) zeroOnly.push_back(FeatureRequest{r.sType, s->members.empty() ? 0u : s->members[0].offset, true});
    }
    FeatureStructures query = MakeStructures(zeroOnly);
    for (void* p : query.Pointers()) {                                                   // undo the one VK_TRUE each got
        const FeatureStructInfo* s = FindFeatureStruct(reinterpret_cast<VkBaseOutStructure*>(p)->sType);
        std::memset(static_cast<std::byte*>(p) + sizeof(VkBaseOutStructure), 0, s->size - sizeof(VkBaseOutStructure));
    }
    VkPhysicalDeviceFeatures2 head{}; head.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    head.pNext = LinkExtensionStructs(query.Pointers());
    vkGetPhysicalDeviceFeatures2(gpu, &head);
    for (const FeatureRequest& r : features_) {
        if (!r.required) continue;
        const FeatureStructInfo* s = FindFeatureStruct(r.sType);
        bool present = false;
        if (s && askable(*s)) {
            const void* p = r.sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 ? static_cast<const void*>(&head) : query.Find(r.sType);
            VkBool32 v = VK_FALSE; std::memcpy(&v, static_cast<const std::byte*>(p) + r.offset, sizeof v);
            present = v == VK_TRUE;
        }
        if (!present) out.push_back("feature " + NameOf(r));
    }
    return out;
}
Result<void> DeviceFeatureSet::ApplyTo(DeviceBuilder& builder, VkPhysicalDevice gpu) {
    const std::vector<std::string> missing = Missing(gpu);
    if (!missing.empty()) {
        VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(gpu, &props);
        std::string list; for (const std::string& m : missing) list += (list.empty() ? "" : ", ") + m;
        Error e(ErrorCode::FeatureUnsupported, std::string(props.deviceName) + " lacks: " + list);
        LogError() << LogCategoryName{"Device"} << e << End();
        return e;
    }
    const std::vector<std::string> have = DeviceExtensionNames(gpu);
    builder.SetPhysicalDevice(gpu).SetComputeRequired(compute_).SetAsyncCompute(asyncCompute_);   // Lesson 59: the wish for a compute queue
    enabledExtensions_.clear();
    for (const std::string& e : requiredExtensions_) { builder.AddRequiredExtension(e); enabledExtensions_.push_back(e); }
    for (const std::string& e : optionalExtensions_) if (Listed(have, e)) { builder.AddRequiredExtension(e); enabledExtensions_.push_back(e); }
    // The optional features the GPU has: Missing answers for required ones, so ask it about these as if required.
    enabled_.clear();
    for (const FeatureRequest& r : features_) {
        if (r.required) { enabled_.push_back(r); continue; }
        DeviceFeatureSet probe; probe.requiredExtensions_.clear(); probe.features_.push_back(FeatureRequest{r.sType, r.offset, true});
        if (probe.Missing(gpu).empty()) enabled_.push_back(FeatureRequest{r.sType, r.offset, false});
    }
    structures_ = MakeStructures(enabled_);
    for (void* p : structures_.Pointers()) builder.AddExtensionStruct(p);
    return Ok();
}
bool DeviceFeatureSet::IsEnabled(VkStructureType sType, size_t offset) const noexcept {
    for (const FeatureRequest& f : enabled_) if (f.sType == sType && f.offset == offset) return true;
    return false;
}
bool DeviceFeatureSet::IsExtensionEnabled(std::string_view name) const noexcept { return Listed(enabledExtensions_, name); }

DeviceFunctions DeviceFunctions::Load(VkDevice device) {
    DeviceFunctions f;
    for (const DeviceFunctionEntry& e : kDeviceFunctions) {
        const PFN_vkVoidFunction p = vkGetDeviceProcAddr(device, e.name);
        std::memcpy(reinterpret_cast<std::byte*>(&f) + e.offset, &p, sizeof p);
    }
    return f;
}
Result<void> DeviceFunctions::Require(std::string_view name) const {
    for (const DeviceFunctionEntry& e : kDeviceFunctions) {
        if (name != e.name) continue;
        PFN_vkVoidFunction p = nullptr; std::memcpy(&p, reinterpret_cast<const std::byte*>(this) + e.offset, sizeof p);
        if (p != nullptr) return Ok();
        return Error(ErrorCode::NotSupported, std::string(name) + " was not loaded: enable " + std::string(e.extension) + " on the device");
    }
    return Error(ErrorCode::InvalidArgument, std::string(name) + " is not a device extension function");
}
size_t DeviceFunctions::LoadedCount() const noexcept {
    size_t n = 0u;
    for (const DeviceFunctionEntry& e : kDeviceFunctions) {
        PFN_vkVoidFunction p = nullptr; std::memcpy(&p, reinterpret_cast<const std::byte*>(this) + e.offset, sizeof p);
        n += p != nullptr;
    }
    return n;
}
} // namespace FRG::Devices

// ---- FRG additions (13 November): HostBuffer (Lesson 15), the binds (Lesson 21), RecordMemoryBarrier and ReadBack (Lesson 26) ----
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>
#include <Commands/Command.hpp>
namespace FRG::Resources
{
Result<Buffer> HostBuffer(const Device& device, MemoryAllocator& allocator, std::span<const std::byte> data,
                          VkBufferUsageFlags usage, std::string debugName) {
    if (data.empty()) {
        Error e(ErrorCode::InvalidArgument, "HostBuffer of no data");
        LogError() << LogCategoryName{"Buffer"} << e << End();
        return e;
    }
    auto buffer = BufferBuilder().SetSize(data.size()).AddUsage(usage).SetMemory(MemoryUsage::HostVisible)
                      .SetDebugName(std::move(debugName)).Build(device, allocator);
    if (!buffer) return buffer.GetError();
    if (auto written = buffer->Write(data); !written) return written.GetError();
    return buffer;
}
void Buffer::BindAsVertexBuffer(VkCommandBuffer commandBuffer, uint32_t binding, VkDeviceSize offset) const {
    if ((usage_ & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) == 0u) { AssertionFailed("vertex buffer usage", "a buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT bound as a vertex buffer"); return; }
    const VkBuffer handle = buffer_.Get();
    vkCmdBindVertexBuffers(commandBuffer, binding, 1u, &handle, &offset);
}
void Buffer::BindAsIndexBuffer(VkCommandBuffer commandBuffer, VkIndexType type, VkDeviceSize offset) const {
    if ((usage_ & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) == 0u) { AssertionFailed("index buffer usage", "a buffer made without VK_BUFFER_USAGE_INDEX_BUFFER_BIT bound as an index buffer"); return; }
    vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), offset, type);
}
Result<std::vector<std::byte>> ReadBack(const Device& device, MemoryAllocator& allocator, CommandPool& pool, VkImage image,
                                        VkImageLayout layout, VkExtent2D extent, uint32_t bytesPerTexel) {
    const VkDeviceSize size = VkDeviceSize{extent.width} * extent.height * bytesPerTexel;
    auto staging = BufferBuilder().SetSize(size).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached)
                       .SetDebugName("ReadBack").Build(device, allocator);
    if (!staging) return staging.GetError();
    const bool move = layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {extent.width, extent.height, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging->Handle(), 1u, &region);
        if (move) TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) return ran.GetError();
    if (auto fresh = staging->Invalidate(); !fresh) return fresh.GetError();
    std::vector<std::byte> bytes(size);
    std::memcpy(bytes.data(), staging->MappedData(), size);
    return bytes;
}
} // namespace FRG::Resources
namespace FRG::Sync
{
void RecordMemoryBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                         VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = srcStage; barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage; barrier.dstAccessMask = dstAccess;
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
VkBufferMemoryBarrier2 MakeBufferBarrier(VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkPipelineStageFlags2 srcStage,
                                         VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) noexcept {
    VkBufferMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
    barrier.srcStageMask = srcStage; barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage; barrier.dstAccessMask = dstAccess;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.buffer = buffer; barrier.offset = offset; barrier.size = size;
    return barrier;
}
void RecordBufferBarrier(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size, VkPipelineStageFlags2 srcStage,
                         VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
    const VkBufferMemoryBarrier2 barrier = MakeBufferBarrier(buffer, offset, size, srcStage, srcAccess, dstStage, dstAccess);
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.bufferMemoryBarrierCount = 1u;
    dependency.pBufferMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
} // namespace FRG::Sync
// ---- FRG additions (13 November): render passes in the open (Lesson 67) ----
#include <FrameGraph/RenderPass.hpp>
#include <Commands/Secondary.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
namespace FRG::FrameGraph
{
void BeginRenderPass(VkCommandBuffer commandBuffer, const RenderPass& pass, const Framebuffer& framebuffer, VkRect2D area,
                     std::span<const VkClearValue> clears, VkSubpassContents contents) {
    VkRenderPassBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    begin.renderPass = pass.Handle(); begin.framebuffer = framebuffer.Handle(); begin.renderArea = area;
    begin.clearValueCount = static_cast<uint32_t>(clears.size()); begin.pClearValues = clears.data();
    VkSubpassBeginInfo subpass{}; subpass.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO; subpass.contents = contents;
    vkCmdBeginRenderPass2(commandBuffer, &begin, &subpass);
}
void NextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents) {
    VkSubpassBeginInfo begin{}; begin.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO; begin.contents = contents;
    VkSubpassEndInfo end{}; end.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
    vkCmdNextSubpass2(commandBuffer, &begin, &end);
}
void EndRenderPass(VkCommandBuffer commandBuffer) {
    VkSubpassEndInfo end{}; end.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
    vkCmdEndRenderPass2(commandBuffer, &end);
}
} // namespace FRG::FrameGraph
namespace FRG::Pipelines
{
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetRenderPass(VkRenderPass pass, uint32_t subpass) {
    desc_.renderPass = pass; desc_.subpass = subpass; return *this;
}
} // namespace FRG::Pipelines
namespace FRG::Commands
{
VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const InheritedRenderPass& pass) noexcept {
    VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, nullptr);
    info.renderPass = pass.renderPass; info.subpass = pass.subpass; info.framebuffer = pass.framebuffer;
    return info;
}
Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRenderPass& pass, const InheritedQueries& queries, VkCommandBufferUsageFlags usage) {
    if (pass.renderPass == VK_NULL_HANDLE) {
        AssertionFailed("a render pass to inherit", "BeginSecondary for a render pass was given none");
        return Error{ErrorCode::InvalidArgument, "BeginSecondary for a render pass was given none"};
    }
    const VkCommandBufferInheritanceInfo inheritance = MakeInheritanceInfo(queries, pass);
    return cb.Begin(usage | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, &inheritance);
}

std::vector<std::string> ValidateSecondaryInRenderPass(const InheritedRenderPass& primary, uint32_t subpassCount,
                                                       const InheritedRenderPass& secondary)
{
    std::vector<std::string> problems;
    if (secondary.renderPass == VK_NULL_HANDLE)
    {
        problems.push_back("the secondary was begun for no render pass: it cannot run inside one "
                           "(VUID-vkCmdExecuteCommands-pBeginInfo-06020)");
        return problems;   // nothing else to compare
    }
    if (secondary.renderPass != primary.renderPass)
        problems.push_back("the secondary was begun for another render pass than the primary's, which the check cannot "
                           "show to be compatible (VUID-vkCmdExecuteCommands-pBeginInfo-06020)");
    if (secondary.subpass >= subpassCount)
    {
        problems.push_back("the secondary was begun for subpass " + std::to_string(secondary.subpass) + " of a render pass of " +
                           std::to_string(subpassCount) + " (VUID-VkCommandBufferBeginInfo-flags-06001)");
        return problems;   // no such subpass to compare with the primary's
    }
    if (secondary.subpass != primary.subpass)
        problems.push_back("the secondary was begun for subpass " + std::to_string(secondary.subpass) + ", and runs in subpass " +
                           std::to_string(primary.subpass) + " (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)");
    if (secondary.framebuffer != VK_NULL_HANDLE && secondary.framebuffer != primary.framebuffer)
        problems.push_back("the secondary was begun for another framebuffer than the primary's "
                           "(VUID-vkCmdExecuteCommands-pCommandBuffers-00099)");
    return problems;
}
} // namespace FRG::Commands

// ---- FRG additions (13 November): Swapchain::Handle/Images (Lesson 36), the Framework module (Lesson 37) ----
// File-local helpers that call engine functions are declared first: the simulator removes a later lesson's functions
// from this file, and removes a helper that calls one; a caller left behind must still compile until it goes too.
#include <Framework/App.hpp>
namespace FRG::Framework { namespace {
Error Logged(Error error);
Error Report(Error error);
template <class T> const T& Need(const std::optional<T>& made, const char* what);
} }

// The Framework's code is the answer of Lesson 37 (lessons/37/answer/src/Framework), copied here by frgtools without its
// step markers, so that the reference and the answer are the same code.
#include <Commands/Command.hpp>
#include <Common/Png.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Framework/App.hpp>
#include <Framework/Capture.hpp>
#include <Framework/Run.hpp>
#include <Framework/Steps.hpp>
#include <Presentation/FrameRing.hpp>
#if defined(FRG_HAS_GLFW)
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif
#include <GpuMemory/MemoryAllocator.hpp>
#include <Presentation/Swapchain.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>
#include <cctype>
#include <chrono>
#include <optional>
#include <sstream>
#if defined(FRG_HAS_GLFW)
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif
namespace FRG::Presentation
{
VkSwapchainKHR Swapchain::Handle() const noexcept { return swapchain_.Get(); }
std::span<const Resources::Image> Swapchain::Images() const noexcept { return images_; }
} // namespace FRG::Presentation

namespace FRG::Framework
{
// ---- Steps.cpp
namespace
{
std::string OneDecimal(double value)
{
    char text[32];
    std::snprintf(text, sizeof text, "%.1f", value);
    return text;
}
} // namespace

Result<void> RunSteps(std::string_view what, std::initializer_list<Step> steps)
{
    // How deep in RunSteps this thread is, and whether the failure on its way up was logged already (by an inner one).
    // Kept between calls: a thread_local inside a function lives as long as the thread, and is made once.
    thread_local int  depth  = 0;
    thread_local bool logged = false;
    if (depth == 0)
        logged = false;                                   // a new run of steps: nothing logged yet
    ++depth;
    const size_t count = steps.size();
    size_t k = 0;
    for (const Step& step : steps)
    {
        ++k;
        const auto start = std::chrono::steady_clock::now();
        Result<void> result = step.run ? step.run() : Result<void>{Error{ErrorCode::InvalidArgument, "the step has nothing to run"}};
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (!result)
        {
            Error error = std::move(result).GetError();
            if (!logged)                                  // the innermost RunSteps logs it, once
            {
                LogError() << LogCategoryName{"Steps"} << std::string(what) << " failed at step " << k << " of " << count
                           << ", " << step.name << ": " << error.ToString() << End();
                logged = true;
            }
            --depth;
            return std::move(error).Context(std::string(what) + ": " + step.name);
        }
        LogInfo() << LogCategoryName{"Steps"} << std::string(what) << ": step " << k << " of " << count << ", " << step.name
                  << ": " << OneDecimal(ms) << " ms" << End();
    }
    --depth;
    return Ok();
}

// ---- Frame.cpp
void Frame::SetViewportAndScissor(VkCommandBuffer commandBuffer) const
{
    const VkExtent2D extent = target_->Extent();
    const VkViewport viewport{0.f, 0.f, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.f, 1.f};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(commandBuffer, 0u, 1u, &viewport);
    vkCmdSetScissor(commandBuffer, 0u, 1u, &scissor);
}

Result<void> Frame::Submit(VkCommandBuffer commandBuffer)
{
    if (submits_ > 0u)                                    // the fence is already on its way: a second signal is invalid
        return Error{ErrorCode::InvalidArgument,
                     "Frame::Submit called twice in frame " + std::to_string(index_) + ": a frame submits once"};
    VkCommandBufferSubmitInfo commands{};
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commands.commandBuffer = commandBuffer;
    VkSemaphoreSubmitInfo wait{};                         // with a window: the image is the presentation engine's until then
    wait.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait.semaphore = acquired_;
    wait.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSemaphoreSubmitInfo signal{};                       // with a window: presenting waits for this
    signal.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal.semaphore = readyToPresent_;
    signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.waitSemaphoreInfoCount = acquired_ != VK_NULL_HANDLE ? 1u : 0u;
    submit.pWaitSemaphoreInfos = &wait;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &commands;
    submit.signalSemaphoreInfoCount = readyToPresent_ != VK_NULL_HANDLE ? 1u : 0u;
    submit.pSignalSemaphoreInfos = &signal;
    FRG_CHECK(vkQueueSubmit2(queue_, 1u, &submit, fence_));
    ++submits_;
    return Ok();
}

// ---- App.cpp
FRG_LOG_CATEGORY_FILE(Framework)

namespace
{
Error Logged(Error error)
{
    LogError() << LogCategory() << error << End();
    return error;
}
} // namespace

App::State::~State()
{
    if (device)
        static_cast<void>(device->WaitIdle());           // nothing below may go while the GPU still uses it
    capture.reset(); targets.clear(); offscreen.clear(); readyToPresent.clear(); acquired.clear(); swapchain.reset();
    fences.clear(); framePool.reset(); pool.reset(); allocator.reset(); device.reset(); surface.reset(); instance.reset();
#if defined(FRG_HAS_GLFW)
    if (window != nullptr)
    {
        glfwDestroyWindow(window);
        glfwTerminate();
    }
#endif
}

App::App(std::string name, std::string brief)
    : name_{std::move(name)}, brief_{std::move(brief)}, state_{std::make_unique<State>()}
{
}


namespace
{
// A bug, not a failure: the app asked for something CreateDevice makes before CreateDevice made it.
template <class T>
const T& Need(const std::optional<T>& made, const char* what)
{
    if (!made)
        AssertionFailed("CreateDevice succeeded", std::string(what) + " before CreateDevice succeeded");
    return *made;
}
} // namespace

const Devices::Instance& App::Instance() const { return Need(state_->instance, "Instance()"); }
const Devices::Device& App::Device() const { return Need(state_->device, "Device()"); }
MemoryAllocator& App::Allocator() { return const_cast<MemoryAllocator&>(Need(state_->allocator, "Allocator()")); }
Commands::CommandPool& App::SetupPool() { return const_cast<Commands::CommandPool&>(Need(state_->pool, "SetupPool()")); }
const DeviceFunctions& App::Functions() const { Need(state_->device, "Functions()"); return state_->functions; }
const DeviceFeatureSet& App::Features() const { return state_->features; }

std::span<const TargetImage> App::TargetImages() const
{
    if (state_->targets.empty())
        AssertionFailed("CreateDevice succeeded", "TargetImages() before CreateDevice succeeded");
    return state_->targets;
}

VkFormat App::TargetFormat() const { return TargetImages().front().Format(); }
VkExtent2D App::TargetExtent() const { return TargetImages().front().Extent(); }
uint32_t App::TargetWidth() const { return TargetExtent().width; }
uint32_t App::TargetHeight() const { return TargetExtent().height; }

VkViewport App::TargetViewport() const
{
    const VkExtent2D e = TargetExtent();
    return {0.f, 0.f, static_cast<float>(e.width), static_cast<float>(e.height), 0.f, 1.f};
}

VkRect2D App::TargetScissor() const { return {{0, 0}, TargetExtent()}; }

std::filesystem::path App::ShaderPath(std::string_view relative) const
{
    return appFolder_ / "Source" / std::filesystem::path(relative);
}

std::filesystem::path App::OutputFolder() const
{
    return standard_.outputFolder.empty() ? appFolder_ / "Output" : standard_.outputFolder;
}

Result<void> App::State::MakeInstance(const App& app)
{
    const StandardOptions& o = app.standard_;
    // Synchronization validation is a feature of the validation layer, turned on through two structures it reads.
    static VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT validation{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT, nullptr, 1u, &sync, 0u, nullptr};
    static const VkBool32 on = VK_TRUE;
    static const VkLayerSettingEXT shaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                  VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
    static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &shaderAccesses};
    InstanceBuilder builder;
    builder.SetApplicationName(app.name_).SetValidation(o.validation);
    if (o.validation && o.syncValidation)
        builder.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&validation).AddExtensionStruct(&settings);
    if (o.headlessSurface)
        builder.AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension("VK_EXT_headless_surface");
    else if (o.window)
    {
#if defined(FRG_HAS_GLFW)
        if (!glfwInit())
            return Logged(Error{ErrorCode::NotSupported, "GLFW could not start: is there a display?"});
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);                     // Vulkan draws; GLFW only opens the window
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);                       // fixed size: the targets live as long as the app
        window = glfwCreateWindow(static_cast<int>(o.width), static_cast<int>(o.height), app.name_.c_str(), nullptr, nullptr);
        if (window == nullptr)
            return Logged(Error{ErrorCode::NotSupported, "GLFW could not open a window"});
        uint32_t count = 0u;
        const char** names = glfwGetRequiredInstanceExtensions(&count);
        for (uint32_t i = 0; i < count; ++i)
            builder.AddRequiredExtension(names[i]);
#else
        return Logged(Error{ErrorCode::NotSupported, "this build has no window support: it was built without GLFW "
                                                     "(RunApps.bat NNx window builds an app with it)"});
#endif
    }
    auto made = builder.Build();
    if (!made)
        return made.GetError();                           // Build logged it
    instance.emplace(std::move(made).Value());
    return Ok();
}

Result<void> App::State::MakeSurface(const App& app)
{
    const StandardOptions& o = app.standard_;
    if (!o.window && !o.headlessSurface)
        return Ok();                                      // offscreen: no surface
    VkSurfaceKHR raw = VK_NULL_HANDLE;
    if (o.headlessSurface)
    {
        auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance->Handle(), "vkCreateHeadlessSurfaceEXT"));
        const VkHeadlessSurfaceCreateInfoEXT info{VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT, nullptr, 0u};
        if (create == nullptr || create(instance->Handle(), &info, nullptr, &raw) != VK_SUCCESS)
            return Logged(Error{ErrorCode::NotSupported, "vkCreateHeadlessSurfaceEXT failed"});
    }
#if defined(FRG_HAS_GLFW)
    else if (glfwCreateWindowSurface(instance->Handle(), window, nullptr, &raw) != VK_SUCCESS)
        return Logged(Error{ErrorCode::NotSupported, "glfwCreateWindowSurface failed"});
#endif
    auto adopted = Surface::Adopt(*instance, raw);
    if (!adopted)
        return adopted.GetError();
    surface.emplace(std::move(adopted).Value());
    features.RequireExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);   // a GPU that cannot make a swapchain will not do
    return Ok();
}

namespace
{
bool NameContains(std::string_view name, std::string_view part)
{
    auto lower = [](std::string_view s) {
        std::string out(s);
        for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    };
    return lower(name).find(lower(part)) != std::string::npos;
}
} // namespace

Result<void> App::State::ChooseGpu(const App& app)
{
    const std::string& asked = app.standard_.gpu;
    const std::vector<VkPhysicalDevice> gpus = instance->EnumeratePhysicalDevices();
    std::vector<DeviceDescription> described;
    for (VkPhysicalDevice g : gpus)
        described.push_back(DescribePhysicalDevice(g, surface ? surface->Handle() : VK_NULL_HANDLE));
    if (!asked.empty())                                   // --gpu: by index, or by part of the name
    {
        const bool index = std::all_of(asked.begin(), asked.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
        for (size_t i = 0; i < gpus.size() && gpu == VK_NULL_HANDLE; ++i)
            if (index ? std::to_string(i) == asked : NameContains(described[i].name, asked))
                gpu = gpus[i];
        if (gpu != VK_NULL_HANDLE)
            return Ok();
        std::string list;
        for (size_t i = 0; i < described.size(); ++i)
            list += (list.empty() ? "" : ", ") + std::to_string(i) + ": " + described[i].name;
        return Logged(Error{ErrorCode::NoSuitableDevice, "no GPU matches --gpu " + asked + "; the GPUs: " + list});
    }
    // Otherwise the best of those that have everything the app requires (Lesson 06's selection, Lesson 10's Missing).
    DeviceRequirements requirements;
    requirements.needsPresent = surface.has_value();
    requirements.needsCompute = features.NeedsCompute();
    requirements.requiredExtensions = features.RequiredExtensions();
    std::vector<DeviceDescription> able;
    std::string why;
    for (size_t i = 0; i < gpus.size(); ++i)
    {
        const std::vector<std::string> missing = features.Missing(gpus[i]);
        if (missing.empty())
        {
            able.push_back(described[i]);
            continue;
        }
        std::string lacks;
        for (const std::string& m : missing) lacks += (lacks.empty() ? "" : ", ") + m;
        why += "\n" + described[i].name + ": lacks " + lacks;
    }
    const std::optional<size_t> best = SelectBestDevice(able, requirements);
    if (!best)
        return Logged(Error{ErrorCode::NoSuitableDevice, "no GPU has everything this app needs:" + why +
                                                          (able.empty() ? "" : "\n" + DescribeRejections(able, requirements))});
    gpu = able[*best].handle;
    return Ok();
}

Result<void> App::State::MakeDevice(const App& app)
{
    DeviceBuilder builder;
    builder.SetPresentRequired(surface.has_value());
    if (surface)
        builder.SetSurface(surface->Handle());
    if (auto applied = features.ApplyTo(builder, gpu); !applied)
        return applied.GetError();
    auto made = builder.Build(*instance);
    if (!made)
        return made.GetError();
    device.emplace(std::move(made).Value());
    functions = DeviceFunctions::Load(device->Handle());
    // Buffers with device addresses need memory allocated for them: the allocator follows the features asked for.
    const bool addresses = features.IsEnabled(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress) ||
                           features.IsEnabled(&VkPhysicalDeviceBufferDeviceAddressFeatures::bufferDeviceAddress);
    auto memory = AllocatorBuilder().SetDeviceAddresses(addresses).Build(*device);
    if (!memory)
        return memory.GetError();
    allocator.emplace(std::move(memory).Value());
    static_cast<void>(app);
    return Ok();
}

Result<void> App::State::MakeFrameResources(const App& app)
{
    CommandPoolDesc desc;
    desc.queueFamily = device->GraphicsQueue().FamilyIndex();
    desc.debugName = app.name_ + " setup";
    auto setupPool = Commands::CommandPool::Create(*device, desc);
    if (!setupPool)
        return setupPool.GetError();
    pool.emplace(std::move(setupPool).Value());
    desc.debugName = app.name_ + " frames";
    auto frames = Commands::CommandPool::Create(*device, desc);   // RESET_COMMAND_BUFFER, the default: a slot's buffer is reset when the slot is reused
    if (!frames)
        return frames.GetError();
    framePool.emplace(std::move(frames).Value());
    for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)  // one command buffer and one fence per slot
    {
        auto commands = framePool->AllocatePrimary();
        if (!commands)
            return commands.GetError();
        frameCommands.push_back(*commands);
        FenceDesc fenceDesc;
        fenceDesc.signalled = true;                       // a wait on a slot no frame has used yet returns at once
        fenceDesc.debugName = app.name_ + " frame" + (app.framesInFlight_ > 1u ? " slot " + std::to_string(slot) : "");
        auto made = Fence::Create(*device, fenceDesc);
        if (!made)
            return made.GetError();
        fences.push_back(std::move(made).Value());
    }
    return Ok();
}

Result<void> App::State::MakeTargets(const App& app)
{
    // What each kind of target is made for, said once: the builder is asked for it, and the TargetImage reports it.
    // A swapchain's images are also a colour attachment: SwapchainBuilder ORs that in.
    const VkImageUsageFlags kSwapchainUsage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const VkImageUsageFlags kOffscreenUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
                                              VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                              VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const StandardOptions& o = app.standard_;
    if (surface)
    {
        auto made = SwapchainBuilder()
                        .SetExtent(o.width, o.height)
                        .SetFormat(VK_FORMAT_B8G8R8A8_UNORM)
                        .SetDepth(false)
                        .AddUsage(kSwapchainUsage)
                        .SetDebugName(app.name_)
                        .Build(*device, *allocator, *surface);
        if (!made)
            return made.GetError();
        swapchain.emplace(std::move(made).Value());
        const auto images = swapchain->Images();
        for (uint32_t i = 0; i < images.size(); ++i)
            targets.emplace_back(images[i].Handle(), images[i].View(), images[i].Format(), images[i].Extent(), i,
                                 VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | kSwapchainUsage);
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)
        {
            auto semaphore = Semaphore::Create(*device);  // per slot: an acquire signals it, the slot's submit waits on it
            if (!semaphore)
                return semaphore.GetError();
            acquired.push_back(std::move(semaphore).Value());
        }
        for (size_t i = 0; i < targets.size(); ++i)
        {
            auto ready = Semaphore::Create(*device);
            if (!ready)
                return ready.GetError();
            readyToPresent.push_back(std::move(ready).Value());
        }
    }
    else
    {
        // One per slot: two frames in flight writing one image would race (Lesson 37, Step 3).
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)
        {
            auto made = ImageBuilder()
                            .SetExtent(o.width, o.height)
                            .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                            .AddUsage(kOffscreenUsage)
                            .SetDebugName(app.name_ + " target" + (app.framesInFlight_ > 1u ? " " + std::to_string(slot) : ""))
                            .Build(*device, *allocator);
            if (!made)
                return made.GetError();
            offscreen.push_back(std::move(made).Value());
        }
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)   // after the loop: the vector no longer moves
            targets.emplace_back(offscreen[slot].Handle(), offscreen[slot].View(), offscreen[slot].Format(),
                                 offscreen[slot].Extent(), slot, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, kOffscreenUsage);
    }
    const VkExtent2D e = targets.front().Extent();
    auto buffer = BufferBuilder()
                      .SetSize(VkDeviceSize{e.width} * e.height * 4u)
                      .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                      .SetMemory(MemoryUsage::HostCached)
                      .SetDebugName(app.name_ + " capture")
                      .Build(*device, *allocator);
    if (!buffer)
        return buffer.GetError();
    capture.emplace(std::move(buffer).Value());
    return Ok();
}

Result<void> App::CreateDevice(DeviceFeatureSet features)
{
    State& s = *state_;
    if (s.device)
        return Logged(Error{ErrorCode::InvalidArgument, "CreateDevice called twice: an app has one device"});
    s.features = std::move(features);
    auto made = RunSteps("CreateDevice", {
        {"instance", [&] { return s.MakeInstance(*this); }},
        {"surface", [&] { return s.MakeSurface(*this); }},
        {"gpu", [&] { return s.ChooseGpu(*this); }},
        {"device", [&] { return s.MakeDevice(*this); }},
        {"frame resources", [&] { return s.MakeFrameResources(*this); }},
        {"targets", [&] { return s.MakeTargets(*this); }},
    });
    if (!made)
        return made;
    const VkExtent2D e = s.targets.front().Extent();
    LogInfo() << LogCategory() << name_ << " runs on " << s.device->Properties().deviceName << ", target " << e.width
              << " x " << e.height << (s.surface ? (standard_.headlessSurface ? ", headless surface" : ", window") : ", offscreen")
              << End();
    return Ok();
}

// ---- Run.cpp
// App's friend: it reads and writes the app's private parts. Each function is one part of a run.
class AppRunner final
{
public:
    [[nodiscard]] static std::optional<int> ParseCommandLine(App& app, int argc, const char* const* argv);
    [[nodiscard]] static Result<std::shared_ptr<FileSink>> OpenOutput(App& app, const MemorySink& early);
    [[nodiscard]] static Result<void> RunFrames(App& app, std::ostringstream& summary, uint64_t& framesRun);
    [[nodiscard]] static Result<void> CaptureTarget(App::State& s, const TargetImage& target, const std::filesystem::path& file);
    [[nodiscard]] static int Run(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
                                 const std::filesystem::path& appFolder);
};

namespace
{
constexpr LogCategoryName kCategory{"Framework"};

Error Report(Error error)
{
    LogError() << kCategory << error << End();
    return error;
}

std::string Version(uint32_t packed)
{
    return std::to_string(VK_API_VERSION_MAJOR(packed)) + "." + std::to_string(VK_API_VERSION_MINOR(packed)) + "." +
           std::to_string(VK_API_VERSION_PATCH(packed));
}
} // namespace

std::optional<int> AppRunner::ParseCommandLine(App& app, int argc, const char* const* argv)
{
    StandardOptions& o = app.standard_;
    Arguments args(app.Name(), app.Brief());
    args.AddOption("frames", "How many frames ExecuteIteration runs; with --window, 0 runs until the window is closed", o.frames)
        .AddOption("output_folder", "Where the log, the run summary and the captures go; unset, the app's Output folder", ArgumentType::Path)
        .AddOption("output_image", "Write the capture exactly here; unset, <App>_frameNNNN.png in the output folder", ArgumentType::Path)
        .AddOption("capture_frame", "Which frame is captured; -1, the last", o.captureFrame)
        .AddOption("width", "The target's width", o.width)
        .AddOption("height", "The target's height", o.height)
        .AddFlag("window", "Draw into a window, presenting each frame")
        .AddFlag("headless_surface", "The window path without a display: a swapchain on VK_EXT_headless_surface")
        .AddOption("gpu", "Run on the GPU whose name contains this (case ignored), or of this index (--list_gpus)", ArgumentType::Text)
        .AddFlag("list_gpus", "List the GPUs, then stop")
        .AddOption("validation", "The validation layer", true)
        .AddOption("sync_validation", "The validation layer's synchronization checks", true);
    for (const OptionBinding& b : app.options_)
        b.declare(args);                                  // the app's own options, after the standard ones
    auto parsed = args.Parse(argc, argv);
    if (!parsed)
        return 2;                                         // Parse logged why
    if (parsed->HelpRequested())
    {
        std::printf("%s", args.Help().c_str());
        return 0;
    }
    o.frames = parsed->Get<uint32_t>("frames");
    if (parsed->Has("output_folder")) o.outputFolder = parsed->Get<std::filesystem::path>("output_folder");
    if (parsed->Has("output_image")) o.outputImage = parsed->Get<std::filesystem::path>("output_image");
    o.captureFrame = parsed->Get<int64_t>("capture_frame");
    o.width = parsed->Get<uint32_t>("width");
    o.height = parsed->Get<uint32_t>("height");
    o.window = parsed->Get<bool>("window");
    o.headlessSurface = parsed->Get<bool>("headless_surface");
    if (parsed->Has("gpu")) o.gpu = parsed->Get<std::string>("gpu");
    o.listGpus = parsed->Get<bool>("list_gpus");
    o.validation = parsed->Get<bool>("validation");
    o.syncValidation = parsed->Get<bool>("sync_validation");
    for (const OptionBinding& b : app.options_)
        b.read(*parsed);                                  // into the app's variables, before Setup
    if (o.width == 0u || o.height == 0u)
    {
        LogError() << kCategory << "--width and --height must be at least 1" << End();
        return 2;
    }
    if (o.frames == 0u && !o.window)
    {
        LogError() << kCategory << "--frames 0 runs until the window is closed: it needs --window" << End();
        return 2;
    }
    if (o.listGpus)
    {
        auto instance = InstanceBuilder().SetApplicationName(app.Name()).SetValidation(false).Build();
        if (!instance)
            return 1;
        const std::vector<VkPhysicalDevice> gpus = instance->EnumeratePhysicalDevices();
        for (size_t i = 0; i < gpus.size(); ++i)
        {
            VkPhysicalDeviceProperties p{};
            vkGetPhysicalDeviceProperties(gpus[i], &p);
            std::printf("%zu: %s, %s, Vulkan %s, driver %u\n", i, p.deviceName, std::string(NameOf(p.deviceType)).c_str(),
                        Version(p.apiVersion).c_str(), p.driverVersion);
        }
        return 0;
    }
    return std::nullopt;                                  // go on: run the app
}

Result<std::shared_ptr<FileSink>> AppRunner::OpenOutput(App& app, const MemorySink& early)
{
    const std::filesystem::path folder = app.OutputFolder();
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const std::filesystem::path path = folder / (app.Name() + ".log");
    std::filesystem::remove(path, ignored);               // FileSink appends: each run replaces the last one's log
    auto file = std::make_shared<FileSink>(path);
    if (!file->IsOpen())
    {
        Error error{ErrorCode::FileNotFound, "cannot write the log file " + path.generic_string()};
        LogError() << kCategory << error << End();
        return error;
    }
    for (const LogRecord& record : early.Records())
        file->Write(record);                              // every line logged before the folder was known
    return file;
}

Result<void> AppRunner::RunFrames(App& app, std::ostringstream& summary, uint64_t& framesRun)
{
    App::State& s = *app.state_;
    const StandardOptions& o = app.standard_;
    const uint64_t captured = o.captureFrame >= 0 ? static_cast<uint64_t>(o.captureFrame) : (o.frames > 0u ? o.frames - 1u : 0u);
    if (o.captureFrame >= 0 && o.frames > 0u && captured >= o.frames)
        LogWarning() << kCategory << "--capture_frame " << o.captureFrame << " is past the last frame: nothing is captured" << End();
    Presentation::FrameRing ring(app.framesInFlight_);
    std::vector<bool> running(ring.Slots(), false);       // a slot whose frame was submitted and not yet waited for
    // Waits for the frame a slot last ran, if it may still be running; a frame counts as run once it has finished.
    auto finish = [&](uint32_t slot, bool reuse) -> Result<void> {
        if (!running[slot])
            return Ok();
        const auto start = std::chrono::steady_clock::now();
        if (auto waited = s.fences[slot].Wait(); !waited) return waited.GetError();
        if (reuse)                                        // only the waits that hold the CPU back are the ring's
            ring.RecordWait(static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start).count()));
        running[slot] = false;
        ++framesRun;
        return Ok();
    };
    for (uint64_t f = 0u; o.frames == 0u || f < o.frames; ++f)
    {
#if defined(FRG_HAS_GLFW)
        if (s.window != nullptr)
        {
            glfwPollEvents();
            if (glfwWindowShouldClose(s.window))
                break;                                    // the person closed the window: the run ends, successfully
        }
#endif
        // The slot's last frame has finished before this one touches anything that frame used (FrameRing, Lesson 37):
        // with one slot, the frame before; the first frame of each slot waits for nothing.
        const uint32_t slot = ring.SlotFor(f);
        bool hasPrevious = false;
        static_cast<void>(ring.FrameToWaitFor(f, hasPrevious));
        if (hasPrevious)
            if (auto done = finish(slot, true); !done) return done.GetError();
        if (auto reset = s.fences[slot].Reset(); !reset) return reset.GetError();
        uint32_t index = slot;                            // without a window, the slot's own target
        if (s.swapchain)
        {
            const VkResult got = vkAcquireNextImageKHR(s.device->Handle(), s.swapchain->Handle(), UINT64_MAX, s.acquired[slot].Handle(),
                                                       VK_NULL_HANDLE, &index);
            if (got != VK_SUCCESS && got != VK_SUBOPTIMAL_KHR)
                return Report(Error{ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", got});
        }
        vkResetCommandBuffer(s.frameCommands[slot], 0u);
        Frame frame(f, s.frameCommands[slot], s.targets[index], s.swapchain ? s.acquired[slot].Handle() : VK_NULL_HANDLE,
                    s.swapchain ? s.readyToPresent[index].Handle() : VK_NULL_HANDLE, s.fences[slot].Handle(),
                    s.device->GraphicsQueue().Handle(), slot, ring.Slots(), f == captured);
        Result<void> drawn = app.ExecuteIteration(frame);
        if (drawn && frame.SubmitCount() != 1u)
            drawn = Report(Error{ErrorCode::InvalidArgument, "ExecuteIteration must Submit exactly once; frame " + std::to_string(f) +
                                                             " submitted " + std::to_string(frame.SubmitCount()) + " times"});
        if (!drawn)                                       // the fence left as it is: a ValidationFailed submit still runs
            return drawn.GetError();
        running[slot] = true;
        if (f == captured)
        {
            if (auto done = finish(slot, false); !done) return done.GetError();   // the capture reads what the frame drew
            char name[32];
            std::snprintf(name, sizeof name, "_frame%04llu.png", static_cast<unsigned long long>(f));
            const std::filesystem::path png = o.outputImage.empty() ? app.OutputFolder() / (app.Name() + name) : o.outputImage;
            if (auto c = CaptureTarget(s, s.targets[index], png); !c) return c.GetError();
            summary << "capture: " << png.generic_string() << "\n";
            for (const CaptureRequest& r : frame.Captures())   // the app's own images, in the order it asked
            {
                auto file = CaptureFileFor(app.OutputFolder(), r, png);   // never the target's own file
                if (!file) return file.GetError();
                if (auto c = CaptureImage(*s.device, *s.allocator, *s.pool, r, *file); !c) return c.GetError();
                summary << "capture: " << file->generic_string() << "\n";
            }
        }
        if (s.swapchain)
        {
            const VkSwapchainKHR swapchain = s.swapchain->Handle();
            const VkSemaphore ready = s.readyToPresent[index].Handle();
            const VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, nullptr, 1u, &ready, 1u, &swapchain, &index, nullptr};
            const VkResult shown = vkQueuePresentKHR(s.device->GraphicsQueue().Handle(), &present);
            if (shown != VK_SUCCESS && shown != VK_SUBOPTIMAL_KHR)
            {
                if (auto done = finish(slot, false); !done) return done.GetError();   // its submit ran: it counts
                return Report(Error{ErrorCode::VulkanCallFailed, "vkQueuePresentKHR", shown});
            }
        }
    }
    for (uint32_t slot = 0u; slot < ring.Slots(); ++slot)  // the frames still running: all have finished before the summary
        if (auto done = finish(slot, false); !done) return done.GetError();
    if (ring.Slots() > 1u)
    {
        summary << "frames in flight: " << ring.Slots() << ", waits: " << ring.WaitSamples() << "\n";
        LogInfo() << kCategory << ring.Slots() << " frames in flight: the CPU waited for a slot " << ring.WaitSamples()
                  << " times, " << ring.MeanWaitNs() / 1000u << " us on average, " << ring.WorstWaitNs() / 1000u << " us at worst" << End();
    }
    return Ok();
}

Result<void> AppRunner::CaptureTarget(App::State& s, const TargetImage& target, const std::filesystem::path& file)
{
    const VkImageLayout layout = target.FinalLayout();
    const VkExtent2D e = target.Extent();
    const bool move = layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    auto ran = ImmediateSubmit(*s.device, *s.pool, [&](VkCommandBuffer cb) {
        if (move)
            TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {e.width, e.height, 1u};
        vkCmdCopyImageToBuffer(cb, target.Image(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, s.capture->Handle(), 1u, &region);
        if (move)
            TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) return ran.GetError();
    if (auto fresh = s.capture->Invalidate(); !fresh) return fresh.GetError();
    std::vector<uint8_t> rgba(size_t{e.width} * e.height * 4u);
    std::memcpy(rgba.data(), s.capture->MappedData(), rgba.size());
    if (target.Format() == VK_FORMAT_B8G8R8A8_UNORM || target.Format() == VK_FORMAT_B8G8R8A8_SRGB)
        for (size_t i = 0; i < rgba.size(); i += 4u)
            std::swap(rgba[i], rgba[i + 2u]);             // a swapchain's B, G, R, A to the PNG's R, G, B, A
    if (!Common::WritePng(file, rgba, e.width, e.height))
        return Report(Error{ErrorCode::FileNotFound, "the capture could not be written to " + file.generic_string()});
    LogInfo() << kCategory << "Captured frame to " << file << End();
    return Ok();
}

// Counts the validation layer's errors from every thread. ValidationErrorsOnThisThread sees only the thread that asks,
// and GPU-assisted validation reports from a thread of the layer's own (Lesson 107).
class ValidationErrorSink final : public LogSink
{
public:
    void Write(const LogRecord& record) override
    {
        if (record.category != "Validation" || record.level < LogLevel::Error || record.level == LogLevel::Off)
            return;
        std::lock_guard lock(mutex_);
        ++count_;
    }
    [[nodiscard]] uint64_t Count() const
    {
        std::lock_guard lock(mutex_);
        return count_;
    }
private:
    mutable std::mutex mutex_;
    uint64_t count_{0u};
};

int AppRunner::Run(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
                   const std::filesystem::path& appFolder)
{
    // Every line from here on reaches the console, and is kept until the log file can be opened.
    auto console = std::make_shared<ConsoleSink>();
    auto early = std::make_shared<MemorySink>();
    Log::ClearSinks();
    Log::AddSink(console);
    Log::AddSink(early);
    std::unique_ptr<App> app = make();
    app->appFolder_ = appFolder;
    if (const std::optional<int> stop = ParseCommandLine(*app, argc, argv))
    {
        Log::ClearSinks();
        return *stop;
    }
    auto file = OpenOutput(*app, *early);
    if (!file)
    {
        Log::ClearSinks();
        return 1;
    }
    Log::ClearSinks();
    auto validation = std::make_shared<ValidationErrorSink>();
    Log::AddSink(console);
    Log::AddSink(*file);
    Log::AddSink(validation);
    std::string commandLine;
    for (int i = 0; i < argc; ++i)
        commandLine += (i ? " " : "") + std::string(argv[i]);
    LogInfo() << kCategory << app->Name() << ": " << commandLine << End();
    const std::filesystem::path output = app->OutputFolder();
    const std::string name = app->Name();
    std::ostringstream summary;
    summary << "app: " << name << "\ncommand line: " << commandLine << "\n";
    // Setup, the frames, Cleanup (after a failure too, once the device is idle).
    const auto start = std::chrono::steady_clock::now();
    Result<void> result = app->Setup();
    const double setupMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    App::State& s = *app->state_;
    if (result && !s.device)
        result = Report(Error{ErrorCode::InvalidArgument, "Setup returned without calling CreateDevice"});
    if (s.device)
    {
        const VkPhysicalDeviceProperties& p = s.device->Properties();
        summary << "gpu: " << p.deviceName << "\ndriver version: " << p.driverVersion << "\nvulkan: instance "
                << s.instance->NegotiatedVersion().Major() << "." << s.instance->NegotiatedVersion().Minor() << ", device "
                << Version(p.apiVersion) << "\n";
    }
    char ms[32];
    std::snprintf(ms, sizeof ms, "%.1f", setupMs);
    summary << "setup: " << (result ? "ok" : "FAILED") << ", " << ms << " ms\n";
    uint64_t framesRun = 0u;
    if (result)
        result = RunFrames(*app, summary, framesRun);
    if (s.device)
        static_cast<void>(s.device->WaitIdle());
    const Result<void> cleaned = app->Cleanup();
    bool ok = result && cleaned;
    app.reset();                                          // the app's members first, then the device and the instance
    const uint64_t validationErrors = validation->Count();
    if (validationErrors > 0u)
    {
        LogError() << kCategory << "The validation layer reported " << validationErrors << " error(s)" << End();
        ok = false;
    }
    const int code = ok ? 0 : 1;
    summary << "frames run: " << framesRun << "\nvalidation errors: " << validationErrors << "\nresult: "
            << (ok ? "ok" : "FAILED") << "\nexit code: " << code << "\n";
    std::ofstream(output / (name + ".run.txt"), std::ios::trunc) << summary.str();
    LogInfo() << kCategory << "Finished: " << (ok ? "ok" : "FAILED") << ", exit code " << code << End();
    Log::ClearSinks();
    return code;
}

int RunApp(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
           const std::filesystem::path& appFolder)
{
    return AppRunner::Run(make, argc, argv, appFolder);
}

} // namespace FRG::Framework

// ---- FRG additions (13 November): App::MakeTargetFramebuffers (Lesson 67) ----
namespace FRG::Framework
{
Result<std::vector<FrameGraph::Framebuffer>> App::MakeTargetFramebuffers(const FrameGraph::RenderPass& pass, std::span<const VkImageView> others) const
{
    std::vector<FrameGraph::Framebuffer> framebuffers;
    for (const TargetImage& target : TargetImages()) {
        std::vector<VkImageView> views{target.View()};
        views.insert(views.end(), others.begin(), others.end());
        auto made = FrameGraph::Framebuffer::Create(Device(), pass, views, target.Extent());
        if (!made) return made.GetError();
        framebuffers.push_back(std::move(made).Value());
    }
    return framebuffers;
}
} // namespace FRG::Framework

// ---- FRG additions (13 November): AsBuild (Lesson 118); the code is lessons/118/answer/src/RayTracing/AsBuild.cpp ----
#include <RayTracing/AsBuild.hpp>
namespace FRG::RayTracing { namespace {
Error Refuse(ErrorCode code, std::string detail);
} }

#include <RayTracing/AsBuild.hpp>
namespace FRG::RayTracing
{
namespace
{
Error Refuse(ErrorCode code, std::string detail)
{
    Error error{code, std::move(detail)};
    LogError() << LogCategoryName{"AccelerationStructure"} << error << End();
    return error;
}

VkDeviceSize ScratchAlignment(VkPhysicalDevice gpu)
{
    VkPhysicalDeviceAccelerationStructurePropertiesKHR as{};
    as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &as;
    vkGetPhysicalDeviceProperties2(gpu, &properties);
    return as.minAccelerationStructureScratchOffsetAlignment;
}
} // namespace

AccelerationStructure::~AccelerationStructure()
{
    if (structure_ != VK_NULL_HANDLE && destroy_ != nullptr)
        destroy_(device_, structure_, nullptr);           // the structure first; its buffer after, as members go
}

AccelerationStructure::AccelerationStructure(AccelerationStructure&& other) noexcept
    : device_{other.device_}, destroy_{other.destroy_}, structure_{std::exchange(other.structure_, VK_NULL_HANDLE)},
      buffer_{std::move(other.buffer_)}, address_{std::exchange(other.address_, 0u)}, type_{other.type_}, size_{other.size_}
{
}

AccelerationStructure& AccelerationStructure::operator=(AccelerationStructure&& other) noexcept
{
    if (this != &other)
    {
        if (structure_ != VK_NULL_HANDLE && destroy_ != nullptr)
            destroy_(device_, structure_, nullptr);
        device_ = other.device_;
        destroy_ = other.destroy_;
        structure_ = std::exchange(other.structure_, VK_NULL_HANDLE);
        buffer_ = std::move(other.buffer_);
        address_ = std::exchange(other.address_, 0u);
        type_ = other.type_;
        size_ = other.size_;
    }
    return *this;
}

Result<AccelerationStructure> Build(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                    const DeviceFunctions& functions, VkAccelerationStructureTypeKHR type,
                                    std::span<const VkAccelerationStructureGeometryKHR> geometries,
                                    std::span<const VkAccelerationStructureBuildRangeInfoKHR> ranges,
                                    VkBuildAccelerationStructureFlagsKHR flags, const std::string& debugName)
{
    if (!functions.Require("vkCmdBuildAccelerationStructuresKHR"))
        return Refuse(ErrorCode::NotSupported, "building an acceleration structure needs VK_KHR_acceleration_structure enabled on the device");
    if (geometries.empty() || geometries.size() != ranges.size())
        return Refuse(ErrorCode::InvalidArgument, "an acceleration structure needs at least one geometry, and one range for each");
    // The sizes.
    VkAccelerationStructureBuildGeometryInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    info.type = type;
    info.flags = flags;
    info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = static_cast<uint32_t>(geometries.size());
    info.pGeometries = geometries.data();
    std::vector<uint32_t> counts;
    for (const auto& r : ranges) counts.push_back(r.primitiveCount);
    VkAccelerationStructureBuildSizesInfoKHR sizes{};
    sizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
    functions.vkGetAccelerationStructureBuildSizesKHR(device.Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, counts.data(), &sizes);
    // The structure, in a buffer of its own.
    AccelerationStructure out;
    auto storage = BufferBuilder().SetSize(sizes.accelerationStructureSize)
                       .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName).Build(device, allocator);
    if (!storage) return storage.GetError();
    out.buffer_.emplace(std::move(storage).Value());
    VkAccelerationStructureCreateInfoKHR create{};
    create.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    create.buffer = out.buffer_->Handle();
    create.size = sizes.accelerationStructureSize;
    create.type = type;
    if (const VkResult r = functions.vkCreateAccelerationStructureKHR(device.Handle(), &create, nullptr, &out.structure_); r != VK_SUCCESS)
    {
        Error error{ErrorCode::VulkanCallFailed, "vkCreateAccelerationStructureKHR", r};
        LogError() << LogCategoryName{"AccelerationStructure"} << error << End();
        return error;
    }
    out.device_ = device.Handle();
    out.destroy_ = functions.vkDestroyAccelerationStructureKHR;
    out.type_ = type;
    out.size_ = sizes.accelerationStructureSize;
    if (!debugName.empty())
        device.SetObjectName(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, reinterpret_cast<uint64_t>(out.structure_), debugName);
    // Scratch, its address aligned up.
    const VkDeviceSize alignment = std::max<VkDeviceSize>(ScratchAlignment(device.PhysicalHandle()), 1u);
    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize + alignment)
                       .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(MemoryUsage::DeviceLocal).Build(device, allocator);
    if (!scratch) return scratch.GetError();
    auto scratchAddress = scratch->DeviceAddress();
    if (!scratchAddress) return scratchAddress.GetError();
    info.dstAccelerationStructure = out.structure_;
    info.scratchData.deviceAddress = AlignUp(*scratchAddress, alignment);
    // The build, between two barriers, and the wait.
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        const VkAccelerationStructureBuildRangeInfoKHR* first = ranges.data();
        functions.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &first);
        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    });
    if (!ran) return ran.GetError();
    VkAccelerationStructureDeviceAddressInfoKHR where{};
    where.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
    where.accelerationStructure = out.structure_;
    out.address_ = functions.vkGetAccelerationStructureDeviceAddressKHR(device.Handle(), &where);
    return out;
}

Result<AccelerationStructure> BuildBottomLevel(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                               const DeviceFunctions& functions, std::span<const BlasGeometry> geometries,
                                               std::string debugName)
{
    std::vector<VkAccelerationStructureGeometryKHR> parts;
    std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
    for (const BlasGeometry& g : geometries)
    {
        parts.push_back(g.geometry);
        ranges.push_back(g.range);
    }
    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, parts, ranges,
                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);
}

Result<AccelerationStructure> BuildTopLevel(const Device& device, MemoryAllocator& allocator, CommandPool& pool,
                                            const DeviceFunctions& functions,
                                            std::span<const VkAccelerationStructureInstanceKHR> instances, std::string debugName)
{
    if (instances.empty())
        return Refuse(ErrorCode::InvalidArgument, "a top level needs at least one instance");
    const VkDeviceSize bytes = instances.size_bytes();
    auto input = BufferBuilder().SetSize(bytes + 15u)
                     .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                     .SetMemory(MemoryUsage::HostVisible).Build(device, allocator);
    if (!input) return input.GetError();
    auto address = input->DeviceAddress();
    if (!address) return address.GetError();
    const VkDeviceAddress aligned = AlignUp(*address, 16u);                       // instances start on a multiple of 16
    if (auto written = input->Write(std::as_bytes(instances), aligned - *address); !written) return written.GetError();
    VkAccelerationStructureGeometryKHR geometry{};
    geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
    geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    geometry.geometry.instances.data.deviceAddress = aligned;
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = static_cast<uint32_t>(instances.size());
    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,
                 std::span<const VkAccelerationStructureGeometryKHR>(&geometry, 1u),
                 std::span<const VkAccelerationStructureBuildRangeInfoKHR>(&range, 1u),
                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);
}
} // namespace FRG::RayTracing
