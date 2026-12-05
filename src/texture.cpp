// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#include <qce/objects/texture.hpp>
#include <qce/loaders/read.hpp>

#include <iostream>

namespace QCE {
    Texture2D::Texture2D(Texture2D&& other) noexcept :
        id(std::move(other.id)),
        format(other.format),
        base_width(other.base_width),
        base_height(other.base_height),
        mip_levels(std::move(other.mip_levels)) {}

    Texture2D& Texture2D::operator=(Texture2D&& other) noexcept {
        if (this != &other) {
            id = std::move(other.id);
            format = other.format;
            base_width = other.base_width;
            base_height = other.base_height;
            mip_levels = std::move(other.mip_levels);
        }
        return *this;
    }

    ErrorCode import_ktx2_texture(const std::filesystem::path& path, Texture2D& texture);

    ErrorCode texture2d_color(const color_rgba& color, Texture2D& texture) {
        texture.format = TextureFormat::E_TEXFMT_R32G32B32A32_SFLOAT;
        texture.base_width = 1;
        texture.base_height = 1;

        auto& mip_level = texture.mip_levels.emplace_back();
        mip_level.width = 1;
        mip_level.height = 1;
        mip_level.row_pitch = 16;
        mip_level.slice_pitch = 16;
        mip_level.data.resize(sizeof(color.arr));
        std::memcpy(mip_level.data.data(), color.arr, sizeof(color.arr));

        return ErrorCode::SUCCESS;
    }
}