// ShaderCheck.cpp — spec parsing, pixel and SPIR-V assertions, reporting.
#include "ShaderCheck.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace st
{
namespace
{

/// The opcodes a lesson might reasonably require or forbid. Numbers are from
/// the SPIR-V specification, section 3.37.
const std::map<std::string, uint16_t>& OpcodeTable()
{
    static const std::map<std::string, uint16_t> table = {
        {"OpBranch", 249}, {"OpBranchConditional", 250}, {"OpSwitch", 251},
        {"OpLoopMerge", 246}, {"OpSelectionMerge", 247},
        {"OpDot", 148}, {"OpFMul", 133}, {"OpFAdd", 129}, {"OpFSub", 131},
        {"OpFDiv", 136}, {"OpVectorTimesScalar", 142},
        {"OpUMod", 137}, {"OpSRem", 138}, {"OpSMod", 139}, {"OpFRem", 140}, {"OpFMod", 141},   // % and mod() (Lesson 27)
        {"OpConvertFToU", 109}, {"OpConvertFToS", 110}, {"OpConvertSToF", 111}, {"OpConvertUToF", 112},   // int(), uint(), float() (Lesson 130)
        {"OpISub", 130},
        {"OpImageSampleImplicitLod", 87}, {"OpImageSampleExplicitLod", 88},
        {"OpImageFetch", 95}, {"OpImageGather", 96}, {"OpImageQuerySize", 104},
        {"OpImageQuerySizeLod", 103}, {"OpImageQueryLod", 105},   // textureQueryLod: the GPU's own lambda (Lesson 29)
        {"OpDPdx", 207}, {"OpDPdy", 208}, {"OpFwidth", 209},
        {"OpExtInst", 12},       // ANY GLSL.std.450 call. Too broad to check a
                                 // specific function: max satisfies it. Use the
                                 // GLSL.<Function> names below for that.
        // Subgroup operations. Numbers verified against a compiled module
        // rather than quoted, because these are easy to mis-transcribe.
        {"OpGroupNonUniformElect", 333}, {"OpGroupNonUniformAll", 334},
        {"OpGroupNonUniformAny", 335}, {"OpGroupNonUniformBroadcast", 337},
        {"OpGroupNonUniformBroadcastFirst", 338}, {"OpGroupNonUniformBallot", 339},
        {"OpGroupNonUniformShuffle", 345}, {"OpGroupNonUniformShuffleXor", 346},
        {"OpGroupNonUniformBallotBitCount", 342}, {"OpGroupNonUniformSMax", 356},
        {"OpGroupNonUniformIMul", 351}, {"OpGroupNonUniformIAdd", 349},
        {"OpGroupNonUniformFAdd", 350}, {"OpGroupNonUniformFMax", 358},
        // SMax, FMax and IMul were 355, 354 and 349 here — FMin, UMin and IAdd.
        // Found by checking this table against the SPIR-V grammar, which is now
        // part of the course's validation; the comment above claimed a check
        // that had not been done for these three.
        {"OpSelect", 169},
        {"OpTypeArray", 28},     // an array declared in the shader: a lesson can forbid one (Lesson 13)
        {"OpKill", 252}, {"OpTerminateInvocation", 4416}, {"OpDemoteToHelperInvocation", 5380},
        {"OpRayQueryInitializeKHR", 4473}, {"OpBitcast", 124}, {"OpIMul", 132}, {"OpShiftRightLogical", 194}, {"OpShiftLeftLogical", 196}, {"OpBitwiseXor", 198}, {"OpBitReverse", 204}, {"OpCooperativeMatrixLoadKHR", 4457}, {"OpCooperativeMatrixStoreKHR", 4458}, {"OpCooperativeMatrixMulAddKHR", 4459}, {"OpRayQueryTerminateKHR", 4474}, {"OpRayQueryConfirmIntersectionKHR", 4476}, {"OpRayQueryGetIntersectionTypeKHR", 4479}, {"OpRayQueryGetIntersectionTKHR", 6018}, {"OpRayQueryGetIntersectionBarycentricsKHR", 6024}, {"OpRayQueryGetIntersectionGeometryIndexKHR", 6022}, {"OpRayQueryGetIntersectionPrimitiveIndexKHR", 6023}, {"OpRayQueryGetIntersectionInstanceCustomIndexKHR", 6019}, {"OpRayQueryGetIntersectionInstanceIdKHR", 6020}, {"OpRayQueryProceedKHR", 4477}, {"OpTraceRayKHR", 4445}, {"OpIgnoreIntersectionKHR", 4448}, {"OpTerminateRayKHR", 4449}, {"OpReportIntersectionKHR", 5334},
        {"OpSpecConstantTrue", 48}, {"OpSpecConstantFalse", 49}, {"OpSpecConstant", 50},
        // Compute. ImageWrite is how a compute shader produces output at all,
        // and the barrier pair is how workgroups cooperate; a lesson that asks
        // for shared memory can require them.
        {"OpImageWrite", 99}, {"OpImageRead", 98},
        {"OpControlBarrier", 224}, {"OpMemoryBarrier", 225},
        {"OpCompositeExtract", 81}, {"OpLoad", 61},
        // 64-bit and conversion, for the device-address lesson.
        {"OpUConvert", 113}, {"OpArrayLength", 68}, {"OpEmitMeshTasksEXT", 5294}, {"OpSetMeshOutputsEXT", 5295}, {"OpSConvert", 114}, {"OpBitwiseAnd", 199},
        {"OpShiftLeftLogical", 196}, {"OpIMul", 132}, {"OpIAdd", 128},
        {"OpAtomicIAdd", 234}, {"OpAtomicExchange", 229},
        {"OpConvertUToPtr", 120},   // a 64-bit address made a buffer reference (Lesson 75)
        {"OpImageSparseSampleExplicitLod", 306}, {"OpImageSparseTexelsResident", 316},   // residency asked (Lesson 76)
        {"OpFOrdLessThan", 184}, {"OpFOrdGreaterThan", 186},
    };
    return table;
}


/// GLSL.std.450 functions by name, so a spec can require a SPECIFIC built-in.
/// "requires OpExtInst" is satisfied by any of them — max(0.0, x) passes a check
/// meant to find normalize — which is how Lesson 09 once approved a shader with
/// no normalize at all. Numbers are from extinst.glsl.std.450.grammar.json and
/// are checked against it by the course's validation whenever it is available.
const std::map<std::string, uint32_t>& GlslExtTable()
{
    static const std::map<std::string, uint32_t> table = {
        {"GLSL.FAbs", 4},
        {"GLSL.Floor", 8},
        {"GLSL.Ceil", 9},
        {"GLSL.Fract", 10},
        {"GLSL.Sin", 13},
        {"GLSL.Cos", 14},
        {"GLSL.Pow", 26},
        {"GLSL.Exp", 27},
        {"GLSL.Exp2", 29},
        {"GLSL.Log", 28},
        {"GLSL.Log2", 30},
        {"GLSL.Sqrt", 31},
        {"GLSL.InverseSqrt", 32},
        {"GLSL.FMin", 37},
        {"GLSL.FMax", 40},
        {"GLSL.FClamp", 43},
        {"GLSL.FMix", 46},
        {"GLSL.Step", 48},
        {"GLSL.SmoothStep", 49},
        {"GLSL.Fma", 50},
        {"GLSL.Length", 66},
        {"GLSL.Distance", 67},
        {"GLSL.Cross", 68},
        {"GLSL.Normalize", 69},
        {"GLSL.Reflect", 71},
        {"GLSL.Refract", 72},
        {"GLSL.FaceForward", 70},
        {"GLSL.UMin", 38},
        {"GLSL.UMax", 41},
        {"GLSL.SMin", 39},
        {"GLSL.SMax", 42},
        {"GLSL.NMin", 79},
        {"GLSL.NMax", 80},
        {"GLSL.NClamp", 81}
    };
    return table;
}

/// A spec names a GLSL.std.450 function as "GLSL.Name". Encoded above the
/// 16-bit opcode range so both kinds share one counts map.
constexpr uint32_t kExtBase = 0x10000u;

/// Built-in variables by name, so a spec can require that a shader uses one: "requires BuiltIn.ViewportIndex" passes
/// when the module decorates a variable (OpDecorate) or a block member (OpMemberDecorate) BuiltIn ViewportIndex,
/// which glslang does only for a built-in the shader reads or writes. An opcode cannot say this: reading
/// gl_ViewportIndex is an OpLoad like any other (Lesson 18 approved a colour chosen by gl_FragCoord.x until this
/// existed). Numbers are the BuiltIn enumerants of spirv.core.grammar.json. Encoded above the GLSL.std.450 range.
constexpr uint32_t kBuiltInBase = 0x20000u;

const std::map<std::string, uint32_t>& BuiltInTable()
{
    static const std::map<std::string, uint32_t> table = {
        {"BuiltIn.Position", 0},     {"BuiltIn.PointSize", 1},        {"BuiltIn.PrimitiveId", 7},
        {"BuiltIn.Layer", 9},        {"BuiltIn.ViewportIndex", 10},   {"BuiltIn.FragCoord", 15},
        {"BuiltIn.PointCoord", 16},  {"BuiltIn.FrontFacing", 17},     {"BuiltIn.SampleId", 18},
        {"BuiltIn.FragDepth", 22},   {"BuiltIn.HelperInvocation", 23},
        {"BuiltIn.SubgroupSize", 36}, {"BuiltIn.SubgroupLocalInvocationId", 41},
        {"BuiltIn.VertexIndex", 42}, {"BuiltIn.InstanceIndex", 43},
    };
    return table;
}

std::string Trim(const std::string& text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) { return {}; }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

double ChannelValue(const unsigned char* rgba, int width, int x, int y, char channel)
{
    const size_t index = (static_cast<size_t>(y) * width + x) * 4u;
    switch (channel) {
        case 'r': return rgba[index + 0];
        case 'g': return rgba[index + 1];
        case 'b': return rgba[index + 2];
        default:  return rgba[index + 3];
    }
}

} // namespace

uint32_t OpcodeFromName(const std::string& name)
{
    const auto it = OpcodeTable().find(name);
    if (it != OpcodeTable().end()) { return it->second; }
    const auto ext = GlslExtTable().find(name);
    if (ext != GlslExtTable().end()) { return kExtBase + ext->second; }
    const auto builtIn = BuiltInTable().find(name);
    return builtIn == BuiltInTable().end() ? 0u : kBuiltInBase + builtIn->second;
}

// The names the render line accepts for the texture's sampler (shadertool's address_mode_from_name and filter_from_name
// accept the same): checked while the spec is read, so a typo is a spec error, not a failure after the device exists.
static bool IsAddressName(const std::string& m)
{
    return m == "repeat" || m == "mirror" || m == "clamp" || m == "border" || m == "mirrorclamp";
}
static bool IsFilterName(const std::string& f) { return f == "linear" || f == "nearest"; }

std::string ParseSpecFile(const std::string& path, CheckSpec& out)
{
    std::ifstream file(path);
    if (!file) { return "cannot open spec file: " + path; }

    // Paths inside a spec are written relative to the spec, not to wherever the
    // command happens to be run from. Resolving them here means the same spec
    // works from the course root, from shader-specs/, or from anywhere else.
    // Faces and textures are named relative to the spec file, not the working
    // directory, so a spec can be run from anywhere.
    const auto ResolveAgainstSpec = [](const std::filesystem::path& dir,
                                       const std::string& name) {
        std::filesystem::path resolved{name};
        if (resolved.is_relative() && !dir.empty()) { resolved = dir / resolved; }
        return resolved.lexically_normal().string();
    };
    const std::filesystem::path specDirectory =
        std::filesystem::path(path).parent_path();

    std::string line;
    Assertion* current = nullptr;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;
        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') { continue; }

        std::istringstream in(trimmed);
        std::string keyword;
        in >> keyword;

        auto fail = [&](const std::string& why) {
            return path + ":" + std::to_string(lineNumber) + ": " + why;
        };

        if (keyword == "lesson") {
            in >> out.lessonId;
            std::getline(in, out.lessonTitle);
            out.lessonTitle = Trim(out.lessonTitle);
        } else if (keyword == "methods") {
            std::string stage;
            in >> stage;
            if (stage == "compute") { out.methodsCompute = true; }
            else if (stage == "mesh") { out.methodsMesh = true; }
            else if (stage == "task") { out.methodsTask = true; }
            else if (stage == "rgen" || stage == "rmiss" || stage == "rchit" || stage == "rahit" || stage == "rint" || stage == "rcall") { out.methodsRayStage = stage; }
            else { return fail("methods expects 'compute', 'mesh', 'task' or a ray tracing stage (rgen, rmiss, rchit, rahit, rint, rcall), not '" + stage + "'"); }
        } else if (keyword == "render") {
            std::string token;
            while (in >> token) {
                if (token == "size")          { in >> out.width >> out.height; }
                else if (token == "time")     { in >> out.time; }
                else if (token == "geometry")  { in >> out.geometry; }
                else if (token == "light")     { in >> out.light[0] >> out.light[1] >> out.light[2]; out.lightSet = true; }
                else if (token == "viewports") { in >> out.viewports; }
                else if (token == "subgroups") { out.subgroups = true; }
                else if (token == "compute")   { out.compute = true; }
                else if (token == "dispatch") {
                    // A workgroup that is not 8x8 needs its own counts; the
                    // default derives from the image size and assumes 8x8.
                    out.compute = true;
                    in >> out.dispatchX >> out.dispatchY >> out.dispatchZ;
                }
                else if (token == "texture") {
                    std::string name;
                    in >> name;
                    std::filesystem::path resolved{name};
                    if (resolved.is_relative() && !specDirectory.empty()) {
                        resolved = specDirectory / resolved;
                    }
                    out.texture = resolved.lexically_normal().string();
                }
                else if (token == "cubemap") {
                    // Resolve each face relative to the spec file, as for texture.
                    // Six comma-separated faces, each resolved relative to the
                    // spec file just as a single texture path is.
                    std::string joined;
                    in >> joined;
                    std::string face;
                    for (char ch : joined) {
                        if (ch == ',') {
                            if (!face.empty()) {
                                out.cubemap.push_back(
                                    ResolveAgainstSpec(specDirectory, face));
                            }
                            face.clear();
                        } else { face.push_back(ch); }
                    }
                    if (!face.empty()) {
                        out.cubemap.push_back(ResolveAgainstSpec(specDirectory, face));
                    }
                }
                else if (token == "filter")    { in >> out.textureFilter; if (!IsFilterName(out.textureFilter)) return fail("unknown filter: " + out.textureFilter + " (linear or nearest)"); }
                else if (token == "nomips")    { out.textureMips = false; }
                else if (token == "address")   {
                    in >> out.addressU >> out.addressV;
                    for (const std::string& m : {out.addressU, out.addressV})
                        if (!IsAddressName(m)) return fail("unknown address mode: " + m + " (repeat, mirror, clamp, border or mirrorclamp)");
                }
                else if (token == "magfilter") { in >> out.magFilter; if (!IsFilterName(out.magFilter)) return fail("unknown filter: " + out.magFilter); }
                else if (token == "minfilter") { in >> out.minFilter; if (!IsFilterName(out.minFilter)) return fail("unknown filter: " + out.minFilter); }
                else if (token == "mipfilter") { in >> out.mipFilter; if (!IsFilterName(out.mipFilter)) return fail("unknown filter: " + out.mipFilter); }
                else if (token == "anisotropy") {
                    if (!(in >> out.anisotropy) || !(out.anisotropy >= 1.0f))
                        return fail("anisotropy needs a number of 1 or more (1 is off)");
                }
                else { return fail("unknown render option: " + token); }
            }
        } else if (keyword == "pixel") {
            Assertion a; a.kind = Assertion::Kind::Pixel;
            std::string token;
            if (!(in >> a.x >> a.y)) { return fail("pixel needs x and y"); }
            while (in >> token) {
                if (token == "rgb")      { in >> a.r >> a.g >> a.b; }
                else if (token == "tol") { in >> a.tolerance; }
                else { return fail("unknown pixel option: " + token); }
            }
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "monotonic") {
            Assertion a; a.kind = Assertion::Kind::RowMonotonic;
            std::string direction, channelName;
            if (!(in >> a.row >> channelName >> direction)) {
                return fail("monotonic needs row, channel and direction");
            }
            a.channel = channelName.empty() ? 'r' : channelName[0];
            a.increasing = (direction == "increasing");
            std::string token;
            while (in >> token) {
                if (token == "from")    { in >> a.fromX; }
                else if (token == "to") { in >> a.toX; }
                else if (token == "rise") { in >> a.minRise; }   // never turning back is not rising: a constant passes that
                else { return fail("unknown monotonic option: " + token); }
            }
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "mean") {
            Assertion a; a.kind = Assertion::Kind::MeanRange;
            if (!(in >> a.low >> a.high)) { return fail("mean needs low and high"); }
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "region") {
            // region x0 y0 x1 y1 mean low high  |  region x0 y0 x1 y1 spread low high   (x1, y1 exclusive)
            Assertion a; std::string what;
            if (!(in >> a.x >> a.y >> a.x1 >> a.y1 >> what >> a.low >> a.high)) {
                return fail("region needs x0 y0 x1 y1, then mean or spread, then low high");
            }
            if (what == "mean") a.kind = Assertion::Kind::RegionMean;
            else if (what == "spread") a.kind = Assertion::Kind::RegionSpread;
            else return fail("region measures mean or spread, not " + what);
            if (a.x1 <= a.x || a.y1 <= a.y) return fail("region's far corner must be past its near one");
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "symmetric") {
            Assertion a; a.kind = Assertion::Kind::Symmetric;
            std::string axis; in >> axis;
            a.axis = axis.empty() ? 'x' : axis[0];
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "requires" || keyword == "forbids") {
            Assertion a;
            a.kind = (keyword == "requires") ? Assertion::Kind::SpirvRequires
                                             : Assertion::Kind::SpirvForbids;
            // "requires A or B": either will do (discard is OpTerminateInvocation up to glslang 15.3, and
            // OpDemoteToHelperInvocation from 15.4 for SPIR-V 1.6). "forbids A or B": neither may appear.
            std::string name, word;
            if (!(in >> name)) { return fail(keyword + " needs an opcode name"); }
            while (true) {
                const uint32_t code = OpcodeFromName(name);
                if (code == 0u) { return fail("unknown opcode: " + name); }
                a.opcodes.push_back(code);
                a.opcodeName += (a.opcodeName.empty() ? "" : " or ") + name;
                if (!(in >> word)) { break; }
                if (word != "or" || !(in >> name)) { return fail(keyword + ": after an opcode name, only \"or\" and another name"); }
            }
            out.assertions.push_back(a); current = &out.assertions.back();
        } else if (keyword == "shader" || keyword == "args") {
            // An app's expected.spec: which shader stage 3 checks, and the options stage 4 runs the app with. RunApps
            // reads both lines itself; there is nothing here to check.
        } else if (keyword == "title" || keyword == "why" || keyword == "hint") {
            if (current == nullptr) { return fail(keyword + " must follow an assertion"); }
            std::string rest; std::getline(in, rest); rest = Trim(rest);
            if (keyword == "title")     { current->title = rest; }
            else if (keyword == "why")  { current->why = rest; }
            else                        { current->hint = rest; }
        } else {
            return fail("unknown keyword: " + keyword);
        }
    }
    if (out.assertions.empty()) { return "spec contains no assertions"; }
    return {};
}

