import numpy as np
far=np.array([1,0,0,.5]); mid=np.array([0,1,0,.5]); near=np.array([0,0,1,.5]); bg=np.array([0,0,0,1.])
def straight(dst, src):   # AlphaBlend: colour SRC_ALPHA / ONE_MINUS_SRC_ALPHA, alpha ONE / ONE_MINUS_SRC_ALPHA
    rgb=src[:3]*src[3]+dst[:3]*(1-src[3]); a=src[3]+dst[3]*(1-src[3]); return np.r_[rgb,a]
def pm(c): return np.r_[c[:3]*c[3],c[3]]
def premul(dst, src):     # src premultiplied; ONE / ONE_MINUS_SRC_ALPHA
    return src+dst*(1-src[3])
in_order=straight(straight(straight(bg,far),mid),near)
print('in order, straight:', (in_order*255).round())
print('reverse order     :', (straight(straight(straight(bg,near),mid),far)*255).round())
layer=straight(straight(np.zeros(4),mid),near)
print('mid+near into a transparent layer, straight, then composited:', (straight(straight(bg,far),layer)*255).round())
layerp=premul(premul(np.zeros(4),pm(mid)),pm(near))
print('the same, premultiplied:', (premul(premul(bg,pm(far)),layerp)*255).round())
