// Practice.cpp - a scene with a mistake in it, for finding with a frame debugger.
//
//   practice --bug N --out frame.png      render with mistake N (0: none), write the picture
//
// Two textured cubes on a floor, lit from above: one draw call each, one small frame. Each --bug plants a
// mistake that the Vulkan validation layer does NOT report - every one is legal Vulkan that draws the wrong
// picture. That is the case a frame debugger is for. Launch this from RenderDoc (File > Launch Application,
// with the arguments above) and it captures its own frame: there is no window, so the program marks the frame
// itself through RenderDoc's in-app API.
//
// Everything is in this one file on purpose, and the mistakes are in it too. Reading the code to find one is
// the "I give up" button: the exercise is to find it from the capture.
//
// Standalone: plain Vulkan, no FRG - it works at any point in the course. Built by build.bat.
#include <vulkan/vulkan.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#define NOMINMAX                  // windows.h would otherwise make min and max macros, and std::min would not compile
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#include "renderdoc_app.h"
#include "scene_frag.spv.h"
#include "scene_vert.spv.h"

namespace
{
constexpr uint32_t kWidth = 480, kHeight = 320;
constexpr VkFormat kColour = VK_FORMAT_R8G8B8A8_UNORM, kDepth = VK_FORMAT_D32_SFLOAT;

#define CHECK(call)                                                                                   \
    do {                                                                                              \
        if (const VkResult r_ = (call); r_ != VK_SUCCESS) {                                           \
            std::fprintf(stderr, "%s failed: VkResult %d (line %d)\n", #call, int(r_), __LINE__);    \
            std::exit(1);                                                                             \
        }                                                                                             \
    } while (false)

// ---- small maths: column-major 4x4, as GLSL reads it -------------------------------------------------------
using Mat4 = std::array<float, 16>;
Mat4 Multiply(const Mat4& a, const Mat4& b)
{
    Mat4 r{};
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k) r[c * 4 + row] += a[k * 4 + row] * b[c * 4 + k];
    return r;
}
Mat4 Transposed(const Mat4& m)
{
    Mat4 r{};
    for (int c = 0; c < 4; ++c) for (int row = 0; row < 4; ++row) r[c * 4 + row] = m[row * 4 + c];
    return r;
}
Mat4 Model(float x, float y, float z, float scale, float yawDegrees)
{
    const float a = yawDegrees * 3.14159265f / 180.0f, c = std::cos(a) * scale, s = std::sin(a) * scale;
    return {c, 0, -s, 0,  0, scale, 0, 0,  s, 0, c, 0,  x, y, z, 1};
}
Mat4 ViewProjection()
{
    // Looking from (0, 2.4, 5.6) at (0, 0.5, 0); Vulkan's clip space has y pointing down, so y is flipped.
    const float ex = 0, ey = 2.4f, ez = 5.6f, tx = 0, ty = 0.5f, tz = 0;
    float fx = tx - ex, fy = ty - ey, fz = tz - ez;
    const float fl = std::sqrt(fx * fx + fy * fy + fz * fz); fx /= fl; fy /= fl; fz /= fl;
    float sx = fy * 0 - fz * 1, sy = fz * 0 - fx * 0, sz = fx * 1 - fy * 0;           // f x up(0,1,0)
    const float sl = std::sqrt(sx * sx + sy * sy + sz * sz); sx /= sl; sy /= sl; sz /= sl;
    const float ux = sy * fz - sz * fy, uy = sz * fx - sx * fz, uz = sx * fy - sy * fx;
    const Mat4 view{sx, ux, -fx, 0,  sy, uy, -fy, 0,  sz, uz, -fz, 0,
                    -(sx * ex + sy * ey + sz * ez), -(ux * ex + uy * ey + uz * ez), (fx * ex + fy * ey + fz * ez), 1};
    const float fov = 50.0f * 3.14159265f / 180.0f, aspect = float(kWidth) / float(kHeight), n = 0.1f, f = 50.0f;
    const float t = 1.0f / std::tan(fov / 2);
    const Mat4 projection{t / aspect, 0, 0, 0,  0, -t, 0, 0,  0, 0, f / (n - f), -1,  0, 0, n * f / (n - f), 0};
    return Multiply(projection, view);
}

// ---- the scene's geometry -----------------------------------------------------------------------------------
struct Vertex { float position[3]; float normal[3]; float uv[2]; };

void AddQuad(std::vector<Vertex>& v, std::vector<uint32_t>& i, const float n[3], const float corners[4][3], float uvScale)
{
    const uint32_t base = uint32_t(v.size());
    const float uv[4][2] = {{0, 0}, {uvScale, 0}, {uvScale, uvScale}, {0, uvScale}};
    for (int k = 0; k < 4; ++k)
        v.push_back({{corners[k][0], corners[k][1], corners[k][2]}, {n[0], n[1], n[2]}, {uv[k][0], uv[k][1]}});
    for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) i.push_back(base + k);
}

