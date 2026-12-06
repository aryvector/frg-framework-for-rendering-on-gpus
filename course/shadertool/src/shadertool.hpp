// shadertool.hpp
// =============================================================================
// A standalone Vulkan shader runner. This is a TOOL, not the library you are
// building in the engine track. You should not need to edit this file; it
// exists so you can run, watch, and capture shaders from day one.
//
// Deliberately separate from gpud/ so that a broken library never stops you
// from doing a shader lesson.
// =============================================================================
#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>

#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>
#ifdef _WIN32
#include <process.h>                       // _getpid
inline int process_id() { return ::_getpid(); }
#else
#include <unistd.h>
inline int process_id() { return static_cast<int>(::getpid()); }
#endif

namespace st {

// -----------------------------------------------------------------------------
// Push constants. This block is ALWAYS bound, in both quad and mesh mode.
// The layout is fixed at exactly 128 bytes, which is the minimum guaranteed
// push-constant size in Vulkan, so it works on every conformant device.
//
// Matching GLSL (see shaders/shadertool.glsl, injected automatically):
//
//   layout(push_constant) uniform PC {
//       mat4  u_mvp;
//       vec4  u_camera;      // xyz = camera world position
//       vec4  u_light;       // xyz = light world position
//       vec2  u_resolution;  // framebuffer size in pixels
//       vec2  u_mouse;       // cursor position in pixels, origin top-left
//       float u_time;        // seconds since start (pausable)
//       int   u_frame;       // frame counter
//   } pc;
// -----------------------------------------------------------------------------
struct PushConstants {
    float mvp[16];        // offset   0
    float camera[4];      // offset  64
    float light[4];       // offset  80
    float resolution[2];  // offset  96
    float mouse[2];       // offset 104
    float time;           // offset 112
    int32_t frame;        // offset 116
    float _pad[2];        // offset 120
};
static_assert(sizeof(PushConstants) == 128,
              "PushConstants must be exactly 128 bytes (Vulkan minimum guarantee)");

// -----------------------------------------------------------------------------
// Command-line options.
// -----------------------------------------------------------------------------
// SphereLow: few enough triangles that interpolated normals visibly shrink
// between vertices, as on real low-poly meshes. It exists so that a missing
// normalize(N) shows in the picture instead of hiding in a smooth sphere.
enum class Geometry { Quad, Sphere, Cube, Plane, SphereLow };

struct Options {
    std::string frag = "shader.frag";
    std::string vert;                  // empty = use the built-in default
    uint32_t    width = 1280;
    uint32_t    height = 720;
    Geometry    geometry = Geometry::Quad;

    bool        headless = false;      // render offscreen, write PNG, exit
    uint32_t    frames = 1;            // how many frames to render in headless
    float       seconds = 0.0f;        // window mode: close after this long (0: when closed)
    float       fixed_time = 0.0f;     // u_time value used in headless
    std::string out = "out.png";

    bool        validate_only = false; // compile + spirv-val, then exit
    std::string check_spec;            // verify against a lesson specification
    bool        verbose = false;       // also list checks that passed
    bool        info = false;          // print device capabilities, then exit
    bool        dump_defaults = false; // write built-in shaders to disk, exit

    bool        validation = true;     // validation layers on by default
    bool        strict = false;        // exit non-zero if any validation error

