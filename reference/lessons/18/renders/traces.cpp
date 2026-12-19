// Lesson 18's checks for maintainer/tools/traces.py 18. A shader lesson: its code blocks are GLSL, a formula and shell
// commands, which renders/variants.py lists in NOT_CODE (make.py, claims.py, turn/variants.py and the simulation
// render and run them). What this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, the file that ran:
//     Step 2's block is shadertool's own vertex shader (shadertool.cpp), Step 9's declarations are the ones
//     turn/variants.py ran with the answer's main, and Step 9's answer is shaders/step-9.frag.
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas, and every
//     measured number or fact the page quotes, found in the run or the source that shows it (make.out, claims.out,
//     turn/variants.out, shadertool's source, the specs).
#include "trace_support.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/18/";
const std::string C = FRGP_REPO "/course/";

std::string ReadFile(const std::string& path)
{
    std::ifstream f(path);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// The fenced blocks of lesson.md, each with its lines' trailing spaces dropped.
std::vector<std::string> PageBlocks()
{
    std::vector<std::string> blocks;
    std::istringstream md(ReadFile(L + "lesson.md"));
    std::string line, cur;
    bool in = false;
    while (std::getline(md, line)) {
        if (line.rfind("```", 0) == 0) {
            if (in) blocks.push_back(cur);
            in = !in;
            cur.clear();
            continue;
        }
        if (in) {
            while (!line.empty() && line.back() == ' ') line.pop_back();
            cur += line + "\n";
        }
    }
    return blocks;
}

std::string Trim(std::string s)
{
    while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
    while (!s.empty() && s.front() == '\n') s.erase(0, 1);
    return s;
}

bool HasBlock(const std::string& text)
{
    for (const auto& b : PageBlocks())
        if (Trim(b) == Trim(text)) return true;
    return false;
}

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
bool Accepts(double answer, double tol, double typed) { return std::fabs(typed - answer) <= tol; }   // course-ui.js
double Dist(double x, double y) { return std::sqrt(x * x + y * y); }
// a pixel's distance from a viewport's centre, in pixels, measured from the pixel's centre
double FromCentre(int px, int py, double cx, double cy) { return Dist(px + 0.5 - cx, py + 0.5 - cy); }

const std::string Make = ReadFile(L + "renders/make.out");
const std::string Claims = ReadFile(L + "renders/claims.out");
const std::string Variants = ReadFile(L + "turn/variants.out");
const std::string Page = ReadFile(L + "lesson.md");
const std::string Tool = ReadFile(C + "shadertool/src/shadertool.cpp");
const std::string Main = ReadFile(C + "shadertool/src/main.cpp");
bool In(const std::string& out, const std::string& text) { return out.find(text) != std::string::npos; }

// The row of turn/variants.out for one variant: its line and its pixels line.
std::string Row(const std::string& name)
{
    const size_t at = Variants.find(name);
    if (at == std::string::npos) return "";
    const size_t end = Variants.find("pixels:", at);
    const size_t eol = Variants.find('\n', end == std::string::npos ? at : end);
    return Variants.substr(at, eol - at);
}
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    // Step 2: shadertool's vertex shader for two viewports, as its source holds it
    const size_t fn = Tool.find("const char* default_quad_vert_viewports() \x7b\n    return R\"GLSL(");
    CHECK(fn != std::string::npos);
    const size_t from = Tool.find("R\"GLSL(", fn) + 7;
    const std::string vert = Tool.substr(from, Tool.find(")GLSL\"", from) - from);
    CHECK(HasBlock(vert));
    // and it is the one used when a spec asks for more than one viewport
    CHECK(In(Main, "builtin = (o.viewport_count > 1u) ? default_quad_vert_viewports()"));
    CHECK(In(Main, "if (spec.viewports > 1u) { o.viewport_count = spec.viewports; o.viewport_arrays = true; }"));
    CHECK(In(ReadFile(C + "shader-specs/lesson18.spec"), "render size 320 200 time 0.0 geometry quad viewports 2"));
    CHECK(In(ReadFile(C + "shader-specs/lesson18-size.spec"), "render size 480 200 time 0.0 geometry quad viewports 2"));
    // Step 9's answer: shaders/step-9.frag, the file the simulation and turn/variants.py ran
    const std::string answer = ReadFile(L + "shaders/step-9.frag");
    CHECK(!answer.empty() && HasBlock(answer));
    CHECK(In(ReadFile(L + "turn/variants.py"), "REF = (H.parent / 'shaders' / 'step-9.frag').read_text()"));
    // Step 9's given declarations: the block turn/variants.py read from the page and ran with the answer's main
    const std::string given = ReadFile(L + "turn/variants/the_given_declarations_with_the_answer_main.frag");
    const size_t body = given.find("void main()");
    CHECK(body != std::string::npos && HasBlock(given.substr(0, body)));
    CHECK(given.substr(body) == answer.substr(answer.find("void main()")));
    CHECK(In(Variants, "the given declarations, answer main  14 of 14 passing.  lesson18-size.spec: 3 of 3 passing.  failing: []"));
    // claims.py ran this file as yours.frag with Step 9's commands
    CHECK(In(ReadFile(L + "renders/claims.py"), "shutil.copy(A, D / 'yours.frag')"));
}

