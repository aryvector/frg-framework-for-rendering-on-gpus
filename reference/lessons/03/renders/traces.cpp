// Lesson 03's page code and page numbers, checked (maintainer/tools/traces.py 03). A shader lesson: its code blocks are GLSL,
// so each one is kept here as a //== block inside a string, and checked to be, character for character, the file that
// renders/make.py or turn/variants.py compiled and ran (comments and all). The numbers the page quotes are checked
// against what those runs printed: renders/make.out and renders/turn.out (written by turn/variants.py).
#include "trace_support.hpp"
#include <cmath>
#include <fstream>
#include <sstream>

static const std::string kBundle = FRGP_REPO "/reference/lessons/03/";
static const std::string kCourse = FRGP_REPO "/course/";

static std::string ReadFile(const std::string& path)
{
    std::ifstream in(path);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}

// A page block as written below: the text between its //== block line and its //== end line, ending in a newline.
static std::string Block(const char* raw)
{
    std::string s = raw;
    s = s.substr(s.find('\n', 1) + 1);      // drops the leading newline and the //== block line
    return s.substr(0, s.rfind("//== end"));
}

static bool Holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// One line of a page block, its trailing comment and the spaces before it dropped.
static std::string Code(const std::string& line)
{
    std::string s = line.substr(0, line.find("//"));
    return s.substr(0, s.find_last_not_of(' ') + 1);
}

// Step 1
static const char* kStep1Vert = R"GLSL(
//== block step1_vert
#version 450

vec2 positions[3] = vec2[](
    vec2( 0.0, -0.5),   // top
    vec2( 0.5,  0.5),   // bottom right
    vec2(-0.5,  0.5)    // bottom left
);

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
}
//== end
)GLSL";

// Step 3
static const char* kTriangleVert = R"GLSL(
//== block triangle_vert
// triangle.vert
#version 450

vec2 positions[3] = vec2[](vec2(0.0, -0.5), vec2(0.5, 0.5), vec2(-0.5, 0.5));
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) out vec3 v_color;   // one colour for each corner

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    v_color = colors[gl_VertexIndex];
}
//== end
)GLSL";

static const char* kTriangleFrag = R"GLSL(
//== block triangle_frag
// triangle.frag
#version 450

layout(location = 0) in vec3 v_color;    // a blend of the corners' colours, for this pixel
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);
}
//== end
)GLSL";

// Step 5: the two lines, each with the file it belongs to in a comment
static const char* kFlatLines = R"GLSL(
//== block flat_lines
layout(location = 0) flat out vec3 v_color;   // triangle.vert
layout(location = 0) flat in vec3 v_color;    // triangle.frag
//== end
)GLSL";

// Step 6: the line of shadertool's own vertex shader for meshes, with the page's comment
static const char* kMeshVuv = R"GLSL(
//== block mesh_vuv
layout(location = 0) out vec2 v_uv;      // (0, 0) at one corner of the plane, (1, 1) at the opposite one
//== end
)GLSL";

// Step 10's answer, both files
static const char* kCornersVert = R"GLSL(
//== block corners_vert
#version 450

// The three corners, in clip space: a pixel p of the 256 by 256 picture is at p / 128 - 1 on each axis,
// so the picture's left and top edges are -1 and its right and bottom edges +1 (Step 2: y is -1 at the top).
vec2 positions[3] = vec2[](
    vec2( 0.0,  -0.75),   // pixel (128, 32), near the top
    vec2( 0.75,  0.75),   // pixel (224, 224), bottom right
    vec2(-0.75,  0.25)    // pixel (32, 160), on the left
);
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) out vec3 v_color;   // one colour for each corner, blended on the way

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);   // w = 1: the division by w changes nothing
    v_color = colors[gl_VertexIndex];
}
//== end
)GLSL";

static const char* kCornersFrag = R"GLSL(
//== block corners_frag
#version 450

