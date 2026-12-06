//@@ step 19
#version 460
#extension GL_EXT_ray_tracing : require

layout(location = 1) rayPayloadInEXT float sunSeen;

// A shadow ray that meets nothing: nothing stands between the point and the sun.
void main()
{
    sunSeen = 1.0;
}
//@@ end
