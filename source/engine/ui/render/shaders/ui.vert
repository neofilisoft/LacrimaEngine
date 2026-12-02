#version 450

layout(push_constant) uniform UIPushConstants {
    float screenWidth;
    float screenHeight;
    uint  hasTexture;
    uint  padding;
} pc;

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec4 inColor;
layout(location = 3) in vec4 inRectInfo;
layout(location = 4) in vec2 inSdfParams;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec4 fragColor;
layout(location = 2) out vec4 fragRectInfo;
layout(location = 3) out vec2 fragSdfParams;

void main()
{
    float ndcX = (inPosition.x / max(pc.screenWidth, 1.0)) * 2.0 - 1.0;
    float ndcY = (inPosition.y / max(pc.screenHeight, 1.0)) * 2.0 - 1.0;
    gl_Position = vec4(ndcX, ndcY, 0.0, 1.0);

    fragTexCoord  = inTexCoord;
    fragColor     = inColor;
    fragRectInfo  = inRectInfo;
    fragSdfParams = inSdfParams;
}
