// LineCheck.hpp - a colleague's check of the Bresenham lines a GPU draws, from the driver team's nightly suite.
// "Every pixel of the line, compared with the reference: a line is right when it is exactly the reference's."
#pragma once
#include <Rasterizer/LinesAndPoints.hpp>
#include <span>
#include <string>
#include <vector>

// What is wrong with the line the GPU drew from the centre of `from` to the centre of `to`, by the limits the
// specification sets any GPU: empty when the line is one it allows, even where it differs from the reference at a tie.
inline std::vector<std::string> CheckLine(FRG::Rasterizer::Pixel from, FRG::Rasterizer::Pixel to, std::span<const FRG::Rasterizer::Pixel> drawn)
{
    return FRG::Rasterizer::CheckBresenhamLine(from, to, drawn);
}
