// Lesson 08's checks for maintainer/tools/traces.py 08. A shader lesson: its code blocks are GLSL and shell commands, which
// renders/variants.py lists in NOT_CODE (make.py, claims.py and turn/variants.py render and run them, on Windows). What
// this file checks:
//   byhand_blocks_are_the_files: each GLSL block on the page is, character for character, the file that make.py or
//     turn/variants.py rendered (inst.vert, face.frag, turn/ball.frag), and mirror.vert is the one change Step 4 names.
//   the other byhand_ traces: every number the page works out by arithmetic, from the page's own formulas; and every
//     measured number the page quotes is the one in the recorded runs (make.out, claims.out, turn/variants.out).
#include "trace_support.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
const std::string L = FRGP_REPO "/reference/lessons/08/";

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

bool Has(const std::string& file, const std::string& text) { return ReadFile(L + file).find(text) != std::string::npos; }
// The line of a recorded run that starts with prefix, or "" when there is none.
std::string LineWith(const std::string& file, const std::string& prefix)
{
    std::istringstream in(ReadFile(L + file));
    std::string line;
    while (std::getline(in, line))
        if (line.rfind(prefix, 0) == 0) return line;
    return "";
}

bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
long Byte(double v) { return std::lround(std::fmin(std::fmax(v, 0.0), 1.0) * 255.0); }   // a colour as the PNG stores it
} // namespace

TRACE(byhand_blocks_are_the_files)
{
    CHECK(HasBlock(ReadFile(L + "renders/inst.vert")));
    CHECK(HasBlock(ReadFile(L + "renders/face.frag")));
    CHECK(HasBlock(ReadFile(L + "turn/ball.frag")));
    // Step 4: mirror.vert is shadertool's mesh vertex shader with vec4(in_pos, 1.0) made vec4(-in_pos.x, ...)
    CHECK(Has("renders/make.out", "mirror.vert = the default mesh vertex shader with x negated"));
    CHECK(Has("renders/mirror.vert", "vec4(-in_pos.x, in_pos.y, in_pos.z, 1.0)"));
    CHECK(Has("renders/defaults/default_mesh.vert", "gl_Position = pc.u_mvp * vec4(in_pos, 1.0);"));
    // Step 2's fragment shader writes v_color; Step 3's grey is float(gl_PrimitiveID + 1) / 4.0
    CHECK(Has("renders/inst.frag", "out_color = vec4(v_color, 1.0);"));
    CHECK(Has("renders/prim.frag", "float(gl_PrimitiveID + 1) / 4.0"));
    CHECK(ReadFile(L + "renders/first0.txt") == "3 4 0 0\n" && ReadFile(L + "renders/first16.txt") == "3 4 0 16\n");
}

TRACE(byhand_step2_copies)
{
    CHECK(5 % 4 == 1);
    const double xs[] = {-0.75, -0.25, 0.25, 0.75};
    for (int i = 0; i < 4; ++i) CHECK(-0.75 + 0.5 * (i % 4) == xs[i]);
    CHECK(-0.75 + 0.5 * (16 % 4) == xs[0]);                           // copy 16 lands where copy 0 was
    // the greys, (gl_InstanceIndex + 1) / 20, as stored: copies 0 to 3, then 16 to 19
    const long first0[] = {13, 26, 38, 51}, first16[] = {217, 230, 242, 255};
    for (int i = 0; i < 4; ++i) CHECK(Byte((i + 1) / 20.0) == first0[i] && Byte((16 + i + 1) / 20.0) == first16[i]);
    CHECK(Has("renders/make.out", "first0 greys left to right: [13, 26, 38, 51]"));
    CHECK(Has("renders/make.out", "first16 greys left to right: [217, 230, 242, 255]"));
}

