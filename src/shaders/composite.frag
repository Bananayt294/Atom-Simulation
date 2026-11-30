#version 460

layout(set = 0, binding = 0) uniform sampler2D hdrImage;

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outFragColor;

void main()
{
    vec3 hdrColor = texture(hdrImage, inUV).rgb;

    outFragColor = vec4(hdrColor, 1.0);
}