void BuildScene(std::vector<Vertex>& v, std::vector<uint32_t>& i)
{
    // A unit cube, counter-clockwise seen from outside: indices 0..35.
    const float faces[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, -1}, {0, 0, 1}};   // +z, facing the camera, last
    for (const auto& n : faces) {
        const float ax[3] = {n[1] != 0 ? 1.0f : 0.0f, n[1] == 0 ? 1.0f : 0.0f, 0};           // a direction along the face
        float bx[3] = {n[1] * ax[2] - n[2] * ax[1], n[2] * ax[0] - n[0] * ax[2], n[0] * ax[1] - n[1] * ax[0]};
        float c[4][3];
        const float su[4] = {-1, -1, 1, 1}, sv[4] = {-1, 1, 1, -1};              // counter-clockwise seen from outside
        for (int k = 0; k < 4; ++k)
            for (int d = 0; d < 3; ++d) c[k][d] = 0.5f * n[d] + 0.5f * su[k] * bx[d] + 0.5f * sv[k] * ax[d];
        AddQuad(v, i, n, c, 1.0f);
    }
    // The floor: indices 36..41.
    const float up[3] = {0, 1, 0};
    const float floorCorners[4][3] = {{-4, 0, 4}, {4, 0, 4}, {4, 0, -4}, {-4, 0, -4}};
    AddQuad(v, i, up, floorCorners, 4.0f);
}

// ---- textures ---------------------------------------------------------------------------------------------------
std::vector<uint8_t> MakeTexture(int kind)
{
    std::vector<uint8_t> p(64 * 64 * 4);
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            uint8_t* o = &p[(y * 64 + x) * 4];
            bool on = false; uint8_t r = 0, g = 0, b = 0;
            if (kind == 0) { on = ((x / 16) + (y / 16)) % 2 == 0; r = on ? 240 : 250; g = on ? 130 : 240; b = on ? 30 : 225; }   // orange checks
            if (kind == 1) { on = (x / 8) % 2 == 0; r = on ? 40 : 230; g = on ? 110 : 235; b = on ? 220 : 245; }               // blue stripes
            if (kind == 2) { on = x % 32 < 2 || y % 32 < 2; r = g = b = on ? 90 : 170; }                                       // grey grid
            o[0] = r; o[1] = g; o[2] = b; o[3] = 255;
        }
    return p;
}

