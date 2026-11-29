#version 460

layout(set = 0, binding = 0) uniform sampler2D hdrImage;
layout(location = 0) out vec4 outFragColor;

void main() {
	vec2 uv = gl_FragCoord.xy / vec2(textureSize(hdrImage, 0));
	vec3 hdrColor = texture(hdrImage, uv).rgb;
	outFragColor = vec4(hdrColor, 1);
}