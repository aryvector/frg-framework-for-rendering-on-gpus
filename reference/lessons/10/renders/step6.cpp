// Lesson 10, Step 6: FRG_TRY in a function of two fallible steps. The block between the markers is the page's.
#include <Core/Macros.hpp>   // the engine's macros, with Log.hpp: frg/src/Core/Macros.hpp (make.py: /I frg/src)
#include <Core/Result.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
using namespace FRG::Core;

// ---- the page's block
// FileNotFound if the file is not there
Result<std::string> ReadText(const std::filesystem::path& path);
// InvalidArgument if the text is empty
Result<int> CountLines(const std::string& text);

Result<int> LinesIn(const std::filesystem::path& path)
{
    // on failure: returned, with the frame "ReadText(path)"
    FRG_TRY(auto text, ReadText(path));
    FRG_TRY(const int lines, CountLines(text));
    return lines;
}
// ---- end of the page's block

Result<std::string> ReadText(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file) return Error(ErrorCode::FileNotFound, path.string());
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

Result<int> CountLines(const std::string& text)
{
    if (text.empty()) return Error(ErrorCode::InvalidArgument, "the file is empty");
    return static_cast<int>(std::count(text.begin(), text.end(), '\n'));
}

int main()
{
    std::printf("step6.cpp: %d lines\n", LinesIn("step6.cpp").Value());
    const auto missing = LinesIn("no/such/file.txt");
    std::printf("no/such/file.txt, its ToString():\n%s\n", missing.GetError().ToString().c_str());
    return 0;
}