TRACE(byhand_step3_triangles)
{
    CHECK(Near((0 + 1) / 4.0 * 255.0, 63.75, 1e-12) && Byte(0.25) == 64);
    CHECK(Has("renders/make.out", "prim greys left to right: [64, 64, 64, 64]"));
    CHECK(7 / 2 == 3);
    const int shown[] = {0, 1, 6, 7, 8, 9}, faces[] = {0, 0, 3, 3, 4, 4};
    for (int i = 0; i < 6; ++i) CHECK(shown[i] / 2 == faces[i]);
    CHECK(Has("renders/claims.out", "cube triangles that show: [0, 1, 6, 7, 8, 9]"));
    CHECK(Has("renders/claims.out", "cube check pixels are in triangles: [0, 1, 6, 7, 8, 9]"));
    // the camera turns 0.4 radians per second of time: at 1.9635 an eighth of a turn
    CHECK(Near(0.4 * 1.9635, 2 * std::acos(-1.0) / 8, 1e-4));
    // the box: OpCapability Geometry with gl_PrimitiveID, not without
    CHECK(Has("renders/claims.out", "step-8.frag: OpCapability Shader OpCapability Geometry \n"));
    CHECK(Has("renders/claims.out", "inst.frag: OpCapability Shader \n"));
    CHECK(Has("renders/claims.out", "Glslang Version: 11:16.4.0"));
    // the camera, and the cube's faces in order: normals +z, -z, -x, +x, +y, -y, six indices to a face
    CHECK(Has("renders/claims.out", "cam[0] = r * std::sin(time * 0.4f);") && Has("renders/claims.out", "cam[1] = 1.2f;"));
    CHECK(Has("renders/claims.out", "{0,0,1}, {0,0,-1}, {-1,0,0}, {1,0,0}, {0,1,0}, {0,-1,0},"));
    CHECK(Has("renders/claims.out", "idx.insert(idx.end(), {base+0, base+1, base+2, base+2, base+3, base+0});"));
    // the box: Vulkan's rule, the capability table, and this GPU's features
    CHECK(Has("renders/claims.out", "VUID-PrimitiveId-Fragment-04333: If Fragment Execution Model contains a variable decorated with "
                                    "PrimitiveId, then either the MeshShadingEXT, MeshShadingNV, Geometry or Tessellation capability must also be declared"));
    CHECK(Has("renders/claims.out", "<enable struct=\"VkPhysicalDeviceFeatures\" feature=\"geometryShader\" requires=\"VK_VERSION_1_0\" />"));
    CHECK(Has("renders/claims.out", "<enable struct=\"VkPhysicalDeviceFeatures\" feature=\"tessellationShader\" requires=\"VK_VERSION_1_0\" />"));
    CHECK(LineWith("renders/claims.out", "geometryShader ").find("= true") != std::string::npos);
}

TRACE(byhand_step4_and_6_measured)
{
    CHECK(Has("renders/make.out", "face centre pixel (51, 204, 76)"));         // green, vec4(0.2, 0.8, 0.3, 1.0)
    CHECK(Has("renders/make.out", "face-mirror centre pixel (230, 51, 51)"));  // red, vec4(0.9, 0.2, 0.2, 1.0)
    CHECK(Byte(0.2) == 51 && Byte(0.8) == 204 && Byte(0.9) == 230);
    CHECK(Has("renders/claims.out", "rs.cullMode = VK_CULL_MODE_NONE;"));
    CHECK(Has("renders/claims.out", "rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;"));
    CHECK(Has("renders/claims.out", "ds.depthTestEnable = vertex_input ? VK_TRUE : VK_FALSE;"));
    // every pixel of each picture: black background, and the one colour
    CHECK(Has("renders/claims.out", "face.png [(25314, (51, 204, 76)), (40222, (0, 0, 0))]"));
    CHECK(Has("renders/claims.out", "face-mirror.png [(25314, (230, 51, 51)), (40222, (0, 0, 0))]"));
    CHECK(25314 + 40222 == 256 * 256);
    // Step 6: without --geometry cube, every pixel red
    CHECK(Has("renders/make.out", "step-8.frag without --geometry, (pixels, colour): [(65536, (255, 0, 0))]"));
    CHECK(65536 == 256 * 256);
}

TRACE(byhand_step8)
{
    CHECK(1.0 - 0.4 * 0 == 1.0 && Near(1.0 - 0.4 * 1, 0.6, 1e-12));
    CHECK(Byte(0.6) == 153);
    // with int face = gl_PrimitiveID, triangle 8's check pixel reads palette[8]: magenta here
    CHECK(Has("renders/make.out", "no / 2: check pixels in triangles 0, 1, 6, 7, 8, 9: [(255, 0, 0), (0, 153, 0), (255, 0, 255)"));
    CHECK(Has("renders/claims.out", "#version 450, 0.4 * second: compiles"));
    CHECK(Has("renders/claims.out", "#version 310 es, 0.4 * second: refused: ERROR: 0:4: '*' :  wrong operand types"));
    CHECK(Has("renders/claims.out", "#version 300 es, 0.4 * second: refused: ERROR: 0:4: '*' :  wrong operand types"));
    CHECK(Has("renders/claims.out", "#version 300 es, 0.4 * float(second): compiles"));
    CHECK(Has("renders/claims.out", "#version 310 es, 0.4 * float(second): compiles"));
}

