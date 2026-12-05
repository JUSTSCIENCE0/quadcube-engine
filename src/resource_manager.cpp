// Copyright (c) 2025, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#include <qce/objects/resource_manager.hpp>
#include <qce/loaders/read.hpp>

namespace QCE {
    std::filesystem::path ResourceManager::GetResourcesDirectory() {
        std::filesystem::path result = CU::get_current_module_directory();
        result.append(RESOURCES_DIRECTORY);

        if (!std::filesystem::exists(result) ||
            !std::filesystem::is_directory(result))
            throw ErrorCodeException(E_RM_BAD_RESOURCES_DIRECTORY);

        return result;
    }

    void ResourceManager::RegisterDefaultCommands() {
        Add(Command{
            "Exit", std::make_shared<ExitCommand>()
        });
    }

    void ResourceManager::AddDefaultTextures() {
        QCE::Texture2D no_texture2d{};
        no_texture2d.id = "no_texture2d";
        QCE_SOFT(QCE::texture2d_color(WHITE, no_texture2d));
        Add(std::move(no_texture2d));

        QCE::Texture2D missed_texture2d{};
        missed_texture2d.id = "missed_texture2d";
        QCE_SOFT(QCE::texture2d_color(RED, missed_texture2d));
        Add(std::move(missed_texture2d));
    }

    ErrorCode ResourceManager::AddFigure(const FigureParams& params, const std::string& mesh_name) {
        if (mesh_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        if (Exists<Mesh>(mesh_name))
            return ErrorCode::E_RM_RESOURCE_ALREADY_EXISTS;

        auto mesh = generate_figure(params, mesh_name);
        assert(
            !mesh.id.empty() &&
            !mesh.indices.empty() &&
            !mesh.vertices.empty());

        return Add(std::move(mesh));
    }

    ErrorCode ResourceManager::AddShader(
            const std::string& shader_name,
            ShaderType shader_type) {
        if (shader_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        Shader shader{};
        QCE_CRITICAL(
            load_shader(
                shader_name,
                shader_type,
                m_shaders_bytecode_directory,
                m_render_type,
                shader
            )
        );

        return Add(std::move(shader));
    }

    ErrorCode ResourceManager::AddTexture(
            const std::string& texture_name
            /*TODO: TextureType texture_type = TextureType::TEXTURE_2D*/) {
        if (texture_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        const auto file_name = m_textures_directory / (texture_name + "." + TEXTURE_CONTAINER);

        QCE::Texture2D texture{};
        QCE_CRITICAL(read_from_file(file_name, texture));

        if (texture.id != texture_name)
            return ErrorCode::E_RM_WRONG_RESOURCE_NAME;

        return Add(std::move(texture));
    }

    ErrorCode ResourceManager::AddAnimation(
            const std::string& animation_name
            /*TODO: AnimationType animation_type = AnimationType::TRANSFORM_ANIMATION*/) {
        if (animation_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        const auto file_name = m_animations_directory / (animation_name + "." + ANIMATION_CONTAINER);

        QCE::TransformAnimation animation{};
        QCE_CRITICAL(read_from_file(file_name, animation));
        QCE_CRITICAL(QCE::validate_animation(animation));

        if (animation.id != animation_name)
            return ErrorCode::E_RM_WRONG_RESOURCE_NAME;

        return Add(std::move(animation));
    }

    ErrorCode ResourceManager::AddMesh(const std::string& mesh_name) {
        if (mesh_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        const auto file_name = m_meshes_directory / (mesh_name + "." + MESH_CONTAINER);

        QCE::Mesh mesh{};
        QCE_CRITICAL(read_from_file(file_name, mesh));

        if (mesh.id != mesh_name)
            return ErrorCode::E_RM_WRONG_RESOURCE_NAME;

        return Add(std::move(mesh));
    }

    ErrorCode ResourceManager::AddMaterial(const std::string& material_name) {
        if (material_name.empty())
            return ErrorCode::E_RM_EMPTY_RESOURCE_NAME;

        const auto file_name = m_materials_directory / (material_name + "." + MATERIAL_CONTAINER);

        QCE::MaterialParams material_params{};
        QCE_CRITICAL(read_from_file(file_name, material_params));

        if (material_params.id.has_value() && material_params.id.value() != material_name)
            return ErrorCode::E_RM_WRONG_RESOURCE_NAME;
        else
            material_params.id = material_name;

        return AddMaterial(material_params);
    }

    ErrorCode ResourceManager::AddMaterial(const MaterialParams& material_params) {
        if (!material_params.id.has_value() ||
            !material_params.albedo_color.has_value() ||
            !material_params.fresnel.has_value() ||
            !material_params.shininess.has_value())
            return ErrorCode::E_RM_MATERIAL_INVALID_PARAMS;

        QCE::Material material{};
        material.id = material_params.id.value();
        material.albedo_color = material_params.albedo_color.value();
        material.fresnel = material_params.fresnel.value();
        material.shininess = material_params.shininess.value();
        if (material_params.albedo_texture.has_value()) {
            const auto texture_index =
                GetIndex<QCE::Texture2D>(material_params.albedo_texture.value());
            if (INVALID_RESOURCE_INDEX == texture_index)
                return ErrorCode::E_RM_RESOURCE_NOT_FOUND; // FIXME: resource order in the scene description currently matters
            material.albedo_texture = texture_index;
        }
        // TODO: add other textures
        return Add(std::move(material));
    }

    ErrorCode ResourceManager::LoadResources(const std::vector<ResourceDescription>& resources) {
        for (const auto& resource : resources) {
            auto result = std::visit([this, &resource](const auto& params) {
                using T = std::decay_t<decltype(params)>;
                if constexpr (std::is_same_v<T, CuboidParams> ||
                              std::is_same_v<T, SphereParams> ||
                              std::is_same_v<T, PlaneParams>) {
                   return AddFigure(params, resource.name);
                }
                else if constexpr (std::is_same_v<T, MeshParams>) {
                    if (params.is_empty) {
                        QCE::Mesh mesh{};
                        mesh.id = resource.name;
                        return Add(std::move(mesh));
                    }
                    else
                        return AddMesh(resource.name);
                }
                else if constexpr (std::is_same_v<T, TextureParams>) {
                    return AddTexture(resource.name);
                }
                else if constexpr (std::is_same_v<T, MaterialParams>) {
                    MaterialParams material_params = params;
                    if (material_params.load_from_file.value_or(false))
                        return AddMaterial(resource.name);

                    material_params.id = resource.name;
                    return AddMaterial(material_params);
                }
                else if constexpr (std::is_same_v<T, AnimationParams>) {
                    return AddAnimation(resource.name);
                }
                else {
                    assert(!"Unknown resource type");
                    return ErrorCode::E_RM_UNKNOWN_RESOURCE_TYPE;
                }
            }, resource.params);
            QCE_CRITICAL(result);
        }

        return ErrorCode::SUCCESS;
    }
}
