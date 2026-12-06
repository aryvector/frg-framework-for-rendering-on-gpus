#include <RayTracing/AccelerationInputs.hpp>
#include <cstdio>
int main(){ for (unsigned s : {8u, 12u, 14u, 16u}) { FRG::RayTracing::TriangleMeshDesc m; m.vertexAddress=256; m.vertexCount=3; m.vertexStride=s; m.indexAddress=512; m.indexCount=3;
  auto p = FRG::RayTracing::ValidateTriangles(m); std::printf("stride %2u: %s\n", s, p.empty() ? "no problem reported" : p[0].c_str()); } }