TRACE(byhand_step1_viewport_transform)
{
    // a viewport from x = 160, 160 wide: clip x -1, 0, +1 land on 160, 240, 320
    auto land = [](double clip) { return 160 + (clip + 1) / 2 * 160; };
    CHECK(land(-1) == 160 && land(0) == 240 && land(1) == 320);
    // shadertool: each scissor the same rectangle as its viewport, equal slices of the width, all of the height
    CHECK(In(Main, "vps[i] = {slice * i, 0.0f, slice, float(extent.height), 0.0f, 1.0f};"));
    CHECK(In(Main, "scs[i] = {{int32_t(slice * i), 0}, {uint32_t(slice), extent.height}};"));
    CHECK(In(Main, "const float slice = float(extent.width) / float(viewport_count);"));
    // the Deeper box: viewportCount and scissorCount equal, dynamic, one call each that sets them all
    CHECK(In(Main, "vp.viewportCount = viewport_count;\n    vp.scissorCount = viewport_count;"));
    CHECK(In(Main, "const VkDynamicState dyn[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};"));
    CHECK(In(Main, "vkCmdSetViewport(cmd, 0, viewport_count, vps.data());\n    vkCmdSetScissor(cmd, 0, viewport_count, scs.data());"));
    // measured: sixteen viewports and the four features (make.out 1-3); shadertool --info prints 16
    CHECK(In(Make, "llvmpipe (LLVM 21.1.7, 256 bits)\nmultiViewport 1, geometryShader 1, shaderOutputViewportIndex 1, shaderOutputLayer 1\nmaxViewports 16,"));
    CHECK(In(Claims, "max viewports       : 16"));
    // the machine the page names: Windows 11 (claims.out section 0)
    CHECK(In(Claims, "== 0. the machine\nthe system: Microsoft Windows 11 ") && In(Page, "On the course's machine, Windows 11, measured:"));
    CHECK(In(Main, "std::printf(\"max viewports       : %u\\n\", p.limits.maxViewports);") && In(Main, "else if (a == \"--info\") o.info = true;"));
    // Lesson 08, Step 4's Deeper box defines dynamic state as the page says
    CHECK(In(ReadFile(FRGP_REPO "/reference/lessons/08/lesson.md"), "dynamic state, a setting given with the draw instead of fixed in the pipeline"));
}

