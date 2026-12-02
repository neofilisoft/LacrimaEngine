// Copyright Neofilisoft. All Rights Reserved.
#version 450

layout(set = 0, binding = 0) uniform GlobalUniforms {
    mat4 viewMatrix;
    mat4 projectionMatrix;
    mat4 viewProjectionMatrix;
    vec4 lightDirection;
    vec4 lightColor;
    vec4 ambientColor;
    vec4 cameraPosition;
} ubo;

layout(push_constant) uniform PushConstants {
    vec2 position; // world X, world Z
    vec2 size;     // full world size
    vec4 color;
    vec2 uvOffset;
    vec2 uvScale;
} pc;

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec2 fragUV;

// Unit quad centered on origin
vec2 positions[6] = vec2[](
    vec2(-0.5, -0.5),
    vec2( 0.5, -0.5),
    vec2(-0.5,  0.5),
    vec2( 0.5, -0.5),
    vec2( 0.5,  0.5),
    vec2(-0.5,  0.5)
);

vec2 uvs[6] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(0.0, 1.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0)
);

void main() {
    vec2 local = positions[gl_VertexIndex] * pc.size + pc.position;
    gl_Position = ubo.viewProjectionMatrix * vec4(local.x, 0.0, local.y, 1.0);
    fragColor = pc.color;
    fragUV = pc.uvOffset + uvs[gl_VertexIndex] * pc.uvScale;
}
