// main.cpp — shadertool entry point.
//
//   shadertool lesson01.frag                    # window, fullscreen quad
//   shadertool lighting.frag --geometry sphere  # window, lit sphere
//   shadertool a.frag --headless --out a.png    # offscreen capture, no window
//   shadertool a.frag --validate                # compile + spirv-val, exit
//   shadertool --info                           # device capabilities
//
// Keys in window mode:  R reload   S screenshot   Space pause   ESC quit
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../third_party/stb_image_write.h"
#include "../../tools/course/Progress.hpp"   // records a shader lesson's result for the course pages
#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"

#include "ShaderCheck.hpp"

#include "shadertool.hpp"

#include <cstdlib>
#include <stdexcept>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <vector>
#include <string>

#if defined(_WIN32)
// kernel32's SetConsoleOutputCP, declared here rather than through <windows.h> and its macros.
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int codePage);
#endif

using namespace st;

// =============================================================================
// Tiny matrix helpers (column-major, matching GLSL mat4 memory layout)
// =============================================================================
struct Mat4 { float m[16]{}; };

// The texture's sampler, from the options (Lessons 27 to 29).
static TextureSampling texture_sampling(const Options& o) {
    TextureSampling t;
    t.filter = o.texture_filter;
    t.mag = o.texture_mag; t.min = o.texture_min; t.mip = o.texture_mip;
    t.addressU = o.address_u; t.addressV = o.address_v;
    t.anisotropy = o.texture_anisotropy;
    return t;
}

static Mat4 mat4_identity() {
    Mat4 r; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f; return r;
}

static Mat4 mat4_mul(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row) {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
            r.m[c * 4 + row] = s;
        }
    return r;
}

// Right-handed perspective producing Vulkan's [0,1] depth range.
// m[5] is negated so +Y is up on screen despite Vulkan's Y-down NDC.
static Mat4 mat4_perspective(float fovy_rad, float aspect, float znear, float zfar) {
    Mat4 r;
    const float f = 1.0f / std::tan(fovy_rad * 0.5f);
    r.m[0]  = f / aspect;
    r.m[5]  = -f;
    r.m[10] = zfar / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (znear * zfar) / (znear - zfar);
    return r;
}

static void vec3_sub(const float a[3], const float b[3], float o[3]) {
    o[0]=a[0]-b[0]; o[1]=a[1]-b[1]; o[2]=a[2]-b[2];
}
static void vec3_cross(const float a[3], const float b[3], float o[3]) {
    o[0]=a[1]*b[2]-a[2]*b[1]; o[1]=a[2]*b[0]-a[0]*b[2]; o[2]=a[0]*b[1]-a[1]*b[0];
}
static void vec3_norm(float v[3]) {
    const float l = std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if (l > 0.0f) { v[0]/=l; v[1]/=l; v[2]/=l; }
}
static float vec3_dot(const float a[3], const float b[3]) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

static Mat4 mat4_look_at(const float eye[3], const float center[3], const float up[3]) {
    float f[3], s[3], u[3];
    vec3_sub(center, eye, f); vec3_norm(f);
    vec3_cross(f, up, s);     vec3_norm(s);
    vec3_cross(s, f, u);
    Mat4 r = mat4_identity();
    r.m[0]=s[0]; r.m[4]=s[1]; r.m[8]=s[2];
    r.m[1]=u[0]; r.m[5]=u[1]; r.m[9]=u[2];
    r.m[2]=-f[0]; r.m[6]=-f[1]; r.m[10]=-f[2];
    r.m[12]=-vec3_dot(s,eye); r.m[13]=-vec3_dot(u,eye); r.m[14]=vec3_dot(f,eye);
    return r;
}

// =============================================================================
// Validation messaging
// =============================================================================
static uint32_t g_validation_errors = 0;

// --samples N: multisampling for the single-pass render. The colour attachment
// and depth are N-sample; the colour is resolved (averaged) into the ordinary
// single-sample target, which is what gets written out.
static VkSampleCountFlagBits g_samples = VK_SAMPLE_COUNT_1_BIT;
static VkImageView           g_resolveView = VK_NULL_HANDLE;

// --spec-const id=value, repeatable: specialization constants for the fragment
// stage, each a 32-bit value (VkBool32 for a bool constant: 0 or 1).
static std::vector<VkSpecializationMapEntry> g_specEntries;
static std::vector<uint32_t>                 g_specData;
static VkSpecializationInfo                  g_specInfo{};

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_cb(
        VkDebugUtilsMessageSeverityFlagBitsEXT severity,
        VkDebugUtilsMessageTypeFlagsEXT,
        const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        ++g_validation_errors;
        std::fprintf(stderr, "[vulkan:error] %s\n", data->pMessage);
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        std::fprintf(stderr, "[vulkan:warn ] %s\n", data->pMessage);
    }
    return VK_FALSE;
}

// =============================================================================
// CLI
// =============================================================================
static void print_usage() {
    std::printf(
      "shadertool - run, watch and capture Vulkan shaders\n\n"
      "usage: shadertool <fragment.frag> [options]\n\n"
      "  --file <file>          fragment shader to run (same as first argument)\n"
      "  --vert <file>          custom vertex shader (default: built-in)\n"
      "  --geometry <g>         quad | sphere | sphere-low | cube | plane\n"
      "                         (default quad). sphere-low: 6 rings and 12\n"
      "                         sectors, for Lesson 09's lighting checks\n"
      "  --size <W> <H>         framebuffer size (default 1280 720)\n"
      "  --headless             render offscreen and write a PNG, no window\n"
      "  --frames <n>           frames to render, then exit. Works windowed\n"
      "                         too, which is what makes the windowed path\n"
      "                         testable without someone closing the window.\n"
      "  --seconds <s>          window mode: close after s seconds, however\n"
      "                         fast the device draws\n"
      "  --time <seconds>       u_time value used in headless mode\n"
      "  --out <file.png>       headless/screenshot output path\n"
      "  --validate             compile + spirv-val the shaders, then exit\n"
      "  --indirect <n>         issue n draws from a GPU buffer the shader can\n"
      "                         see and modify, rather than from the CPU\n"
      "  --indirect-table <f>   draw commands from a file, one per line:\n"
      "                         vertexCount instanceCount firstVertex firstInstance\n"
      "                         Each can differ, which is what multi-draw is for\n"
      "  --buffer <file.bin>    with --compute: a storage buffer at binding 1,\n"
      "                         filled with the file's bytes exactly as they are.\n"
      "                         Layout is the file's business — which is the point\n"
      "  --cull <file.comp>     a compute pass that WRITES the indirect commands\n"
      "                         and the draw count, before the draw reads them.\n"
      "                         binding 0: commands, binding 1: count (uint)\n"
      "  --cull-instances       with --cull: an instance list of --objects uints at\n"
      "                         compute binding 2, readable by the vertex shader at\n"
      "                         set 0, binding 0 — one instanced draw per mesh\n"
      "  --objects <n>          how many objects the cull pass considers; also the\n"
      "                         most draws the CPU submits room for\n"
      "  --indirect-count <n>   the CPU submits room for --indirect draws; the\n"
      "                         GPU-side count says how many actually happen.\n"
      "                         Uses vkCmdDrawIndirectCount\n"
      "  --targets <n>          n colour attachments. Writes out0.png, out1.png\n"
      "                         and so on, for visibility buffers and G-buffers\n"
      "  --mesh <file.mesh>     a mesh shader, replacing the vertex stage and\n"
      "                         input assembly. Fragment shader is still --file\n"
      "  --task <file.task>     a task shader in front of it, optional\n"
      "  --mesh-groups <x y z>  workgroups to launch; the default is 1 1 1\n"
      "  --geometry-file <f>    an indexed mesh for the classic pipeline, in the\n"
      "                         format Lessons 91 and 92 ship\n"
      "  --prepass <file.frag>  two passes: this shader draws the geometry into\n"
      "                         intermediate targets; the main shader then runs\n"
      "                         full-screen and samples them at set 0, bindings\n"
      "                         0, 1, 2 ... (nearest, clamped: use texelFetch)\n"
      "  --prepass-vert <f>     the first pass's vertex shader\n"
      "  --resolve-texture <f>  a mipmapped, linearly filtered texture for the second\n"
      "                         pass, at the binding after the resolve buffers\n"
      "  --resolve-buffer <f>   a storage buffer for the second pass, repeatable;\n"
      "                         bindings follow the sampled targets in set 0\n"
      "  --prepass-format <f>   one per target: rgba8 rgba16f r32f r32ui rg32ui\n"
      "  --prepass-scale <s>    intermediate size relative to the output (0.5 = half)\n"
      "  --prepass-round up|down  how a fractional size rounds (default up)\n"
      "  --light <x y z>        where the light is, in world space (default 3 4 2)\n"
      "  --spec-const <id=v>    a fragment-stage specialization constant, repeatable\n"
      "  --compute-format <f>   the compute output image: rgba8 (default) or r8ui\n"
      "  --compute-input <png>  an image the compute shader reads, as a sampler2D at binding 1\n"
      "  --samples <n>          multisampling, 1 or 4; the colour is resolved before writing\n"
      "  --bench                with --headless: time every frame, from submit to\n"
      "                         finished, and print the times. The first frame\n"
      "                         can include the driver compiling the shader\n"
      "  --stats                count the draw's work with a pipeline-statistics\n"
      "                         query and print it. Counts, not times: a count is\n"
      "                         the same on any machine that does the same work\n"
      "  --mesh-buffer <file>   a storage buffer for the task and mesh shaders,\n"
      "                         repeatable: bindings 0, 1, 2 ... in order.\n"
      "                         The file's bytes, exactly; no layout imposed\n"
      "  --methods-only         with --check, verify the compiled shader only\n"
      "                         and do not render. For the app harness, where\n"
      "                         your own engine does the rendering\n"
      "  --check-image <png>    check an existing PNG against --spec. Used by\n"
      "                         RunApps to judge what your app drew\n"
      "  --compute <file.comp>  run a compute shader instead of drawing. It\n"
      "                         writes to a storage image at set 0, binding 0,\n"
      "                         which is saved with --out\n"
      "  --dispatch <x> <y> <z> workgroup counts. Omitted, they are derived\n"
      "                         from --size and a local_size of 8x8\n"
      "  --check <file.spec>    render and verify against a lesson specification\n"
      "  --verbose              also list the checks that passed\n"
      "  --info                 print GPU capabilities, then exit\n"
      "  --dump-defaults <dir>  write the built-in shaders to <dir>, then exit\n"
      "  --no-validation        disable Vulkan validation layers\n"
      "  --strict               exit non-zero if any validation error occurred\n"
      "  --texture <file>       image to sample at set 0, binding 0\n"
      "  --cubemap <six files>  comma-separated +X,-X,+Y,-Y,+Z,-Z faces,\n"
      "                         sampled as a samplerCube at set 0, binding 0\n"
      "  --filter <f>           linear | nearest   (default linear)\n"
      "  --no-mips              do not build a mip chain for the texture\n"
      "  --address <u> <v>      the texture's address mode on each axis: repeat | mirror |\n"
      "                         clamp | border (opaque black) | mirrorclamp (default repeat repeat)\n"
      "  --mag-filter <f>       linear | nearest, for magnification only (overrides --filter)\n"
      "  --min-filter <f>       linear | nearest, for minification only (overrides --filter)\n"
      "  --mip-filter <f>       linear | nearest, between mip levels (overrides --filter)\n"
      "  --anisotropy <n>       anisotropic filtering up to n samples (needs samplerAnisotropy)\n"
      "  --subgroups            enable subgroup extensions\n"
      "  --viewport-arrays      enable gl_ViewportIndex / gl_Layer output\n"
      "  --viewports <n>        number of viewports (splits window horizontally)\n"
      "  -h, --help             this message\n\n"
      "keys: R reload   S screenshot   Space pause   ESC quit\n");
}

static bool parse_args(int argc, char** argv, Options& o, std::string& dump_dir) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](const char* what) -> std::string {
            if (i + 1 >= argc) throw std::runtime_error(std::string(what) + " needs a value");
            return argv[++i];
        };
        if (a == "-h" || a == "--help") { print_usage(); return false; }
        else if (a == "--file") o.frag = next("--file");
        else if (a == "--vert") o.vert = next("--vert");
        else if (a == "--geometry") {
            const std::string g = next("--geometry");
            if (g == "quad") o.geometry = Geometry::Quad;
            else if (g == "sphere") o.geometry = Geometry::Sphere;
            else if (g == "sphere-low") o.geometry = Geometry::SphereLow;
            else if (g == "cube") o.geometry = Geometry::Cube;
            else if (g == "plane") o.geometry = Geometry::Plane;
            else throw std::runtime_error("unknown geometry: " + g);
        }
        else if (a == "--size") {
            o.width  = static_cast<uint32_t>(std::stoul(next("--size")));
            o.height = static_cast<uint32_t>(std::stoul(next("--size")));
        }
        else if (a == "--headless") o.headless = true;
        else if (a == "--frames") o.frames = static_cast<uint32_t>(std::stoul(next("--frames")));
        else if (a == "--time") o.fixed_time = std::stof(next("--time"));
        else if (a == "--seconds") o.seconds = std::stof(next("--seconds"));
        else if (a == "--out") o.out = next("--out");
        else if (a == "--validate") o.validate_only = true;
        else if (a == "--check") o.check_spec = next("--check");
        else if (a == "--verbose") o.verbose = true;
        else if (a == "--info") o.info = true;
        else if (a == "--dump-defaults") { o.dump_defaults = true; dump_dir = next("--dump-defaults"); }
        else if (a == "--no-validation") o.validation = false;
        else if (a == "--strict") o.strict = true;
        else if (a == "--compute") o.compute = next("--compute");
        else if (a == "--methods-only") o.methods_only = true;
        else if (a == "--indirect") o.indirect_draws = static_cast<uint32_t>(std::stoul(next("--indirect")));
        else if (a == "--indirect-table") o.indirect_table = next("--indirect-table");
        else if (a == "--cull") o.cull = next("--cull");
        else if (a == "--buffer") o.buffer = next("--buffer");
        else if (a == "--objects") o.objects = static_cast<uint32_t>(std::stoul(next("--objects")));
        else if (a == "--cull-instances") o.cull_instances = true;
        else if (a == "--indirect-count") o.indirect_gpu_count = static_cast<uint32_t>(std::stoul(next("--indirect-count")));
        else if (a == "--targets") o.targets = static_cast<uint32_t>(std::stoul(next("--targets")));
        else if (a == "--mesh") o.mesh = next("--mesh");
        else if (a == "--task") o.task = next("--task");
        else if (a == "--mesh-buffer") o.mesh_buffers.push_back(next("--mesh-buffer"));
        else if (a == "--geometry-file") o.geometry_file = next("--geometry-file");
        else if (a == "--stats") o.stats = true;
        else if (a == "--bench") o.bench = true;
        else if (a == "--samples") {
            const int n = std::stoi(next("--samples"));
            if (n != 1 && n != 4) { std::fprintf(stderr, "--samples: 1 or 4\n"); std::exit(2); }
            g_samples = (n == 4) ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
        }
        else if (a == "--spec-const") {
            const std::string kv = next("--spec-const");
            const auto eq = kv.find('=');
            if (eq == std::string::npos) { std::fprintf(stderr, "--spec-const wants id=value\n"); std::exit(2); }
            const uint32_t id = uint32_t(std::stoul(kv.substr(0, eq)));
            g_specEntries.push_back({id, uint32_t(g_specData.size() * sizeof(uint32_t)), sizeof(uint32_t)});
            g_specData.push_back(uint32_t(std::stoul(kv.substr(eq + 1))));
        }
        else if (a == "--light") {
            o.light[0] = std::stof(next("--light")); o.light[1] = std::stof(next("--light"));
            o.light[2] = std::stof(next("--light"));
        }
        else if (a == "--prepass") o.prepass = next("--prepass");
        else if (a == "--prepass-vert") o.prepass_vert = next("--prepass-vert");
        else if (a == "--resolve-buffer") o.resolve_buffers.push_back(next("--resolve-buffer"));
        else if (a == "--resolve-texture") o.resolve_texture = next("--resolve-texture");
        else if (a == "--compute-format") o.compute_format = next("--compute-format");
        else if (a == "--compute-input") o.compute_input = next("--compute-input");
        else if (a == "--prepass-format") o.prepass_formats.push_back(next("--prepass-format"));
        else if (a == "--prepass-scale") o.prepass_scale = std::stof(next("--prepass-scale"));
        else if (a == "--prepass-round") {
            const std::string r = next("--prepass-round");
            if (r == "up") o.prepass_round_up = true;
            else if (r == "down") o.prepass_round_up = false;
            else throw std::runtime_error("--prepass-round takes up or down");
        }
        else if (a == "--mesh-groups") {
            for (int k = 0; k < 3; ++k)
                o.mesh_groups[k] = static_cast<uint32_t>(std::stoul(next("--mesh-groups")));
        }
        else if (a == "--check-image") o.check_image = next("--check-image");
        else if (a == "--spec") o.image_spec = next("--spec");
        else if (a == "--dispatch") {
            o.dispatch_x = static_cast<uint32_t>(std::stoul(next("--dispatch")));
            o.dispatch_y = static_cast<uint32_t>(std::stoul(next("--dispatch")));
            o.dispatch_z = static_cast<uint32_t>(std::stoul(next("--dispatch")));
        }
        else if (a == "--texture") o.texture = next("--texture");
        else if (a == "--cubemap") {
            // Six faces, comma separated, in Vulkan's order: +X -X +Y -Y +Z -Z.
            const std::string joined = next("--cubemap");
            std::string face;
            for (char ch : joined) {
                if (ch == ',') { o.cubemap.push_back(face); face.clear(); }
                else { face.push_back(ch); }
            }
            if (!face.empty()) o.cubemap.push_back(face);
            if (o.cubemap.size() != 6) {
                std::fprintf(stderr,
                    "[shadertool] --cubemap needs exactly six comma-separated faces, got %zu\n",
                    o.cubemap.size());
                return 1;
            }
        }
        else if (a == "--filter") { o.texture_filter = next("--filter"); filter_from_name(o.texture_filter); }
        else if (a == "--no-mips") o.texture_mips = false;
        else if (a == "--address") {
            o.address_u = next("--address"); o.address_v = next("--address");
            address_mode_from_name(o.address_u); address_mode_from_name(o.address_v);   // a bad name stops here, before any Vulkan object
        }
        else if (a == "--mag-filter") { o.texture_mag = next("--mag-filter"); filter_from_name(o.texture_mag); }
        else if (a == "--min-filter") { o.texture_min = next("--min-filter"); filter_from_name(o.texture_min); }
        else if (a == "--mip-filter") { o.texture_mip = next("--mip-filter"); filter_from_name(o.texture_mip); }
        else if (a == "--anisotropy") {
            const std::string v = next("--anisotropy");
            char* end = nullptr;
            o.texture_anisotropy = std::strtof(v.c_str(), &end);
            if (end == v.c_str() || *end != '\0' || !(o.texture_anisotropy >= 1.0f))
                throw std::runtime_error("--anisotropy needs a number of 1 or more (1 is off), not '" + v + "'");
        }
        else if (a == "--subgroups") o.subgroups = true;
        else if (a == "--viewport-arrays") o.viewport_arrays = true;
        else if (a == "--viewports") {
            o.viewport_count = static_cast<uint32_t>(std::stoul(next("--viewports")));
            if (o.viewport_count > 1) o.viewport_arrays = true;
        }
        else if (!a.empty() && a[0] == '-') throw std::runtime_error("unknown option: " + a);
        else o.frag = a;
    }
    return true;
}

