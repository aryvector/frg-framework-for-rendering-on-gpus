"""Lesson 133: which of trace.comp's 128 x 128 camera rays hit the floor (a square 2.6 wide at z -0.6; the arrow lies
inside its outline) from the eye at z 2, as shaders/trace.comp aims them: those pixels trace occlusion rays, the rest
see the sky and trace none. python3 hits133.py > hits133.out"""
import math
hit=0
for y in range(128):
  for x in range(128):
    px=(x+0.5)/128*2-1; py=(y+0.5)/128*2-1
    d=(px*0.57735027,-py*0.57735027,-1.0)
    t=(2.0+0.6)/1.0  # along unnormalised d, z from 2 to -0.6
    X=d[0]*t; Y=d[1]*t
    if abs(X)<=1.3 and abs(Y)<=1.3: hit+=1
print(hit, 16384, hit/16384)
