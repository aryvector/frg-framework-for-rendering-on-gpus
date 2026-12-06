// Lesson 10, Step 4: an error made four calls down, with a frame added at three calls on its way up.
#include <Core/Macros.hpp>   // the engine's macros, with Log.hpp: frg/src/Core/Macros.hpp (make.py: /I frg/src)
#include <Core/Result.hpp>
#include <string>
using namespace FRG::Core;
FRG_LOG_CATEGORY_FILE(Renderer)
Result<std::string> LoadShaderText(const std::string& path)
{
    return Error(ErrorCode::FileNotFound, path);       // the file is not there
}
Result<int> BuildMaterial()
{
    auto text = LoadShaderText("shaders/lit.frag");
    if (!text)
        return std::move(text).GetError().Context("building the lit material");
    return static_cast<int>(text->size());
}
Result<void> StartRenderer()
{
    // FRG_TRY adds the frame "BuildMaterial()": the expression it was given
    FRG_TRY(const int material, BuildMaterial());
    (void)material;
    return {};
}
int main()
{
    auto started = StartRenderer();
    if (!started)
    {
        LogError() << LogCategory() << std::move(started).GetError().Context("starting the renderer") << End();
        return 1;
    }
    return 0;
}
