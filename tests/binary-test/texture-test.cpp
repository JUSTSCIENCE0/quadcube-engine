// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#include <gtest/gtest.h>

#include <qce/loaders/binary/texture.hpp>
#include <qce/loaders/read.hpp>
#include <qce/loaders/write.hpp>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

class ScopedTempFile {
public:
    ScopedTempFile() {
        const auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = std::filesystem::temp_directory_path() /
            ("qce_texture_save_" + std::to_string(timestamp) + ".ktx2");
    }

    ~ScopedTempFile() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }

    std::filesystem::path path;
};

static const std::vector<uint8_t> PNG_IMAGE = {
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a,
    0x00, 0x00, 0x00, 0x0d, 0x49, 0x48, 0x44, 0x52,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
    0x08, 0x06, 0x00, 0x00, 0x00, 0x1f, 0x15, 0xc4,
    0x89, 0x00, 0x00, 0x00, 0x0d, 0x49, 0x44, 0x41,
    0x54, 0x78, 0xda, 0x63, 0xf8, 0xcf, 0xc0, 0xf0,
    0x1f, 0x00, 0x05, 0x00, 0x01, 0xff, 0x56, 0xc7,
    0x2f, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45,
    0x4e, 0x44, 0xae, 0x42, 0x60, 0x82
};
static const std::vector<uint8_t> JPEG_IMAGE = {
    0xff, 0xd8, 0xff, 0xe0, 0x00, 0x10, 0x4a, 0x46,
    0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0xff, 0xdb, 0x00, 0x43,
    0x00, 0x06, 0x04, 0x05, 0x06, 0x05, 0x04, 0x06,
    0x06, 0x05, 0x06, 0x07, 0x07, 0x06, 0x08, 0x0a,
    0x10, 0x0a, 0x0a, 0x09, 0x09, 0x0a, 0x14, 0x0e,
    0x0f, 0x0c, 0x10, 0x17, 0x14, 0x18, 0x18, 0x17,
    0x14, 0x16, 0x16, 0x1a, 0x1d, 0x25, 0x1f, 0x1a,
    0x1b, 0x23, 0x1c, 0x16, 0x16, 0x20, 0x2c, 0x20,
    0x23, 0x26, 0x27, 0x29, 0x2a, 0x29, 0x19, 0x1f,
    0x2d, 0x30, 0x2d, 0x28, 0x30, 0x25, 0x28, 0x29,
    0x28, 0xff, 0xdb, 0x00, 0x43, 0x01, 0x07, 0x07,
    0x07, 0x0a, 0x08, 0x0a, 0x13, 0x0a, 0x0a, 0x13,
    0x28, 0x1a, 0x16, 0x1a, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0x28,
    0x28, 0x28, 0x28, 0x28, 0x28, 0x28, 0xff, 0xc0,
    0x00, 0x11, 0x08, 0x00, 0x20, 0x00, 0x40, 0x03,
    0x01, 0x22, 0x00, 0x02, 0x11, 0x01, 0x03, 0x11,
    0x01, 0xff, 0xc4, 0x00, 0x15, 0x00, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06,
    0xff, 0xc4, 0x00, 0x14, 0x10, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xc4,
    0x00, 0x16, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x06, 0x07, 0xff, 0xc4,
    0x00, 0x14, 0x11, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xda, 0x00, 0x0c,
    0x03, 0x01, 0x00, 0x02, 0x11, 0x03, 0x11, 0x00,
    0x3f, 0x00, 0x8f, 0x01, 0x1c, 0xde, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x01, 0xff, 0xd9
};