TRACE(byhand_step9)
{
    CHECK(Has("renders/claims.out", "lines changed: 2\n  6 of 6 passing."));     // green and blue swapped
    // the checks see faces 0, 3 and 4 only, so faces 1, 2 and 5 never show to them
    for (int t : {0, 1, 6, 7, 8, 9}) CHECK(t / 2 != 1 && t / 2 != 2 && t / 2 != 5);
    CHECK(Has("sim/summary.json", "\"passing\": 3,\n  \"total\": 6"));            // Step 7: three of six
}

TRACE(byhand_step10)
{
    CHECK(6 * 12 * 2 == 144 && 12 * 2 == 24);                 // ring 0 is triangles 0 to 23, ring 1 24 to 47
    // the mesh: make_sphere(ctx, 6, 12); rings from +y (phi 0) down, sectors from +x (theta 0) towards +z (z = sin phi
    // sin theta); 13 vertices a ring (stride sectors + 1), and the tile's triangles {a, b, a+1} and {a+1, b, b+1}
    CHECK(Has("renders/claims.out", "case Geometry::SphereLow: return make_sphere(ctx, 6, 12);"));
    // Step 2: shadertool draws a mesh through its index buffer
    CHECK(Has("renders/claims.out", "vkCmdBindIndexBuffer(cmd, mesh.ibo, 0, VK_INDEX_TYPE_UINT32);"));
    CHECK(Has("renders/claims.out", "vkCmdDrawIndexed(cmd, mesh.index_count,"));
    CHECK(Has("renders/claims.out", "const float phi = v * PI;               // 0..pi, from +Y pole down"));
    CHECK(Has("renders/claims.out", "const float x = std::sin(phi) * std::cos(theta);") &&
          Has("renders/claims.out", "const float z = std::sin(phi) * std::sin(theta);"));
    CHECK(Has("renders/claims.out", "const uint32_t stride = sectors + 1;") && 12 + 1 == 13);
    CHECK(Has("renders/claims.out", "idx.insert(idx.end(), {a, b, a + 1, a + 1, b, b + 1});"));
    auto tile = [](int t) { return t / 2; };
    auto ring = [&](int t) { return tile(t) / 12; };
    auto sector = [&](int t) { return tile(t) % 12; };
    auto odd = [&](int t) { return (ring(t) + sector(t)) % 2; };
    CHECK(Has("renders/claims.out", "ball check pixels are in triangles: [26, 27, 28, 50, 51, 3]"));
    // white tile 13 (ring 1, sector 1) and its second triangle; red tile 14 beside it; red tile 25 below it, and its second
    CHECK(ring(26) == 1 && sector(26) == 1 && odd(26) == 0 && tile(27) == 13);
    CHECK(ring(28) == 1 && sector(28) == 2 && odd(28) == 1);
    CHECK(ring(50) == 2 && sector(50) == 1 && odd(50) == 1 && tile(51) == 25);
    CHECK(ring(3) == 0 && sector(3) == 1 && odd(3) == 1);      // the tile next to the pole: its second triangle
    // only the odd (second) triangles of ring 0 show; the caption's sectors
    CHECK(Has("renders/claims.out", "ball ring 0: sectors [0, 1, 2, 3, 4, 10, 11]; triangles [1, 3, 5, 7, 9, 21, 23]"));
    for (int r = 1; r <= 3; ++r) CHECK(Has("renders/claims.out", "ball ring " + std::to_string(r) + ": sectors [0, 1, 2, 3, 11]"));
    CHECK(Has("renders/claims.out", "ball ring 4: sectors [0, 1, 2]") && Has("renders/claims.out", "ball ring 5: sectors []"));
    CHECK(Has("renders/claims.out", "ball check pixels with every pixel within 3 in the same triangle: True"));
    CHECK(Has("renders/claims.out", "cube check pixels with every pixel within 3 in the same triangle: True"));
    // red is rgb(0.9, 0.2, 0.2), stored as 230, 51, 51
    CHECK(Byte(0.9) == 230 && Byte(0.2) == 51);
}