// ---- a PNG writer: stored deflate blocks, no compression, no dependencies --------------------------------------
uint32_t Crc(const uint8_t* d, size_t n, uint32_t c = 0xffffffffu)
{
    for (size_t i = 0; i < n; ++i) { c ^= d[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u))); }
    return c;
}
void WritePng(const std::string& path, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h)
{
    std::vector<uint8_t> raw;
    for (uint32_t y = 0; y < h; ++y) { raw.push_back(0); raw.insert(raw.end(), &rgba[y * w * 4], &rgba[y * w * 4] + w * 4); }
    std::vector<uint8_t> z{0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
    for (size_t at = 0; at < raw.size();) {
        const size_t n = std::min<size_t>(65535, raw.size() - at);
        z.push_back(at + n == raw.size() ? 1 : 0);
        z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8)); z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n;
    }
    const uint32_t adler = (b << 16) | a;
    for (int s = 24; s >= 0; s -= 8) z.push_back(uint8_t(adler >> s));
    std::ofstream out(path, std::ios::binary);
    const auto be = [&](uint32_t v) { const uint8_t q[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; out.write((const char*)q, 4); };
    const auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
        be(uint32_t(data.size())); out.write(type, 4); out.write((const char*)data.data(), std::streamsize(data.size()));
        uint32_t c = Crc((const uint8_t*)type, 4); c = Crc(data.data(), data.size(), c); be(c ^ 0xffffffffu);
    };
    out.write("\x89PNG\r\n\x1a\n", 8);
    std::vector<uint8_t> ihdr{uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w), uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 6, 0, 0, 0};
    chunk("IHDR", ihdr); chunk("IDAT", z); chunk("IEND", {});
}

// ---- RenderDoc: when this program was launched from it, capture the frame ------------------------------------
RENDERDOC_API_1_1_2* RenderDoc()
{
    pRENDERDOC_GetAPI getApi = nullptr;
#if defined(_WIN32)
    if (HMODULE m = GetModuleHandleA("renderdoc.dll")) getApi = (pRENDERDOC_GetAPI)GetProcAddress(m, "RENDERDOC_GetAPI");
#else
    if (void* m = dlopen("librenderdoc.so", RTLD_NOW | RTLD_NOLOAD)) getApi = (pRENDERDOC_GetAPI)dlsym(m, "RENDERDOC_GetAPI");
#endif
    RENDERDOC_API_1_1_2* api = nullptr;
    if (getApi && getApi(eRENDERDOC_API_Version_1_1_2, (void**)&api) == 1) return api;
    return nullptr;
}

// ---- --validate: every validation message printed, and counted ----------------------------------------------
uint32_t g_validationMessages = 0;
VKAPI_ATTR VkBool32 VKAPI_CALL OnValidation(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                            const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    ++g_validationMessages;
    std::printf("validation: %s\n", data->pMessage);
    return VK_FALSE;
}

// ---- Vulkan helpers ---------------------------------------------------------------------------------------------
struct Gpu
{
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    uint32_t family{0};
    PFN_vkSetDebugUtilsObjectNameEXT setName{};
    void Name(VkObjectType type, uint64_t handle, const char* name) const
    {
        if (!setName) return;
        VkDebugUtilsObjectNameInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
        info.objectType = type; info.objectHandle = handle; info.pObjectName = name;
        setName(device, &info);
    }
    uint32_t MemoryType(uint32_t bits, VkMemoryPropertyFlags want) const
    {
        VkPhysicalDeviceMemoryProperties p; vkGetPhysicalDeviceMemoryProperties(physical, &p);
        for (uint32_t i = 0; i < p.memoryTypeCount; ++i)
            if ((bits & (1u << i)) && (p.memoryTypes[i].propertyFlags & want) == want) return i;
        std::fprintf(stderr, "no suitable memory type\n"); std::exit(1);
    }
};

