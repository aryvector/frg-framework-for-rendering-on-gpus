// Lesson 151: the variance one unguided pass of this lesson's answer leaves, on the noise test's own input (Test151Denoiser.cpp).
// Built with the answers' Denoiser.cpp (151) and Random.cpp (139); its output is noise.out.
#include <PathTracing/Denoiser.hpp>
#include <PathTracing/Random.hpp>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace FRG::PathTracing;
int main(){ const uint32_t n=256u; std::vector<float> in(n*n), out(n*n); Rng rng{PcgHash(122u)};
 for(float& v:in) v=(NextFloat(rng)-0.5f)*std::sqrt(12.0f);
 ATrousIteration(in,out,n,n,0u,nullptr); double s=0,q=0; int c=0;
 for(uint32_t y=4;y<n-4;++y) for(uint32_t x=4;x<n-4;++x){const double v=out[y*n+x]; s+=v;q+=v*v;++c;}
 std::printf("variance after one pass: %.4f (expected %.4f)\n", q/c-(s/c)*(s/c), 0.2734375*0.2734375); }