// =============================================================================
// Instance / device
// =============================================================================
static bool has_layer(const char* name) {
    uint32_t n = 0; vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> v(n);
    vkEnumerateInstanceLayerProperties(&n, v.data());
    for (auto& l : v) if (std::strcmp(l.layerName, name) == 0) return true;
    return false;
}

static void create_instance(Context& ctx, const Options& o) {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "shadertool";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName = "shadertool";
    app.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion = VK_API_VERSION_1_3;

    std::vector<const char*> exts;
    if (!o.headless) {
        uint32_t n = 0;
        const char** g = glfwGetRequiredInstanceExtensions(&n);
        if (!g) throw std::runtime_error("GLFW reports no Vulkan surface support here");
        exts.assign(g, g + n);
    }
    std::vector<const char*> layers;
    const bool want_validation = o.validation && has_layer("VK_LAYER_KHRONOS_validation");
    if (o.validation && !want_validation)
        std::fprintf(stderr, "[shadertool] validation layers not installed; continuing without\n");
    if (want_validation) {
        layers.push_back("VK_LAYER_KHRONOS_validation");
        exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ci.pApplicationInfo = &app;
    ci.enabledExtensionCount = static_cast<uint32_t>(exts.size());
    ci.ppEnabledExtensionNames = exts.data();
    ci.enabledLayerCount = static_cast<uint32_t>(layers.size());
    ci.ppEnabledLayerNames = layers.data();
    check(vkCreateInstance(&ci, nullptr, &ctx.instance), "vkCreateInstance");

    if (want_validation) {
        VkDebugUtilsMessengerCreateInfoEXT d{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        d.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                            VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        d.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        d.pfnUserCallback = debug_cb;
        auto fn = (PFN_vkCreateDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(ctx.instance, "vkCreateDebugUtilsMessengerEXT");
        if (fn) check(fn(ctx.instance, &d, nullptr, &ctx.debug), "vkCreateDebugUtilsMessengerEXT");
    }
}

static bool device_has_extension(VkPhysicalDevice pd, const char* name) {
    uint32_t n = 0; vkEnumerateDeviceExtensionProperties(pd, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> v(n);
    vkEnumerateDeviceExtensionProperties(pd, nullptr, &n, v.data());
    for (auto& e : v) if (std::strcmp(e.extensionName, name) == 0) return true;
    return false;
}

static int find_queue_family(VkPhysicalDevice pd, VkSurfaceKHR surface) {
    uint32_t n = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, nullptr);
    std::vector<VkQueueFamilyProperties> fams(n);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &n, fams.data());
    for (uint32_t i = 0; i < n; ++i) {
        if (!(fams[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
        if (surface) {
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, surface, &present);
            if (!present) continue;
        }
        return static_cast<int>(i);
    }
    return -1;
}

static void pick_physical_device(Context& ctx, const Options& o) {
    uint32_t n = 0;
    check(vkEnumeratePhysicalDevices(ctx.instance, &n, nullptr), "vkEnumeratePhysicalDevices");
    if (n == 0) throw std::runtime_error("no Vulkan-capable device found");
    std::vector<VkPhysicalDevice> devs(n);
    vkEnumeratePhysicalDevices(ctx.instance, &n, devs.data());

    VkPhysicalDevice best = VK_NULL_HANDLE;
    int best_score = -1;
    for (auto pd : devs) {
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(pd, &p);
        if (p.apiVersion < VK_API_VERSION_1_3) continue;
        if (find_queue_family(pd, ctx.surface) < 0) continue;
        if (!o.headless && !device_has_extension(pd, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) continue;
        int score = 0;
        if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) score += 1000;
        else if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) score += 500;
        score += static_cast<int>(p.limits.maxImageDimension2D / 1024);
        if (score > best_score) { best_score = score; best = pd; }
    }
    if (!best) throw std::runtime_error("no device supports Vulkan 1.3 with the required queue/extensions");

    ctx.physical = best;
    ctx.queue_family = static_cast<uint32_t>(find_queue_family(best, ctx.surface));
    vkGetPhysicalDeviceProperties(best, &ctx.props);
    vkGetPhysicalDeviceMemoryProperties(best, &ctx.mem_props);

    ctx.subgroup_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    p2.pNext = &ctx.subgroup_props;
    vkGetPhysicalDeviceProperties2(best, &p2);
}

static void create_device(Context& ctx, const Options& o) {
    const float prio = 1.0f;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueFamilyIndex = ctx.queue_family;
    q.queueCount = 1;
    q.pQueuePriorities = &prio;

    std::vector<const char*> exts;
    if (!o.headless) exts.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    // Mesh shaders are an extension, not core. Requested only when --mesh is
    // given, so every other run is unaffected on hardware without it.
    const bool wantMesh = !o.mesh.empty();
    if (wantMesh) exts.push_back(VK_EXT_MESH_SHADER_EXTENSION_NAME);

    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = VK_TRUE;
    f13.synchronization2 = VK_TRUE;
    // glslang emits LocalSizeId for mesh and task shaders when targeting
    // Vulkan 1.3, and LocalSizeId requires maintenance4. Nothing in the shader
    // source mentions it, which makes the validation message hard to act on.
    // Core in 1.3, so it is safe to enable unconditionally.
    f13.maintenance4 = VK_TRUE;
    // glslang 15.4 and later compile discard to OpDemoteToHelperInvocation when
    // targeting Vulkan 1.3 (SPIR-V 1.6), and that needs this feature. Core and
    // required in 1.3 too.
    f13.shaderDemoteToHelperInvocation = VK_TRUE;

    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    f12.pNext = &f13;
    // vkCmdDrawIndirectCount is core in 1.2 but gated by a feature. Without it
    // the command is invalid, and the count buffer is decoration.
    {
        VkPhysicalDeviceVulkan12Features have12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        q.pNext = &have12;
        vkGetPhysicalDeviceFeatures2(ctx.physical, &q);
        if ((o.indirect_gpu_count > 0 || !o.cull.empty()) && !have12.drawIndirectCount) {
            throw std::runtime_error(
                "--indirect-count needs the drawIndirectCount feature, which this "
                "device does not report");
        }
        f12.drawIndirectCount = have12.drawIndirectCount;
        // MIRROR_CLAMP_TO_EDGE is core in 1.2 but behind a feature (Lesson 27).
        const bool wantMirrorClamp = o.address_u == "mirrorclamp" || o.address_v == "mirrorclamp";
        if (wantMirrorClamp && !have12.samplerMirrorClampToEdge) {
            throw std::runtime_error(
                "--address mirrorclamp needs the samplerMirrorClampToEdge feature, which this "
                "device does not report");
        }
        f12.samplerMirrorClampToEdge = wantMirrorClamp ? VK_TRUE : VK_FALSE;
    }
    if (o.viewport_arrays) {
        f12.shaderOutputViewportIndex = VK_TRUE;
        f12.shaderOutputLayer = VK_TRUE;
    }

    VkPhysicalDeviceMeshShaderFeaturesEXT meshFeat{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    // multiDrawIndirect is a FEATURE, not a given. Without it drawCount must be
    // 0 or 1, and a loop of single indirect draws is the fallback — which is
    // most of what Lesson 83 is about. Ask for it, and say so if it is absent.
    {
        VkPhysicalDeviceFeatures2 avail{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        vkGetPhysicalDeviceFeatures2(ctx.physical, &avail);
        if (o.stats) {
            if (!avail.features.pipelineStatisticsQuery)
                throw std::runtime_error("--stats needs pipelineStatisticsQuery, which this device lacks");
            f2.features.pipelineStatisticsQuery = VK_TRUE;
        }
        // Reading gl_PrimitiveID in a fragment shader compiles to
        // OpCapability Geometry, which needs this feature — with no geometry
        // shader anywhere. A visibility buffer on the classic pipeline needs
        // it just to know which triangle it is.
        f2.features.geometryShader = avail.features.geometryShader;
        // Two more features lessons use without saying so. Found when the
        // checker began failing renders with validation errors: Lesson 18's
        // two viewports need multiViewport, and Lesson 75's 64-bit addresses
        // need shaderInt64. Both lessons had raised validation errors on every
        // run, whatever the learner wrote, and nothing had reported it.
        f2.features.multiViewport = avail.features.multiViewport;
        // interpolateAtOffset, interpolateAtSample and interpolateAtCentroid compile to
        // OpCapability InterpolationFunction, and gl_SampleID or a `sample` input to
        // SampleRateShading; both need this feature (VUID-VkShaderModuleCreateInfo-pCode-08740).
        // Enabling it changes nothing for a pipeline that does not ask for sample shading.
        f2.features.sampleRateShading = avail.features.sampleRateShading;
        if (o.texture_anisotropy > 1.0f) {
            if (!avail.features.samplerAnisotropy)
                throw std::runtime_error("--anisotropy needs the samplerAnisotropy feature, which this device lacks");
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(ctx.physical, &props);
            if (o.texture_anisotropy > props.limits.maxSamplerAnisotropy)
                throw std::runtime_error("--anisotropy " + std::to_string(o.texture_anisotropy) + " is above this device's "
                                         "maxSamplerAnisotropy, " + std::to_string(props.limits.maxSamplerAnisotropy));
            f2.features.samplerAnisotropy = VK_TRUE;
        }
        f2.features.shaderInt64 = avail.features.shaderInt64;
        if (avail.features.multiDrawIndirect) {
            f2.features.multiDrawIndirect = VK_TRUE;
            f2.features.drawIndirectFirstInstance = avail.features.drawIndirectFirstInstance;
        } else if (o.indirect_draws > 1) {
            std::fprintf(stderr,
                "  This device does not support multiDrawIndirect, so a single\n"
                "  vkCmdDrawIndirect cannot issue %u draws. Falling back to one\n"
                "  call per draw, which is what a renderer would have to do.\n",
                o.indirect_draws);
        }
    }
    f2.pNext = &f12;
    if (wantMesh) {
        // Ask the device what it supports before enabling, because taskShader
        // is optional even where meshShader is present.
        VkPhysicalDeviceMeshShaderFeaturesEXT have{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        VkPhysicalDeviceFeatures2 q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        q.pNext = &have;
        vkGetPhysicalDeviceFeatures2(ctx.physical, &q);
        if (!have.meshShader) {
            throw std::runtime_error(
                "this device reports VK_EXT_mesh_shader but not the meshShader "
                "feature, so no mesh pipeline can be created");
        }
        meshFeat.meshShader = VK_TRUE;
        meshFeat.taskShader = have.taskShader;
        meshFeat.meshShaderQueries = o.stats ? have.meshShaderQueries : VK_FALSE;
        if (!o.task.empty() && !have.taskShader) {
            throw std::runtime_error(
                "--task was given but this device does not support task shaders");
        }
        meshFeat.pNext = f12.pNext;
        f12.pNext = &meshFeat;
    }

    VkDeviceCreateInfo ci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    ci.pNext = &f2;
    ci.queueCreateInfoCount = 1;
    ci.pQueueCreateInfos = &q;
    ci.enabledExtensionCount = static_cast<uint32_t>(exts.size());
    ci.ppEnabledExtensionNames = exts.data();
    check(vkCreateDevice(ctx.physical, &ci, nullptr, &ctx.device), "vkCreateDevice");
    vkGetDeviceQueue(ctx.device, ctx.queue_family, 0, &ctx.queue);
}

// =============================================================================
// Images
// =============================================================================
static void create_image(const Context& ctx, VkExtent2D extent, VkFormat fmt,
                         VkImageUsageFlags usage, VkImageAspectFlags aspect,
                         VkImage* img, VkDeviceMemory* mem, VkImageView* view,
                         VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = fmt;
    ii.extent = {extent.width, extent.height, 1};
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = samples;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = usage;
    ii.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    check(vkCreateImage(ctx.device, &ii, nullptr, img), "vkCreateImage");

    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(ctx.device, *img, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
                                              VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(ctx.device, &ai, nullptr, mem), "vkAllocateMemory(image)");
    check(vkBindImageMemory(ctx.device, *img, *mem, 0), "vkBindImageMemory");

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = *img;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = fmt;
    vi.subresourceRange = {aspect, 0, 1, 0, 1};
    check(vkCreateImageView(ctx.device, &vi, nullptr, view), "vkCreateImageView");
}

static void transition(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect,
                       VkImageLayout from, VkImageLayout to,
                       VkAccessFlags src_access, VkAccessFlags dst_access,
                       VkPipelineStageFlags src_stage, VkPipelineStageFlags dst_stage) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = {aspect, 0, 1, 0, 1};
    b.srcAccessMask = src_access;
    b.dstAccessMask = dst_access;
    vkCmdPipelineBarrier(cmd, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1, &b);
}

// =============================================================================
// Swapchain
// =============================================================================
static void create_swapchain(const Context& ctx, Swapchain& sc, GLFWwindow* win,
                             VkSwapchainKHR old_swapchain) {
    VkSurfaceCapabilitiesKHR caps{};
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx.physical, ctx.surface, &caps),
          "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");

    uint32_t fn = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physical, ctx.surface, &fn, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(fn);
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.physical, ctx.surface, &fn, formats.data());
    VkSurfaceFormatKHR chosen = formats[0];
    for (auto& f : formats)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { chosen = f; break; }

    VkExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        int w = 0, h = 0;
        glfwGetFramebufferSize(win, &w, &h);
        extent.width  = static_cast<uint32_t>(w);
        extent.height = static_cast<uint32_t>(h);
    }
    if (extent.width < caps.minImageExtent.width)  extent.width  = caps.minImageExtent.width;
    if (extent.height < caps.minImageExtent.height) extent.height = caps.minImageExtent.height;
    if (extent.width > caps.maxImageExtent.width)  extent.width  = caps.maxImageExtent.width;
    if (extent.height > caps.maxImageExtent.height) extent.height = caps.maxImageExtent.height;

    uint32_t count = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && count > caps.maxImageCount) count = caps.maxImageCount;

    VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;   // needed for screenshots

    VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    ci.surface = ctx.surface;
    ci.minImageCount = count;
    ci.imageFormat = chosen.format;
    ci.imageColorSpace = chosen.colorSpace;
    ci.imageExtent = extent;
    ci.imageArrayLayers = 1;
    ci.imageUsage = usage;
    ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;   // always supported
    ci.clipped = VK_TRUE;
    ci.oldSwapchain = old_swapchain;
    check(vkCreateSwapchainKHR(ctx.device, &ci, nullptr, &sc.swapchain), "vkCreateSwapchainKHR");

    sc.format = chosen.format;
    sc.extent = extent;

    uint32_t n = 0;
    vkGetSwapchainImagesKHR(ctx.device, sc.swapchain, &n, nullptr);
    sc.images.resize(n);
    vkGetSwapchainImagesKHR(ctx.device, sc.swapchain, &n, sc.images.data());
    sc.views.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = sc.images[i];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = sc.format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(ctx.device, &vi, nullptr, &sc.views[i]), "vkCreateImageView(swapchain)");
    }

    create_image(ctx, extent, sc.depth_format,
                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_IMAGE_ASPECT_DEPTH_BIT, &sc.depth, &sc.depth_mem, &sc.depth_view);
}