struct Buffer { VkBuffer buffer{}; VkDeviceMemory memory{}; void* mapped{}; };
Buffer MakeBuffer(const Gpu& g, VkDeviceSize size, VkBufferUsageFlags usage, const char* name)
{
    Buffer b;
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size; info.usage = usage;
    CHECK(vkCreateBuffer(g.device, &info, nullptr, &b.buffer));
    VkMemoryRequirements req; vkGetBufferMemoryRequirements(g.device, b.buffer, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = g.MemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    CHECK(vkAllocateMemory(g.device, &alloc, nullptr, &b.memory));
    CHECK(vkBindBufferMemory(g.device, b.buffer, b.memory, 0));
    CHECK(vkMapMemory(g.device, b.memory, 0, VK_WHOLE_SIZE, 0, &b.mapped));
    g.Name(VK_OBJECT_TYPE_BUFFER, uint64_t(b.buffer), name);
    return b;
}

struct Image { VkImage image{}; VkDeviceMemory memory{}; VkImageView view{}; };
Image MakeImage(const Gpu& g, uint32_t w, uint32_t h, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect, const char* name)
{
    Image im;
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D; info.format = format; info.extent = {w, h, 1};
    info.mipLevels = 1; info.arrayLayers = 1; info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL; info.usage = usage; info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    CHECK(vkCreateImage(g.device, &info, nullptr, &im.image));
    VkMemoryRequirements req; vkGetImageMemoryRequirements(g.device, im.image, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size; alloc.memoryTypeIndex = g.MemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    CHECK(vkAllocateMemory(g.device, &alloc, nullptr, &im.memory));
    CHECK(vkBindImageMemory(g.device, im.image, im.memory, 0));
    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = im.image; view.viewType = VK_IMAGE_VIEW_TYPE_2D; view.format = format;
    view.subresourceRange = {aspect, 0, 1, 0, 1};
    CHECK(vkCreateImageView(g.device, &view, nullptr, &im.view));
    g.Name(VK_OBJECT_TYPE_IMAGE, uint64_t(im.image), name);
    return im;
}

void Barrier(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to,
             VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage; b.srcAccessMask = srcAccess; b.dstStageMask = dstStage; b.dstAccessMask = dstAccess;
    b.oldLayout = from; b.newLayout = to; b.image = image; b.subresourceRange = {aspect, 0, 1, 0, 1};
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cmd, &d);
}

VkShaderModule Module(const Gpu& g, const uint32_t* code, size_t bytes, const char* name)
{
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = bytes; info.pCode = code;
    VkShaderModule m; CHECK(vkCreateShaderModule(g.device, &info, nullptr, &m));
    g.Name(VK_OBJECT_TYPE_SHADER_MODULE, uint64_t(m), name);
    return m;
}
}   // namespace

