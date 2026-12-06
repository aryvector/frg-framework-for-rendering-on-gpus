//@@ step 7
// Reference app: Lesson 153, cooperative matrices. Follows apps/lesson153/README.md against the engine's API: C = A x B on the
// portable path always, and on the cooperative path where the device lists the shape; the numbers checked, then the picture.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Shaders/PipelineVariants.hpp>
#include "../common/WritePng.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson153)

namespace {
constexpr uint32_t kRows = 8192, kW = 64, kH = 128;
uint16_t ToHalf(float f) {
    uint32_t x; std::memcpy(&x, &f, 4);
    const uint32_t sign = (x >> 16) & 0x8000u; int32_t exp = int32_t((x >> 23) & 0xFFu) - 127 + 15; uint32_t man = x & 0x7FFFFFu;
    if (exp <= 0) {                                              // subnormal half, or zero
        if (exp < -10) return uint16_t(sign);
        man |= 0x800000u; const uint32_t shift = uint32_t(14 - exp);
        uint32_t h = man >> shift; const uint32_t rem = man & ((1u << shift) - 1u), half = 1u << (shift - 1u);
        if (rem > half || (rem == half && (h & 1u))) ++h;
        return uint16_t(sign | h);
    }
    uint32_t h = (uint32_t(exp) << 10) | (man >> 13); const uint32_t rem = man & 0x1FFFu;
    if (rem > 0x1000u || (rem == 0x1000u && (h & 1u))) ++h;       // may carry into the exponent: still correct
    return uint16_t(sign | h);
}
float FromHalf(uint16_t h) {
    const uint32_t sign = uint32_t(h & 0x8000u) << 16; uint32_t exp = (h >> 10) & 0x1Fu, man = h & 0x3FFu, x;
    if (exp == 0) { if (man == 0) x = sign; else { exp = 1; while (!(man & 0x400u)) { man <<= 1; --exp; } man &= 0x3FFu; x = sign | ((exp + 112u) << 23) | (man << 13); } }
    else x = sign | ((exp + 112u) << 23) | (man << 13);
    float f; std::memcpy(&f, &x, 4); return f;
}

// The input image: an 8-pixel checkerboard, 0.25 and 0.75, plus a gentle ramp across x.
float Input(int x, int y) {
    x = std::clamp(x, 0, int(kW) - 1); y = std::clamp(y, 0, int(kH) - 1);
    return (((x >> 3) + (y >> 3)) & 1 ? 0.75f : 0.25f) + 0.2f * float(x) / 63.0f - 0.1f;
}

template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson153", "Cooperative matrices from a shader")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();