TRACE(byhand_step2_the_vertex_shader)
{
    // the reminder box's table: the same operations on 0, 1 and 2
    int u[3], v[3];
    for (int i = 0; i < 3; ++i) { u[i] = (i << 1) & 2; v[i] = i & 2; }
    CHECK(u[0] == 0 && v[0] == 0 && u[1] == 2 && v[1] == 0 && u[2] == 0 && v[2] == 2);
    CHECK((1 << 1) == 2 && (4 & 2) == 0 && (2 & 2) == 2 && (2 << 1) == 4);
    // v_uv * 2 - 1: (-1, -1), (3, -1), (-1, 3); the viewport's -1 to 1 is v_uv 0 to 1
    CHECK(u[0] * 2 - 1 == -1 && v[0] * 2 - 1 == -1 && u[1] * 2 - 1 == 3 && v[2] * 2 - 1 == 3);
    CHECK((-1 + 1) / 2.0 == 0 && (1 + 1) / 2.0 == 1);
    // one draw of two instances from firstInstance 0 (and the split figure's call)
    CHECK(In(Main, "vkCmdDraw(cmd, 3, viewport_count > 1 ? viewport_count : 1, 0, 0);"));
    const std::string fig = ReadFile(L + "diagrams.py");
    CHECK(In(fig, "'vkCmdDraw(cb, 3, 2, 0, 0)'") && In(fig, "'x 0 to 159'") && In(fig, "'x 160 to 319'"));
    // Lesson 08, Step 3: a feature, a capability, and gl_PrimitiveID's Geometry needing geometryShader
    {
        const std::string l08 = ReadFile(FRGP_REPO "/reference/lessons/08/lesson.md");
        const size_t s3 = l08.find("## Step 3 "), s4 = l08.find("## Step 4 ");
        const std::string step3 = l08.substr(s3, s4 - s3);
        CHECK(In(step3, "A feature (Lesson 06) is an optional ability of a GPU, which a\nprogram must ask to have turned on when it creates the device."));
        CHECK(In(step3, "A capability is a line near the top of the\nSPIR-V naming something the code uses."));
        CHECK(In(step3, "compiles with `OpCapability Geometry`") && In(step3, "Vulkan accepts Geometry only when `geometryShader` is on"));
        CHECK(In(step3, "Geometry and tessellation shaders are optional stages"));
        const size_t s5 = l08.find("## Step 5 ");
        CHECK(In(l08.substr(s4, s5 - s4), "dynamic state, a setting given with the draw instead of fixed in the pipeline"));
    }
    // Lesson 08, Step 2: gl_InstanceIndex counts from firstInstance
    CHECK(In(ReadFile(FRGP_REPO "/reference/lessons/08/lesson.md"), "| `gl_InstanceIndex` | `firstInstance`, then one more for each copy |"));
}

TRACE(byhand_step3_what_each_use_needs)
{
    // glslang's refusal without the #extension line, with glslang 16.4.0 (make.out 11-15)
    CHECK(In(Make, "vertex_writes_viewport_no_extension.vert:\n    ERROR: vertex_writes_viewport_no_extension.vert:2: 'gl_ViewportIndex' : \n"
                   "    required extension not requested: Possible extensions include:\n    GL_ARB_shader_viewport_layer_array\n    GL_NV_viewport_array2\n"));
    CHECK(In(Claims, "Glslang Version: 11:16.4.0") && In(Page, "glslang 16.4.0's command-line tool"));
    CHECK(!In(ReadFile(L + "renders/vertex_writes_viewport_no_extension.vert"), "#extension"));
    // reading it needs no #extension line: the fragment shader that reads it has none and compiles
    CHECK(!In(ReadFile(L + "renders/fragment_reads_viewport.frag"), "#extension"));
    CHECK(In(Make, "fragment_reads_viewport.frag: capabilities Shader MultiViewport \n"));
    // the answer reads it, with no #extension line, and declares MultiViewport and the BuiltIn ViewportIndex
    CHECK(!In(ReadFile(L + "shaders/step-9.frag"), "#extension"));
    CHECK(In(Claims, "capabilities: Shader MultiViewport \n"));
    CHECK(In(Claims, "BuiltIn decorations: ViewportIndex \n"));
    CHECK(In(Claims, "image sampling instructions: 0"));
    // shadertool turns multiViewport on whenever the GPU has it, and the two output features for two viewports
    CHECK(In(Main, "f2.features.multiViewport = avail.features.multiViewport;"));
    CHECK(In(Main, "if (o.viewport_arrays) \x7b\n        f12.shaderOutputViewportIndex = VK_TRUE;\n        f12.shaderOutputLayer = VK_TRUE;"));
    CHECK(In(Make, "multiViewport 1, geometryShader 1, shaderOutputViewportIndex 1, shaderOutputLayer 1"));
    // the Deeper box's table, row by row, from make.out 4-10
    CHECK(In(Make, "fragment_reads_layer.frag: capabilities Shader Geometry \n"));
    CHECK(In(Make, "vertex_writes_both.vert: capabilities Shader ShaderLayer ShaderViewportIndex \n"));
    CHECK(In(Make, "vertex_writes_layer.vert: capabilities Shader ShaderLayer \n"));
    CHECK(In(Make, "geometry_writes_viewport.geom: capabilities Geometry MultiViewport \n"));
    CHECK(In(Make, "tessellation_writes_viewport.tese: capabilities Tessellation ShaderViewportIndex \n"));
    CHECK(In(Make, "tessellation_writes_layer.tese: capabilities Tessellation ShaderLayer \n"));
    CHECK(In(ReadFile(L + "renders/make.py"), "['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R / f)"));
    // "This course writes neither": no geometry or tessellation shader outside this lesson's renders
    CHECK(In(Claims, "files with a geometry or tessellation shader: 0"));
}