int main(int argc, char** argv)
{
    int bug = 0; std::string out = "frame.png"; bool validate = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--bug" && i + 1 < argc) bug = std::atoi(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out = argv[++i];
        else if (a == "--validate") validate = true;
        else { std::printf("usage: practice [--bug 0-8] [--out frame.png] [--validate]\n"); return 2; }
    }
    if (bug < 0 || bug > 8) { std::printf("--bug takes 0 (no mistake) to 8\n"); return 2; }

    // ---- instance and device ----
    std::vector<const char*> layers, instanceExtensions;
    uint32_t count = 0; vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count); vkEnumerateInstanceExtensionProperties(nullptr, &count, available.data());
    for (const auto& e : available) if (std::strcmp(e.extensionName, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0) instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    if (validate) layers.push_back("VK_LAYER_KHRONOS_validation");
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "frame-debugger practice"; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    ici.enabledLayerCount = uint32_t(layers.size()); ici.ppEnabledLayerNames = layers.data();
    ici.enabledExtensionCount = uint32_t(instanceExtensions.size()); ici.ppEnabledExtensionNames = instanceExtensions.data();
    VkInstance instance; CHECK(vkCreateInstance(&ici, nullptr, &instance));
    if (validate) {
        // Without a messenger of its own, a validation layer may say nothing at all - and "no messages" would mean nothing.
        auto create = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
        if (instanceExtensions.empty() || !create) { std::fprintf(stderr, "--validate needs VK_EXT_debug_utils\n"); return 1; }
        VkDebugUtilsMessengerCreateInfoEXT m{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        m.pfnUserCallback = OnValidation;
        VkDebugUtilsMessengerEXT messenger; CHECK(create(instance, &m, nullptr, &messenger));
    }

    Gpu g;
    count = 0; vkEnumeratePhysicalDevices(instance, &count, nullptr);
    std::vector<VkPhysicalDevice> devices(count); vkEnumeratePhysicalDevices(instance, &count, devices.data());
    if (devices.empty()) { std::fprintf(stderr, "no Vulkan device\n"); return 1; }
    g.physical = devices[0];
    for (VkPhysicalDevice d : devices) {                          // a real GPU if there is one
        VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(d, &p);
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU || p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) { g.physical = d; break; }
    }
    count = 0; vkGetPhysicalDeviceQueueFamilyProperties(g.physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count); vkGetPhysicalDeviceQueueFamilyProperties(g.physical, &count, families.data());
    for (uint32_t i = 0; i < count; ++i) if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { g.family = i; break; }
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = g.family; qci.queueCount = 1; qci.pQueuePriorities = &priority;
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    v13.dynamicRendering = VK_TRUE; v13.synchronization2 = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &v13; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    CHECK(vkCreateDevice(g.physical, &dci, nullptr, &g.device));
    vkGetDeviceQueue(g.device, g.family, 0, &g.queue);
    if (!instanceExtensions.empty()) g.setName = (PFN_vkSetDebugUtilsObjectNameEXT)vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectNameEXT");

    RENDERDOC_API_1_1_2* renderDoc = RenderDoc();
    if (renderDoc) {
        std::printf("RenderDoc is attached: this frame will be captured.\n");
        renderDoc->StartFrameCapture(RENDERDOC_DEVICEPOINTER_FROM_VKINSTANCE(instance), nullptr);
    }

    // ---- the scene's data ----
    std::vector<Vertex> vertices; std::vector<uint32_t> indices;
    BuildScene(vertices, indices);
    Buffer vertexBuffer = MakeBuffer(g, sizeof(Vertex) * vertices.size(), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "scene vertices");
    Buffer indexBuffer = MakeBuffer(g, sizeof(uint32_t) * indices.size(), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "scene indices");
    std::memcpy(vertexBuffer.mapped, vertices.data(), sizeof(Vertex) * vertices.size());
    std::memcpy(indexBuffer.mapped, indices.data(), sizeof(uint32_t) * indices.size());

    struct CameraBlock { Mat4 viewProjection; float lightDirection[4]; } camera{};
    camera.viewProjection = ViewProjection();
    if (bug == 5) camera.viewProjection = Transposed(camera.viewProjection);
    const float l[3] = {-0.45f, -1.0f, -0.35f}; const float ll = std::sqrt(l[0] * l[0] + l[1] * l[1] + l[2] * l[2]);
    camera.lightDirection[0] = l[0] / ll; camera.lightDirection[1] = l[1] / ll; camera.lightDirection[2] = l[2] / ll;
    Buffer cameraBuffer = MakeBuffer(g, sizeof(CameraBlock), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "camera");
    std::memcpy(cameraBuffer.mapped, &camera, sizeof camera);

    const char* textureNames[3] = {"orange checks", "blue stripes", "grey grid"};
    std::array<Image, 3> textures;
    std::array<Buffer, 3> staging;
    for (int t = 0; t < 3; ++t) {
        textures[t] = MakeImage(g, 64, 64, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, textureNames[t]);
        const auto pixels = MakeTexture(t);
        staging[t] = MakeBuffer(g, pixels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "texture upload");
        std::memcpy(staging[t].mapped, pixels.data(), pixels.size());
    }
    Image colour = MakeImage(g, kWidth, kHeight, kColour, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, "frame colour");
    Image depth = MakeImage(g, kWidth, kHeight, kDepth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, "frame depth");
    Buffer readback = MakeBuffer(g, kWidth * kHeight * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, "readback");

    VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sci.magFilter = sci.minFilter = VK_FILTER_LINEAR;
    sci.addressModeU = sci.addressModeV = sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    sci.maxLod = 1.0f;
    VkSampler sampler; CHECK(vkCreateSampler(g.device, &sci, nullptr, &sampler));

    // ---- descriptors: one set per object - its camera and its texture ----
    const VkDescriptorSetLayoutBinding bindings[2] = {
        {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo dsl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dsl.bindingCount = 2; dsl.pBindings = bindings;
    VkDescriptorSetLayout setLayout; CHECK(vkCreateDescriptorSetLayout(g.device, &dsl, nullptr, &setLayout));
    const VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 3; dpi.poolSizeCount = 2; dpi.pPoolSizes = sizes;
    VkDescriptorPool pool; CHECK(vkCreateDescriptorPool(g.device, &dpi, nullptr, &pool));
    const VkDescriptorSetLayout layouts[3] = {setLayout, setLayout, setLayout};
    VkDescriptorSetAllocateInfo dsa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dsa.descriptorPool = pool; dsa.descriptorSetCount = 3; dsa.pSetLayouts = layouts;
    std::array<VkDescriptorSet, 3> sets; CHECK(vkAllocateDescriptorSets(g.device, &dsa, sets.data()));
    const char* setNames[3] = {"front cube's set", "back cube's set", "floor's set"};
    for (int s = 0; s < 3; ++s) {
        int texture = s;                                           // the front cube's set holds the orange checks
        if (bug == 4 && s == 0) texture = 1;
        const VkDescriptorBufferInfo bi{cameraBuffer.buffer, 0, sizeof(CameraBlock)};
        const VkDescriptorImageInfo ii{sampler, textures[texture].view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w[2]{{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
        w[0].dstSet = sets[s]; w[0].dstBinding = 0; w[0].descriptorCount = 1; w[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[0].pBufferInfo = &bi;
        w[1].dstSet = sets[s]; w[1].dstBinding = 1; w[1].descriptorCount = 1; w[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[1].pImageInfo = &ii;
        vkUpdateDescriptorSets(g.device, 2, w, 0, nullptr);
        g.Name(VK_OBJECT_TYPE_DESCRIPTOR_SET, uint64_t(sets[s]), setNames[s]);
    }

    // ---- the pipeline ----
    const VkPushConstantRange push{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(Mat4)};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1; pli.pSetLayouts = &setLayout; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &push;
    VkPipelineLayout pipelineLayout; CHECK(vkCreatePipelineLayout(g.device, &pli, nullptr, &pipelineLayout));

    const VkShaderModule vs = Module(g, scene_vert_spv, sizeof scene_vert_spv, "scene.vert");
    const VkShaderModule fs = Module(g, scene_frag_spv, sizeof scene_frag_spv, "scene.frag");
    VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vs; stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = fs; stages[1].pName = "main";

    const VkVertexInputBindingDescription vertexBinding{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attributes[3] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)}};
    if (bug == 1) attributes[1].offset = offsetof(Vertex, position);
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &vertexBinding;
    vi.vertexAttributeDescriptionCount = 3; vi.pVertexAttributeDescriptions = attributes;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{0, 0, float(kWidth), float(kHeight), 0, 1};
    if (bug == 6) viewport.height = float(kHeight) / 2;
    const VkRect2D scissor{{0, 0}, {kWidth, kHeight}};
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = 1; vp.pViewports = &viewport; vp.scissorCount = 1; vp.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1.0f;
    rs.cullMode = VK_CULL_MODE_BACK_BIT;
    rs.frontFace = bug == 2 ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = bug == 3 ? VK_FALSE : VK_TRUE;
    ds.depthWriteEnable = VK_TRUE; ds.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (bug == 7) {
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; blend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; blend.colorBlendOp = VK_BLEND_OP_ADD;
        blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; blend.alphaBlendOp = VK_BLEND_OP_ADD;
    }
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1; cb.pAttachments = &blend;
    VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.colorAttachmentCount = 1; rendering.pColorAttachmentFormats = &kColour; rendering.depthAttachmentFormat = kDepth;
    VkGraphicsPipelineCreateInfo gpi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gpi.pNext = &rendering; gpi.stageCount = 2; gpi.pStages = stages; gpi.pVertexInputState = &vi; gpi.pInputAssemblyState = &ia;
    gpi.pViewportState = &vp; gpi.pRasterizationState = &rs; gpi.pMultisampleState = &ms; gpi.pDepthStencilState = &ds;
    gpi.pColorBlendState = &cb; gpi.layout = pipelineLayout;
    VkPipeline pipeline; CHECK(vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1, &gpi, nullptr, &pipeline));
    g.Name(VK_OBJECT_TYPE_PIPELINE, uint64_t(pipeline), "scene pipeline");

    // ---- record the frame ----
    VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    cpi.queueFamilyIndex = g.family;
    VkCommandPool commandPool; CHECK(vkCreateCommandPool(g.device, &cpi, nullptr, &commandPool));
    VkCommandBufferAllocateInfo cba{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cba.commandPool = commandPool; cba.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cba.commandBufferCount = 1;
    VkCommandBuffer cmd; CHECK(vkAllocateCommandBuffers(g.device, &cba, &cmd));
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    CHECK(vkBeginCommandBuffer(cmd, &begin));

    for (int t = 0; t < 3; ++t) {                                 // textures: upload, then ready to sample
        Barrier(cmd, textures[t].image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy copy{}; copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; copy.imageExtent = {64, 64, 1};
        vkCmdCopyBufferToImage(cmd, staging[t].buffer, textures[t].image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
        Barrier(cmd, textures[t].image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    Barrier(cmd, colour.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    Barrier(cmd, depth.image, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);

    VkRenderingAttachmentInfo colourAttachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colourAttachment.imageView = colour.view; colourAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colourAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; colourAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colourAttachment.clearValue.color = {{0.55f, 0.70f, 0.85f, 1.0f}};
    VkRenderingAttachmentInfo depthAttachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depthAttachment.imageView = depth.view; depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.clearValue.depthStencil = {1.0f, 0};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {kWidth, kHeight}}; ri.layerCount = 1;
    ri.colorAttachmentCount = 1; ri.pColorAttachments = &colourAttachment; ri.pDepthAttachment = &depthAttachment;
    vkCmdBeginRendering(cmd, &ri);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    const VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertexBuffer.buffer, &zero);
    vkCmdBindIndexBuffer(cmd, indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);

    struct Draw { Mat4 model; int set; uint32_t first, count; };
    const Draw draws[3] = {
        {Model(0, 0, 0, 1, 0), 2, 36, 6},                         // the floor
        {Model(-0.35f, 0.55f, 1.3f, 1.1f, 32), 0, 0, 36},         // the front cube: orange checks
        {Model(0.25f, 0.8f, -0.5f, 1.6f, -18), 1, 0, 36}};        // the back cube: blue stripes
    for (int d = 0; d < 3; ++d) {
        uint32_t indexCount = draws[d].count;
        if (bug == 8 && d == 1) indexCount = 30;
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &sets[draws[d].set], 0, nullptr);
        vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(Mat4), draws[d].model.data());
        vkCmdDrawIndexed(cmd, indexCount, 1, draws[d].first, 0, 0);
    }
    vkCmdEndRendering(cmd);

    Barrier(cmd, colour.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy back{}; back.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; back.imageExtent = {kWidth, kHeight, 1};
    vkCmdCopyImageToBuffer(cmd, colour.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1, &back);
    CHECK(vkEndCommandBuffer(cmd));

    VkCommandBufferSubmitInfo cbs{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; cbs.commandBuffer = cmd;
    VkSubmitInfo2 submit{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; submit.commandBufferInfoCount = 1; submit.pCommandBufferInfos = &cbs;
    CHECK(vkQueueSubmit2(g.queue, 1, &submit, VK_NULL_HANDLE));
    CHECK(vkQueueWaitIdle(g.queue));
    if (renderDoc) renderDoc->EndFrameCapture(RENDERDOC_DEVICEPOINTER_FROM_VKINSTANCE(instance), nullptr);

    std::vector<uint8_t> pixels(kWidth * kHeight * 4);
    std::memcpy(pixels.data(), readback.mapped, pixels.size());
    for (size_t i = 3; i < pixels.size(); i += 4) pixels[i] = 255;   // the picture, not the alpha the shader left behind
    WritePng(out, pixels, kWidth, kHeight);
    std::printf("wrote %s (%ux%u)%s\n", out.c_str(), kWidth, kHeight, bug ? "  - something in this frame is wrong" : "");
    if (validate) std::printf("validation: %u messages\n", g_validationMessages);

    vkDeviceWaitIdle(g.device);
    return 0;   // the process ending releases everything; a practice program need not tidy up
}
