// Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
// Lesson 91, Step 9: a cone of cutoff 1 that ConeCulled culls, because a dot of unit vectors rounds past 1: six
// normals one way and one nearly opposite, seen along the cone's own axis.
// MAINTAINERS: built against the course's header and the maintainer's answer (its "Pch.hpp" is the course's
// frg/src/MeshShading/Pch.hpp); or against your own frg/src/MeshShading/Meshlets.cpp once you have written Step 9:
//   g++ -std=c++20 -O0 -I COURSE/frg/include -I COURSE/frg/src/MeshShading cone_round.cpp \
//       ${MAINTAINERS}/lessons/91/answer/src/MeshShading/Meshlets.cpp -o t && ./t > cone_round.out
// (g++ 13.3 on x86-64, -O0, no fused multiply-add; another compiler or target may round these dots differently.)
#include <MeshShading/Meshlets.hpp>
#include <cstdio>
using namespace FRG::MeshShading;
int main(){
  std::array<float,3> n{-0.235011011f,-0.657799959f,0.71559f}, m{0.11237707f,0.698560774f,-0.706671298f};
  std::vector<std::array<float,3>> ns(6,n); ns.push_back(m);
  NormalCone c = ComputeCone(ns);
  float d = c.axis[0]*c.axis[0]+c.axis[1]*c.axis[1]+c.axis[2]*c.axis[2];
  float dm = c.axis[0]*m[0]+c.axis[1]*m[1]+c.axis[2]*m[2];
  printf("axis (%.9g, %.9g, %.9g) cutoff %.9g\ndot(axis, axis) %.9g\nConeCulled along its axis: %d\ndot(axis, m) %.9g (m faces the camera when this is below 0)\n",
    c.axis[0],c.axis[1],c.axis[2],c.cutoff,d,ConeCulled(c,c.axis),dm);
}
