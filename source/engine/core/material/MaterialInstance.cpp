// Copyright Neofilisoft. All Rights Reserved.
#include "core/material/MaterialInstance.h"

#include <algorithm>
#include <cmath>

namespace lacrima::material
{
    namespace
    {
        bool IsFinite(const Vec4& value)
        {
            return std::isfinite(value.x) && std::isfinite(value.y)
                && std::isfinite(value.z) && std::isfinite(value.w);
        }

        bool IsFinite(const Vec3& value)
        {
            return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
        }
    }

    MaterialInstance::MaterialInstance(std::string templateId)
        : m_templateId(std::move(templateId))
    {
    }

    const std::string& MaterialInstance::TextureOverride(u32 channel) const
    {
        static const std::string kEmpty;
        return channel < kTextureChannelCount ? m_textureOverrides[channel] : kEmpty;
    }

    bool MaterialInstance::SetParameters(PBRParameters parameters)
    {
        if (!IsFinite(parameters.baseColor) || !IsFinite(parameters.emissiveColor)
            || !std::isfinite(parameters.metallic) || !std::isfinite(parameters.roughness)
            || !std::isfinite(parameters.ambientOcclusion) || !std::isfinite(parameters.normalScale))
        {
            return false;
        }

        parameters.baseColor.x = std::max(0.0f, parameters.baseColor.x);
        parameters.baseColor.y = std::max(0.0f, parameters.baseColor.y);
        parameters.baseColor.z = std::max(0.0f, parameters.baseColor.z);
        parameters.baseColor.w = std::clamp(parameters.baseColor.w, 0.0f, 1.0f);
        parameters.emissiveColor.x = std::max(0.0f, parameters.emissiveColor.x);
        parameters.emissiveColor.y = std::max(0.0f, parameters.emissiveColor.y);
        parameters.emissiveColor.z = std::max(0.0f, parameters.emissiveColor.z);
        parameters.metallic = std::clamp(parameters.metallic, 0.0f, 1.0f);
        parameters.roughness = std::clamp(parameters.roughness, 0.04f, 1.0f);
        parameters.ambientOcclusion = std::clamp(parameters.ambientOcclusion, 0.0f, 1.0f);
        parameters.normalScale = std::clamp(parameters.normalScale, 0.0f, 4.0f);

        m_parameters = parameters;
        m_dirty = true;
        return true;
    }

    bool MaterialInstance::SetTextureOverride(u32 channel, std::string assetId)
    {
        if (channel >= kTextureChannelCount || assetId.find('\0') != std::string::npos)
        {
            return false;
        }

        m_textureOverrides[channel] = std::move(assetId);
        m_dirty = true;
        return true;
    }
}
