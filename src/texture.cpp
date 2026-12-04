// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#include <qce/objects/texture.hpp>
#include <qce/loaders/read.hpp>

#include <ktx.h>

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

    ErrorCode texture2d_load(const std::filesystem::path& path, Texture2D& texture) {
        auto full_path = path;
        full_path.concat(std::string(".") + QCE::TEXTURE_CONTAINER);
        auto result = read_from_file(full_path, texture);
        if (result == ErrorCode::SUCCESS)
            return result;

        full_path.replace_extension(QCE::KTX_TEXTURE_CONTAINER);
        std::cout << "Loading KTX2 texture: " << full_path.string() << std::endl;
        return import_ktx2_texture(full_path, texture);
    }

    ErrorCode texture2d_color(const color_rgba& color, Texture2D& texture) {
        ktxTextureCreateInfo createInfo{};
        createInfo.vkFormat = TextureFormat::E_TEXFMT_R32G32B32A32_SFLOAT;

        createInfo.baseWidth = 1;
        createInfo.baseHeight = 1;
        createInfo.baseDepth = 1;

        createInfo.numDimensions = 2;
        createInfo.numLevels = 1;
        createInfo.numLayers = 1;
        createInfo.numFaces = 1;

        createInfo.isArray = KTX_FALSE;
        createInfo.generateMipmaps = KTX_FALSE;

        ktxTexture2* ktx_texture = nullptr;
        auto ktx_result = ktxTexture2_Create(&createInfo, KTX_TEXTURE_CREATE_ALLOC_STORAGE, &ktx_texture);

        if (ktx_result != KTX_SUCCESS) {
            // TODO: use log system
            std::cerr << "KTX: Failed to create texture: " << ktxErrorString(ktx_result) << '\n';
            return ErrorCode::E_RM_TEXTURE_CREATE_FAILED;
        }

        ktx_size_t offset;
        ktx_result = ktxTexture2_GetImageOffset(
            ktx_texture,
            0, // mip level
            0, // layer
            0, // face
            &offset);

        if (ktx_result != KTX_SUCCESS) {
            // TODO: use log system
            std::cerr << "KTX: Failed to get image offset: " << ktxErrorString(ktx_result) << '\n';
            ktxTexture2_Destroy(ktx_texture);
            return ErrorCode::E_RM_TEXTURE_CREATE_FAILED;
        }

        memcpy(ktx_texture->pData + offset,
            color.arr,
            sizeof(color.arr));

        texture.format = TextureFormat::E_TEXFMT_R32G32B32A32_SFLOAT;
        texture.base_width = 1;
        texture.base_height = 1;

        auto& mip_level = texture.mip_levels.emplace_back();
        mip_level.width = 1;
        mip_level.height = 1;
        mip_level.row_pitch = 16;
        mip_level.slice_pitch = 16;
        mip_level.data.resize(mip_level.slice_pitch);
        std::memcpy(mip_level.data.data(), ktx_texture->pData + offset, mip_level.slice_pitch);

        ktxTexture2_Destroy(ktx_texture);
        return ErrorCode::SUCCESS;
    }
}