    // 1. A and B on the CPU, rounded to fp16; C on the CPU in double from the same fp16 values.
    std::vector<uint16_t> A(kRows * 16), B(16 * 16, 0);
    for (uint32_t y = 0; y < kH; ++y) for (uint32_t x = 0; x < kW; ++x)
        for (int k = 0; k < 16; ++k) A[(y * kW + x) * 16 + k] = ToHalf(Input(int(x) + k % 4 - 1, int(y) + k / 4 - 1));
    for (int k = 0; k < 16; ++k) {
        const int dx = k % 4, dy = k / 4; const bool inner = (dx == 1 || dx == 2) && (dy == 1 || dy == 2);
        B[k * 16 + 0] = ToHalf(1.0f / 16.0f); B[k * 16 + 1] = ToHalf(dx < 2 ? -0.125f : 0.125f);
        B[k * 16 + 2] = ToHalf(dy < 2 ? -0.125f : 0.125f); B[k * 16 + 3] = ToHalf(inner ? 0.5f : -1.0f / 12.0f);
        if (k < 12) B[k * 16 + 4 + k] = ToHalf(1.0f);
    }
    std::vector<double> cpu(kRows * 16);
    for (uint32_t r = 0; r < kRows; ++r) for (int c = 0; c < 16; ++c) {
        double s = 0; for (int k = 0; k < 16; ++k) s += double(FromHalf(A[r * 16 + k])) * double(FromHalf(B[k * 16 + c])); cpu[r * 16 + c] = s; }

//@@ step 7 until 8
    return 0;
}
//@@ step 8
    // 2. The device: chosen first, because what it lists decides what to ask for.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson153").SetValidation(true).Build(), "Creating the instance");
    const auto candidates = instance.EnumeratePhysicalDevices();
    if (candidates.empty()) Take(FRG::Core::Result<int>(FRG::Core::Error(FRG::Core::ErrorCode::NoSuitableDevice, "no physical device")), "Choosing a device");
    const VkPhysicalDevice pd = candidates.front();
    const auto described = FRG::Devices::DescribePhysicalDevice(pd, VK_NULL_HANDLE);
    const bool cmExt = std::find(described.extensions.begin(), described.extensions.end(), std::string(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)) != described.extensions.end();
    bool shape = false;
    VkPhysicalDeviceVulkan13Features h13{}; h13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    VkPhysicalDeviceVulkan12Features h12{}; h12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES; h12.pNext = &h13;
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR hcm{}; hcm.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR;
    if (cmExt) h13.pNext = &hcm;
    VkPhysicalDeviceFeatures2 hf{}; hf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; hf.pNext = &h12;
    vkGetPhysicalDeviceFeatures2(pd, &hf);
    if (cmExt) {
        auto list = reinterpret_cast<PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR>(vkGetInstanceProcAddr(instance.Handle(), "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR"));
        uint32_t n = 0; if (list) list(pd, &n, nullptr);
        std::vector<VkCooperativeMatrixPropertiesKHR> shapes(n); for (auto& s : shapes) s.sType = VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_KHR;
        if (list && n) list(pd, &n, shapes.data());
        for (const auto& s : shapes)
            shape |= s.MSize == 16 && s.NSize == 16 && s.KSize == 16 && s.AType == VK_COMPONENT_TYPE_FLOAT16_KHR && s.BType == VK_COMPONENT_TYPE_FLOAT16_KHR
                   && s.CType == VK_COMPONENT_TYPE_FLOAT32_KHR && s.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR && s.scope == VK_SCOPE_SUBGROUP_KHR;
    }
    // The shader stages that may use cooperative matrices: compute must be one (VUID-RuntimeSpirv-cooperativeMatrixSupportedStages-08985).
    VkPhysicalDeviceCooperativeMatrixPropertiesKHR stages{}; stages.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_PROPERTIES_KHR;
    if (cmExt) { VkPhysicalDeviceProperties2 hp{}; hp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; hp.pNext = &stages; vkGetPhysicalDeviceProperties2(pd, &hp); }
    const bool compute = (stages.cooperativeMatrixSupportedStages & VK_SHADER_STAGE_COMPUTE_BIT) != 0;
    const bool coop = cmExt && shape && compute && hcm.cooperativeMatrix && h12.shaderFloat16 && h12.vulkanMemoryModel && h13.maintenance4;
    FRG::Core::LogInfo() << LogCategory() << "cooperative matrices, 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope: " << (coop ? "supported" : "not available") << FRG::Core::End();
    // 16-bit storage always; the rest only for the cooperative path. The engine merges these into its own feature structures.
    VkPhysicalDeviceVulkan11Features e11{}; e11.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES; e11.storageBuffer16BitAccess = VK_TRUE;
    VkPhysicalDeviceVulkan12Features e12{}; e12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES; e12.shaderFloat16 = VK_TRUE; e12.vulkanMemoryModel = VK_TRUE;
    VkPhysicalDeviceVulkan13Features e13{}; e13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES; e13.maintenance4 = VK_TRUE;
    e13.computeFullSubgroups = h13.computeFullSubgroups;   // REQUIRE_FULL_SUBGROUPS needs it: VUID-VkPipelineShaderStageCreateInfo-flags-02785
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR ecm{}; ecm.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR; ecm.cooperativeMatrix = VK_TRUE;
    FRG::Devices::DeviceBuilder db; db.SetPhysicalDevice(pd).SetPresentRequired(false).SetComputeRequired(true).AddExtensionStruct(&e11);
    if (coop) db.AddRequiredExtension(VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME).AddExtensionStruct(&e12).AddExtensionStruct(&e13).AddExtensionStruct(&ecm);
    auto device = Take(db.Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pdsc; pdsc.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pdsc), "Creating the command pool");