std::vector<CheckOutcome> CheckImage(const CheckSpec& spec,
                                     const unsigned char* rgba,
                                     int width, int height)
{
    std::vector<CheckOutcome> results;
    for (const Assertion& a : spec.assertions) {
        CheckOutcome outcome; outcome.assertion = &a;
        switch (a.kind) {
            case Assertion::Kind::Pixel: {
                if (a.x < 0 || a.y < 0 || a.x >= width || a.y >= height) {
                    outcome.passed = false;
                    outcome.actual = "pixel lies outside the rendered image";
                    break;
                }
                const size_t i = (static_cast<size_t>(a.y) * width + a.x) * 4u;
                const int dr = std::abs(static_cast<int>(rgba[i + 0]) - a.r);
                const int dg = std::abs(static_cast<int>(rgba[i + 1]) - a.g);
                const int db = std::abs(static_cast<int>(rgba[i + 2]) - a.b);
                outcome.passed = (dr <= a.tolerance && dg <= a.tolerance && db <= a.tolerance);
                char buffer[160];
                std::snprintf(buffer, sizeof(buffer),
                              "pixel (%d, %d) is rgb(%d, %d, %d), expected rgb(%d, %d, %d) within %d",
                              a.x, a.y, rgba[i + 0], rgba[i + 1], rgba[i + 2],
                              a.r, a.g, a.b, a.tolerance);
                outcome.actual = buffer;
                break;
            }
            case Assertion::Kind::RowMonotonic: {
                if (a.row < 0 || a.row >= height) {
                    outcome.passed = false; outcome.actual = "row lies outside the image"; break;
                }
                const int first = std::max(1, a.fromX);
                const int last = (a.toX < 0) ? width - 1 : std::min(a.toX, width - 1);
                bool holds = true; int firstBreak = -1;
                for (int x = first; x <= last; ++x) {
                    const double previous = ChannelValue(rgba, width, x - 1, a.row, a.channel);
                    const double value    = ChannelValue(rgba, width, x, a.row, a.channel);
                    const bool stepOk = a.increasing ? (value >= previous - 1.0)
                                                     : (value <= previous + 1.0);
                    if (!stepOk) { holds = false; firstBreak = x; break; }
                }
                outcome.passed = holds;
                outcome.actual = holds ? "channel is monotonic across the row"
                    : ("channel stops being monotonic at x = " + std::to_string(firstBreak));
                if (holds && a.minRise > 0) {
                    // A channel that never moves never turns back either; "rise N" asks that it also change by N levels.
                    const double start = ChannelValue(rgba, width, first, a.row, a.channel);
                    const double end   = ChannelValue(rgba, width, last, a.row, a.channel);
                    const int change = static_cast<int>(a.increasing ? end - start : start - end);
                    if (change < a.minRise) {
                        outcome.passed = false;
                        outcome.actual = "channel never turns back, but changes by only " + std::to_string(change) +
                                         " levels from x = " + std::to_string(first) + " to x = " + std::to_string(last) +
                                         ", expected at least " + std::to_string(a.minRise);
                    }
                }
                break;
            }
            case Assertion::Kind::RegionMean:
            case Assertion::Kind::RegionSpread: {
                if (a.x < 0 || a.y < 0 || a.x1 > static_cast<int>(width) || a.y1 > static_cast<int>(height)) {
                    outcome.passed = false;
                    outcome.actual = "the region reaches outside the " + std::to_string(width) + " x " + std::to_string(height) + " image";
                    break;
                }
                double sum = 0.0, squares = 0.0;
                const double count = static_cast<double>(a.x1 - a.x) * (a.y1 - a.y);
                for (int y = a.y; y < a.y1; ++y)
                    for (int x = a.x; x < a.x1; ++x) {
                        const size_t i = (static_cast<size_t>(y) * width + x) * 4;
                        const double v = (rgba[i + 0] + rgba[i + 1] + rgba[i + 2]) / (3.0 * 255.0);
                        sum += v; squares += v * v;
                    }
                const double mean = sum / count;
                const double spread = std::sqrt(std::max(0.0, squares / count - mean * mean));
                const bool isMean = a.kind == Assertion::Kind::RegionMean;
                const double value = isMean ? mean : spread;
                outcome.passed = (value >= a.low && value <= a.high);
                char buffer[192];
                std::snprintf(buffer, sizeof(buffer), "region (%d, %d) to (%d, %d): %s %.4f, expected between %.4f and %.4f",
                              a.x, a.y, a.x1, a.y1, isMean ? "mean brightness" : "spread", value, a.low, a.high);
                outcome.actual = buffer;
                break;
            }
            case Assertion::Kind::MeanRange: {
                double total = 0.0;
                const size_t count = static_cast<size_t>(width) * height;
                for (size_t i = 0; i < count; ++i) {
                    total += (rgba[i * 4 + 0] + rgba[i * 4 + 1] + rgba[i * 4 + 2]) / (3.0 * 255.0);
                }
                const double mean = total / static_cast<double>(count);
                outcome.passed = (mean >= a.low && mean <= a.high);
                char buffer[128];
                std::snprintf(buffer, sizeof(buffer),
                              "mean brightness is %.3f, expected between %.3f and %.3f",
                              mean, a.low, a.high);
                outcome.actual = buffer;
                break;
            }
            case Assertion::Kind::Symmetric: {
                long long differing = 0;
                for (int y = 0; y < height; ++y) {
                    for (int x = 0; x < width / 2; ++x) {
                        const int mirrorX = (a.axis == 'x') ? (width - 1 - x) : x;
                        const int mirrorY = (a.axis == 'y') ? (height - 1 - y) : y;
                        const size_t i = (static_cast<size_t>(y) * width + x) * 4u;
                        const size_t j = (static_cast<size_t>(mirrorY) * width + mirrorX) * 4u;
                        if (std::abs(static_cast<int>(rgba[i]) - static_cast<int>(rgba[j])) > 4) {
                            ++differing;
                        }
                    }
                }
                outcome.passed = (differing == 0);
                outcome.actual = outcome.passed ? "image is symmetric"
                    : (std::to_string(differing) + " pixels differ from their mirror");
                break;
            }
            default: continue;   // SPIR-V assertions are handled elsewhere
        }
        results.push_back(outcome);
    }
    return results;
}

