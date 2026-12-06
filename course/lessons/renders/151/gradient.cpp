#include <PathTracing/Denoiser.hpp>
#include <cstdio>
#include <limits>
int main(){ std::printf("centre tap, gradient infinite: DepthWeight %f\n", FRG::PathTracing::DepthWeight(1.0f,1.0f,std::numeric_limits<float>::infinity(),0.0f,1.0f)); }