    std::string texture;                   // image to sample, empty for none
    std::vector<std::string> cubemap;      // six faces: +X -X +Y -Y +Z -Z
    std::string compute;                   // .comp shader; runs instead of drawing
    bool        methods_only = false;      // check the SPIR-V, do not render
    // --- Part 4 -----------------------------------------------------------
    uint32_t    indirect_draws = 0;        // >0: issue this many via a GPU buffer
    uint32_t    indirect_gpu_count = 0;    // >0: GPU-side count, read by vkCmdDrawIndirectCount
    std::string indirect_table;            // file of draw commands, one per line
    std::string cull;                      // .comp that WRITES the indirect commands
    uint32_t    objects = 0;               // how many objects the cull shader considers
    bool        cull_instances = false;    // an instance list: compute binding 2, vertex set 0 binding 0
    std::string buffer;                    // bytes for a storage buffer at compute binding 1
    uint32_t    targets = 1;               // colour attachments; >1 gives MRT
    std::string mesh;                      // .mesh shader; replaces the vertex stage
    std::string task;                      // .task shader, optional, before it
    uint32_t    mesh_groups[3] = {1, 1, 1};  // workgroups for vkCmdDrawMeshTasksEXT
    std::vector<std::string> mesh_buffers;   // storage buffers for task/mesh, bindings 0..n-1
    std::string geometry_file;             // an indexed mesh for the classic pipeline
    bool        stats = false;             // count the pipeline's work and print it
    bool        bench = false;             // time each headless frame on the CPU's clock and print it
    float       light[3] = {3.0f, 4.0f, 2.0f};  // world-space light position (pc.li)
    // --- two passes: a first pass into intermediate targets, a second reading them
    std::string prepass;                   // fragment shader of the first pass
    std::string prepass_vert;              // its vertex shader; default: the geometry's
    std::vector<std::string> prepass_formats;  // one per intermediate target
    float       prepass_scale = 1.0f;      // intermediate size relative to the output
    bool        prepass_round_up = true;   // how a fractional size is rounded
    std::vector<std::string> resolve_buffers;  // storage buffers for the second pass
    std::string resolve_texture;           // a mipmapped texture for the second pass
    std::string compute_format = "rgba8";  // the compute output: rgba8 | r8ui
    std::string compute_input;             // an image the compute shader reads, at binding 1
    std::string check_image;               // a PNG to check against a spec
    std::string image_spec;                // the spec for --check-image
    uint32_t    dispatch_x = 0;            // workgroups; 0 means derive from size
    uint32_t    dispatch_y = 0;
    uint32_t    dispatch_z = 1;
    std::string texture_filter = "linear";  // linear | nearest
    bool        texture_mips = true;        // build a mip chain
    // How the texture's sampler treats coordinates outside [0, 1], per axis (Lesson 27):
    // repeat | mirror | clamp | border | mirrorclamp. border is opaque black.
    std::string address_u = "repeat";
    std::string address_v = "repeat";
    // One filter each, overriding texture_filter when set (Lesson 28): linear | nearest.
    std::string texture_mag, texture_min, texture_mip;
    float texture_anisotropy = 1.0f;       // above 1: anisotropic filtering, needs samplerAnisotropy
    bool        subgroups = false;         // for the subgroup lesson
    bool        viewport_arrays = false;   // for the viewport-array lesson
    bool        multiview = false;
    uint32_t    viewport_count = 1;        // >1 splits the window horizontally
};

// -----------------------------------------------------------------------------
// Vulkan objects, grouped. Explicit destroy() with documented ordering rather
// than per-object RAII: this is a tool with one instance of everything, and a
// single readable teardown is clearer here than eight wrapper types.
//
// (The engine track does it the other way, with real RAII. That contrast is
// intentional: you will get to compare them.)
// -----------------------------------------------------------------------------
struct Context {
    VkInstance       instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debug = VK_NULL_HANDLE;
    VkSurfaceKHR     surface = VK_NULL_HANDLE;      // null in headless mode
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice         device = VK_NULL_HANDLE;
    VkQueue          queue = VK_NULL_HANDLE;
    uint32_t         queue_family = 0;

    VkPhysicalDeviceProperties         props{};
    VkPhysicalDeviceMemoryProperties   mem_props{};
    VkPhysicalDeviceSubgroupProperties subgroup_props{};

    void destroy();

    uint32_t find_memory_type(uint32_t type_bits, VkMemoryPropertyFlags want) const;
};

// A colour target plus optional depth. Used for both the offscreen (headless)
// path and, in window mode, as the depth buffer alongside swapchain images.
struct RenderTarget {
    VkImage        color = VK_NULL_HANDLE;
    VkDeviceMemory color_mem = VK_NULL_HANDLE;
    VkImageView    color_view = VK_NULL_HANDLE;
    VkFormat       color_format = VK_FORMAT_R8G8B8A8_UNORM;

    VkImage        depth = VK_NULL_HANDLE;
    VkDeviceMemory depth_mem = VK_NULL_HANDLE;
    VkImageView    depth_view = VK_NULL_HANDLE;
    VkFormat       depth_format = VK_FORMAT_D32_SFLOAT;

    // Attachments 1..n-1 when --targets is above one. Attachment 0 stays in
    // the fields above so every existing path is untouched.
    std::vector<VkImage>        extra_color;
    std::vector<VkDeviceMemory> extra_mem;
    std::vector<VkImageView>    extra_views;

    VkExtent2D     extent{};

    void destroy(VkDevice dev);
};

struct Swapchain {
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat       format = VK_FORMAT_UNDEFINED;
    // Attachments 1..n-1 when --targets is above one. Attachment 0 stays in
    // the fields above so every existing path is untouched.
    std::vector<VkImage>        extra_color;
    std::vector<VkDeviceMemory> extra_mem;
    std::vector<VkImageView>    extra_views;

    VkExtent2D     extent{};
    std::vector<VkImage>     images;
    std::vector<VkImageView> views;

    // Depth is shared across swapchain images (we never read it across frames).
    VkImage        depth = VK_NULL_HANDLE;
    VkDeviceMemory depth_mem = VK_NULL_HANDLE;
    VkImageView    depth_view = VK_NULL_HANDLE;
    VkFormat       depth_format = VK_FORMAT_D32_SFLOAT;