// =============================================================================
// Pipeline
// =============================================================================
struct Pipeline {
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    void destroy(VkDevice d) {
        if (pipeline) vkDestroyPipeline(d, pipeline, nullptr);
        if (layout) vkDestroyPipelineLayout(d, layout, nullptr);
        pipeline = VK_NULL_HANDLE; layout = VK_NULL_HANDLE;
    }
};

static VkShaderModule make_module(VkDevice dev, const std::vector<uint32_t>& code) {
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = code.size() * sizeof(uint32_t);
    ci.pCode = code.data();
    VkShaderModule m = VK_NULL_HANDLE;
    check(vkCreateShaderModule(dev, &ci, nullptr, &m), "vkCreateShaderModule");
    return m;
}

static Pipeline create_pipeline(const Context& ctx,
                                const std::vector<uint32_t>& vs,
                                const std::vector<uint32_t>& fs,
                                VkFormat color_format, VkFormat depth_format,
                                bool vertex_input, uint32_t viewport_count,
                                VkDescriptorSetLayout set_layout = VK_NULL_HANDLE,
                                uint32_t colorTargets = 1,
                                const std::vector<VkFormat>* formats = nullptr) {
    Pipeline p;

    VkPushConstantRange pcr{};
    pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pcr.offset = 0;
    pcr.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.pushConstantRangeCount = 1;
    li.pPushConstantRanges = &pcr;
    if (set_layout != VK_NULL_HANDLE) {
        li.setLayoutCount = 1;
        li.pSetLayouts = &set_layout;
    }
    check(vkCreatePipelineLayout(ctx.device, &li, nullptr, &p.layout), "vkCreatePipelineLayout");

    VkShaderModule vm = make_module(ctx.device, vs);
    VkShaderModule fm = make_module(ctx.device, fs);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vm;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fm;
    stages[1].pName = "main";
    if (!g_specEntries.empty()) {
        g_specInfo = {uint32_t(g_specEntries.size()), g_specEntries.data(),
                      g_specData.size() * sizeof(uint32_t), g_specData.data()};
        stages[1].pSpecializationInfo = &g_specInfo;
    }

    VkVertexInputBindingDescription bind{};
    bind.binding = 0;
    bind.stride = sizeof(Vertex);
    bind.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    VkVertexInputAttributeDescription attrs[3]{};
    attrs[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)};
    attrs[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)};
    attrs[2] = {2, 0, VK_FORMAT_R32G32_SFLOAT,    offsetof(Vertex, uv)};

    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if (vertex_input) {
        vi.vertexBindingDescriptionCount = 1;
        vi.pVertexBindingDescriptions = &bind;
        vi.vertexAttributeDescriptionCount = 3;
        vi.pVertexAttributeDescriptions = attrs;
    }

    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = viewport_count;
    vp.scissorCount = viewport_count;

    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = g_samples;

    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = vertex_input ? VK_TRUE : VK_FALSE;
    ds.depthWriteEnable = vertex_input ? VK_TRUE : VK_FALSE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;
    ds.maxDepthBounds = 1.0f;

    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                         VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = colorTargets;
    // One blend state per attachment. Supplying fewer than colorAttachmentCount
    // is a validation error, and the message names the count rather than the
    // blend state, which sends people to the wrong place.
    std::vector<VkPipelineColorBlendAttachmentState> cbas(colorTargets, cba);
    cb.pAttachments = cbas.data();

    const VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dsi{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dsi.dynamicStateCount = 2;
    dsi.pDynamicStates = dyn;

    VkPipelineRenderingCreateInfo rci{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    // Every attachment must be declared here as well as at render time, and
    // the two must agree or pipeline creation fails.
    rci.colorAttachmentCount = colorTargets;
    // One format per attachment. Mostly they are all the same; a visibility
    // buffer's are not — an integer id beside a colour.
    std::vector<VkFormat> fmts = formats ? *formats : std::vector<VkFormat>(colorTargets, color_format);
    rci.pColorAttachmentFormats = fmts.data();
    rci.depthAttachmentFormat = vertex_input ? depth_format : VK_FORMAT_UNDEFINED;

    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gp.pNext = &rci;
    gp.stageCount = 2;
    gp.pStages = stages;
    gp.pVertexInputState = &vi;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vp;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dsi;
    gp.layout = p.layout;
    gp.renderPass = VK_NULL_HANDLE;   // dynamic rendering

    VkResult r = vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &gp, nullptr, &p.pipeline);
    vkDestroyShaderModule(ctx.device, vm, nullptr);
    vkDestroyShaderModule(ctx.device, fm, nullptr);
    if (r != VK_SUCCESS) {
        vkDestroyPipelineLayout(ctx.device, p.layout, nullptr);
        p.layout = VK_NULL_HANDLE;
        check(r, "vkCreateGraphicsPipelines");
    }
    return p;
}

// =============================================================================
// Shader loading (compile both stages, report clearly)
// =============================================================================
struct ShaderPair {
    /// True when the fragment shader declares a sampler, so an image must be
    /// supplied. Detected from the SPIR-V rather than from the source text,
    /// because a commented-out declaration should not count.
    bool uses_sampler = false;
    std::vector<uint32_t> vs, fs;
    bool ok = false;
};

// Writes a built-in shader to a temp file so glslangValidator can compile it.
static std::string write_temp_shader(const char* src, const char* stage) {
    const auto p = std::filesystem::temp_directory_path() /
                   ("shadertool_builtin_" + std::to_string(process_id()) + "." + stage);
    std::ofstream out(p);
    out << src;
    out.close();
    return p.string();
}

static ShaderPair load_shaders(const Options& o) {
    ShaderPair sp;

    std::string vert_path = o.vert;
    bool temp_vert = false;
    if (vert_path.empty()) {
        const char* builtin = default_mesh_vert();
        if (o.geometry == Geometry::Quad) {
            builtin = (o.viewport_count > 1u) ? default_quad_vert_viewports()
                                              : default_quad_vert();
        }
        vert_path = write_temp_shader(builtin, "vert");
        temp_vert = true;
    }

    CompileResult v = compile_glsl(vert_path, "vert");
    if (temp_vert) { std::error_code ec; std::filesystem::remove(vert_path, ec); }
    if (!v.ok) {
        std::fprintf(stderr, "\n--- vertex shader failed to compile ---\n%s\n", v.log.c_str());
        return sp;
    }

    CompileResult f = compile_glsl(o.frag, "frag");
    if (!f.ok) {
        std::fprintf(stderr, "\n--- fragment shader failed to compile ---\n%s\n", f.log.c_str());
        return sp;
    }

    sp.vs = std::move(v.spirv);
    sp.fs = std::move(f.spirv);
    // OpTypeSampledImage is opcode 27. Its presence means the module declares
    // a combined image sampler of some kind — sampler2D, samplerCube, either.
    for (size_t i = 5; i + 1 <= sp.fs.size(); ) {
        const uint32_t word = sp.fs[i];
        const uint16_t opcode = static_cast<uint16_t>(word & 0xFFFFu);
        const uint16_t length = static_cast<uint16_t>(word >> 16);
        if (length == 0) { break; }            // corrupt; do not spin
        if (opcode == 27) { sp.uses_sampler = true; break; }
        i += length;
    }
    sp.ok = true;
    return sp;
}

// =============================================================================
// Readback to PNG
// =============================================================================
static void write_png(const Context& ctx, VkImage src, VkFormat fmt, VkExtent2D extent,
                      VkImageLayout current_layout, VkCommandPool pool,
                      const std::string& path) {
    // R8_UINT (a shading-rate image) is one byte a texel; written out as grey,
    // the value itself in each channel, so a check can read it exactly.
    const bool oneByte = (fmt == VK_FORMAT_R8_UINT);
    const VkDeviceSize size = VkDeviceSize(extent.width) * extent.height * (oneByte ? 1 : 4);

    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer buf = VK_NULL_HANDLE;
    check(vkCreateBuffer(ctx.device, &bi, nullptr, &buf), "vkCreateBuffer(readback)");
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(ctx.device, buf, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory mem = VK_NULL_HANDLE;
    check(vkAllocateMemory(ctx.device, &ai, nullptr, &mem), "vkAllocateMemory(readback)");
    check(vkBindBufferMemory(ctx.device, buf, mem, 0), "vkBindBufferMemory(readback)");

    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool;
    cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbi.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd), "vkAllocateCommandBuffers(readback)");

    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer(readback)");

    transition(cmd, src, VK_IMAGE_ASPECT_COLOR_BIT, current_layout,
               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
               0, VK_ACCESS_TRANSFER_READ_BIT,
               VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent = {extent.width, extent.height, 1};
    vkCmdCopyImageToBuffer(cmd, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &region);

    transition(cmd, src, VK_IMAGE_ASPECT_COLOR_BIT,
               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, current_layout,
               VK_ACCESS_TRANSFER_READ_BIT, 0,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);

    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(readback)");

    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence = VK_NULL_HANDLE;
    check(vkCreateFence(ctx.device, &fi, nullptr, &fence), "vkCreateFence(readback)");
    check(vkQueueSubmit(ctx.queue, 1, &si, fence), "vkQueueSubmit(readback)");
    check(vkWaitForFences(ctx.device, 1, &fence, VK_TRUE, UINT64_MAX), "vkWaitForFences(readback)");

    void* mapped = nullptr;
    check(vkMapMemory(ctx.device, mem, 0, size, 0, &mapped), "vkMapMemory(readback)");
    std::vector<unsigned char> pixels(static_cast<size_t>(size));
    std::memcpy(pixels.data(), mapped, static_cast<size_t>(size));
    if (oneByte) {
        std::vector<unsigned char> grey(pixels.size() * 4);
        for (size_t i = 0; i < pixels.size(); ++i) { grey[i*4] = grey[i*4+1] = grey[i*4+2] = pixels[i]; grey[i*4+3] = 255; }
        pixels.swap(grey);
    }
    vkUnmapMemory(ctx.device, mem);

    const bool bgra = (fmt == VK_FORMAT_B8G8R8A8_UNORM || fmt == VK_FORMAT_B8G8R8A8_SRGB);
    if (bgra)
        for (size_t i = 0; i + 3 < pixels.size(); i += 4)
            std::swap(pixels[i], pixels[i + 2]);

    if (!stbi_write_png(path.c_str(), int(extent.width), int(extent.height), 4,
                        pixels.data(), int(extent.width) * 4))
        std::fprintf(stderr, "[shadertool] failed to write %s\n", path.c_str());
    else
        std::printf("[shadertool] wrote %s (%ux%u)\n", path.c_str(), extent.width, extent.height);

    vkDestroyFence(ctx.device, fence, nullptr);
    vkFreeCommandBuffers(ctx.device, pool, 1, &cmd);
    vkDestroyBuffer(ctx.device, buf, nullptr);
    vkFreeMemory(ctx.device, mem, nullptr);
}

// =============================================================================
// Recording one frame
// =============================================================================

// Reads draw commands from a text file, one per line, four numbers each.
// Blank lines and lines starting with # are ignored, so a table can explain
// itself. This exists so a lesson can show commands that differ from each
// other, which generated commands cannot.
static std::vector<VkDrawIndirectCommand> load_indirect_table(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open indirect table: " + path);
    std::vector<VkDrawIndirectCommand> out;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        const auto first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#') continue;
        std::istringstream row(line);
        VkDrawIndirectCommand c{};
        if (!(row >> c.vertexCount >> c.instanceCount >> c.firstVertex >> c.firstInstance)) {
            throw std::runtime_error(path + ":" + std::to_string(lineNo) +
                ": expected four numbers — vertexCount instanceCount firstVertex firstInstance");
        }
        out.push_back(c);
    }
    if (out.empty()) throw std::runtime_error("indirect table has no commands: " + path);
    return out;
}

// =============================================================================
//  Pipeline statistics: counting work rather than timing it
//
//  A count is the same on any implementation that does the same work, which is
//  what makes it evidence. A time is only evidence about the machine it ran on.
//  Results come back in increasing bit order of the flags requested.
// =============================================================================
struct StatsQuery final {
    VkQueryPool pool{VK_NULL_HANDLE};
    std::vector<std::pair<VkQueryPipelineStatisticFlagBits, const char*>> names;
};

static StatsQuery create_stats(const Context& ctx, bool mesh) {
    StatsQuery q;
    if (mesh) {
        q.names = {{VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT, "clipping invocations"},
                   {VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT, "clipping primitives"},
                   {VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT, "fragment invocations"},
                   {VK_QUERY_PIPELINE_STATISTIC_TASK_SHADER_INVOCATIONS_BIT_EXT, "task shader invocations"},
                   {VK_QUERY_PIPELINE_STATISTIC_MESH_SHADER_INVOCATIONS_BIT_EXT, "mesh shader invocations"}};
    } else {
        q.names = {{VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT, "input assembly vertices"},
                   {VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT, "input assembly primitives"},
                   {VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT, "vertex shader invocations"},
                   {VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT, "clipping invocations"},
                   {VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT, "clipping primitives"},
                   {VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT, "fragment invocations"}};
    }
    VkQueryPipelineStatisticFlags flags = 0;
    for (auto& n : q.names) flags |= n.first;
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS;
    qi.queryCount = 1;
    qi.pipelineStatistics = flags;
    check(vkCreateQueryPool(ctx.device, &qi, nullptr, &q.pool), "vkCreateQueryPool(stats)");
    return q;
}

static void print_stats(const Context& ctx, const StatsQuery& q) {
    std::vector<uint64_t> r(q.names.size(), 0);
    check(vkGetQueryPoolResults(ctx.device, q.pool, 0, 1, r.size() * sizeof(uint64_t), r.data(),
                                sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT),
          "vkGetQueryPoolResults(stats)");
    for (size_t i = 0; i < r.size(); ++i)
        std::printf("[stats] %-26s %llu\n", q.names[i].second, (unsigned long long)r[i]);
}

// Declared here because record_frame takes one.
struct IndirectBuffer final {
    VkBuffer       buffer{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkBuffer       countBuffer{VK_NULL_HANDLE};
    VkDeviceMemory countMemory{VK_NULL_HANDLE};
    uint32_t       maxDraws{0};
    bool           multiDraw{false};   ///< False means one call per draw.
    bool           indexed{false};     ///< VkDrawIndexedIndirectCommand, 20 bytes.
    uint32_t       stride{0};          ///< 16 for plain draws, 20 for indexed.
    bool           gpuCount{false};    ///< Draw with vkCmdDrawIndirectCount.
    VkBuffer       instanceBuffer{VK_NULL_HANDLE};   ///< Object ids, one per instance.
    VkDeviceMemory instanceMemory{VK_NULL_HANDLE};
};

static IndirectBuffer create_indirect(Context& ctx, uint32_t draws, uint32_t elements,
                                      bool indexed, uint32_t gpuCount,
                                      const std::vector<VkDrawIndirectCommand>* table = nullptr) {
    if (table != nullptr) {
        if (indexed) throw std::runtime_error(
            "--indirect-table supports non-indexed draws; use the built-in quad geometry");
        draws = static_cast<uint32_t>(table->size());
    }
    IndirectBuffer out;
    out.maxDraws = draws;
    out.indexed = indexed;
    // The two command structs are different sizes: 16 bytes and 20. A stride of
    // 16 for indexed commands reads each draw's firstInstance as the next
    // draw's indexCount. Validation catches it; the image usually does not.
    out.stride = indexed ? sizeof(VkDrawIndexedIndirectCommand)
                         : sizeof(VkDrawIndirectCommand);
    out.gpuCount = gpuCount > 0;
    VkPhysicalDeviceFeatures have{};
    vkGetPhysicalDeviceFeatures(ctx.physical, &have);
    out.multiDraw = have.multiDrawIndirect == VK_TRUE;
    const VkDeviceSize size = VkDeviceSize(out.stride) * draws;

    auto make = [&](VkDeviceSize bytes, VkBufferUsageFlags usage,
                    VkBuffer& buf, VkDeviceMemory& mem) {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = usage;
        bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &buf), "vkCreateBuffer(indirect)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, buf, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(
            req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &mem), "vkAllocateMemory(indirect)");
        check(vkBindBufferMemory(ctx.device, buf, mem, 0), "vkBindBufferMemory(indirect)");
    };

    make(size, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
         out.buffer, out.memory);

    void* mapped = nullptr;
    check(vkMapMemory(ctx.device, out.memory, 0, size, 0, &mapped), "vkMapMemory(indirect)");
    for (uint32_t i = 0; i < draws; ++i) {
        // firstInstance reaches the vertex shader as gl_InstanceIndex, so each
        // draw can tell which one it is without a push constant per draw.
        if (table != nullptr) {
            static_cast<VkDrawIndirectCommand*>(mapped)[i] = (*table)[i];
        } else if (indexed) {
            auto* c = static_cast<VkDrawIndexedIndirectCommand*>(mapped) + i;
            c->indexCount = elements; c->instanceCount = 1; c->firstIndex = 0;
            c->vertexOffset = 0; c->firstInstance = i;
        } else {
            auto* c = static_cast<VkDrawIndirectCommand*>(mapped) + i;
            c->vertexCount = elements; c->instanceCount = 1;
            c->firstVertex = 0; c->firstInstance = i;
        }
    }
    vkUnmapMemory(ctx.device, out.memory);

    if (out.gpuCount) {
        make(sizeof(uint32_t),
             VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT
                 | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
             out.countBuffer, out.countMemory);
        void* cm = nullptr;
        check(vkMapMemory(ctx.device, out.countMemory, 0, sizeof(uint32_t), 0, &cm),
              "vkMapMemory(count)");
        // The GPU-side count. In a real renderer a culling shader writes this;
        // here it is set once so the effect is visible: fewer draws than the
        // CPU submitted room for.
        *static_cast<uint32_t*>(cm) = gpuCount;
        vkUnmapMemory(ctx.device, out.countMemory);
    }
    return out;
}

