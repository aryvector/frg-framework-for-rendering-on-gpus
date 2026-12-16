// Lesson 91, Step 9: a cone of cutoff 1 that ConeCulled culls, because a dot of unit vectors rounds past 1: six
// normals one way and one nearly opposite, seen along the cone's own axis.
// Built by cone_round.py, with cl and TestEngine.bat's flags (no optimisation), against the course's header and a
// Meshlets.cpp: your own once you have written Step 9. MSVC 19.51, x64; another compiler or target may round these
// dots differently.
#include <MeshShading/Meshlets.hpp>
#include <cstdio>
using namespace FRG::MeshShading;
int main(){
  std::array<float,3> n{-0.235011011f,-0.657799959f,0.71559f}, m{0.11237707f,0.698560774f,-0.706671298f};
  std::vector<std::array<float,3>> ns(6,n); ns.push_back(m);
  NormalCone c = ComputeCone(ns);
  float d = c.axis[0]*c.axis[0]+c.axis[1]*c.axis[1]+c.axis[2]*c.axis[2];
  float dm = c.axis[0]*m[0]+c.axis[1]*m[1]+c.axis[2]*m[2];
  printf("axis (%.9g, %.9g, %.9g) cutoff %.9g\ndot(axis, axis) %.9g\nConeCulled along its axis: %s\ndot(axis, m) %.9g (m faces the camera when this is below 0)\n",
    c.axis[0],c.axis[1],c.axis[2],c.cutoff,d,ConeCulled(c,c.axis) ? "culled" : "kept",dm);
}