layout(location = 0) in vec3 v_color;    // the same location as the vertex shader's output: the wire
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);      // the blend the rasteriser made for this pixel
}
//== end
)GLSL";

// Every GLSL block is the file that was run.
TRACE(byhand_blocks_are_the_files_run)
{
    CHECK(Block(kStep1Vert) == ReadFile(kBundle + "renders/step1.vert"));
    CHECK(Block(kTriangleVert) == ReadFile(kBundle + "renders/triangle.vert"));
    CHECK(Block(kTriangleFrag) == ReadFile(kBundle + "renders/triangle.frag"));
    CHECK(Block(kCornersVert) == ReadFile(kBundle + "turn/corners.vert"));
    CHECK(Block(kCornersFrag) == ReadFile(kBundle + "turn/corners.frag"));
    const std::string flat = Block(kFlatLines);
    const std::string outLine = flat.substr(0, flat.find('\n'));
    const std::string inLine = flat.substr(flat.find('\n') + 1);
    CHECK(Holds(ReadFile(kBundle + "renders/flat.vert"), Code(outLine) + "\n"));
    CHECK(Holds(ReadFile(kBundle + "renders/flat.frag"), Code(inLine.substr(0, inLine.size() - 1)) + "\n"));
    // flat.vert and flat.frag are triangle.vert and triangle.frag with the qualifier added (and their comments gone)
    CHECK(Holds(ReadFile(kBundle + "renders/triangle.vert"), "layout(location = 0) out vec3 v_color;"));
    CHECK(Holds(ReadFile(kBundle + "renders/triangle.frag"), "layout(location = 0) in vec3 v_color;"));
    // Step 6's line is in shadertool's mesh vertex shader, the one --geometry plane uses
    const std::string tool = ReadFile(kCourse + "shadertool/src/shadertool.cpp");
    const std::string mesh = tool.substr(tool.find("const char* default_mesh_vert()"));
    CHECK(Holds(mesh.substr(0, mesh.find("\n)GLSL")), Code(Block(kMeshVuv)) + "\n"));
    // the plane's surface coordinate: (0, 0) and (1, 1) at opposite corners of a square
    CHECK(Holds(tool, "{{-1,0,-1},{0,1,0},{0,0}}") && Holds(tool, "{{ 1,0, 1},{0,1,0},{1,1}}"));
}

