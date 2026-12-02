// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/reflection/Reflection.h"

namespace lacrima::sim
{
    struct TransformComponent
    {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 z = 0.0f;
        f32 pitch = 0.0f; // in radians (X axis)
        f32 yaw   = 0.0f; // in radians (Y axis)
        f32 roll  = 0.0f; // in radians (Z axis)
        f32 scaleX = 1.0f;
        f32 scaleY = 1.0f;
        f32 scaleZ = 1.0f;
        bool visible = true;

        REFLECT_BEGIN(TransformComponent)
            REFLECT_FIELD(x)
            REFLECT_FIELD(y)
            REFLECT_FIELD(z)
            REFLECT_FIELD(pitch)
            REFLECT_FIELD(yaw)
            REFLECT_FIELD(roll)
            REFLECT_FIELD(scaleX)
            REFLECT_FIELD(scaleY)
            REFLECT_FIELD(scaleZ)
            REFLECT_FIELD(visible)
        REFLECT_END()
    };
}

