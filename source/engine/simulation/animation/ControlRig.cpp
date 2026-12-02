// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/animation/ControlRig.h"

#include <algorithm>
#include <cmath>

namespace lacrima::sim
{
    namespace
    {
        Quat Normalize(const Quat& value)
        {
            const f32 length = std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z + value.w * value.w);
            return length > 1e-6f ? Quat(value.x / length, value.y / length, value.z / length, value.w / length) : Quat{};
        }
    }

    bool ControlRig::SetControl(RigControl control)
    {
        if (control.boneName.empty() || !std::isfinite(control.weight)) return false;
        control.weight = std::clamp(control.weight, 0.0f, 1.0f);
        control.rotationOffset = Normalize(control.rotationOffset);

        const auto found = std::find_if(m_controls.begin(), m_controls.end(), [&control](const RigControl& current)
        {
            return current.boneName == control.boneName;
        });
        if (found != m_controls.end()) *found = std::move(control);
        else m_controls.push_back(std::move(control));
        return true;
    }

    bool ControlRig::RemoveControl(const std::string& boneName)
    {
        const auto found = std::remove_if(m_controls.begin(), m_controls.end(), [&boneName](const RigControl& control)
        {
            return control.boneName == boneName;
        });
        if (found == m_controls.end()) return false;
        m_controls.erase(found, m_controls.end());
        return true;
    }

    void ControlRig::Clear()
    {
        m_controls.clear();
    }

    void ControlRig::Evaluate(const Skeleton& skeleton, AnimationPose& pose) const
    {
        for (const RigControl& control : m_controls)
        {
            if (!control.enabled || control.weight <= 0.0f) continue;
            const i32 boneIndex = skeleton.FindBoneIndex(control.boneName);
            if (boneIndex < 0 || static_cast<usize>(boneIndex) >= pose.BoneCount()) continue;

            const f32 weight = control.weight;
            pose.LocalPosition(boneIndex) += control.translationOffset * weight;
            pose.LocalRotation(boneIndex) = Normalize(
                pose.LocalRotation(boneIndex) * Quat::Slerp(Quat{}, control.rotationOffset, weight));
            const Vec3 currentScale = pose.LocalScale(boneIndex);
            pose.LocalScale(boneIndex) = Vec3::Lerp(
                currentScale,
                Vec3(currentScale.x * control.scaleMultiplier.x,
                     currentScale.y * control.scaleMultiplier.y,
                     currentScale.z * control.scaleMultiplier.z),
                weight);
        }
    }
}