std::vector<CheckOutcome> CheckSpirv(const CheckSpec& spec,
                                     const std::vector<uint32_t>& spirv)
{
    std::vector<CheckOutcome> results;

    // Walk the instruction stream once and record which opcodes appear.
    std::map<uint32_t, int> counts;
    bool malformed = spirv.size() < 5u || spirv[0] != 0x07230203u;
    if (!malformed) {
        // Built-in functions are all one opcode, OpExtInst, naming a function
        // number within an imported set. Record which id is GLSL.std.450 so a
        // call's function can be counted by name, not just "some built-in".
        uint32_t glslSet = 0xFFFFFFFFu;
        size_t word = 5u;
        while (word < spirv.size()) {
            const uint16_t opcode = static_cast<uint16_t>(spirv[word] & 0xFFFFu);
            const uint16_t length = static_cast<uint16_t>(spirv[word] >> 16);
            if (length == 0u || word + length > spirv.size()) { malformed = true; break; }
            ++counts[opcode];
            if (opcode == 11u && length >= 3u) {              // OpExtInstImport
                std::string name;
                for (size_t w = word + 2; w < word + length; ++w)
                    for (int b = 0; b < 4; ++b) {
                        const char ch = static_cast<char>((spirv[w] >> (8 * b)) & 0xFFu);
                        if (ch == 0) { w = word + length; break; }
                        name.push_back(ch);
                    }
                if (name == "GLSL.std.450") { glslSet = spirv[word + 1]; }
            } else if (opcode == 12u && length >= 5u && spirv[word + 3] == glslSet) {  // OpExtInst
                ++counts[kExtBase + spirv[word + 4]];
            } else if (opcode == 71u && length >= 4u && spirv[word + 2] == 11u) {      // OpDecorate %id BuiltIn X
                ++counts[kBuiltInBase + spirv[word + 3]];
            } else if (opcode == 72u && length >= 5u && spirv[word + 3] == 11u) {      // OpMemberDecorate %s m BuiltIn X
                ++counts[kBuiltInBase + spirv[word + 4]];
            }
            word += length;
        }
    }

    for (const Assertion& a : spec.assertions) {
        if (a.kind != Assertion::Kind::SpirvRequires &&
            a.kind != Assertion::Kind::SpirvForbids) {
            continue;
        }
        CheckOutcome outcome; outcome.assertion = &a;
        if (malformed) {
            outcome.passed = false;
            outcome.actual = "the compiled module could not be parsed";
            results.push_back(outcome);
            continue;
        }
        int found = 0;
        for (const uint32_t code : a.opcodes) { found += counts.count(code) ? counts.at(code) : 0; }
        if (a.kind == Assertion::Kind::SpirvRequires) {
            outcome.passed = (found > 0);
            outcome.actual = outcome.passed
                ? (a.opcodeName + " appears " + std::to_string(found) + " time(s)")
                : (a.opcodeName + " does not appear in the compiled shader");
        } else {
            outcome.passed = (found == 0);
            outcome.actual = outcome.passed
                ? (a.opcodeName + " does not appear")
                : (a.opcodeName + " appears " + std::to_string(found) + " time(s)");
        }
        results.push_back(outcome);
    }
    return results;
}