// What make.py printed (renders/make.out), for the numbers and claims of Steps 1 to 9.
TRACE(byhand_make_out)
{
    const std::string out = ReadFile(kBundle + "renders/make.out");
    // Step 1: the triangle lands where its positions say: the bottom-right corner (0.5, 0.5) is pixel 192 of 256,
    // the top (0.0, -0.5) is row 64; drawn red by Lesson 02's shader, half of a 128 by 128 square
    CHECK(Holds(out, "step1.png: 8192 lit pixels, 8192 of them red; x 64 to 191 , y 65 to 191"));
    CHECK((0.5 + 1.0) * 128.0 == 192.0 && (-0.5 + 1.0) * 128.0 == 64.0 && 128 * 128 / 2 == 8192);
    // Step 3: the picture on the page is the one the page's two files make
    CHECK(Holds(out, "smooth.png is byte-identical to 03-smooth.png"));
    // Step 5: flat on both sides, and flat in the fragment shader alone, give the same (flat) picture
    CHECK(Holds(out, "flat.png is byte-identical to 03-flat.png"));
    CHECK(Holds(out, "--file flat.frag --vert triangle.vert") && Holds(out, "flatin.png is byte-identical to 03-flat.png"));
    // Step 5: GLSL refuses an integer fragment input without flat
    CHECK(Holds(out, "ERROR: intnoflat.frag:3: 'int' : must be qualified as flat in") && Holds(out, "  exit code 2"));
    // Step 6: the message, the exit code 0, the picture, blue 0; lines 15 to 27 are the message and the exit code
    std::vector<std::string> lines;
    std::stringstream ss(out);
    for (std::string l; std::getline(ss, l);) lines.push_back(l);
    CHECK(lines.size() > 28 && lines[14].rfind("[vulkan:error] vkCreateGraphicsPipelines()", 0) == 0);
    CHECK(lines.size() > 28 && lines[26] == "  exit code 0" && lines[12].rfind("$ shadertool.bat --file triangle.frag --geometry plane", 0) == 0);
    CHECK(Holds(out, "Location 0 Component 2") && Holds(out, "pointer to Input -> vec3 of float32"));
    CHECK(Holds(out, "#VUID-RuntimeSpirv-OpEntr\nyPoint-08743)"));
    CHECK(Holds(out, "nowire.png is byte-identical to 03-nowire.png") && Holds(out, "the blue channel takes the values [0]"));
    // Step 8: nothing on this plane is outside 0 to 1; min(max(...)) passes the five checks too
    CHECK(Holds(out, "range.png: 5268 green pixels, 0 red pixels, 0 of any other colour but black"));
    CHECK(Holds(out, "--file minmax.frag --check shader-specs/lesson03.spec\n  5 of 5 passing.\n  exit code 0"));
    // Step 3: the input renamed on the fragment side alone: the same picture, byte for byte
    CHECK(Holds(out, "renamed.png is byte-identical to 03-smooth.png"));
    CHECK(Holds(ReadFile(kBundle + "renders/renamed.frag"), "in vec3 colour_in;") && !Holds(ReadFile(kBundle + "renders/renamed.frag"), "v_color"));
    // Step 6: with --no-validation, no message, exit code 0, the same picture
    CHECK(Holds(out, "--no-validation --headless\n--out nowire-off.png --size 256 256\n  exit code 0\n  nowire-off.png is byte-identical to 03-nowire.png"));
    // Step 7: from gl_FragCoord, the second and third checks fail, 3 of 5 pass; Step 9: pixel (60, 150) is (60, 150, 0)
    CHECK(Holds(out, "  FAILED   Red increases across the surface\n  FAILED   Near the plane's corner, the colour comes from the plane, not the screen\n  3 of 5 passing."));
    CHECK(Holds(out, "fragcoord.png: pixel (60, 150) is (60, 150, 0)"));
    // Going deeper: if is a branch, ?: a select with no branch, step() an OpExtInst; glslang 16.4
    CHECK(Holds(out, "branch.frag: OpBranchConditional \n") && Holds(out, "select.frag: OpSelect \n") && Holds(out, "stepfn.frag: OpExtInst Step \n"));
    CHECK(Holds(out, "Glslang Version: 11:16.4.0"));
    CHECK(Holds(ReadFile(kBundle + "renders/branch.frag"), "    if (u >= 0.5) c = 1.0; else c = 0.0;\n"));
    CHECK(Holds(ReadFile(kBundle + "renders/select.frag"), "    c = (u >= 0.5) ? 1.0 : 0.0;\n"));
    CHECK(Holds(ReadFile(kBundle + "renders/stepfn.frag"), "    c = step(0.5, u);\n"));
    // Going deeper: the three agree, 0.5 included; with > in place of >= they do not (step is 1 at its edge)
    CHECK(Holds(ReadFile(kBundle + "renders/stepeq.frag"), "0.4999, 0.5, 0.5001"));
    CHECK(Holds(out, "stepeq.png: 65536 green pixels, 0 red, of 65536"));
    CHECK(Holds(out, "stepgt.png: 0 green pixels, 65536 red, of 65536"));
    // the validation layer these runs loaded (Step 6: "here version 1.4.357")
    CHECK(Holds(out, "  validation layer: VK_LAYER_KHRONOS_validation 1.4.357; device: llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    // Step 9: row 128 of the answer's picture
    CHECK(Holds(out, "03-step-8.png row 128: lit from x = 68 to 187 ; red 6 at x = 70, 249 at x = 185"));
}

// Step 9's table, against the spec itself; and its one sum.
TRACE(byhand_spec)
{
    const std::string spec = ReadFile(kCourse + "shader-specs/lesson03.spec");
    CHECK(Holds(spec, "pixel 128 128 rgb 128 128 0 tol 20"));
    CHECK(Holds(spec, "monotonic 128 r increasing from 70 to 185 rise 128"));
    CHECK(Holds(spec, "pixel 60 150 rgb 17 241 0 tol 30"));
    CHECK(Holds(spec, "requires OpExtInst") && Holds(spec, "forbids OpImageSampleImplicitLod"));
    // rebuilt from gl_FragCoord, pixel (60, 150) (its centre 60.5, 150.5) over 256 would store about (60, 150, 0)
    CHECK(std::lround(60.5 / 256.0 * 255.0) == 60 && std::lround(150.5 / 256.0 * 255.0) == 150);
    // "one level": shadertool's monotonic check allows a step back of 1.0
    const std::string check = ReadFile(kCourse + "shadertool/src/ShaderCheck.cpp");
    CHECK(Holds(check, "(value >= previous - 1.0)"));
}

// Step 10: the answer's arithmetic, and what turn/variants.py printed for each mistake.
TRACE(byhand_your_turn)
{
    auto clip = [](double p) { return p / 128.0 - 1.0; };
    CHECK(clip(128) == 0.0 && clip(32) == -0.75);           // (128, 32) becomes (0, -0.75)
    CHECK(clip(224) == 0.75);                               // (224, 224) becomes (0.75, 0.75)
    CHECK(clip(32) == -0.75 && clip(160) == 0.25);          // (32, 160) becomes (-0.75, 0.25)
    CHECK(32.0 / 256.0 == 0.125);                           // an eighth of the way down
    // the triangle's area, by the shoelace formula: 15,360 of 65,536 pixels is 0.234 of the picture; a third of it 0.078
    const double area = std::fabs(128.0 * (224 - 160) + 224.0 * (160 - 32) + 32.0 * (32 - 224)) / 2.0;
    CHECK(area == 15360.0 && std::floor(area / 65536.0 * 1000.0 + 0.5) == 234.0);
    CHECK(std::floor(area / 65536.0 / 3.0 * 1000.0 + 0.5) == 78.0);
    const std::string spec = ReadFile(kCourse + "shader-specs/lesson03-corners.spec");
    // the brightness check, and the nine checks the page lists: three corners, centre, right edge, two outside,
    // brightness, no gl_FragCoord
    CHECK(Holds(spec, "\nmean 0.07 0.09\n") && Holds(spec, "\nforbids BuiltIn.FragCoord\n"));
    CHECK(Holds(spec, "pixel 128 44 ") && Holds(spec, "pixel 212 214 ") && Holds(spec, "pixel 44 158 ") &&
          Holds(spec, "pixel 128 138 ") && Holds(spec, "pixel 174 128 ") && Holds(spec, "pixel 200 64 rgb 0 0 0") &&
          Holds(spec, "pixel 64 224 rgb 0 0 0"));
    const std::string v = ReadFile(kBundle + "renders/turn.out");
    auto line = [&](const std::string& name) {
        const size_t at = v.find(name);
        if (at == std::string::npos) return std::string();
        const size_t next = v.find("\n", v.find("lit pixels", at));
        const size_t vuid = v.find("validation:", at);
        const size_t more = v.find("\n", next + 1);
        return v.substr(at, (vuid != std::string::npos && vuid < more ? more : next) - at);
    };
    CHECK(Holds(line("the solution"), "9 of 9 passing") && Holds(line("the solution"), "r+g+b 254 to 256"));
    CHECK(Holds(line("--vert forgotten"), "1 of 10 passing") && Holds(line("--vert forgotten"), "VUID-RuntimeSpirv-OpEntryPoint-08743"));
    // the layer's own words for it, and which layer: "Measured with ... validation layer 1.4.357"
    CHECK(Holds(v.substr(v.find("--vert forgotten")), "has a declared Input at Location 0 Component 2 but the previous stage"));
    CHECK(Holds(v, "\nvalidation layer: VK_LAYER_KHRONOS_validation 1.4.357; device: llvmpipe (LLVM 21.1.7, 256 bits)\n"));
    // Step 4: near a corner nearly all its colour; halfway along the red-green edge half of each; the middle a third
    CHECK(Holds(line("the solution"), "(128, 44): (235, 10, 9), (212, 214): (9, 235, 11), (44, 158): (9, 12, 234), (128, 138): (86, 85, 84), (174, 128): (126, 126, 3)"));
    // Step 2: a triangle reaching outside the box is cut off at its edge: moved down and right, 15,360 pixels of
    // triangle leave 3,456 lit, up to the picture's last column and row
    CHECK(Holds(line("pixels / 128, without"), "lit pixels 3456 (x 184 to 255, y 161 to 255;"));
    CHECK(Holds(line("upside down"), "4 of 9 passing") && Holds(line("upside down"), "(200, 64): (39, 204, 12)"));
    CHECK(Holds(line("upside down"), "(128, 44): (0, 0, 0), (212, 214): (0, 0, 0), (44, 158): (0, 0, 0)"));
    CHECK(Holds(line("pixels / 128, without"), "3 of 9 passing") && Holds(line("pixels / 128, without"), "lit pixels 3456"));
    CHECK(Holds(line("pixels / 128, without"), "(128, 44): (0, 0, 0), (212, 214): (0, 0, 0), (44, 158): (0, 0, 0), (128, 138): (0, 0, 0), (174, 128): (0, 0, 0), (200, 64): (0, 0, 0), (64, 224): (0, 0, 0)"));
    CHECK(Holds(line("pixels / 256"), "3 of 9 passing") && Holds(line("pixels / 256"), "x 144 to 239, y 145 to 239"));
    CHECK(Holds(line("flat on both sides"), "4 of 9 passing") && Holds(line("flat on both sides"), "r+g+b 255 to 255"));
    CHECK(Holds(line("flat in the fragment shader only"), "4 of 9 passing") && Holds(line("flat in the fragment shader only"), "(128, 44): (255, 0, 0)"));
    CHECK(Holds(line("flat in the vertex shader only"), "9 of 9 passing") && Holds(line("flat in the vertex shader only"), "differing from the solution 0,"));
    CHECK(!Holds(line("flat in the vertex shader only"), "validation:"));
    CHECK(Holds(line("the wire at two locations"), "3 of 10 passing") && Holds(line("the wire at two locations"), "lit pixels 0 "));
    CHECK(Holds(line("the wire at two locations"), "'The shader runs without validation errors'") && Holds(line("the wire at two locations"), "VUID-RuntimeSpirv-OpEntryPoint-08743"));
    CHECK(Holds(line("colours in the other order"), "6 of 9 passing") && Holds(line("colours in the other order"), "(128, 44): (9, 10, 235)"));
    CHECK(Holds(line("colours in the other order"), "(44, 158): (234, 12, 9)") && !Holds(line("colours in the other order"), "bottom-right corner, it is nearly all green"));
    CHECK(Holds(line("w = 0"), "3 of 9 passing") && Holds(line("w = 0"), "lit pixels 0 "));
    CHECK(Holds(line("the colour from gl_FragCoord"), "8 of 9 passing") && Holds(line("the colour from gl_FragCoord"), "differing from the solution 187, by at most 1"));
    CHECK(Holds(line("not a mistake"), "9 of 9 passing") && Holds(line("not a mistake"), "differing from the solution 0, by at most 0"));
}