//@@ step 8 until 9
    return 0;
}
//@@ step 9
    auto buffer = [&](const void* data, VkDeviceSize size) {
        auto b = Take(FRG::Resources::BufferBuilder().SetSize(size).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator), "Creating a buffer");
        if (data) std::memcpy(b.MappedData(), data, size_t(size)); else std::memset(b.MappedData(), 0, size_t(size));
        return b; };
    auto bufA = buffer(A.data(), A.size() * 2), bufB = buffer(B.data(), B.size() * 2), bufC = buffer(nullptr, kRows * 16 * 4);
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                           .Build(device), "Creating the layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter().WriteBuffer(0, bufA.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).WriteBuffer(1, bufB.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                           .WriteBuffer(2, bufC.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, set);

    // 3. Run one path: the portable one, one element an invocation; the cooperative one, a subgroup a workgroup, one tile each.
    auto run = [&](bool cooperative) {
        std::memset(bufC.MappedData(), 0, kRows * 16 * 4);
        FRG::Shaders::Specialization spec; spec.entries = {{0u, 0u, 4u}}; spec.data = {described.subgroupSize};
        FRG::Pipelines::ComputePipelineBuilder pb; pb.SetShader(folder / (cooperative ? "coopmat.comp" : "portable.comp")).AddDescriptorSetLayout(layout);
        if (cooperative) { pb.SetSpecialization(spec); if (h13.computeFullSubgroups) pb.AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT); }
        auto pipeline = Take(pb.Build(device), cooperative ? "Building the cooperative pipeline" : "Building the portable pipeline");
        const auto ran = FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            pipeline.Bind(cb); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
            if (cooperative) vkCmdDispatch(cb, kRows / 16, 1, 1); else vkCmdDispatch(cb, 1, kRows / 4, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr); });
        if (!ran) { FRG::Core::LogError() << LogCategory() << "running the multiply failed: " << ran.GetError() << FRG::Core::End(); std::exit(1); }
        const auto* c = static_cast<const float*>(bufC.MappedData());
        return std::vector<float>(c, c + kRows * 16);
    };
    // 4. The check: numbers, not only the picture.
    bool pass = true;
    auto check = [&](const char* name, const std::vector<float>& C) {
        double worst = 0; uint32_t layoutWrong = 0;
        for (uint32_t r = 0; r < kRows; ++r) for (int c = 0; c < 16; ++c) {
            worst = std::max(worst, std::fabs(double(C[r * 16 + c]) - cpu[r * 16 + c]));
            if (c >= 4 && C[r * 16 + c] != FromHalf(A[r * 16 + (c - 4)])) ++layoutWrong; }
        const bool ok = worst <= 1e-5 && layoutWrong == 0;
        FRG::Core::LogInfo() << LogCategory() << name << ": largest difference from the CPU " << float(worst) << "; layout columns wrong in " << layoutWrong
                       << " of " << kRows * 12 << (ok ? " - PASS" : " - FAIL") << FRG::Core::End();
        pass &= ok;
    };
    const std::vector<float> portable = run(false);
    check("portable path", portable);
    std::optional<std::vector<float>> cooperative;
    if (coop) { cooperative = run(true); check("cooperative path", *cooperative); }
    if (!pass) { FRG::Core::LogError() << LogCategory() << "the numbers are wrong: see above" << FRG::Core::End(); return 1; }

    // The picture: blur, 0.5 + x gradient, 0.5 + y gradient, sharpen, 64 columns each, from the cooperative result if it ran.
    const std::vector<float>& C = cooperative ? *cooperative : portable;
    std::vector<uint8_t> px(256 * 128 * 4, 255);
    for (uint32_t y = 0; y < kH; ++y) for (uint32_t x = 0; x < 256; ++x) {
        const uint32_t band = x / 64, row = y * kW + x % 64; const float v = C[row * 16 + band] + (band == 1 || band == 2 ? 0.5f : 0.0f);
        const uint8_t g = uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); for (int ch = 0; ch < 3; ++ch) px[(y * 256 + x) * 4 + ch] = g; }
    if (!frgapp::WritePng(out, px, 256, 128)) { FRG::Core::LogError() << LogCategory() << "could not write the image" << FRG::Core::End(); return 1; }
    return 0;
}
//@@ end