TRACE(byhand_step4_two_rulers)
{
    // the coords figure: pixel (240, 100) in the right viewport
    CHECK(Near((240.5 - 160) / 160, 0.503, 0.0005) && Near(100.5 / 200, 0.5025, 1e-12));
    CHECK(In(ReadFile(L + "diagrams.py"), "'gl_FragCoord.xy: (240.5, 100.5)'") && In(ReadFile(L + "diagrams.py"), "'v_uv: (0.503, 0.5025)'"));
    // measured: v_uv.x at (240, 100), 128 of 255
    CHECK(In(Variants, "probe.frag at (240, 100): v_uv.x 128 of 255 = 0.5020"));
    // Lesson 02, Step 3: gl_FragCoord to the pixel's centre, (0.5, 0.5) at the top left, and its / 800.0
    {
        const std::string l02 = ReadFile(FRGP_REPO "/reference/lessons/02/lesson.md");
        const std::string step3 = l02.substr(l02.find("## Step 3 "), l02.find("## Step 4 ") - l02.find("## Step 3 "));
        CHECK(In(step3, "The top-left pixel is at (0.5, 0.5), the one to its right at (1.5, 0.5).") && In(step3, "gl_FragCoord.x / 800.0"));
    }
    // the ellipse: 0.25 of 160 across, 0.25 of 200 down: taller than wide
    CHECK(0.25 * 160 == 40 && 0.25 * 200 == 50);
    // Lesson 07, Step 10: the oval on a picture wider than tall
    CHECK(In(ReadFile(FRGP_REPO "/reference/lessons/07/lesson.md"), "an oval 192 pixels wide and 128 tall"));
    // the three wrong discs, as the page describes them, and what the checks say of each (make.out 16-30)
    const std::string naive = ReadFile(L + "renders/naive.frag"), ell = ReadFile(L + "renders/ellipse.frag"),
                      sq = ReadFile(L + "renders/square.frag");
    CHECK(In(naive, "if (length(gl_FragCoord.xy - 0.5 * pc.u_resolution) < 40.0)"));
    CHECK(In(ell, "if (length(v_uv - 0.5) < 0.25)"));
    CHECK(In(sq, "vec2 d = abs(v_uv * vec2(pc.u_resolution.x * 0.5, pc.u_resolution.y) - vec2(pc.u_resolution.x * 0.25, pc.u_resolution.y * 0.5));"));
    CHECK(In(sq, "if (max(d.x, d.y) < 40.0)"));
    CHECK(In(Make, "== naive.frag\n  FAILED   The left viewport has its disc at its own centre\n"));
    CHECK(In(Make, "  FAILED   And no further\n  8 of 14 passing."));
    CHECK(In(Make, "== ellipse.frag\n  FAILED   The disc is round, not squashed\n  FAILED   The disc is a disc, not a square\n  12 of 14 passing."));
    CHECK(In(Make, "== square.frag\n  FAILED   The disc is a disc, not a square\n  13 of 14 passing."));
    // Step 5: the 320 by 200 picture is an image; Lesson 05's layer is the validation layer
    CHECK(In(Main, "check(vkCreateImage(ctx.device, &ii, nullptr, img), \"vkCreateImage\");"));
    CHECK(In(ReadFile(FRGP_REPO "/maintainer/briefs/TERMS.md"), "- **layer** (layers) · Lesson 05, Step 3"));
    // At work: with one full-screen viewport the corner is 0, so gl_FragCoord.xy = v_uv x size, the viewport's pixels
    CHECK(0 + 0.5 * 320 == 0.5 * 320);
    // measured: naive.frag with one viewport at 320 by 200 draws a round disc of radius 40 at the centre
    CHECK(In(Claims, "== 8. naive.frag with one viewport, 320 by 200 (run in a temporary folder)\nrender exit code 0\n"));
    CHECK(In(Claims, "white on row 100 from x 120 to 199 (80 pixels); on column 160 from y 60 to 139 (80 pixels)"));
    CHECK(In(Claims, "pixels within 39.5 of (160, 100), all white: True") && In(Claims, "pixels beyond 40.5 of (160, 100), none white: True"));
    // Going deeper: lavapipe has no VK_NV_viewport_array2
    CHECK(In(Claims, "lines naming it in vulkaninfo: 0") && In(Claims, "device extensions listed in vulkaninfo: 1"));
}

