
#version 460

layout(set = 0, binding = 0) uniform sampler2D sourceImage;

layout(push_constant) uniform BlurSettings {
    vec2 direction;
} blurSettings;

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outFragColor;

void main() {
    const float weights[5] = float[](
        0.227027,
        0.194595,
        0.121622,
        0.054054,
        0.016216
    );

    vec2 texelSize = 1.0 / vec2(textureSize(sourceImage, 0));
    vec2 offset = blurSettings.direction * texelSize;

    vec3 result = texture(sourceImage, inUV).rgb * weights[0];

    for (int i = 1; i < 5; i++) {
        vec2 sampleOffset = offset * float(i);

        result += texture(sourceImage, inUV + sampleOffset).rgb * weights[i];
        result += texture(sourceImage, inUV - sampleOffset).rgb * weights[i];
    }

    outFragColor = vec4(result, 1.0);
}