static void destroy_indirect(Context& ctx, IndirectBuffer& b) {
    if (b.buffer) vkDestroyBuffer(ctx.device, b.buffer, nullptr);
    if (b.memory) vkFreeMemory(ctx.device, b.memory, nullptr);
    if (b.countBuffer) vkDestroyBuffer(ctx.device, b.countBuffer, nullptr);
    if (b.countMemory) vkFreeMemory(ctx.device, b.countMemory, nullptr);
    if (b.instanceBuffer) vkDestroyBuffer(ctx.device, b.instanceBuffer, nullptr);
    if (b.instanceMemory) vkFreeMemory(ctx.device, b.instanceMemory, nullptr);
    b = {};
}

static void record_frame(VkCommandBuffer cmd, const Pipeline& pipe, const Mesh& mesh,
                         VkImageView color_view, VkImageView depth_view,
                         VkExtent2D extent, const PushConstants& pc,
                         uint32_t viewport_count,
                         VkDescriptorSet texture_set = VK_NULL_HANDLE,
                         const std::vector<VkImageView>& extra_views = {},
                         const IndirectBuffer* indirect = nullptr){
    VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = color_view;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    if (g_resolveView != VK_NULL_HANDLE) {
        color.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
        color.resolveImageView = g_resolveView;
        color.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }
    color.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView = depth_view;
    depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.0f, 0};

    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, extent};
    ri.layerCount = 1;
    // Every attachment declared in the pipeline must be present here too.
    std::vector<VkRenderingAttachmentInfo> colors(1, color);
    for (VkImageView v : extra_views) {
        VkRenderingAttachmentInfo a = color;
        a.imageView = v;
        colors.push_back(a);
    }
    ri.colorAttachmentCount = static_cast<uint32_t>(colors.size());
    ri.pColorAttachments = colors.data();
    if (mesh.uses_vertex_input && depth_view) ri.pDepthAttachment = &depth;

    vkCmdBeginRendering(cmd, &ri);

    std::vector<VkViewport> vps(viewport_count);
    std::vector<VkRect2D>   scs(viewport_count);
    const float slice = float(extent.width) / float(viewport_count);
    for (uint32_t i = 0; i < viewport_count; ++i) {
        vps[i] = {slice * i, 0.0f, slice, float(extent.height), 0.0f, 1.0f};
        scs[i] = {{int32_t(slice * i), 0}, {uint32_t(slice), extent.height}};
    }
    vkCmdSetViewport(cmd, 0, viewport_count, vps.data());
    vkCmdSetScissor(cmd, 0, viewport_count, scs.data());

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe.pipeline);
    if (texture_set != VK_NULL_HANDLE) {
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe.layout,
                                0, 1, &texture_set, 0, nullptr);
    }
    vkCmdPushConstants(cmd, pipe.layout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(PushConstants), &pc);

    if (indirect != nullptr && indirect->buffer != VK_NULL_HANDLE) {
        // The arguments are in GPU memory. Note what a capture sees here: one
        // command, whatever the draw count turns out to be.
        if (mesh.uses_vertex_input) {
            VkDeviceSize off = 0;
            vkCmdBindVertexBuffers(cmd, 0, 1, &mesh.vbo, &off);
            vkCmdBindIndexBuffer(cmd, mesh.ibo, 0, VK_INDEX_TYPE_UINT32);
        }
        const uint32_t st = indirect->stride;
        if (indirect->gpuCount) {
            // The CPU says "up to maxDraws"; the GPU says how many. This is the
            // form a capture cannot explain without reading the count buffer.
            if (indirect->indexed) {
                vkCmdDrawIndexedIndirectCount(cmd, indirect->buffer, 0, indirect->countBuffer,
                                              0, indirect->maxDraws, st);
            } else {
                vkCmdDrawIndirectCount(cmd, indirect->buffer, 0, indirect->countBuffer,
                                       0, indirect->maxDraws, st);
            }
        } else if (indirect->multiDraw) {
            if (indirect->indexed)
                vkCmdDrawIndexedIndirect(cmd, indirect->buffer, 0, indirect->maxDraws, st);
            else
                vkCmdDrawIndirect(cmd, indirect->buffer, 0, indirect->maxDraws, st);
        } else {
            // One call per draw. Correct, and it gives back the CPU cost that
            // indirect drawing existed to remove.
            for (uint32_t i = 0; i < indirect->maxDraws; ++i) {
                if (indirect->indexed)
                    vkCmdDrawIndexedIndirect(cmd, indirect->buffer, VkDeviceSize(i) * st, 1, st);
                else
                    vkCmdDrawIndirect(cmd, indirect->buffer, VkDeviceSize(i) * st, 1, st);
            }
        }
    } else if (mesh.uses_vertex_input) {
        VkDeviceSize off = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &mesh.vbo, &off);
        vkCmdBindIndexBuffer(cmd, mesh.ibo, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, mesh.index_count, viewport_count > 1 ? viewport_count : 1, 0, 0, 0);
    } else {
        vkCmdDraw(cmd, 3, viewport_count > 1 ? viewport_count : 1, 0, 0);
    }

    vkCmdEndRendering(cmd);
}

static void fill_push(PushConstants& pc, const Options& o, VkExtent2D extent,
                      float time, int frame, float mouse_x, float mouse_y) {
    Mat4 mvp = mat4_identity();
    float cam[3] = {0.0f, 0.0f, 0.0f};
    if (o.geometry != Geometry::Quad) {
        const float r = 3.5f;
        cam[0] = r * std::sin(time * 0.4f);
        cam[1] = 1.2f;
        cam[2] = r * std::cos(time * 0.4f);
        const float center[3] = {0, 0, 0};
        const float up[3] = {0, 1, 0};
        const float aspect = float(extent.width) / float(extent.height ? extent.height : 1);
        mvp = mat4_mul(mat4_perspective(1.0472f, aspect, 0.1f, 100.0f),
                       mat4_look_at(cam, center, up));
    }
    std::memcpy(pc.mvp, mvp.m, sizeof(pc.mvp));
    pc.camera[0] = cam[0]; pc.camera[1] = cam[1]; pc.camera[2] = cam[2]; pc.camera[3] = 1.0f;
    pc.light[0] = o.light[0]; pc.light[1] = o.light[1]; pc.light[2] = o.light[2]; pc.light[3] = 1.0f;
    pc.resolution[0] = float(extent.width);
    pc.resolution[1] = float(extent.height);
    pc.mouse[0] = mouse_x;
    pc.mouse[1] = mouse_y;
    pc.time = time;
    pc.frame = frame;
}

static Mesh make_geometry(const Context& ctx, Geometry g) {
    switch (g) {
        case Geometry::Sphere: return make_sphere(ctx);
        case Geometry::SphereLow: return make_sphere(ctx, 6, 12);
        case Geometry::Cube:   return make_cube(ctx);
        case Geometry::Plane:  return make_plane(ctx);
        case Geometry::Quad:
        default:               return make_quad(ctx);
    }
}

// =============================================================================
// Modes
// =============================================================================
static int run_info(const Context& ctx) {
    const auto& p = ctx.props;
    std::printf("device              : %s\n", p.deviceName);
    std::printf("api version         : %u.%u.%u\n",
                VK_VERSION_MAJOR(p.apiVersion), VK_VERSION_MINOR(p.apiVersion),
                VK_VERSION_PATCH(p.apiVersion));
    const char* type = "other";
    switch (p.deviceType) {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: type = "discrete GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: type = "integrated GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: type = "virtual GPU"; break;
        case VK_PHYSICAL_DEVICE_TYPE_CPU: type = "CPU"; break;
        default: break;
    }
    std::printf("device type         : %s\n", type);
    std::printf("subgroup size       : %u\n", ctx.subgroup_props.subgroupSize);
    const VkSubgroupFeatureFlags f = ctx.subgroup_props.supportedOperations;
    std::printf("subgroup ops        :%s%s%s%s%s%s%s%s\n",
        (f & VK_SUBGROUP_FEATURE_BASIC_BIT) ? " basic" : "",
        (f & VK_SUBGROUP_FEATURE_VOTE_BIT) ? " vote" : "",
        (f & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT) ? " arithmetic" : "",
        (f & VK_SUBGROUP_FEATURE_BALLOT_BIT) ? " ballot" : "",
        (f & VK_SUBGROUP_FEATURE_SHUFFLE_BIT) ? " shuffle" : "",
        (f & VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT) ? " shuffle_relative" : "",
        (f & VK_SUBGROUP_FEATURE_CLUSTERED_BIT) ? " clustered" : "",
        (f & VK_SUBGROUP_FEATURE_QUAD_BIT) ? " quad" : "");
    std::printf("max viewports       : %u\n", p.limits.maxViewports);
    std::printf("max push constants  : %u bytes\n", p.limits.maxPushConstantsSize);
    std::printf("max color samples   : 0x%x\n", p.limits.framebufferColorSampleCounts);
    std::printf("max compute invoc.  : %u\n", p.limits.maxComputeWorkGroupInvocations);
    std::printf("max 2D image dim    : %u\n", p.limits.maxImageDimension2D);
    return 0;
}

// =============================================================================
//  Culling: a compute pass that writes the indirect commands
//
//  From Lesson 85 onward the CPU submits room for every object and a compute
//  shader decides which are drawn. The shader sees the command buffer at
//  binding 0 and the count at binding 1, and the draw that follows reads both.
//
//  Two barriers matter, and the second is the one Part 4 keeps producing:
//    - clearing the count (a transfer) must finish before the shader adds to it
//    - the shader's writes must be visible to the INDIRECT read, which is its
//      own pipeline stage, DRAW_INDIRECT, with its own access flag. A barrier
//      naming only the vertex stage does not cover it.
// =============================================================================
struct CullPass final {
    VkDescriptorSetLayout setLayout{VK_NULL_HANDLE};
    VkDescriptorPool      pool{VK_NULL_HANDLE};
    VkDescriptorSet       set{VK_NULL_HANDLE};
    VkPipelineLayout      layout{VK_NULL_HANDLE};
    VkPipeline            pipeline{VK_NULL_HANDLE};
    uint32_t              objects{0};
};

static CullPass create_cull(Context& ctx, const std::string& path, uint32_t objects,
                            const IndirectBuffer& ib) {
    CompileResult c = compile_glsl(path, "comp");
    if (!c.ok) throw std::runtime_error("cull shader failed to compile:\n" + c.log);
    CullPass cp;
    cp.objects = objects;

    // Commands at 0, the count at 1, and — for instanced draws — the instance
    // list at 2, which the vertex shader then reads through its own set.
    const uint32_t nb = ib.instanceBuffer ? 3u : 2u;
    VkDescriptorSetLayoutBinding b[3]{};
    for (uint32_t i = 0; i < nb; ++i) {
        b[i].binding = i;
        b[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        b[i].descriptorCount = 1;
        b[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = nb; li.pBindings = b;
    check(vkCreateDescriptorSetLayout(ctx.device, &li, nullptr, &cp.setLayout), "cull set layout");

    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nb};
    VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pi.maxSets = 1; pi.poolSizeCount = 1; pi.pPoolSizes = &ps;
    check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &cp.pool), "cull pool");
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = cp.pool; ai.descriptorSetCount = 1; ai.pSetLayouts = &cp.setLayout;
    check(vkAllocateDescriptorSets(ctx.device, &ai, &cp.set), "cull set");

    VkDescriptorBufferInfo bi[3]{};
    bi[0] = {ib.buffer, 0, VK_WHOLE_SIZE};
    bi[1] = {ib.countBuffer, 0, VK_WHOLE_SIZE};
    bi[2] = {ib.instanceBuffer, 0, VK_WHOLE_SIZE};
    VkWriteDescriptorSet w[3]{};
    for (uint32_t i = 0; i < nb; ++i) {
        w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w[i].dstSet = cp.set; w[i].dstBinding = i; w[i].descriptorCount = 1;
        w[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[i].pBufferInfo = &bi[i];
    }
    vkUpdateDescriptorSets(ctx.device, nb, w, 0, nullptr);

    VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(PushConstants)};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1; pli.pSetLayouts = &cp.setLayout;
    pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
    check(vkCreatePipelineLayout(ctx.device, &pli, nullptr, &cp.layout), "cull layout");

    VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mi.codeSize = c.spirv.size() * sizeof(uint32_t); mi.pCode = c.spirv.data();
    VkShaderModule mod = VK_NULL_HANDLE;
    check(vkCreateShaderModule(ctx.device, &mi, nullptr, &mod), "cull module");
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod; ci.stage.pName = "main";
    ci.layout = cp.layout;
    check(vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &ci, nullptr, &cp.pipeline),
          "cull pipeline");
    vkDestroyShaderModule(ctx.device, mod, nullptr);
    return cp;
}

static void record_cull(VkCommandBuffer cmd, const CullPass& cp, const IndirectBuffer& ib,
                        const PushConstants& pc) {
    // The count starts at zero every frame. On the GPU, so a frame in flight
    // never sees another frame's count.
    vkCmdFillBuffer(cmd, ib.countBuffer, 0, sizeof(uint32_t), 0u);
    VkMemoryBarrier toCompute{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    toCompute.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toCompute.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         0, 1, &toCompute, 0, nullptr, 0, nullptr);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, cp.pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, cp.layout, 0, 1, &cp.set, 0, nullptr);
    vkCmdPushConstants(cmd, cp.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
    vkCmdDispatch(cmd, (cp.objects + 63u) / 64u, 1, 1);

    // The one that matters: shader writes -> the indirect read.
    // With an instance list the vertex shader reads the compute shader's writes
    // as well, so the barrier must reach the vertex stage too — a barrier to
    // DRAW_INDIRECT alone orders the commands and leaves the list racing.
    VkMemoryBarrier toIndirect{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    toIndirect.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    toIndirect.dstAccessMask = VK_ACCESS_INDIRECT_COMMAND_READ_BIT
                             | (ib.instanceBuffer ? VkAccessFlags(VK_ACCESS_SHADER_READ_BIT) : 0u);
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT
                             | (ib.instanceBuffer ? VkPipelineStageFlags(VK_PIPELINE_STAGE_VERTEX_SHADER_BIT) : 0u),
                         0, 1, &toIndirect, 0, nullptr, 0, nullptr);
}

static void destroy_cull(Context& ctx, CullPass& cp) {
    if (cp.pipeline) vkDestroyPipeline(ctx.device, cp.pipeline, nullptr);
    if (cp.layout) vkDestroyPipelineLayout(ctx.device, cp.layout, nullptr);
    if (cp.pool) vkDestroyDescriptorPool(ctx.device, cp.pool, nullptr);
    if (cp.setLayout) vkDestroyDescriptorSetLayout(ctx.device, cp.setLayout, nullptr);
    cp = {};
}

// =============================================================================
//  Two passes: the first draws into intermediate targets, the second reads them
//
//  This is the shape of everything deferred: a pass writes targets that a later
//  pass samples. Three things make it work, and each is a lesson's worth of
//  bugs: the intermediate targets need SAMPLED usage as well as COLOR_ATTACHMENT;
//  their size, if relative, must round the way the reading pass assumes; and a
//  barrier must make the first pass's writes visible to the second's reads,
//  with a layout change to SHADER_READ_ONLY_OPTIMAL.
// =============================================================================
static VkFormat parse_target_format(const std::string& s) {
    if (s == "rgba8")   return VK_FORMAT_R8G8B8A8_UNORM;
    if (s == "rgba16f") return VK_FORMAT_R16G16B16A16_SFLOAT;
    if (s == "r32f")    return VK_FORMAT_R32_SFLOAT;
    if (s == "r32ui")   return VK_FORMAT_R32_UINT;
    if (s == "rg32ui")  return VK_FORMAT_R32G32_UINT;
    throw std::runtime_error("--prepass-format: unknown format '" + s + "' (rgba8 rgba16f r32f r32ui rg32ui)");
}

