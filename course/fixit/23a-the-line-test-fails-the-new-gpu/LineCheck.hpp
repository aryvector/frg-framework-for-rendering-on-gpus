// LineCheck.hpp - a colleague's check of the Bresenham lines a GPU draws, from the driver team's nightly suite.
// "Every pixel of the line, compared with the reference: a line is right when it is exactly the reference's."
#pragma once
#include <Rasterizer/LinesAndPoints.hpp>
#include <algorithm>
#include <span>
#include <string>
#include <vector>

// What is wrong with the line the GPU drew from the centre of `from` to the centre of `to`: one message per pixel that
// is not the reference's, or that the reference has and the GPU did not draw. Empty: the GPU is right.
inline std::vector<std::string> CheckLine(FRG::Rasterizer::Pixel from, FRG::Rasterizer::Pixel to, std::span<const FRG::Rasterizer::Pixel> drawn)
{
    const std::vector<FRG::Rasterizer::Pixel> reference = FRG::Rasterizer::BresenhamLine(from, to);
    std::vector<std::string> problems;
    const auto name = [](const FRG::Rasterizer::Pixel& p) { return "(" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")"; };
    for (const FRG::Rasterizer::Pixel& p : drawn)
        if (std::find(reference.begin(), reference.end(), p) == reference.end())
            problems.push_back("drew " + name(p) + ", which the reference does not");
    for (const FRG::Rasterizer::Pixel& p : reference)
        if (std::find(drawn.begin(), drawn.end(), p) == drawn.end())
            problems.push_back("left out " + name(p) + ", which the reference has");
    return problems;
}