TRACE(byhand_step10_answer_mistakes)
{
    const std::string v = "turn/variants.out";
    CHECK(Has(v, "the solution                             11 of 11 passing."));
    CHECK(Has(v, "no / 2: a tile per triangle              7 of 11 passing."));
    CHECK(Has(v, "the triangle decides: gl_PrimitiveID % 2 7 of 11 passing."));
    CHECK(Has(v, "the sector alone                         8 of 11 passing."));
    CHECK(Has(v, "the ring alone                           6 of 11 passing."));
    CHECK(Has(v, "13 to a ring, as the vertices            8 of 11 passing."));
    CHECK(Has(v, "six to a ring: / 6 and % 6               7 of 11 passing."));
    CHECK(Has(v, "the ring from the triangle: / 12         7 of 11 passing."));
    CHECK(Has(v, "the sector from the triangle: % 12       9 of 11 passing."));
    CHECK(Has(v, "floats, with the halves kept             5 of 11 passing."));
    CHECK(Has(v, "an if                                    10 of 11 passing.  failing: ['The shader is branch-free']"));
    CHECK(Has(v, "a ?: with its sides built in place       10 of 11 passing.  failing: ['The shader is branch-free']"));
    CHECK(Has(v, "a ?: between two plain variables (passes) 11 of 11 passing."));
    CHECK(Has(v, "the colours swapped                      5 of 11 passing."));
    CHECK(Has("turn/variants/a_with_its_sides_built_in_place.frag", "odd > 0.5 ? vec4(red, 1.0) : vec4(white, 1.0)"));
    CHECK(Has("turn/variants/a_between_two_plain_variables_passes.frag", "vec4(odd > 0.5 ? red : white, 1.0)"));
    CHECK(Has("renders/claims.out", "a_with_its_sides_built_in_place: OpSelect 0, OpBranchConditional 1"));
    CHECK(Has("renders/claims.out", "a_between_two_plain_variables_passes: OpSelect 1, OpBranchConditional 0"));
    CHECK(Has("turn/variants/six_to_a_ring_6_and_6.frag", "int ring = tile / 6;") &&
          Has("turn/variants/six_to_a_ring_6_and_6.frag", "int sector = tile % 6;"));
    // the floats mistake: a sum of 0.5 is half way to red, 1.5 goes past it (mix(a, b, t) = a + (b - a) t)
    auto mix = [](double a, double b, double t) { return a + (b - a) * t; };
    CHECK(Byte(mix(1.0, 0.9, 0.5)) == 242 && Byte(mix(1.0, 0.2, 0.5)) == 153);
    CHECK(Byte(mix(1.0, 0.9, 1.5)) == 217 && Byte(mix(1.0, 0.2, 1.5)) == 0 && mix(1.0, 0.2, 1.5) < 0.0);
    CHECK(Has(v, "floats, with the halves kept: pixel (124, 100) is (242, 153, 153) and pixel (121, 139) is (217, 0, 0)"));
    // Going deeper: moved by a fraction of a pixel, the answer still passes all 11
    for (const char* px : {"1/512", "1/256", "1/64", "1/2"})
        CHECK(LineWith(v, std::string("the solution, moved ") + px + " of a pixel ").find("11 of 11 passing.  failing: []") != std::string::npos);
    CHECK(Has(v, "Glslang Version: 11:16.4.0"));
}

TRACE(byhand_deeper_machine)
{
    // Windows 11 runs (make.py, claims.py, turn/variants.py): the device, driver and layer the page names
    for (const char* f : {"renders/claims.out", "turn/variants.out", "renders/make.out"}) {
        CHECK(Has(f, "VK_LAYER_KHRONOS_validation Khronos Validation Layer 1.4.357"));
        CHECK(Has(f, "deviceName = llvmpipe (LLVM 21.1.7, 256 bits)") && Has(f, "driverInfo = Mesa 25.2.8") &&
              Has(f, "apiVersion = 1.4.318"));
    }
    // the page's pictures: each Windows render is pixel for pixel the course's picture
    for (const char* p : {"08-first0.png", "08-first16.png", "08-face.png", "08-face-mirror.png", "08-faces.png"})
        CHECK(Has("renders/make.out", std::string(p) + ": pixel-identical to the course's lessons/images/" + p));
    CHECK(Has("renders/claims.out", "ball.png: pixel-identical to 08-ball.png"));
    CHECK(Has("turn/variants.out", "the solution is the picture the page shows, 08-ball.png: True"));
    // Steps 7 and 8 (@seen, @tests): the simulation's record holds on Windows
    CHECK(Has("renders/make.out", "step-7.frag: 3 of 6 passing. exit 1; the text is the same as sim/step-7.txt; "
                                  "the picture is pixel-identical to 08-step-7.png"));
    CHECK(Has("renders/make.out", "step-8.frag: 6 of 6 passing. exit 0; the text is the same as sim/step-8.txt; "
                                  "the picture is pixel-identical to 08-step-8.png"));
    // Step 4's command, run as typed: it writes default_mesh.vert into DIR
    CHECK(Has("renders/claims.out", "> shadertool.bat --dump-defaults DIR\n"));
    CHECK(Has("renders/claims.out", "DIR/default_mesh.vert is the one make.py dumped: True"));
}
