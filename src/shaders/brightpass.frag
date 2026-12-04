#version 460

layout(set = 0, binding = 0) uniform sampler2D hdrImage;

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outFragColor;

void main()
{
    vec3 hdrColor = texture(hdrImage, inUV).rgb;

    float brightness = max(
        hdrColor.r,
        max(hdrColor.g, hdrColor.b)
    );

    float contribution = max(brightness - 1.0, 0.0)
                       / max(brightness, 0.00001);

    outFragColor = vec4(hdrColor * contribution, 1.0);
}