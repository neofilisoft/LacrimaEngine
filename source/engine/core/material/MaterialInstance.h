// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/math/Math.h"
#include "core/platform/Types.h"

#include <array>
#include <string>

namespace lacrima::material
{
    enum class CharacterMaterialSlot : u8
    {
        Skin,
        Hair,
        Headwear,
        UpperBody,
        LowerBody,
        Footwear,
        Accessory,
        Count
    };

    struct PBRParameters
    {
        Vec4 baseColor{1.0f, 1.0f, 1.0f, 1.0f};
        Vec3 emissiveColor{0.0f, 0.0f, 0.0f};
        f32 metallic = 0.0f;
        f32 roughness = 0.5f;
        f32 ambientOcclusion = 1.0f;
        f32 normalScale = 1.0f;
    };

    // Mutable material data owned by one character instance. Texture asset
    // references are stable identifiers; scalar and color parameters can be
    // changed at runtime without modifying the shared material template.
    class MaterialInstance
    {
    public:
        explicit MaterialInstance(std::string templateId = {});

        const std::string& TemplateId() const { return m_templateId; }
        const PBRParameters& Parameters() const { return m_parameters; }
        const std::string& TextureOverride(u32 channel) const;

        bool SetParameters(PBRParameters parameters);
        bool SetTextureOverride(u32 channel, std::string assetId);
        bool IsDirty() const { return m_dirty; }
        void MarkSynchronized() { m_dirty = false; }

    private:
        static constexpr u32 kTextureChannelCount = 5;

        std::string m_templateId;
        PBRParameters m_parameters{};
        std::array<std::string, kTextureChannelCount> m_textureOverrides{};
        bool m_dirty = true;
    };
}