TEST(TextureImportTest, DecodesPngAndReturnsBc7Texture) {
    QCE::ImageContainer container = QCE::ImageContainer::E_IMAGE_CONTAINER_JPEG;
    QCE::Texture2D texture;

    const auto status = QCE::import_texture(
        PNG_IMAGE.data(), PNG_IMAGE.size(), container, texture);

    ASSERT_EQ(status, QCE::ErrorCode::SUCCESS);
    EXPECT_EQ(container, QCE::ImageContainer::E_IMAGE_CONTAINER_PNG);
    EXPECT_EQ(texture.format, QCE::TextureFormat::E_TEXFMT_BC7_UNORM_BLOCK);
    EXPECT_EQ(texture.base_width, 1u);
    EXPECT_EQ(texture.base_height, 1u);
    ASSERT_EQ(texture.mip_levels.size(), 1u);
    EXPECT_EQ(texture.mip_levels[0].width, 1u);
    EXPECT_EQ(texture.mip_levels[0].height, 1u);
    EXPECT_EQ(texture.mip_levels[0].row_pitch, 16u);
    EXPECT_EQ(texture.mip_levels[0].slice_pitch, 16u);
    EXPECT_EQ(texture.mip_levels[0].data.size(), texture.mip_levels[0].slice_pitch);
}

TEST(TextureImportTest, DecodesJpegAndGeneratesMipLevelsToSixteenPixels) {
    QCE::ImageContainer container = QCE::ImageContainer::E_IMAGE_CONTAINER_PNG;
    QCE::Texture2D texture;

    const auto status = QCE::import_texture(
        JPEG_IMAGE.data(), JPEG_IMAGE.size(), container, texture);

    ASSERT_EQ(status, QCE::ErrorCode::SUCCESS);
    EXPECT_EQ(container, QCE::ImageContainer::E_IMAGE_CONTAINER_JPEG);
    EXPECT_EQ(texture.format, QCE::TextureFormat::E_TEXFMT_BC7_UNORM_BLOCK);
    EXPECT_EQ(texture.base_width, 64u);
    EXPECT_EQ(texture.base_height, 32u);
    ASSERT_EQ(texture.mip_levels.size(), 3u);

    constexpr std::uint32_t expected_widths[] = { 64, 32, 16 };
    constexpr std::uint32_t expected_heights[] = { 32, 16, 8 };
    for (size_t level = 0; level < texture.mip_levels.size(); ++level) {
        const auto& mip = texture.mip_levels[level];
        EXPECT_EQ(mip.width, expected_widths[level]);
        EXPECT_EQ(mip.height, expected_heights[level]);
        EXPECT_EQ(mip.row_pitch, ((mip.width + 3) / 4) * 16);
        EXPECT_EQ(mip.slice_pitch, mip.row_pitch * ((mip.height + 3) / 4));
        EXPECT_EQ(mip.data.size(), mip.slice_pitch);
    }
}

TEST(TextureImportTest, PreservesOutputsWhenInputIsInvalid) {
    QCE::ImageContainer container = QCE::ImageContainer::E_IMAGE_CONTAINER_JPEG;
    QCE::Texture2D texture;
    ASSERT_EQ(
        QCE::import_texture(PNG_IMAGE.data(), PNG_IMAGE.size(), container, texture),
        QCE::ErrorCode::SUCCESS);
    const auto previous_mip_data = texture.mip_levels[0].data;
    const auto previous_format = texture.format;

    constexpr uint8_t invalid_data[] = { 0x00, 0x01, 0x02, 0x03 };
    const auto status = QCE::import_texture(
        invalid_data, sizeof(invalid_data), container, texture);

    EXPECT_EQ(status, QCE::ErrorCode::E_ENG_UNSUPPORTED_CONTAINER);
    EXPECT_EQ(container, QCE::ImageContainer::E_IMAGE_CONTAINER_PNG);
    EXPECT_EQ(texture.format, previous_format);
    ASSERT_EQ(texture.mip_levels.size(), 1u);
    EXPECT_EQ(texture.mip_levels[0].data, previous_mip_data);
}

