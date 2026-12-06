/**
 * @file    ShaderCheck.hpp
 * @brief   Verifying a shader against a specification.
 * @details Two kinds of check. Pixel assertions judge the image the shader
 *          produced. SPIR-V assertions judge how it produced it, which is what
 *          stops a lighting exercise being passed with a lookup table.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace st
{

/// @brief One requirement, plus what to say when it is not met.
struct Assertion
{
    enum class Kind
    {
        Pixel,        ///< A named pixel must be a colour, within tolerance.
        RowMonotonic, ///< A channel must increase or decrease across a row.
        MeanRange,    ///< Average brightness must fall inside a range.
        RegionMean,   ///< A rectangle's average brightness must fall inside a range.
        RegionSpread, ///< How much a rectangle's pixels scatter (standard deviation) must fall inside a range.
        Symmetric,    ///< The image must mirror about an axis.
        SpirvRequires,///< The compiled module must contain an opcode (or a GLSL.std.450 function, or a BuiltIn).
        SpirvForbids, ///< The compiled module must not contain an opcode (or a GLSL.std.450 function, or a BuiltIn).
    };

    Kind        kind{Kind::Pixel};
    std::string title;      ///< The property, as a sentence.
    std::string why;        ///< Why it matters. Printed on failure.
    std::string hint;       ///< What to reconsider. Never the answer.

    int      x{0}, y{0};
    int      r{0}, g{0}, b{0};
    int      tolerance{8};
    int      row{0};
    int      fromX{0};      ///< Monotonic: first column considered.
    int      toX{-1};       ///< Monotonic: last column, -1 meaning the right edge.
    int      minRise{0};    ///< Monotonic: the least the channel must change from the first column to the last (0: any).
    char     channel{'r'};
    bool     increasing{true};
    double   low{0.0}, high{1.0};
    int      x1{0}, y1{0};  ///< Region: the rectangle's far corner, exclusive; (x, y) is the near one.
    char     axis{'x'};
    std::string opcodeName;   ///< e.g. "OpDot", or "OpTerminateInvocation or OpDemoteToHelperInvocation"
    std::vector<uint32_t> opcodes; ///< Each an opcode, kExtBase + a GLSL.std.450 function, or kBuiltInBase + a BuiltIn;
                                   ///< several when the spec names them with "or": their counts are added.
};

/// @brief A whole lesson's requirements.
struct CheckSpec
{
    std::string lessonId;     ///< "L04"
    std::string lessonTitle;
    uint32_t    width{256u};
    uint32_t    height{256u};
    float       time{0.0f};
    std::string geometry{"quad"};
    uint32_t    viewports{1u};     ///< Above one splits the frame horizontally.
    bool        lightSet{false};   ///< The spec places the light itself.
    float       light[3]{3.0f, 4.0f, 2.0f};
    bool        subgroups{false};  ///< Enable the subgroup extensions.
    std::string texture;           ///< Image to bind at set 0, binding 0.
    std::vector<std::string> cubemap;  ///< Six faces, +X -X +Y -Y +Z -Z.
    bool compute{false};           ///< Run the shader as compute, not graphics.
    /// Method checks apply to a compute shader that something else renders
    /// with — a culling pass whose output is a draw. The image is judged
    /// separately, with --check-image.
    bool methodsCompute{false};
    /// Method checks apply to a mesh shader; the image is judged separately.
    bool methodsMesh{false};
    /// Method checks apply to a task shader; the image is judged separately.
    bool methodsTask{false};
    /// A ray tracing stage whose methods are checked (glslang's name: rgen, rmiss,
    /// rchit, rahit, rint, rcall); its image comes from the pipeline that runs it.
    std::string methodsRayStage;
    uint32_t dispatchX{0u};        ///< Workgroup counts. 0 means derive from size.
    uint32_t dispatchY{0u};
    uint32_t dispatchZ{0u};
    std::string textureFilter{"linear"};
    bool        textureMips{true};
    std::string addressU{"repeat"};   // the texture's address modes (Lesson 27)
    std::string addressV{"repeat"};
    std::string magFilter, minFilter, mipFilter;   // one filter each, overriding filter (Lesson 28)
    float       anisotropy{1.0f};
    std::vector<Assertion> assertions;
};

/// @brief Parses a .spec file. Returns an error string, empty on success.
std::string ParseSpecFile(const std::string& path, CheckSpec& out);

/// @brief Outcome of one assertion.
struct CheckOutcome
{
    const Assertion* assertion{nullptr};
    bool        passed{false};
    std::string actual;   ///< What was found, in plain language.
};

/// @brief Evaluates the pixel assertions against RGBA8 image data.
std::vector<CheckOutcome> CheckImage(const CheckSpec& spec,
                                     const unsigned char* rgba,
                                     int width, int height);

/// @brief Evaluates the SPIR-V assertions against a compiled module.
std::vector<CheckOutcome> CheckSpirv(const CheckSpec& spec,
                                     const std::vector<uint32_t>& spirv);

/// @brief Prints results in the same plain style the engine tests use.
/// @return True when everything passed.
bool ReportOutcomes(const CheckSpec& spec,
                    const std::vector<CheckOutcome>& outcomes,
                    bool verbose);

/// @brief Maps a SPIR-V opcode name to its number. Zero when unknown.
uint32_t OpcodeFromName(const std::string& name);

} // namespace st