static uint32_t scaled_axis(uint32_t v, float s, bool up) {
    const double x = double(v) * double(s);
    const double y = up ? std::ceil(x - 1e-9) : std::floor(x + 1e-9);
    return y < 1.0 ? 1u : uint32_t(y);
}

static int run_two_pass(Context& ctx, const Options& o) {
    Options po = o; po.frag = o.prepass; po.vert = o.prepass_vert;
    ShaderPair psp = load_shaders(po);
    if (!psp.ok) return 1;
    Options mo = o; mo.vert.clear(); mo.geometry = Geometry::Quad; mo.viewport_count = 1;
    ShaderPair msp = load_shaders(mo);
    if (!msp.ok) return 1;

    std::vector<VkFormat> fmts;
    for (const auto& f : o.prepass_formats) fmts.push_back(parse_target_format(f));
    if (fmts.empty()) fmts.push_back(VK_FORMAT_R8G8B8A8_UNORM);
    const uint32_t nT = static_cast<uint32_t>(fmts.size());

    const VkExtent2D outExt{o.width, o.height};
    const VkExtent2D preExt{scaled_axis(o.width, o.prepass_scale, o.prepass_round_up),
                            scaled_axis(o.height, o.prepass_scale, o.prepass_round_up)};
    std::printf("[shadertool] first pass %ux%u (rounded %s), second pass %ux%u\n",
                preExt.width, preExt.height, o.prepass_round_up ? "up" : "down",
                outExt.width, outExt.height);

    std::vector<VkImage> pImg(nT, VK_NULL_HANDLE);
    std::vector<VkDeviceMemory> pMem(nT, VK_NULL_HANDLE);
    std::vector<VkImageView> pView(nT, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < nT; ++i)
        create_image(ctx, preExt, fmts[i], VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &pImg[i], &pMem[i], &pView[i]);
    RenderTarget pre;                       // just for its depth image
    pre.extent = preExt;
    create_image(ctx, preExt, pre.depth_format, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_IMAGE_ASPECT_DEPTH_BIT, &pre.depth, &pre.depth_mem, &pre.depth_view);

    RenderTarget rt;
    rt.extent = outExt;
    rt.color_format = VK_FORMAT_R8G8B8A8_UNORM;
    create_image(ctx, outExt, rt.color_format,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 VK_IMAGE_ASPECT_COLOR_BIT, &rt.color, &rt.color_mem, &rt.color_view);
    create_image(ctx, outExt, rt.depth_format, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_IMAGE_ASPECT_DEPTH_BIT, &rt.depth, &rt.depth_mem, &rt.depth_view);

    Mesh mesh = o.geometry_file.empty() ? make_geometry(ctx, o.geometry)
                                        : make_mesh_from_file(ctx, o.geometry_file);
    Mesh quad = make_geometry(ctx, Geometry::Quad);

    // Nearest and clamped: integer targets cannot be filtered at all, and an
    // exact read is what a deferred pass wants.
    VkSampler sampler = VK_NULL_HANDLE;
    {
        VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        si.magFilter = VK_FILTER_NEAREST; si.minFilter = VK_FILTER_NEAREST;
        si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        si.maxLod = 0.0f;
        check(vkCreateSampler(ctx.device, &si, nullptr, &sampler), "vkCreateSampler(two-pass)");
    }
    // Storage buffers for the second pass: what a resolve pass needs to rebuild
    // a triangle from its id — vertex positions, indices.
    const uint32_t nB = static_cast<uint32_t>(o.resolve_buffers.size());
    std::vector<VkBuffer> rBuf(nB, VK_NULL_HANDLE);
    std::vector<VkDeviceMemory> rMem(nB, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < nB; ++i) {
        std::ifstream f(o.resolve_buffers[i], std::ios::binary);
        if (!f) throw std::runtime_error("cannot open --resolve-buffer file: " + o.resolve_buffers[i]);
        std::vector<char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (bytes.empty()) throw std::runtime_error("--resolve-buffer file is empty: " + o.resolve_buffers[i]);
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes.size(); bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &rBuf[i]), "vkCreateBuffer(--resolve-buffer)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, rBuf[i], &req);
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &mai, nullptr, &rMem[i]), "vkAllocateMemory(--resolve-buffer)");
        check(vkBindBufferMemory(ctx.device, rBuf[i], rMem[i], 0), "vkBindBufferMemory(--resolve-buffer)");
        void* m = nullptr;
        check(vkMapMemory(ctx.device, rMem[i], 0, bytes.size(), 0, &m), "vkMapMemory(--resolve-buffer)");
        std::memcpy(m, bytes.data(), bytes.size());
        vkUnmapMemory(ctx.device, rMem[i]);
    }
    // A material texture for the second pass: what a deferred-texturing resolve
    // samples with the coordinates it rebuilt. Mipmapped and linearly filtered,
    // because mip selection is exactly what such a resolve gets wrong.
    Texture resolveTex{};
    const uint32_t nX = o.resolve_texture.empty() ? 0u : 1u;
    if (nX) resolveTex = load_texture(ctx, o.resolve_texture, "linear", true);
    TextureBinding sb;
    {
        std::vector<VkDescriptorSetLayoutBinding> lb(nT + nB + nX);
        for (uint32_t i = 0; i < nT + nB + nX; ++i) {
            lb[i] = {};
            lb[i].binding = i;
            lb[i].descriptorType = (i < nT || i >= nT + nB) ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
                                                            : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            lb[i].descriptorCount = 1; lb[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = nT + nB + nX; dl.pBindings = lb.data();
        check(vkCreateDescriptorSetLayout(ctx.device, &dl, nullptr, &sb.layout), "two-pass set layout");
        VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, nT + nX},
                                   {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nB > 0 ? nB : 1u}};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1; pi.poolSizeCount = nB > 0 ? 2u : 1u; pi.pPoolSizes = ps;
        check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &sb.pool), "two-pass pool");
        VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        sa.descriptorPool = sb.pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sb.layout;
        check(vkAllocateDescriptorSets(ctx.device, &sa, &sb.set), "two-pass set");
        std::vector<VkDescriptorImageInfo> ii(nT + nX);
        std::vector<VkDescriptorBufferInfo> bb(nB);
        std::vector<VkWriteDescriptorSet> w(nT + nB + nX);
        for (uint32_t i = 0; i < nT + nB + nX; ++i) {
            w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            w[i].dstSet = sb.set; w[i].dstBinding = i; w[i].descriptorCount = 1;
            if (i < nT) {
                ii[i] = {sampler, pView[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
                w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &ii[i];
            } else if (i < nT + nB) {
                bb[i - nT] = {rBuf[i - nT], 0, VK_WHOLE_SIZE};
                w[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[i].pBufferInfo = &bb[i - nT];
            } else {
                ii[nT] = {resolveTex.sampler, resolveTex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
                w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &ii[nT];
            }
        }
        vkUpdateDescriptorSets(ctx.device, nT + nB + nX, w.data(), 0, nullptr);
    }

    Pipeline prePipe = create_pipeline(ctx, psp.vs, psp.fs, fmts[0], pre.depth_format,
                                       mesh.uses_vertex_input, 1u, VK_NULL_HANDLE, nT, &fmts);
    Pipeline mainPipe = create_pipeline(ctx, msp.vs, msp.fs, rt.color_format, rt.depth_format,
                                        false, 1u, sb.layout, 1u);

    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.queueFamilyIndex = ctx.queue_family;
    VkCommandPool pool = VK_NULL_HANDLE;
    check(vkCreateCommandPool(ctx.device, &pci, nullptr, &pool), "vkCreateCommandPool(two-pass)");
    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool; cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbi.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd), "vkAllocateCommandBuffers(two-pass)");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer(two-pass)");

    // ---- first pass ----
    for (VkImage img : pImg)
        transition(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
    transition(cmd, pre.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);
    PushConstants pc1{};
    fill_push(pc1, o, preExt, o.fixed_time, 0, 0.0f, 0.0f);
    const std::vector<VkImageView> extra(pView.begin() + 1, pView.end());
    // --stats counts the FIRST pass: the geometry pass, where overdraw lives.
    // The second pass is full-screen and runs once per pixel whatever was drawn.
    StatsQuery stats{};
    if (o.stats) {
        stats = create_stats(ctx, false);
        vkCmdResetQueryPool(cmd, stats.pool, 0, 1);
        vkCmdBeginQuery(cmd, stats.pool, 0, 0);
    }
    record_frame(cmd, prePipe, mesh, pView[0], pre.depth_view, preExt, pc1, 1u, VK_NULL_HANDLE, extra, nullptr);
    if (stats.pool) vkCmdEndQuery(cmd, stats.pool, 0);

    // ---- the hand-over: writes finished and visible, layout for sampling ----
    for (VkImage img : pImg)
        transition(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

    // ---- second pass ----
    transition(cmd, rt.color, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
    transition(cmd, rt.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);
    PushConstants pc2{};
    fill_push(pc2, o, outExt, o.fixed_time, 0, 0.0f, 0.0f);
    record_frame(cmd, mainPipe, quad, rt.color_view, rt.depth_view, outExt, pc2, 1u, sb.set, {}, nullptr);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(two-pass)");

    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence = VK_NULL_HANDLE;
    check(vkCreateFence(ctx.device, &fi, nullptr, &fence), "vkCreateFence(two-pass)");
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
    check(vkQueueSubmit(ctx.queue, 1, &si, fence), "vkQueueSubmit(two-pass)");
    check(vkWaitForFences(ctx.device, 1, &fence, VK_TRUE, UINT64_MAX), "vkWaitForFences(two-pass)");

    write_png(ctx, rt.color, rt.color_format, outExt, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, pool, o.out);
    if (stats.pool) {
        std::printf("[stats] first pass only:\n");
        print_stats(ctx, stats);
        vkDestroyQueryPool(ctx.device, stats.pool, nullptr);
    }

    vkDestroyFence(ctx.device, fence, nullptr);
    vkDestroyCommandPool(ctx.device, pool, nullptr);
    prePipe.destroy(ctx.device);
    mainPipe.destroy(ctx.device);
    sb.destroy(ctx.device);
    vkDestroySampler(ctx.device, sampler, nullptr);
    for (uint32_t i = 0; i < nB; ++i) {
        vkDestroyBuffer(ctx.device, rBuf[i], nullptr);
        vkFreeMemory(ctx.device, rMem[i], nullptr);
    }
    if (nX) resolveTex.destroy(ctx.device);
    for (uint32_t i = 0; i < nT; ++i) {
        vkDestroyImageView(ctx.device, pView[i], nullptr);
        vkDestroyImage(ctx.device, pImg[i], nullptr);
        vkFreeMemory(ctx.device, pMem[i], nullptr);
    }
    pre.destroy(ctx.device);
    quad.destroy(ctx.device);
    mesh.destroy(ctx.device);
    rt.destroy(ctx.device);
    return 0;
}

static int run_headless(Context& ctx, const Options& o, const ShaderPair& sp) {
    RenderTarget rt;
    rt.extent = {o.width, o.height};
    rt.color_format = VK_FORMAT_R8G8B8A8_UNORM;
    create_image(ctx, rt.extent, rt.color_format,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 VK_IMAGE_ASPECT_COLOR_BIT, &rt.color, &rt.color_mem, &rt.color_view);
    create_image(ctx, rt.extent, rt.depth_format,
                 VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                 VK_IMAGE_ASPECT_DEPTH_BIT, &rt.depth, &rt.depth_mem, &rt.depth_view, g_samples);
    VkImage msColor = VK_NULL_HANDLE; VkDeviceMemory msMem = VK_NULL_HANDLE; VkImageView msView = VK_NULL_HANDLE;
    if (g_samples != VK_SAMPLE_COUNT_1_BIT) {
        if (o.targets > 1) throw std::runtime_error("--samples works with one colour target only");
        create_image(ctx, rt.extent, rt.color_format, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &msColor, &msMem, &msView, g_samples);
        g_resolveView = rt.color_view;
    }

    // Extra colour attachments for --targets. Same format and extent as the
    // first: a visibility buffer's targets differ in what they hold, not in
    // how they are laid out.
    for (uint32_t i = 1; i < o.targets; ++i) {
        VkImage img = VK_NULL_HANDLE;
        VkDeviceMemory mem = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        create_image(ctx, rt.extent, rt.color_format,
                     VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                     VK_IMAGE_ASPECT_COLOR_BIT, &img, &mem, &view);
        rt.extra_color.push_back(img);
        rt.extra_mem.push_back(mem);
        rt.extra_views.push_back(view);
    }

    Mesh mesh = o.geometry_file.empty() ? make_geometry(ctx, o.geometry)
                                        : make_mesh_from_file(ctx, o.geometry_file);

    Texture texture;
    TextureBinding texBinding;
    // A 2D texture and a cubemap are mutually exclusive: both bind at set 0,
    // binding 0, and the shader declares one or the other. Whichever was asked
    // for is loaded, checked, and bound by the same three lines below.
    if (!o.texture.empty()) {
        texture = load_texture(ctx, o.texture, texture_sampling(o), o.texture_mips);
    } else if (!o.cubemap.empty()) {
        texture = load_cubemap(ctx, o.cubemap, o.texture_filter != "nearest");
    }
    if (!o.texture.empty() || !o.cubemap.empty()) {
        if (!texture.valid) { mesh.destroy(ctx.device); rt.destroy(ctx.device); return 1; }
        texBinding = bind_texture(ctx, texture);
    }

    // A shader that declares a sampler but was given no image would create a
    // pipeline whose layout has no descriptor set, and binding nothing at draw
    // time is a crash rather than a diagnostic. Catch it here, where we can say
    // which flag is missing.
    if (texBinding.layout == VK_NULL_HANDLE && sp.uses_sampler) {
        std::fprintf(stderr,
            "[shadertool] this shader samples a texture but none was supplied.\n"
            "             Add --texture <file> for a sampler2D, or --cubemap\n"
            "             <six,comma,separated,faces> for a samplerCube. In a\n"
            "             spec file the keywords are 'texture' and 'cubemap'.\n");
        mesh.destroy(ctx.device);
        rt.destroy(ctx.device);
        return 1;
    }

    // The instance list for --cull-instances: written by the cull pass at its
    // binding 2, read by the vertex shader at set 0, binding 0. Created before
    // the pipeline because the pipeline's layout must include its set.
    VkBuffer instBuf = VK_NULL_HANDLE;
    VkDeviceMemory instMem = VK_NULL_HANDLE;
    if (o.cull_instances) {
        if (o.cull.empty()) throw std::runtime_error("--cull-instances needs --cull");
        if (texBinding.layout != VK_NULL_HANDLE)
            throw std::runtime_error("--cull-instances uses set 0 for the instance list; it cannot be combined with a texture");
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = VkDeviceSize(o.objects) * sizeof(uint32_t);
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &instBuf), "vkCreateBuffer(instances)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, instBuf, &req);
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &mai, nullptr, &instMem), "vkAllocateMemory(instances)");
        check(vkBindBufferMemory(ctx.device, instBuf, instMem, 0), "vkBindBufferMemory(instances)");

        VkDescriptorSetLayoutBinding lb{};
        lb.binding = 0; lb.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        lb.descriptorCount = 1; lb.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = 1; dl.pBindings = &lb;
        check(vkCreateDescriptorSetLayout(ctx.device, &dl, nullptr, &texBinding.layout), "instance set layout");
        VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1; pi.poolSizeCount = 1; pi.pPoolSizes = &ps;
        check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &texBinding.pool), "instance pool");
        VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        sa.descriptorPool = texBinding.pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &texBinding.layout;
        check(vkAllocateDescriptorSets(ctx.device, &sa, &texBinding.set), "instance set");
        VkDescriptorBufferInfo dbi{instBuf, 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = texBinding.set; w.dstBinding = 0; w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &dbi;
        vkUpdateDescriptorSets(ctx.device, 1, &w, 0, nullptr);
    }

    Pipeline pipe = create_pipeline(ctx, sp.vs, sp.fs, rt.color_format, rt.depth_format,
                                    mesh.uses_vertex_input, o.viewport_count,
                                    texBinding.layout,
                                    o.targets);

    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = ctx.queue_family;
    VkCommandPool pool = VK_NULL_HANDLE;
    check(vkCreateCommandPool(ctx.device, &pci, nullptr, &pool), "vkCreateCommandPool");

    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool;
    cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbi.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd), "vkAllocateCommandBuffers");

    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence = VK_NULL_HANDLE;
    check(vkCreateFence(ctx.device, &fi, nullptr, &fence), "vkCreateFence");

    VkImageLayout color_layout = VK_IMAGE_LAYOUT_UNDEFINED;
    // Created once, outside the frame loop: the draw arguments are the same
    // every frame here, and recreating a GPU buffer per frame would be a
    // strange thing for the tool to demonstrate.
    IndirectBuffer indirect{};
    CullPass cullPass{};
    StatsQuery stats{};
    if (o.stats) stats = create_stats(ctx, false);
    std::vector<VkDrawIndirectCommand> table;
    if (!o.indirect_table.empty()) table = load_indirect_table(o.indirect_table);
    if (!o.cull.empty()) {
        if (o.objects == 0) throw std::runtime_error("--cull needs --objects <n>");
        if (mesh.uses_vertex_input) throw std::runtime_error(
            "--cull draws with the built-in quad geometry; the vertex shader places each object");
        // Room for every object; the cull shader decides how many are drawn.
        indirect = create_indirect(ctx, o.objects, 3u, false, o.objects, nullptr);
        indirect.instanceBuffer = instBuf;     // the indirect buffers own it from here
        indirect.instanceMemory = instMem;
        cullPass = create_cull(ctx, o.cull, o.objects, indirect);
    }
    const uint32_t submitted = !o.cull.empty() ? 0u
                             : table.empty() ? o.indirect_draws : uint32_t(table.size());
    if (submitted > 0) {
        if (o.indirect_gpu_count > submitted) {
            throw std::runtime_error("--indirect-count cannot exceed the number of commands "
                                     "submitted: the CPU-side maximum is a hard ceiling");
        }
        indirect = create_indirect(ctx, submitted,
                                   mesh.uses_vertex_input ? mesh.index_count : 3u,
                                   mesh.uses_vertex_input, o.indirect_gpu_count,
                                   table.empty() ? nullptr : &table);
    }

    std::vector<double> frameMs;                  // --bench: each frame, submit to fence, on the CPU's clock
    for (uint32_t frame = 0; frame < o.frames; ++frame) {
        check(vkResetCommandBuffer(cmd, 0), "vkResetCommandBuffer");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

        transition(cmd, rt.color, VK_IMAGE_ASPECT_COLOR_BIT, color_layout,
                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        if (msColor) transition(cmd, msColor, VK_IMAGE_ASPECT_COLOR_BIT, color_layout,
                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        // Every attachment needs the same transition. Missing one produces a
        // validation error naming the image rather than the attachment index,
        // which is why it takes a moment to place.
        for (VkImage img : rt.extra_color) {
            transition(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, color_layout,
                       VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                       0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                       VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                       VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        }
        transition(cmd, rt.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                   VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                   0, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                   VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);

        PushConstants pc{};
        fill_push(pc, o, rt.extent, o.fixed_time, int(frame), 0.0f, 0.0f);
        // Culling happens outside the render pass: a dispatch cannot be
        // recorded inside one.
        if (cullPass.pipeline != VK_NULL_HANDLE) record_cull(cmd, cullPass, indirect, pc);
        if (stats.pool) {
            vkCmdResetQueryPool(cmd, stats.pool, 0, 1);
            vkCmdBeginQuery(cmd, stats.pool, 0, 0);
        }
        record_frame(cmd, pipe, mesh, msView ? msView : rt.color_view, rt.depth_view, rt.extent, pc,
                     o.viewport_count, texBinding.set,
                 rt.extra_views,
                 indirect.buffer != VK_NULL_HANDLE ? &indirect : nullptr);
        if (stats.pool) vkCmdEndQuery(cmd, stats.pool, 0);

        check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
        color_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cmd;
        check(vkResetFences(ctx.device, 1, &fence), "vkResetFences");
        const auto submitted_at = std::chrono::steady_clock::now();
        check(vkQueueSubmit(ctx.queue, 1, &si, fence), "vkQueueSubmit");
        check(vkWaitForFences(ctx.device, 1, &fence, VK_TRUE, UINT64_MAX), "vkWaitForFences");
        frameMs.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - submitted_at).count());
    }
    if (o.bench && !frameMs.empty()) {
        std::printf("[shadertool] bench: %u x %u, %zu frame%s\n", o.width, o.height, frameMs.size(), frameMs.size() == 1 ? "" : "s");
        std::printf("[shadertool]   frame 1: %.2f ms (it may include the driver compiling the shader)\n", frameMs[0]);
        if (frameMs.size() > 1) {
            std::vector<double> rest(frameMs.begin() + 1, frameMs.end());
            std::sort(rest.begin(), rest.end());
            std::printf("[shadertool]   frames 2 to %zu: best %.2f ms, median %.2f ms, worst %.2f ms\n", frameMs.size(),
                        rest.front(), rest[rest.size() / 2], rest.back());
        }
    }

    // With one target the output keeps its given name. With several it becomes
    // out0.png, out1.png and so on, because a visibility buffer's attachments
    // are looked at separately.
    if (rt.extra_views.empty()) {
        write_png(ctx, rt.color, rt.color_format, rt.extent, color_layout, pool, o.out);
    } else {
        auto numbered = [&](uint32_t i) {
            const std::string base = o.out.size() > 4 ? o.out.substr(0, o.out.size() - 4) : o.out;
            return base + std::to_string(i) + ".png";
        };
        write_png(ctx, rt.color, rt.color_format, rt.extent, color_layout, pool, numbered(0));
        for (size_t i = 0; i < rt.extra_color.size(); ++i) {
            write_png(ctx, rt.extra_color[i], rt.color_format, rt.extent,
                      color_layout, pool, numbered(uint32_t(i + 1)));
        }
    }

    for (size_t i = 0; i < rt.extra_color.size(); ++i) {
        vkDestroyImageView(ctx.device, rt.extra_views[i], nullptr);
        vkDestroyImage(ctx.device, rt.extra_color[i], nullptr);
        vkFreeMemory(ctx.device, rt.extra_mem[i], nullptr);
    }
    if (stats.pool) {
        print_stats(ctx, stats);
        vkDestroyQueryPool(ctx.device, stats.pool, nullptr);
    }
    vkDestroyFence(ctx.device, fence, nullptr);
    destroy_cull(ctx, cullPass);
    destroy_indirect(ctx, indirect);
    vkDestroyCommandPool(ctx.device, pool, nullptr);
    pipe.destroy(ctx.device);
    texBinding.destroy(ctx.device);
    texture.destroy(ctx.device);
    mesh.destroy(ctx.device);
    if (msColor) { vkDestroyImageView(ctx.device, msView, nullptr); vkDestroyImage(ctx.device, msColor, nullptr); vkFreeMemory(ctx.device, msMem, nullptr); }
    g_resolveView = VK_NULL_HANDLE;
    rt.destroy(ctx.device);
    return 0;
}