TEST(TextureImportTest, SavesTextureAsKtx2AndLoadsItBack) {
    QCE::ImageContainer container = QCE::ImageContainer::E_IMAGE_CONTAINER_JPEG;
    QCE::Texture2D texture;
    ASSERT_EQ(
        QCE::import_texture(PNG_IMAGE.data(), PNG_IMAGE.size(), container, texture),
        QCE::ErrorCode::SUCCESS);
    ScopedTempFile output;

    ASSERT_EQ(
        QCE::save_texture_to_ktx2(texture, output.path),
        QCE::ErrorCode::SUCCESS);
    ASSERT_TRUE(std::filesystem::exists(output.path));

    QCE::Texture2D loaded_texture;
    ASSERT_EQ(QCE::import_ktx2_texture(output.path, loaded_texture), QCE::ErrorCode::SUCCESS);
    EXPECT_EQ(loaded_texture.format, texture.format);
    EXPECT_EQ(loaded_texture.base_width, texture.base_width);
    EXPECT_EQ(loaded_texture.base_height, texture.base_height);
    ASSERT_EQ(loaded_texture.mip_levels.size(), texture.mip_levels.size());
    for (size_t level = 0; level < texture.mip_levels.size(); ++level) {
        EXPECT_EQ(loaded_texture.mip_levels[level].width, texture.mip_levels[level].width);
        EXPECT_EQ(loaded_texture.mip_levels[level].height, texture.mip_levels[level].height);
        EXPECT_EQ(loaded_texture.mip_levels[level].data, texture.mip_levels[level].data);
    }
}

TEST(TextureImportTest, RejectsEmptyTexture) {
    const QCE::Texture2D texture;
    const auto status = QCE::save_texture_to_ktx2(texture, "unused.ktx2");

    EXPECT_EQ(status, QCE::ErrorCode::E_ENG_BAD_ARG);
}

TEST(TextureSerializationTest, JsonRoundTripsTextureMipData) {
    QCE::Texture2D texture;
    texture.id = "test_texture";
    texture.format = QCE::TextureFormat::E_TEXFMT_BC7_UNORM_BLOCK;
    texture.base_width = 1;
    texture.base_height = 1;

    auto& mip = texture.mip_levels.emplace_back();
    mip.width = 1;
    mip.height = 1;
    mip.row_pitch = 16;
    mip.slice_pitch = 16;
    mip.data = { 0, 1, 127, 128, 254, 255 };

    ScopedTempFile output;
    ASSERT_EQ(QCE::write_to_json(output.path, texture), QCE::ErrorCode::SUCCESS);

    QCE::Texture2D loaded_texture;
    ASSERT_EQ(QCE::read_from_json(output.path, loaded_texture), QCE::ErrorCode::SUCCESS);
    EXPECT_EQ(loaded_texture.id, texture.id);
    EXPECT_EQ(loaded_texture.format, texture.format);
    EXPECT_EQ(loaded_texture.base_width, texture.base_width);
    EXPECT_EQ(loaded_texture.base_height, texture.base_height);
    ASSERT_EQ(loaded_texture.mip_levels.size(), 1u);
    EXPECT_EQ(loaded_texture.mip_levels[0].data, mip.data);
}

TEST(TextureSerializationTest, BinaryRoundTripsTextureMipData) {
    QCE::Texture2D texture;
    texture.id = "test_texture";
    texture.format = QCE::TextureFormat::E_TEXFMT_BC7_UNORM_BLOCK;
    texture.base_width = 1;
    texture.base_height = 1;

    auto& mip = texture.mip_levels.emplace_back();
    mip.width = 1;
    mip.height = 1;
    mip.row_pitch = 16;
    mip.slice_pitch = 16;
    mip.data = { 0, 1, 127, 128, 254, 255 };

    ScopedTempFile output;
    ASSERT_EQ(QCE::write_to_binary(output.path, texture), QCE::ErrorCode::SUCCESS);

    QCE::Texture2D loaded_texture;
    ASSERT_EQ(QCE::read_from_binary(output.path, loaded_texture), QCE::ErrorCode::SUCCESS);
    EXPECT_EQ(loaded_texture.id, texture.id);
    EXPECT_EQ(loaded_texture.format, texture.format);
    EXPECT_EQ(loaded_texture.base_width, texture.base_width);
    EXPECT_EQ(loaded_texture.base_height, texture.base_height);
    ASSERT_EQ(loaded_texture.mip_levels.size(), 1u);
    EXPECT_EQ(loaded_texture.mip_levels[0].width, mip.width);
    EXPECT_EQ(loaded_texture.mip_levels[0].height, mip.height);
    EXPECT_EQ(loaded_texture.mip_levels[0].row_pitch, mip.row_pitch);
    EXPECT_EQ(loaded_texture.mip_levels[0].slice_pitch, mip.slice_pitch);
    EXPECT_EQ(loaded_texture.mip_levels[0].data, mip.data);
}