TRACE(byhand_step7_mechanism)
{
    // corners and size at 320 by 200
    const double W = 320, H = 200;
    CHECK(0 * W / 2 == 0 && 1 * W / 2 == 160 && W / 2 == 160 && H == 200);
    // the viewport's centre in its own pixels: (80, 100)
    CHECK(W / 2 / 2 == 80 && H / 2 == 100);
    // pixel (200, 100): v_uv.x (200.5 - 160) / 160 = 0.253; measured 65 of 255, 0.255, the nearest level
    const double vx = (200.5 - 160) / 160;
    CHECK(Near(vx, 0.253, 0.0005) && std::lround(vx * 255) == 65 && Near(65 / 255.0, 0.255, 0.0005));
    CHECK(In(Variants, "probe.frag at (200, 100): v_uv.x 65 of 255 = 0.2549"));
    // the second line: gl_FragCoord.x - corner = v_uv.x * size, for the right viewport's centre
    CHECK(Near(240.5 - 160, 0.503125 * 160, 1e-9));
    // u_resolution is the framebuffer's size, the render extent the spec sets
    CHECK(In(Main, "pc.resolution[0] = float(extent.width);\n    pc.resolution[1] = float(extent.height);"));
    // length (Lesson 04, Step 5): length(vec2(3.0, 4.0)) is 5
    CHECK(Dist(3, 4) == 5 && In(ReadFile(FRGP_REPO "/reference/lessons/04/lesson.md"), "`length(vec2(3.0, 4.0))` is 5"));
    // the radius row: (119, 100) inside, (120, 100) outside
    CHECK(FromCentre(119, 100, 80, 100) < 40 && FromCentre(120, 100, 80, 100) > 40);
    // the colour by gl_FragCoord.x fails only the compiled-shader check, which reads the BuiltIn decoration
    CHECK(In(Make, "== fragcoord.frag\n  FAILED   The fragment shader reads gl_ViewportIndex\n  13 of 14 passing."));
    CHECK(In(ReadFile(C + "shadertool/src/ShaderCheck.cpp"), "which glslang does only for a built-in the shader reads or writes"));
    // the size written in passes lesson18.spec (make.out) and only the size spec catches it
    CHECK(In(Make, "== fixedsize.frag\n  14 of 14 passing."));
    // v_uv at location 0 in shadertool's vertex shader
    CHECK(In(Tool, "#extension GL_ARB_shader_viewport_layer_array : require\n// Fullscreen triangle, one instance per viewport.\nlayout(location = 0) out vec2 v_uv;"));
}