struct FrameSync {
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkSemaphore image_available = VK_NULL_HANDLE;
    VkFence in_flight = VK_NULL_HANDLE;
};

static int run_window(Context& ctx, Options& o, GLFWwindow* win, ShaderPair& sp) {
    Swapchain sc;
    create_swapchain(ctx, sc, win, VK_NULL_HANDLE);

    Mesh mesh = make_geometry(ctx, o.geometry);

    // Textures work here exactly as they do headless. This was missing for a
    // long time, and the symptom was not a missing image: the pipeline layout
    // had no descriptor set, so a shader declaring a sampler crashed at draw.
    Texture texture;
    TextureBinding texBinding;
    if (!o.texture.empty()) {
        texture = load_texture(ctx, o.texture, texture_sampling(o), o.texture_mips);
    } else if (!o.cubemap.empty()) {
        texture = load_cubemap(ctx, o.cubemap, o.texture_filter != "nearest");
    }
    if (!o.texture.empty() || !o.cubemap.empty()) {
        if (!texture.valid) { mesh.destroy(ctx.device); return 1; }
        texBinding = bind_texture(ctx, texture);
    }
    if (texBinding.layout == VK_NULL_HANDLE && sp.uses_sampler) {
        std::fprintf(stderr,
            "[shadertool] this shader samples a texture but none was supplied.\n"
            "             Add --texture <file> or --cubemap <six,faces>.\n");
        mesh.destroy(ctx.device);
        return 1;
    }

    Pipeline pipe = create_pipeline(ctx, sp.vs, sp.fs, sc.format, sc.depth_format,
                                    mesh.uses_vertex_input, o.viewport_count,
                                    texBinding.layout);

    constexpr uint32_t FRAMES_IN_FLIGHT = 2;
    FrameSync frames[FRAMES_IN_FLIGHT];
    for (auto& f : frames) {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        pci.queueFamilyIndex = ctx.queue_family;
        check(vkCreateCommandPool(ctx.device, &pci, nullptr, &f.pool), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cbi.commandPool = f.pool;
        cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbi.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(ctx.device, &cbi, &f.cmd), "vkAllocateCommandBuffers");
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        check(vkCreateSemaphore(ctx.device, &si, nullptr, &f.image_available), "vkCreateSemaphore");
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        check(vkCreateFence(ctx.device, &fi, nullptr, &f.in_flight), "vkCreateFence");
    }

    // One render-finished semaphore per swapchain image. Tying it to the image
    // rather than to the frame index is what keeps present correct when the
    // swapchain has a different image count than FRAMES_IN_FLIGHT.
    std::vector<VkSemaphore> render_finished(sc.images.size());
    for (auto& s : render_finished) {
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        check(vkCreateSemaphore(ctx.device, &si, nullptr, &s), "vkCreateSemaphore(render)");
    }

    auto mtime = [](const std::string& p) -> long long {
        std::error_code ec;
        auto t = std::filesystem::last_write_time(p, ec);
        if (ec) return 0;
        return t.time_since_epoch().count();
    };
    long long frag_stamp = mtime(o.frag);
    long long vert_stamp = o.vert.empty() ? 0 : mtime(o.vert);

    const auto start = std::chrono::steady_clock::now();
    double paused_at = 0.0;
    bool paused = false;
    uint32_t frame_index = 0;
    int frame_counter = 0;
    bool want_screenshot = false;
    bool key_r_down = false, key_s_down = false, key_space_down = false;

    std::printf("[shadertool] running. R reload, S screenshot, Space pause, ESC quit\n");

    // A frame budget applies windowed as well as headless. Without it the only
    // way out is closing the window, which means no automated test can ever
    // exercise this path — and it is the path with the swapchain in it.
    uint32_t rendered = 0;
    const bool limited = o.frames > 1;
    while (!glfwWindowShouldClose(win)) {
        if (limited && rendered >= o.frames) { break; }
        if (o.seconds > 0.0f && std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() >= o.seconds) break;
        ++rendered;
        glfwPollEvents();

        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS) break;

        const bool r_now = glfwGetKey(win, GLFW_KEY_R) == GLFW_PRESS;
        const bool s_now = glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS;
        const bool sp_now = glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS;
        const bool reload_pressed = r_now && !key_r_down;
        if (s_now && !key_s_down) want_screenshot = true;
        if (sp_now && !key_space_down) paused = !paused;
        key_r_down = r_now; key_s_down = s_now; key_space_down = sp_now;

        const long long fs = mtime(o.frag);
        const long long vs = o.vert.empty() ? 0 : mtime(o.vert);
        const bool changed = (fs != frag_stamp) || (vs != vert_stamp);
        if (changed || reload_pressed) {
            frag_stamp = fs; vert_stamp = vs;
            ShaderPair next = load_shaders(o);
            if (next.ok) {
                vkDeviceWaitIdle(ctx.device);
                Pipeline np;
                bool built = true;
                try {
                    np = create_pipeline(ctx, next.vs, next.fs, sc.format, sc.depth_format,
                                         mesh.uses_vertex_input, o.viewport_count,
                                         texBinding.layout);
                } catch (const std::exception& e) {
                    std::fprintf(stderr, "[shadertool] pipeline rebuild failed: %s\n", e.what());
                    built = false;
                }
                if (built) {
                    pipe.destroy(ctx.device);
                    pipe = np;
                    sp = std::move(next);
                    std::printf("[shadertool] reloaded %s\n", o.frag.c_str());
                }
            } else {
                std::fprintf(stderr, "[shadertool] keeping previous shader\n");
            }
        }

        check(vkWaitForFences(ctx.device, 1, &frames[frame_index].in_flight, VK_TRUE, UINT64_MAX),
              "vkWaitForFences");

        uint32_t image_index = 0;
        VkResult acq = vkAcquireNextImageKHR(ctx.device, sc.swapchain, UINT64_MAX,
                                             frames[frame_index].image_available,
                                             VK_NULL_HANDLE, &image_index);
        if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
            vkDeviceWaitIdle(ctx.device);
            VkSwapchainKHR old = sc.swapchain;
            Swapchain fresh;
            fresh.depth_format = sc.depth_format;
            create_swapchain(ctx, fresh, win, old);
            for (auto s : render_finished) vkDestroySemaphore(ctx.device, s, nullptr);
            sc.destroy(ctx.device);
            sc = fresh;
            render_finished.resize(sc.images.size());
            for (auto& s : render_finished) {
                VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
                check(vkCreateSemaphore(ctx.device, &si, nullptr, &s), "vkCreateSemaphore(render)");
            }
            continue;
        }
        if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) check(acq, "vkAcquireNextImageKHR");

        check(vkResetFences(ctx.device, 1, &frames[frame_index].in_flight), "vkResetFences");

        double now = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        if (paused) now = paused_at; else paused_at = now;

        double mx = 0.0, my = 0.0;
        glfwGetCursorPos(win, &mx, &my);

        VkCommandBuffer cmd = frames[frame_index].cmd;
        check(vkResetCommandBuffer(cmd, 0), "vkResetCommandBuffer");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

        transition(cmd, sc.images[image_index], VK_IMAGE_ASPECT_COLOR_BIT,
                   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                   0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        transition(cmd, sc.depth, VK_IMAGE_ASPECT_DEPTH_BIT,
                   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                   0, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                   VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);

        PushConstants pc{};
        fill_push(pc, o, sc.extent, float(now), frame_counter, float(mx), float(my));
        record_frame(cmd, pipe, mesh, sc.views[image_index], sc.depth_view, sc.extent, pc,
                     o.viewport_count, texBinding.set);

        transition(cmd, sc.images[image_index], VK_IMAGE_ASPECT_COLOR_BIT,
                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                   VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0,
                   VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                   VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

        check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");

        const VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &frames[frame_index].image_available;
        si.pWaitDstStageMask = &wait_stage;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cmd;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores = &render_finished[image_index];
        check(vkQueueSubmit(ctx.queue, 1, &si, frames[frame_index].in_flight), "vkQueueSubmit");

        VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &render_finished[image_index];
        pi.swapchainCount = 1;
        pi.pSwapchains = &sc.swapchain;
        pi.pImageIndices = &image_index;
        VkResult pres = vkQueuePresentKHR(ctx.queue, &pi);
        if (pres != VK_SUCCESS && pres != VK_SUBOPTIMAL_KHR && pres != VK_ERROR_OUT_OF_DATE_KHR)
            check(pres, "vkQueuePresentKHR");

        if (want_screenshot) {
            want_screenshot = false;
            vkDeviceWaitIdle(ctx.device);
            write_png(ctx, sc.images[image_index], sc.format, sc.extent,
                      VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, frames[frame_index].pool, o.out);
        }

        frame_index = (frame_index + 1) % FRAMES_IN_FLIGHT;
        ++frame_counter;
    }

    vkDeviceWaitIdle(ctx.device);
    for (auto s : render_finished) vkDestroySemaphore(ctx.device, s, nullptr);
    for (auto& f : frames) {
        vkDestroyFence(ctx.device, f.in_flight, nullptr);
        vkDestroySemaphore(ctx.device, f.image_available, nullptr);
        vkDestroyCommandPool(ctx.device, f.pool, nullptr);
    }
    pipe.destroy(ctx.device);
    texBinding.destroy(ctx.device);
    texture.destroy(ctx.device);
    mesh.destroy(ctx.device);
    sc.destroy(ctx.device);
    return 0;
}

// =============================================================================
// main
// =============================================================================


// =============================================================================
//  Indirect draws
//
//  The point of Part 4 is that the CPU stops deciding what to draw. Here the
//  draw arguments live in a GPU buffer, so a compute shader could have written
//  them. The CPU still fills it for now, because a learner's first indirect
//  draw should differ from a normal one in exactly one respect.
//
//  With --indirect-count the count comes from the GPU too, which is the form
//  that makes a capture show one command where there were a thousand draws.
// =============================================================================

