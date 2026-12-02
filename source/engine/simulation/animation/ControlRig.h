// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "simulation/animation/AnimationPose.h"

#include <string>
#include <vector>

namespace lacrima::sim
{
    struct RigControl
    {
        std::string boneName;
        Vec3 translationOffset{};
        Quat rotationOffset{};
        Vec3 scaleMultiplier{1.0f, 1.0f, 1.0f};
        f32 weight = 1.0f;
        bool enabled = true;
    };

    class ControlRig
    {
    public:
        bool SetControl(RigControl control);
        bool RemoveControl(const std::string& boneName);
        void Clear();
        void Evaluate(const Skeleton& skeleton, AnimationPose& pose) const;

        const std::vector<RigControl>& Controls() const { return m_controls; }

    private:
        std::vector<RigControl> m_controls;
    };
}