bool ReportOutcomes(const CheckSpec& spec,
                    const std::vector<CheckOutcome>& outcomes,
                    bool verbose)
{
    auto wrap = [](const std::string& text, const char* indent, size_t width) {
        size_t start = 0;
        while (start < text.size()) {
            size_t take = width;
            if (start + take >= text.size()) {
                std::printf("%s%s\n", indent, text.substr(start).c_str());
                return;
            }
            const size_t space = text.rfind(' ', start + take);
            if (space != std::string::npos && space > start) { take = space - start; }
            std::printf("%s%s\n", indent, text.substr(start, take).c_str());
            start += take;
            while (start < text.size() && text[start] == ' ') { ++start; }
        }
    };

    std::printf("\nLesson %s%s%s\n\n",
                spec.lessonId.size() > 1 ? spec.lessonId.c_str() + 1 : spec.lessonId.c_str(),
                spec.lessonTitle.empty() ? "" : " \xc2\xb7 ",
                spec.lessonTitle.c_str());

    int passed = 0;
    for (const CheckOutcome& outcome : outcomes) {
        const Assertion& a = *outcome.assertion;
        if (outcome.passed) {
            ++passed;
            if (verbose) { std::printf("  ok       %s\n", a.title.c_str()); }
            continue;
        }
        std::printf("  FAILED   %s\n", a.title.c_str());
        wrap(outcome.actual, "           ", 66);
        if (!a.why.empty())  { std::printf("\n           Why this matters\n"); wrap(a.why, "             ", 66); }
        if (!a.hint.empty()) { std::printf("\n           Hint\n"); wrap(a.hint, "             ", 66); }
        std::printf("\n");
    }

    std::printf("\n  %d of %zu passing.", passed, outcomes.size());
    if (!verbose && passed != static_cast<int>(outcomes.size())) {   // with --verbose they are listed already
        std::printf("   Add --verbose to see the checks that passed.");
    }
    std::printf("\n\n");
    return passed == static_cast<int>(outcomes.size());
}

} // namespace st