// =============================================================================
//  Compute
//
//  A compute shader has no rasteriser, no vertices and no render pass. It
//  writes directly into a storage image, which is then read back and saved as
//  a PNG exactly as the headless render path does.
//
//  The image is bound at set 0, binding 0 as a VK_DESCRIPTOR_TYPE_STORAGE_IMAGE
//  in the GENERAL layout — storage images cannot use the optimal layouts a
//  sampled image would, because the shader writes arbitrary texels rather than
//  the hardware writing through the ROP.
// =============================================================================
static int run_compute(Context& ctx, const Options& o) {
    CompileResult c = compile_glsl(o.compute, "comp");
    if (!c.ok) {
        std::fprintf(stderr, "\n--- compute shader failed to compile ---\n%s\n", c.log.c_str());
        return 1;
    }

    const uint32_t W = o.width, H = o.height;
    // The output image. r8ui is what a shading-rate image is: one byte a texel.
    if (o.compute_format != "rgba8" && o.compute_format != "r8ui")
        throw std::runtime_error("--compute-format: rgba8 or r8ui, not '" + o.compute_format + "'");
    const VkFormat outFmt = (o.compute_format == "r8ui") ? VK_FORMAT_R8_UINT : VK_FORMAT_R8G8B8A8_UNORM;

    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = outFmt;
        ii.extent = {W, H, 1};
        ii.mipLevels = 1;
        ii.arrayLayers = 1;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.tiling = VK_IMAGE_TILING_OPTIMAL;
        ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                   VK_IMAGE_USAGE_TRANSFER_DST_BIT;   // DST: cleared before the dispatch
        ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        check(vkCreateImage(ctx.device, &ii, nullptr, &image), "vkCreateImage(storage)");
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(ctx.device, image, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &mem), "vkAllocateMemory(storage)");
        check(vkBindImageMemory(ctx.device, image, mem, 0), "vkBindImageMemory(storage)");
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = outFmt;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(ctx.device, &vi, nullptr, &view), "vkCreateImageView(storage)");
    }

    // Optional storage buffer at binding 1, filled from a file byte for byte.
    // shadertool imposes no layout on it: whatever layout the bytes were
    // written in is what the shader reads, which is exactly how a CPU struct
    // that disagrees with std430 fails in a real renderer.
    VkBuffer inBuf = VK_NULL_HANDLE;
    VkDeviceMemory inMem = VK_NULL_HANDLE;
    VkDeviceSize inSize = 0;
    if (!o.buffer.empty()) {
        std::ifstream f(o.buffer, std::ios::binary);
        if (!f) throw std::runtime_error("cannot open --buffer file: " + o.buffer);
        std::vector<char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (bytes.empty()) throw std::runtime_error("--buffer file is empty: " + o.buffer);
        inSize = bytes.size();
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = inSize; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &inBuf), "vkCreateBuffer(--buffer)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, inBuf, &req);
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &mai, nullptr, &inMem), "vkAllocateMemory(--buffer)");
        check(vkBindBufferMemory(ctx.device, inBuf, inMem, 0), "vkBindBufferMemory(--buffer)");
        void* m = nullptr;
        check(vkMapMemory(ctx.device, inMem, 0, inSize, 0, &m), "vkMapMemory(--buffer)");
        std::memcpy(m, bytes.data(), bytes.size());
        vkUnmapMemory(ctx.device, inMem);
    }
    // Optional image to read, at binding 1: a sampler2D, nearest, no mips —
    // the previous frame a shading-rate pass inspects, for example.
    Texture inTex{};
    if (!o.compute_input.empty()) {
        if (inBuf) throw std::runtime_error("--compute-input and --buffer both want binding 1");
        inTex = load_texture(ctx, o.compute_input, "nearest", false);
    }
    const bool inImage = inTex.image != VK_NULL_HANDLE;
    const uint32_t bindingCount = (inBuf || inImage) ? 2u : 1u;

    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    {
        VkDescriptorSetLayoutBinding b[2]{};
        b[0].binding = 0;
        b[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        b[0].descriptorCount = 1;
        b[0].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        b[1].binding = 1;
        b[1].descriptorType = inImage ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        b[1].descriptorCount = 1;
        b[1].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = bindingCount;
        li.pBindings = b;
        check(vkCreateDescriptorSetLayout(ctx.device, &li, nullptr, &setLayout),
              "vkCreateDescriptorSetLayout(compute)");
        VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},
                                   {inImage ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1;
        pi.poolSizeCount = bindingCount;
        pi.pPoolSizes = ps;
        check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &pool), "vkCreateDescriptorPool");
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool;
        ai.descriptorSetCount = 1;
        ai.pSetLayouts = &setLayout;
        check(vkAllocateDescriptorSets(ctx.device, &ai, &set), "vkAllocateDescriptorSets");
        VkDescriptorImageInfo di{};
        di.imageView = view;
        di.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        VkDescriptorBufferInfo dbi{inBuf, 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w[2]{};
        w[0] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w[0].dstSet = set; w[0].dstBinding = 0; w[0].descriptorCount = 1;
        w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; w[0].pImageInfo = &di;
        w[1] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w[1].dstSet = set; w[1].dstBinding = 1; w[1].descriptorCount = 1;
        VkDescriptorImageInfo dii{inTex.sampler, inTex.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        if (inImage) { w[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[1].pImageInfo = &dii; }
        else         { w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[1].pBufferInfo = &dbi; }
        vkUpdateDescriptorSets(ctx.device, bindingCount, w, 0, nullptr);
    }

    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    {
        VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(PushConstants)};
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount = 1;
        li.pSetLayouts = &setLayout;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &pcr;
        check(vkCreatePipelineLayout(ctx.device, &li, nullptr, &layout), "vkCreatePipelineLayout");
        VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mi.codeSize = c.spirv.size() * sizeof(uint32_t);
        mi.pCode = c.spirv.data();
        VkShaderModule mod = VK_NULL_HANDLE;
        check(vkCreateShaderModule(ctx.device, &mi, nullptr, &mod), "vkCreateShaderModule(comp)");
        VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        ci.stage.module = mod;
        ci.stage.pName = "main";
        ci.layout = layout;
        check(vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &ci, nullptr, &pipeline),
              "vkCreateComputePipelines");
        vkDestroyShaderModule(ctx.device, mod, nullptr);
    }

    // Workgroup counts. The default assumes local_size_x/y of 8, which is what
    // the course's compute lessons use, and rounds up so edge pixels are covered.
    const uint32_t gx = o.dispatch_x ? o.dispatch_x : (W + 7u) / 8u;
    const uint32_t gy = o.dispatch_y ? o.dispatch_y : (H + 7u) / 8u;
    const uint32_t gz = o.dispatch_z ? o.dispatch_z : 1u;

    VkCommandPool cpool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = ctx.queue_family;
        check(vkCreateCommandPool(ctx.device, &pci, nullptr, &cpool), "vkCreateCommandPool(comp)");
        VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cbi.commandPool = cpool;
        cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbi.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd), "vkAllocateCommandBuffers(comp)");
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer(comp)");
    }

    // UNDEFINED to GENERAL. A storage image is written by the shader itself, so
    // GENERAL is the only layout that permits it.
    VkImageMemoryBarrier toGeneral{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    toGeneral.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toGeneral.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    toGeneral.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toGeneral.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toGeneral.image = image;
    toGeneral.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    toGeneral.srcAccessMask = 0;
    toGeneral.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr,
                         1, &toGeneral);

    // Cleared to 0 first: a pixel the shader never writes reads 0 (black), not
    // whatever the memory held before, so a check of it gives the same answer
    // every run.
    const VkClearColorValue zero{};
    vkCmdClearColorImage(cmd, image, VK_IMAGE_LAYOUT_GENERAL, &zero, 1,
                         &toGeneral.subresourceRange);
    VkImageMemoryBarrier cleared = toGeneral;
    cleared.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
    cleared.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    cleared.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr,
                         1, &cleared);

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);
    PushConstants pc{};
    pc.resolution[0] = static_cast<float>(W);
    pc.resolution[1] = static_cast<float>(H);
    pc.time = o.fixed_time;
    vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
    vkCmdDispatch(cmd, gx, gy, gz);

    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(comp)");
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    check(vkQueueSubmit(ctx.queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit(comp)");
    check(vkQueueWaitIdle(ctx.queue), "vkQueueWaitIdle(comp)");

    write_png(ctx, image, outFmt, VkExtent2D{W, H},
              VK_IMAGE_LAYOUT_GENERAL, cpool, o.out);
    const int rc = 0;

    vkDestroyPipeline(ctx.device, pipeline, nullptr);
    vkDestroyPipelineLayout(ctx.device, layout, nullptr);
    vkDestroyDescriptorPool(ctx.device, pool, nullptr);
    vkDestroyDescriptorSetLayout(ctx.device, setLayout, nullptr);
    if (inTex.image) inTex.destroy(ctx.device);
    if (inBuf) vkDestroyBuffer(ctx.device, inBuf, nullptr);
    if (inMem) vkFreeMemory(ctx.device, inMem, nullptr);
    vkDestroyCommandPool(ctx.device, cpool, nullptr);
    vkDestroyImageView(ctx.device, view, nullptr);
    vkDestroyImage(ctx.device, image, nullptr);
    vkFreeMemory(ctx.device, mem, nullptr);
    return rc;
}

// =============================================================================
//  Mesh shaders
//
//  A mesh pipeline replaces the vertex stage and everything before it. There is
//  no vertex input state and no input assembly: the mesh shader emits vertices
//  and primitives directly, and the draw call launches workgroups rather than
//  vertices. That last point is the one that changes how you think about it.
// =============================================================================
static int run_mesh(Context& ctx, const Options& o, const std::vector<uint32_t>& fs) {
    CompileResult ms = compile_glsl(o.mesh, "mesh");
    if (!ms.ok) {
        std::fprintf(stderr, "\n--- mesh shader failed to compile ---\n%s\n", ms.log.c_str());
        return 1;
    }
    CompileResult ts;
    if (!o.task.empty()) {
        ts = compile_glsl(o.task, "task");
        if (!ts.ok) {
            std::fprintf(stderr, "\n--- task shader failed to compile ---\n%s\n", ts.log.c_str());
            return 1;
        }
    }

    auto module = [&](const std::vector<uint32_t>& code) {
        VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mi.codeSize = code.size() * sizeof(uint32_t);
        mi.pCode = code.data();
        VkShaderModule m = VK_NULL_HANDLE;
        check(vkCreateShaderModule(ctx.device, &mi, nullptr, &m), "vkCreateShaderModule(mesh)");
        return m;
    };
    VkShaderModule mMesh = module(ms.spirv);
    VkShaderModule mFrag = module(fs);
    VkShaderModule mTask = o.task.empty() ? VK_NULL_HANDLE : module(ts.spirv);

    std::vector<VkPipelineShaderStageCreateInfo> stages;
    if (mTask) {
        VkPipelineShaderStageCreateInfo t{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        t.stage = VK_SHADER_STAGE_TASK_BIT_EXT; t.module = mTask; t.pName = "main";
        stages.push_back(t);
    }
    VkPipelineShaderStageCreateInfo m{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    m.stage = VK_SHADER_STAGE_MESH_BIT_EXT; m.module = mMesh; m.pName = "main";
    stages.push_back(m);
    VkPipelineShaderStageCreateInfo f{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    f.stage = VK_SHADER_STAGE_FRAGMENT_BIT; f.module = mFrag; f.pName = "main";
    stages.push_back(f);

    const VkShaderStageFlags pcStages = VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT
                                      | (mTask ? VkShaderStageFlags(VK_SHADER_STAGE_TASK_BIT_EXT) : 0u);

    // Storage buffers for the task and mesh shaders, one binding per file, in
    // order. Meshlet data lives here: descriptors, cones, vertices, triangles.
    const uint32_t nBuf = static_cast<uint32_t>(o.mesh_buffers.size());
    std::vector<VkBuffer> bufs(nBuf, VK_NULL_HANDLE);
    std::vector<VkDeviceMemory> mems(nBuf, VK_NULL_HANDLE);
    VkDescriptorSetLayout bufLayout = VK_NULL_HANDLE;
    VkDescriptorPool bufPool = VK_NULL_HANDLE;
    VkDescriptorSet bufSet = VK_NULL_HANDLE;
    if (nBuf > 0) {
        const VkShaderStageFlags bufStages = VK_SHADER_STAGE_MESH_BIT_EXT
                                           | (mTask ? VkShaderStageFlags(VK_SHADER_STAGE_TASK_BIT_EXT) : 0u);
        std::vector<VkDescriptorSetLayoutBinding> lb(nBuf);
        for (uint32_t i = 0; i < nBuf; ++i) {
            lb[i] = {};
            lb[i].binding = i;
            lb[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            lb[i].descriptorCount = 1;
            lb[i].stageFlags = bufStages;
            std::ifstream f(o.mesh_buffers[i], std::ios::binary);
            if (!f) throw std::runtime_error("cannot open --mesh-buffer file: " + o.mesh_buffers[i]);
            std::vector<char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            if (bytes.empty()) throw std::runtime_error("--mesh-buffer file is empty: " + o.mesh_buffers[i]);
            VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bi.size = bytes.size(); bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
            bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            check(vkCreateBuffer(ctx.device, &bi, nullptr, &bufs[i]), "vkCreateBuffer(--mesh-buffer)");
            VkMemoryRequirements req{};
            vkGetBufferMemoryRequirements(ctx.device, bufs[i], &req);
            VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            mai.allocationSize = req.size;
            mai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            check(vkAllocateMemory(ctx.device, &mai, nullptr, &mems[i]), "vkAllocateMemory(--mesh-buffer)");
            check(vkBindBufferMemory(ctx.device, bufs[i], mems[i], 0), "vkBindBufferMemory(--mesh-buffer)");
            void* m = nullptr;
            check(vkMapMemory(ctx.device, mems[i], 0, bytes.size(), 0, &m), "vkMapMemory(--mesh-buffer)");
            std::memcpy(m, bytes.data(), bytes.size());
            vkUnmapMemory(ctx.device, mems[i]);
        }
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = nBuf; dl.pBindings = lb.data();
        check(vkCreateDescriptorSetLayout(ctx.device, &dl, nullptr, &bufLayout), "mesh buffer set layout");
        VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, nBuf};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1; pi.poolSizeCount = 1; pi.pPoolSizes = &ps;
        check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &bufPool), "mesh buffer pool");
        VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        sa.descriptorPool = bufPool; sa.descriptorSetCount = 1; sa.pSetLayouts = &bufLayout;
        check(vkAllocateDescriptorSets(ctx.device, &sa, &bufSet), "mesh buffer set");
        std::vector<VkDescriptorBufferInfo> dbi(nBuf);
        std::vector<VkWriteDescriptorSet> w(nBuf);
        for (uint32_t i = 0; i < nBuf; ++i) {
            dbi[i] = {bufs[i], 0, VK_WHOLE_SIZE};
            w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            w[i].dstSet = bufSet; w[i].dstBinding = i; w[i].descriptorCount = 1;
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[i].pBufferInfo = &dbi[i];
        }
        vkUpdateDescriptorSets(ctx.device, nBuf, w.data(), 0, nullptr);
    }

    VkPushConstantRange pcr{pcStages, 0, sizeof(PushConstants)};
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.pushConstantRangeCount = 1;
    li.pPushConstantRanges = &pcr;
    li.setLayoutCount = bufLayout ? 1u : 0u;
    li.pSetLayouts = bufLayout ? &bufLayout : nullptr;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    check(vkCreatePipelineLayout(ctx.device, &li, nullptr, &layout), "vkCreatePipelineLayout(mesh)");

    const VkFormat colorFmt = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo rci{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rci.colorAttachmentCount = 1;
    rci.pColorAttachmentFormats = &colorFmt;

    VkViewport vp{0, 0, float(o.width), float(o.height), 0, 1};
    VkRect2D sc{{0, 0}, {o.width, o.height}};
    VkPipelineViewportStateCreateInfo vs{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vs.viewportCount = 1; vs.pViewports = &vp; vs.scissorCount = 1; vs.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms2{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms2.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xF;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1; cb.pAttachments = &cba;

    VkGraphicsPipelineCreateInfo gi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    gi.pNext = &rci;
    gi.stageCount = uint32_t(stages.size());
    gi.pStages = stages.data();
    // No vertex input and no input assembly: the mesh shader produces
    // primitives itself. Supplying either here is a validation error.
    gi.pVertexInputState = nullptr;
    gi.pInputAssemblyState = nullptr;
    gi.pViewportState = &vs;
    gi.pRasterizationState = &rs;
    gi.pMultisampleState = &ms2;
    gi.pColorBlendState = &cb;
    gi.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    check(vkCreateGraphicsPipelines(ctx.device, VK_NULL_HANDLE, 1, &gi, nullptr, &pipeline),
          "vkCreateGraphicsPipelines(mesh)");

    // The draw entry point is an extension function, so it is loaded rather
    // than linked.
    auto drawMeshTasks = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(
        vkGetDeviceProcAddr(ctx.device, "vkCmdDrawMeshTasksEXT"));
    if (!drawMeshTasks) throw std::runtime_error("vkCmdDrawMeshTasksEXT is not available");

    VkImage img = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE;
    create_image(ctx, VkExtent2D{o.width, o.height}, colorFmt,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 VK_IMAGE_ASPECT_COLOR_BIT, &img, &mem, &view);

    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.queueFamilyIndex = ctx.queue_family;
    check(vkCreateCommandPool(ctx.device, &pci, nullptr, &pool), "vkCreateCommandPool(mesh)");
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    check(vkAllocateCommandBuffers(ctx.device, &cai, &cmd), "vkAllocateCommandBuffers(mesh)");
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &bi), "vkBeginCommandBuffer(mesh)");

    transition(cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkRenderingAttachmentInfo col{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    col.imageView = view; col.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    col.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; col.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = sc; ri.layerCount = 1;
    ri.colorAttachmentCount = 1; ri.pColorAttachments = &col;
    StatsQuery stats{};
    if (o.stats) {
        stats = create_stats(ctx, true);
        vkCmdResetQueryPool(cmd, stats.pool, 0, 1);
        vkCmdBeginQuery(cmd, stats.pool, 0, 0);
    }
    vkCmdBeginRendering(cmd, &ri);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    if (bufSet) vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &bufSet, 0, nullptr);
    PushConstants pc{};
    fill_push(pc, o, VkExtent2D{o.width, o.height}, o.fixed_time, 0, 0.0f, 0.0f);
    vkCmdPushConstants(cmd, layout, pcStages, 0, sizeof(pc), &pc);
    // Workgroups, not vertices. A launch that rounds up has groups with no
    // work, and the shader must notice — Lesson 89's point.
    drawMeshTasks(cmd, o.mesh_groups[0], o.mesh_groups[1], o.mesh_groups[2]);
    vkCmdEndRendering(cmd);
    if (stats.pool) vkCmdEndQuery(cmd, stats.pool, 0);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(mesh)");

    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
    check(vkQueueSubmit(ctx.queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit(mesh)");
    check(vkQueueWaitIdle(ctx.queue), "vkQueueWaitIdle(mesh)");

    if (stats.pool) {
        print_stats(ctx, stats);
        vkDestroyQueryPool(ctx.device, stats.pool, nullptr);
    }
    write_png(ctx, img, colorFmt, VkExtent2D{o.width, o.height},
              VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, pool, o.out);

    vkDestroyCommandPool(ctx.device, pool, nullptr);
    vkDestroyImageView(ctx.device, view, nullptr);
    vkDestroyImage(ctx.device, img, nullptr);
    vkFreeMemory(ctx.device, mem, nullptr);
    vkDestroyPipeline(ctx.device, pipeline, nullptr);
    if (bufPool) vkDestroyDescriptorPool(ctx.device, bufPool, nullptr);
    if (bufLayout) vkDestroyDescriptorSetLayout(ctx.device, bufLayout, nullptr);
    for (uint32_t i = 0; i < nBuf; ++i) {
        vkDestroyBuffer(ctx.device, bufs[i], nullptr);
        vkFreeMemory(ctx.device, mems[i], nullptr);
    }
    vkDestroyPipelineLayout(ctx.device, layout, nullptr);
    vkDestroyShaderModule(ctx.device, mMesh, nullptr);
    vkDestroyShaderModule(ctx.device, mFrag, nullptr);
    if (mTask) vkDestroyShaderModule(ctx.device, mTask, nullptr);
    return 0;
}

int main(int argc, char** argv) {
    // Status lines unbuffered: in a terminal stdout is line-buffered, but written to a file or a pipe it is fully buffered, and a
    // window-mode run that is stopped rather than finished lost its "running" and "reloaded" lines (found 28 September, by the
    // first automated test of window mode). Line buffering would not do: MSVC's C library treats it as full buffering.
    std::setvbuf(stdout, nullptr, _IONBF, 0);
#if defined(_WIN32)
    // The output is UTF-8 (the "·" in "Lesson 02 · title", the dashes in messages); a Windows console reads it in its
    // own code page and shows "┬╖" (the learner's run, 26 November). 65001 is CP_UTF8.
    SetConsoleOutputCP(65001u);
#endif
    Options o;
    std::string dump_dir;
    try {
        if (!parse_args(argc, argv, o, dump_dir)) return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "argument error: %s\n", e.what());
        return 2;
    }

    // Compute runs instead of drawing: no window, no swapchain, no geometry.
    // It still needs a device, so the branch sits after context creation below.

    if (o.dump_defaults) {
        std::error_code ec;
        std::filesystem::create_directories(dump_dir, ec);
        auto put = [&](const char* name, const char* src) {
            std::ofstream out(std::filesystem::path(dump_dir) / name);
            out << src;
            std::printf("wrote %s/%s\n", dump_dir.c_str(), name);
        };
        put("default_quad.vert", default_quad_vert());
        put("default_mesh.vert", default_mesh_vert());
        put("default.frag", default_frag());
        put("shadertool.glsl", shared_glsl_header());
        return 0;
    }

    // --validate does not need a device at all.
    if (o.validate_only) {
        ShaderPair sp = load_shaders(o);
        if (!sp.ok) return 1;
        std::string v = validate_spirv(sp.vs);
        std::string f = validate_spirv(sp.fs);
        if (!v.empty()) { std::fprintf(stderr, "vertex SPIR-V invalid:\n%s\n", v.c_str()); return 1; }
        if (!f.empty()) { std::fprintf(stderr, "fragment SPIR-V invalid:\n%s\n", f.c_str()); return 1; }
        std::printf("[shadertool] both stages compile and validate cleanly\n");
        return 0;
    }

    // --check renders headless, then judges the image and the compiled module.
    // Judge an image somebody else rendered. The app harness uses this: your
    // engine draws, this checks. No device is created at all.
    if (!o.check_image.empty()) {
        if (o.image_spec.empty()) {
            std::fprintf(stderr, "--check-image needs --spec <file.spec>\n");
            return 2;
        }
        st::CheckSpec spec;
        const std::string parseError = st::ParseSpecFile(o.image_spec, spec);
        if (!parseError.empty()) {
            std::fprintf(stderr, "spec error: %s\n", parseError.c_str());
            return 2;
        }
        int w = 0, h = 0, channels = 0;
        unsigned char* pixels = stbi_load(o.check_image.c_str(), &w, &h, &channels, 4);
        if (pixels == nullptr) {
            std::fprintf(stderr, "could not read image: %s\n", o.check_image.c_str());
            return 2;
        }
        if (w != int(spec.width) || h != int(spec.height)) {
            std::fprintf(stderr,
                "  The image is %dx%d; the assignment expects %ux%u.\n"
                "  Your app should render at the size the spec names.\n",
                w, h, spec.width, spec.height);
            stbi_image_free(pixels);
            return 1;
        }
        auto outcomes = st::CheckImage(spec, pixels, w, h);
        stbi_image_free(pixels);
        const bool ok = st::ReportOutcomes(spec, outcomes, o.verbose);
        return ok ? 0 : 1;
    }

    if (!o.check_spec.empty()) {
        st::CheckSpec spec;
        const std::string parseError = st::ParseSpecFile(o.check_spec, spec);
        if (!parseError.empty()) {
            std::fprintf(stderr, "spec error: %s\n", parseError.c_str());
            return 2;
        }
        o.headless = true;
        o.width = spec.width;
        o.height = spec.height;
        o.fixed_time = spec.time;
        if (spec.viewports > 1u) { o.viewport_count = spec.viewports; o.viewport_arrays = true; }
        if (spec.subgroups) { o.subgroups = true; }
        if (spec.compute) {
            // A compute spec names its shader with --file, the same as a
            // fragment one; the spec decides which stage it is.
            o.compute = o.frag;
            o.headless = true;
            o.dispatch_x = spec.dispatchX;
            o.dispatch_y = spec.dispatchY;
            o.dispatch_z = spec.dispatchZ;
        }
        if (!spec.cubemap.empty()) {
            o.cubemap = spec.cubemap;
            o.texture_filter = spec.textureFilter;
        }
        if (!spec.texture.empty()) {
            o.texture = spec.texture;
            o.texture_filter = spec.textureFilter;
            o.texture_mips = spec.textureMips;
            o.address_u = spec.addressU;
            o.address_v = spec.addressV;
            o.texture_mag = spec.magFilter;
            o.texture_min = spec.minFilter;
            o.texture_mip = spec.mipFilter;
            o.texture_anisotropy = spec.anisotropy;
        }
        if (spec.geometry == "sphere") o.geometry = Geometry::Sphere;
        else if (spec.geometry == "sphere-low") o.geometry = Geometry::SphereLow;
        else if (spec.geometry == "cube") o.geometry = Geometry::Cube;
        else if (spec.geometry == "plane") o.geometry = Geometry::Plane;
        if (spec.lightSet) { o.light[0] = spec.light[0]; o.light[1] = spec.light[1]; o.light[2] = spec.light[2]; }
        o.out = ".frg_check.png";

        // The SPIR-V half needs no device, so do it first. That way a machine
        // with no GPU still tells you whether the method was right, and the
        // checker stays usable over SSH and in CI.
        //
        // A compute spec has one stage rather than two, so it compiles its
        // single shader directly instead of going through the vertex+fragment
        // pair. Method checks then run against that module.
        std::vector<uint32_t> methodSpirv;
        ShaderPair sp;
        if (spec.methodsMesh || spec.methodsTask || !spec.methodsRayStage.empty()) {
            // A mesh, task or ray tracing shader whose effect is made elsewhere.
            const char* stage = !spec.methodsRayStage.empty() ? spec.methodsRayStage.c_str() : (spec.methodsTask ? "task" : "mesh");
            if (!o.methods_only) {
                std::fprintf(stderr,
                    "  This spec checks a %s shader's methods; the image is made by\n"
                    "  whatever runs it. Use --methods-only for the shader and\n"
                    "  --check-image for the render.\n", stage);
                return 2;
            }
            CompileResult c = compile_glsl(o.frag, stage);
            if (!c.ok) {
                std::fprintf(stderr, "\n--- %s shader failed to compile ---\n%s\n", stage, c.log.c_str());
                return 1;
            }
            methodSpirv = c.spirv;
        } else if (spec.methodsCompute) {
            // The named file is a compute pass whose effect is a draw made
            // elsewhere. Only its methods can be checked here.
            if (!o.methods_only) {
                std::fprintf(stderr,
                    "  This spec checks a compute shader's methods; the image is made by\n"
                    "  whatever runs it. Use --methods-only for the shader and\n"
                    "  --check-image for the render.\n");
                return 2;
            }
            CompileResult c = compile_glsl(o.frag, "comp");
            if (!c.ok) {
                std::fprintf(stderr, "\n--- compute shader failed to compile ---\n%s\n",
                             c.log.c_str());
                return 1;
            }
            methodSpirv = c.spirv;
        } else if (spec.compute) {
            CompileResult c = compile_glsl(o.compute, "comp");
            if (!c.ok) {
                std::fprintf(stderr, "\n--- compute shader failed to compile ---\n%s\n",
                             c.log.c_str());
                return 1;
            }
            methodSpirv = c.spirv;
        } else {
            sp = load_shaders(o);
            if (!sp.ok) { return 1; }
            methodSpirv = sp.fs;
        }
        std::vector<st::CheckOutcome> outcomes = st::CheckSpirv(spec, methodSpirv);

        // The app harness checks the shader here and renders with the
        // learner's own engine, so there is nothing for this to draw.
        if (o.methods_only) {
            const bool ok = st::ReportOutcomes(spec, outcomes, o.verbose);
            return ok ? 0 : 1;
        }

        bool rendered = false;
        Context checkCtx;
        try {
            create_instance(checkCtx, o);
            pick_physical_device(checkCtx, o);
            create_device(checkCtx, o);
            // Compute produces its image by dispatching rather than drawing,
            // but the PNG that comes out is identical, so every image check
            // works unchanged from here on.
            // A two-pass render (--prepass) used to fall through to the one-pass
            // path here, which never drew the image, and the check reported only
            // its method checks as if that were all of it.
            const int renderRc = spec.compute ? run_compute(checkCtx, o)
                               : !o.prepass.empty() ? run_two_pass(checkCtx, o)
                                                    : run_headless(checkCtx, o, sp);
            if (renderRc == 0) {
                int w = 0, h = 0, channels = 0;
                unsigned char* pixels = stbi_load(o.out.c_str(), &w, &h, &channels, 4);
                if (pixels != nullptr) {
                    auto imageOutcomes = st::CheckImage(spec, pixels, w, h);
                    stbi_image_free(pixels);
                    outcomes.insert(outcomes.begin(),
                                    imageOutcomes.begin(), imageOutcomes.end());
                    rendered = true;
                }
            }
        } catch (const std::exception& e) {
            std::fprintf(stderr, "\n  Could not render: %s\n", e.what());
        }
        checkCtx.destroy();

        // A render that raised validation errors is not a correct shader, however
        // the pixels came out. Lesson 09's own example once passed 5 of 5 while
        // reading UVs as normals — and the only thing that noticed was
        // validation, reporting that the shader's inputs did not match what the
        // pipeline provides. The check now fails on that, as RunApps does.
        static st::Assertion validationClean = [] {
            st::Assertion a;
            a.title = "The shader runs without validation errors";
            a.why = "Validation found a mismatch between your shader and what the pipeline gives it "
                    "- most often an input at a location the vertex stage does not write, or a push "
                    "constant block laid out differently from the one the tool fills. The picture can "
                    "look plausible while every value is read from the wrong place.";
            a.hint = "Run with --strict to see each error. Compare your inputs and push constants with "
                     "the interface in docs/USING-SPECS.md, field by field.";
            return a;
        }();
        if (g_validation_errors > 0) {
            st::CheckOutcome bad;
            bad.assertion = &validationClean;
            bad.passed = false;
            bad.actual = std::to_string(g_validation_errors) + " validation error(s) during the render";
            outcomes.insert(outcomes.begin(), bad);
        }

        if (!rendered) {
            std::fprintf(stderr,
                "  The image checks were skipped because nothing could be rendered.\n"
                "  The checks below judge the compiled shader only.\n");
        }

        const bool allPassed = st::ReportOutcomes(spec, outcomes, o.verbose);
        {   // the course pages learn the result from this file
            FRG::Course::Record r; r.kind = "shader";
            const std::string& id = spec.lessonId;
            r.lesson = std::atoi(id.c_str() + (!id.empty() && (id[0] == 'L' || id[0] == 'l') ? 1 : 0));
            r.pass = allPassed && rendered;
            std::error_code ec;
            const std::string shaderAbs = std::filesystem::absolute(o.frag, ec).generic_string();
            for (const st::CheckOutcome& oc : outcomes) {
                if (oc.passed) { ++r.passed; continue; }
                ++r.failed;
                r.errors.push_back({oc.assertion ? oc.assertion->title : std::string("a check"), oc.actual, shaderAbs, 0});
            }
            if (!rendered) r.errors.push_back({"Nothing could be rendered", "The image checks were skipped.", shaderAbs, 0});
            r.files = {o.frag};
            FRG::Course::WriteRecord(r);
        }
        return (allPassed && rendered) ? 0 : 1;
    }

    GLFWwindow* win = nullptr;
    Context ctx;
    int rc = 0;

    try {
        if (!o.headless && !o.info) {
            if (!glfwInit()) throw std::runtime_error("glfwInit failed");
            if (!glfwVulkanSupported()) throw std::runtime_error("no Vulkan loader found by GLFW");
            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
            win = glfwCreateWindow(int(o.width), int(o.height), "shadertool", nullptr, nullptr);
            if (!win) throw std::runtime_error("glfwCreateWindow failed");
        }
        if (o.info) o.headless = true;   // --info needs no surface

        create_instance(ctx, o);
        if (win) check(glfwCreateWindowSurface(ctx.instance, win, nullptr, &ctx.surface),
                       "glfwCreateWindowSurface");
        pick_physical_device(ctx, o);

        if (o.info) {
            rc = run_info(ctx);
        } else {
            create_device(ctx, o);
            if (!o.mesh.empty()) {
                // The fragment stage is still needed; only the geometry front
                // end is replaced.
                CompileResult f = compile_glsl(o.frag, "frag");
                if (!f.ok) {
                    std::fprintf(stderr, "\n--- fragment shader failed to compile ---\n%s\n",
                                 f.log.c_str());
                    rc = 1;
                } else {
                    rc = run_mesh(ctx, o, f.spirv);
                }
            } else if (!o.compute.empty()) {
                // A compute run has no vertex or fragment stage, so the
                // graphics shaders are never loaded. Requiring a .frag here
                // would make every compute lesson carry a dummy one.
                rc = run_compute(ctx, o);
            } else if (!o.prepass.empty()) {
                if (!o.headless) throw std::runtime_error("--prepass runs headless only: add --headless");
                rc = run_two_pass(ctx, o);
            } else {
                ShaderPair sp = load_shaders(o);
                if (!sp.ok) { rc = 1; }
                else if (o.headless) rc = run_headless(ctx, o, sp);
                else rc = run_window(ctx, o, win, sp);
            }
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "[shadertool] fatal: %s\n", e.what());
        rc = 1;
    }

    ctx.destroy();
    if (win) { glfwDestroyWindow(win); glfwTerminate(); }

    if (g_validation_errors > 0) {
        std::fprintf(stderr, "[shadertool] %u validation error(s) were reported\n",
                     g_validation_errors);
        if (o.strict && rc == 0) rc = 3;
    }
    return rc;
}