TRACE(byhand_step8_questions)
{
    // 1. 240 within 0.05; 80 (no corner) and 160 (the corner alone) refused
    CHECK(160 + 0.5 * 160 == 240 && 0 + 0.5 * 160 == 80);
    CHECK(Accepts(240, 0.05, 240) && !Accepts(240, 0.05, 80) && !Accepts(240, 0.05, 160));
    // 2. (250.5 - 160) / 160 = 0.5656; over 320, 0.783; no corner, 1.566; no half pixel, 0.5625
    const double q2 = (250.5 - 160) / 160;
    CHECK(Near(q2, 0.5656, 0.00005) && Accepts(0.5656, 0.002, q2));
    CHECK(Near(250.5 / 320, 0.783, 0.0005) && Near(250.5 / 160, 1.566, 0.0005));
    CHECK(!Accepts(0.5656, 0.002, 250.5 / 320) && !Accepts(0.5656, 0.002, 250.5 / 160) && !Accepts(0.5656, 0.002, 90.0 / 160));
    CHECK(In(Variants, "probe.frag at (250, 100): v_uv.x 144 of 255 = 0.5647"));
    // 3. (80, 145): 45.503; 45 refused
    const double q3 = FromCentre(80, 145, 80, 100);
    CHECK(Near(q3, 45.503, 0.0005) && Accepts(45.5, 0.05, q3) && !Accepts(45.5, 0.05, 45) && q3 > 40);
    // 4. 0.25 x 200 = 50 down, 40 across; 40 refused; (80, 145) inside that ellipse, white under that mistake
    CHECK(0.25 * 200 == 50 && 0.25 * 160 == 40 && !Accepts(50, 0.5, 40));
    CHECK(std::pow(0.5 / 40, 2) + std::pow(45.5 / 50, 2) < 1);
    CHECK(In(Row("radius 0.25 in v_uv units"), "(80, 145): (255, 255, 255)"));
    // 5. (110, 130): 30.5 root 2 = 43.13; the larger axis 30.5 under 40; the sum 61
    const double q5 = FromCentre(110, 130, 80, 100);
    CHECK(Near(q5, 43.13, 0.005) && Near(q5, 30.5 * std::sqrt(2.0), 1e-9) && Accepts(43.13, 0.05, q5) && q5 > 40);
    CHECK(!Accepts(43.13, 0.05, 30.5) && !Accepts(43.13, 0.05, 61) && !Accepts(43.13, 0.05, 43.0));
    CHECK(In(Row("a square, max of the two axes"), "(110, 130): (255, 255, 255)"));
    // 6. from (160, 100) to (240.5, 100.5): 80.50, twice the radius; 80 refused; (150, 100) white; six checks fail
    const double q6 = Dist(80.5, 0.5);
    CHECK(Near(q6, 80.50, 0.005) && Accepts(80.5, 0.05, q6) && !Accepts(80.5, 0.05, 80) && q6 > 2 * 40);
    CHECK(In(Row("disc placed in framebuffer pixels"), "(150, 100): (255, 255, 255)"));
    CHECK(In(Make, "== naive.frag") && In(Make, "8 of 14 passing.") && 14 - 8 == 6);
    CHECK(In(Make, "== naive.frag\n  FAILED   The left viewport has its disc at its own centre\n  FAILED   The right viewport has its disc at its own centre too\n"));
    // the page's tolerances are these
    CHECK(In(Page, "@question 240 0.05\n") && In(Page, "@question 0.5656 0.002\n") && In(Page, "@question 45.5 0.05\n"));
    CHECK(In(Page, "@question 50 0.5\n") && In(Page, "@question 43.13 0.05\n") && In(Page, "@question 80.5 0.05\n"));
}