    void destroy(VkDevice dev);
};

// Vertex format used by the built-in meshes. Matches the default mesh vertex
// shader's input locations.
struct Vertex {
    float pos[3];
    float normal[3];
    float uv[2];
};

/// @brief A sampled texture: image, memory, view and sampler together.
struct Texture {
    VkImage        image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView    view = VK_NULL_HANDLE;
    VkSampler      sampler = VK_NULL_HANDLE;
    uint32_t       width = 0;
    uint32_t       height = 0;
    uint32_t       mipLevels = 1;
    bool           valid = false;

    void destroy(VkDevice dev);
};

/// @brief Descriptor machinery for binding one texture at set 0, binding 0.
struct TextureBinding {
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    VkDescriptorPool      pool = VK_NULL_HANDLE;
    VkDescriptorSet       set = VK_NULL_HANDLE;

    void destroy(VkDevice dev);
};

struct Mesh {
    VkBuffer       vbo = VK_NULL_HANDLE;
    VkDeviceMemory vbo_mem = VK_NULL_HANDLE;
    VkBuffer       ibo = VK_NULL_HANDLE;
    VkDeviceMemory ibo_mem = VK_NULL_HANDLE;
    uint32_t       index_count = 0;
    bool           uses_vertex_input = false;  // false for the fullscreen quad

    void destroy(VkDevice dev);
};

// Result of compiling a GLSL file. On failure, `log` carries glslang's message
// with line numbers so the runner can print it and keep the previous pipeline.
struct CompileResult {
    bool        ok = false;
    std::string log;
    std::vector<uint32_t> spirv;
};

// -----------------------------------------------------------------------------
// Free functions implemented in shadertool.cpp
// -----------------------------------------------------------------------------

// Throws std::runtime_error with the VkResult name if r is not VK_SUCCESS.
void check(VkResult r, const char* what);
const char* result_name(VkResult r);

// Runs glslangValidator on `source_path` for `stage` ("vert"/"frag"), targeting
// Vulkan 1.3. Returns SPIR-V words on success, or the compiler log on failure.
CompileResult compile_glsl(const std::string& source_path, const char* stage);

// Runs spirv-val over the module. Returns empty string if valid.
std::string validate_spirv(const std::vector<uint32_t>& spirv);

/// @brief Loads a PNG or JPEG, uploads it, and builds a sampler for it.
/// @param filter  "linear" or "nearest".
/// @param mips    Generate and use a full mip chain.
/**
 * @brief   Loads six faces into a cube-compatible image.
 * @param   paths  Exactly six files, in Vulkan's face order:
 *                 +X, -X, +Y, -Y, +Z, -Z. All must share a size.
 * @details A cubemap is one image with six array layers and the CUBE_COMPATIBLE
 *          flag, viewed as VK_IMAGE_VIEW_TYPE_CUBE. The faces are not separate
 *          images, which is why one staging buffer holds all six.
 */
Texture load_cubemap(const Context& ctx, const std::vector<std::string>& paths,
                     bool linearFilter);

/// How the texture is sampled (Lessons 27 to 29). filter sets the magnification, minification and mipmap filters at once;
/// mag, min and mip, when not empty, override one each. Address modes per axis: repeat, mirror, clamp, border (opaque
/// black) or mirrorclamp. Anisotropy above 1 needs the samplerAnisotropy feature and at most maxSamplerAnisotropy.
struct TextureSampling {
    std::string filter = "linear";
    std::string mag, min, mip;
    std::string addressU = "repeat";
    std::string addressV = "repeat";
    float anisotropy = 1.0f;
};

Texture load_texture(const Context& ctx, const std::string& path, const TextureSampling& sampling, bool mips);

/// The same, sampled with @p filter on every filter and repeat on every axis.
Texture load_texture(const Context& ctx, const std::string& path, const std::string& filter, bool mips);

/// @brief The sampler address mode a name stands for: repeat, mirror, clamp, border or mirrorclamp.
///        Any other name throws, naming the five.
VkSamplerAddressMode address_mode_from_name(const std::string& name);

/// @brief The filter a name stands for: linear or nearest. Any other name throws, naming the two.
VkFilter filter_from_name(const std::string& name);

/// @brief Creates the descriptor set that binds @p tex at set 0, binding 0.
TextureBinding bind_texture(const Context& ctx, const Texture& tex);

Mesh make_quad(const Context& ctx);
Mesh make_sphere(const Context& ctx, uint32_t rings = 48, uint32_t sectors = 96);
Mesh make_cube(const Context& ctx);
Mesh make_mesh_from_file(const Context& ctx, const std::string& path);
Mesh make_plane(const Context& ctx);

// Built-in shader sources (GLSL 450, Vulkan 1.3).
const char* default_quad_vert();
/// @brief Quad vertex shader that routes each instance to its own viewport.
const char* default_quad_vert_viewports();
const char* default_mesh_vert();
const char* default_frag();
const char* shared_glsl_header();

} // namespace st
