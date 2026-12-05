#version 460

layout(set = 0, binding = 0) uniform sampler2D hdrImage;
layout(set = 0, binding = 1) uniform sampler2D bloomImage;

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outFragColor;

void main()
{
    vec3 hdrColor = texture(hdrImage, inUV).rgb;
    vec3 bloomColor = texture(bloomImage, inUV).rgb;

    float bloomStrength = 0.8;

    vec3 combinedColor = hdrColor + bloomColor * bloomStrength;

    vec3 mappedColor = combinedColor / (combinedColor + vec3(1.0));

    outFragColor = vec4(mappedColor, 1.0);
}