TRACE(byhand_step9_cases_and_mistakes)
{
    // the cases' distances from the left viewport's centre, (80, 100), from each pixel's centre
    CHECK(Near(FromCentre(119, 100, 80, 100), 39.5, 0.01) && Near(FromCentre(80, 139, 80, 100), 39.5, 0.01));
    CHECK(Near(FromCentre(120, 100, 80, 100), 40.5, 0.01) && Near(FromCentre(80, 145, 80, 100), 45.5, 0.01));
    CHECK(Near(FromCentre(110, 130, 80, 100), 43.1, 0.05));
    // the split at x = 160; pixels 152 and 168 on either side
    CHECK(152 < 160 && 168 >= 160);
    // another size: 480 by 200, each viewport 240 by 200, centre (120, 100); 159 at 39.5, 161 at 41.5
    CHECK(480 / 2 == 240 && 240 / 2 == 120);
    CHECK(Near(FromCentre(159, 100, 120, 100), 39.5, 0.01) && Near(FromCentre(161, 100, 120, 100), 41.5, 0.01));
    // the checks figure: its letters' pixels
    const std::string fig = ReadFile(L + "diagrams.py");
    CHECK(In(fig, "('A', 80, 100,") && In(fig, "('B', 119, 100,") && In(fig, "('C', 80, 139,") && In(fig, "('D', 120, 100,"));
    CHECK(In(fig, "('E', 80, 145,") && In(fig, "('F', 110, 130,") && In(fig, "('G', 150, 100,"));
    CHECK(In(fig, "('H', 152, 180,") && In(fig, "('I', 168, 180,"));
    // no check forbids a branch: the spec forbids texture sampling only
    const std::string spec = ReadFile(C + "shader-specs/lesson18.spec");
    CHECK(In(spec, "forbids OpImageSampleImplicitLod") && !In(spec, "OpBranchConditional"));
    // the answer's list, from turn/variants.out
    CHECK(In(Variants, "the answer                           14 of 14 passing.  lesson18-size.spec: 3 of 3 passing.  failing: []"));
    CHECK(In(Variants, "colour chosen by gl_FragCoord.x      13 of 14 passing.  lesson18-size.spec: 3 of 3 passing.  failing: ['The fragment shader reads gl_ViewportIndex']"));
    CHECK(Row("colour chosen by gl_FragCoord.x").substr(Row("colour chosen by gl_FragCoord.x").find("pixels:")) ==
          Row("the answer").substr(Row("the answer").find("pixels:")));                       // every pixel right
    CHECK(In(Variants, "the two colours swapped              6 of 14 passing.  lesson18-size.spec: 2 of 3 passing."));
    CHECK(In(Row("the two colours swapped"), "'The left viewport is drawn', 'The right viewport is drawn, and differently', "
             "'The boundary is sharp on the left side', 'And sharp on the right side', 'Nothing is drawn where the two viewports meet', "
             "'And no further', 'The disc is round, not squashed', 'The disc is a disc, not a square', 'size: And no further, at this size too'"));
    CHECK(In(Variants, "disc placed in framebuffer pixels    8 of 14 passing.  lesson18-size.spec: 1 of 3 passing."));
    // Step 4's three discs made in the answer: the same counts and the same checks failing as make.out's run
    CHECK(In(Row("disc placed in framebuffer pixels"), "failing: ['The left viewport has its disc at its own centre', 'The right viewport has its disc at its own centre too', 'Nothing is drawn where the two viewports meet', 'The disc reaches 40 pixels from the centre', 'And 40 pixels down, too', 'And no further', \"size:"));
    CHECK(In(Make, "== naive.frag\n  FAILED   The left viewport has its disc at its own centre\n  FAILED   The right viewport has its disc at its own centre too\n  FAILED   Nothing is drawn where the two viewports meet\n  FAILED   The disc reaches 40 pixels from the centre\n  FAILED   And 40 pixels down, too\n  FAILED   And no further\n  8 of 14"));
    CHECK(In(Row("radius 0.25 in v_uv units"), "failing: ['The disc is round, not squashed', 'The disc is a disc, not a square', 'size:"));
    CHECK(In(Row("a square, max of the two axes"), "failing: ['The disc is a disc, not a square']"));
    CHECK(In(Row("disc placed in framebuffer pixels"), "(80, 100): (255, 128, 0), (240, 100): (0, 128, 255), (150, 100): (255, 255, 255)"));
    CHECK(In(Row("disc placed in framebuffer pixels"), "(120, 100): (255, 255, 255)"));
    CHECK(In(Variants, "radius 0.25 in v_uv units            12 of 14 passing.  lesson18-size.spec: 2 of 3 passing."));
    CHECK(In(Row("radius 0.25 in v_uv units"), "(80, 145): (255, 255, 255), (110, 130): (255, 255, 255)"));
    CHECK(std::pow(30.5 / 40, 2) + std::pow(30.5 / 50, 2) < 1);                                  // (110, 130) inside the ellipse
    CHECK(In(Variants, "a square, max of the two axes        13 of 14 passing.  lesson18-size.spec: 3 of 3 passing."));
    CHECK(In(Variants, "the whole framebuffer as the size    13 of 14 passing.  lesson18-size.spec: 2 of 3 passing.  failing: ['The disc reaches 40 pixels from the centre', 'size: The disc still reaches 40 pixels across']"));
    CHECK(In(Row("the whole framebuffer as the size"), "(119, 100): (255, 128, 0)"));
    CHECK(40.0 * 160 / 320 == 20);                         // 40 units of 320 across a viewport 160 wide: 20 pixels
    CHECK(In(Variants, "the centre in v_uv units             10 of 14 passing.  lesson18-size.spec: 1 of 3 passing."));
    CHECK(In(Row("the centre in v_uv units"), "(80, 100): (255, 128, 0), (240, 100): (0, 128, 255)"));
    CHECK(In(Variants, "squared distance against 40          12 of 14 passing.  lesson18-size.spec: 2 of 3 passing.  failing: ['The disc reaches 40 pixels from the centre', 'And 40 pixels down, too', 'size: The disc still reaches 40 pixels across']"));
    CHECK(Near(std::sqrt(40.0), 6.3, 0.05));
    CHECK(In(Variants, "the size written in, 160 by 200      14 of 14 passing.  lesson18-size.spec: 2 of 3 passing.  failing: ['size: And no further, at this size too']"));
    CHECK(40.0 * 240 / 160 == 60);                         // 40 of 160 units across 240 pixels: 60 pixels
    CHECK(In(Variants, "the size written in, at 480 by 200: white on row 100 from x 60 to 179 (120 pixels), on column 120 from y 60 to 139 (80 pixels)"));
    CHECK(In(Variants, "the given declarations, answer main  14 of 14 passing.  lesson18-size.spec: 3 of 3 passing."));
    // the variants are each one change to the answer (turn/variants.py asserts each old text occurs once)
    CHECK(In(ReadFile(L + "turn/variants.py"), "assert REF.count(a) == 1, name"));
}

