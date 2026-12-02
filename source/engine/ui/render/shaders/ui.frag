#version 450

layout(push_constant) uniform UIPushConstants {
    float screenWidth;
    float screenHeight;
    uint  hasTexture;
    uint  padding;
} pc;

layout(set = 0, binding = 0) uniform sampler2D uTexture;

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;
layout(location = 2) in vec4 fragRectInfo;
layout(location = 3) in vec2 fragSdfParams;

layout(location = 0) out vec4 outColor;

float RoundedBoxSDF(vec2 centerPos, vec2 halfSize, float radius)
{
    vec2 q = abs(centerPos) - halfSize + vec2(radius);
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

void main()
{
    vec4 color = fragColor;
    if (pc.hasTexture != 0u)
    {
        color *= texture(uTexture, fragTexCoord);
    }

    float radius = fragSdfParams.x;
    if (radius > 0.0)
    {
        vec2 localPos = fragRectInfo.xy;
        vec2 halfSize = fragRectInfo.zw;
        float dist = RoundedBoxSDF(localPos, halfSize, radius);
        float alpha = 1.0 - smoothstep(-0.75, 0.75, dist);
        color.a *= alpha;
    }

    if (color.a <= 0.001)
    {
        discard;
    }

    outColor = color;
}