TRACE(byhand_step10_run)
{
    // Step 9's commands, as printed, with the answer: 14 of 14 and 3 of 3
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --check shader-specs/lesson18.spec --verbose"));
    CHECK(In(Claims, "  14 of 14 passing.\nexit code 0"));
    CHECK(In(Claims, "> shadertool.bat --file yours.frag --check shader-specs/lesson18-size.spec --verbose"));
    CHECK(In(Claims, "Lesson 18 · Viewport arrays, at another size\n"));
    CHECK(In(Claims, "  3 of 3 passing.\nexit code 0"));
    // and the page's block is exactly those two commands
    CHECK(HasBlock("shadertool.bat --file yours.frag --check shader-specs/lesson18.spec --verbose\n"
                   "shadertool.bat --file yours.frag --check shader-specs/lesson18-size.spec --verbose\n"));
    // the size spec records nothing: its heading is T18, which reads as lesson 0, and lesson 0 is never written
    CHECK(In(ReadFile(C + "shader-specs/lesson18-size.spec"), "\nlesson T18 Viewport arrays, at another size\n"));
    CHECK(In(Main, "r.lesson = std::atoi(id.c_str() + (!id.empty() && (id[0] == 'L' || id[0] == 'l') ? 1 : 0));"));
    CHECK(std::atoi("T18") == 0);
    CHECK(In(ReadFile(C + "tools/course/Progress.hpp"), "if (dir.empty() || r.lesson <= 0) return false;"));
    CHECK(In(ReadFile(C + "shader-specs/lesson18.spec"), "\nlesson L18 Viewport arrays\n"));
    // every run on lavapipe: make.out and claims.out name the device; turn/variants.out was made again here, the same
    CHECK(Make.rfind("llvmpipe", 0) == 0);
    CHECK(In(Claims, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)") && In(Claims, "Khronos Validation Layer 1.4.357"));
    CHECK(In(Claims, "variants.out from this run: identical to the kept one"));
    // Step 2: require stops with an error when glslang lacks the extension; enable only warns
    CHECK(In(Claims, "ERROR: require.frag:2: '#extension' : extension not supported: GL_NOT_A_REAL_extension"));
    CHECK(In(Claims, "require: exit code 2"));
    CHECK(In(Claims, "WARNING: enable.frag:2: '#extension' : extension not supported: GL_NOT_A_REAL_extension\nenable: exit code 0"));
    // the squared-distance variant as the answer's list writes it
    CHECK(In(ReadFile(L + "turn/variants.py"), "'    if (dot(pixel - 0.5 * viewport, pixel - 0.5 * viewport) < 40.0)'"));
    CHECK(In(ReadFile(C + "shader-specs/lesson18.spec"), "forbids OpImageSampleImplicitLod"));
}
