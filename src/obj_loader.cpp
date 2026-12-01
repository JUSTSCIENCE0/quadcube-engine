// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#include <qce/loaders/binary/obj.hpp>
#include <qce/loaders/binary/texture.hpp>

#include <tiny_obj_loader.h>

#include <fstream>
#include <iterator>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace QCE {
    namespace {
        inline bool is_valid_obj_index(int index, std::size_t count) {
            return index >= 0 && static_cast<std::size_t>(index) < count;
        }

        inline bool is_valid_optional_obj_index(int index, std::size_t count) {
            return index == -1 || is_valid_obj_index(index, count);
        }

        inline std::string resolve_material_id(
                const std::vector<tinyobj::material_t>& materials,
                const std::vector<int>& material_ids) {
            for (const auto material_id : material_ids) {
                if (material_id >= 0 && static_cast<std::size_t>(material_id) < materials.size())
                    return materials[material_id].name;
            }
            return {};
        }
    }

    ErrorCode load_obj_file(
            const std::filesystem::path& path,
            ModelResources& resources,
            std::vector<ModelDescription>& model_descriptions) {
        resources = {};
        model_descriptions.clear();

        if (!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path)) {
            return ErrorCode::E_ENG_FILE_NOT_FOUND;
        }

        tinyobj::ObjReaderConfig config{};
        config.triangulate = true;

        tinyobj::ObjReader reader{};
        if (!reader.ParseFromFile(path.string(), config)) {
            // TODO: use log system
            std::cerr << "Failed to load OBJ file: " << path.string() << '\n'
                      << reader.Error() << '\n';
            return ErrorCode::E_ENG_FILE_READ_FAILED;
        }
        if (!reader.Warning().empty()) {
            // TODO: use log system
            std::cerr << "OBJ loader warning: " << reader.Warning() << '\n';
        }

        const auto& attrib = reader.GetAttrib();
        const auto& materials = reader.GetMaterials();
        resources.materials.reserve(materials.size());
        resources.textures.reserve(materials.size());
        for (std::size_t material_index = 0; material_index < materials.size(); ++material_index) {
            const auto& material = materials[material_index];
            MaterialParams loaded_material{};
            loaded_material.id = material.name;
            loaded_material.albedo_color = color_rgba{
                material.diffuse[0],
                material.diffuse[1],
                material.diffuse[2],
                (material.dissolve >= 0.0f && material.dissolve <= 1.0f)
                    ? material.dissolve
                    : 1.0f
            };
            loaded_material.shininess =
                std::clamp(material.shininess / 256.0f, 0.0f, 1.0f);
            loaded_material.fresnel = float3d{
                std::clamp(material.specular[0], 0.0f, 1.0f),
                std::clamp(material.specular[1], 0.0f, 1.0f),
                std::clamp(material.specular[2], 0.0f, 1.0f)
            };

            if (!material.diffuse_texname.empty()) {
                auto texture_path = std::filesystem::path{material.diffuse_texname};
                if (texture_path.is_relative())
                    texture_path = path.parent_path() / texture_path;

                std::ifstream texture_file(texture_path, std::ios::binary);
                if (!texture_file) {
                    std::cerr << "Failed to open OBJ diffuse texture: "
                              << texture_path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_OPEN_FAILED;
                }

                const std::vector<uint8_t> image_data{
                    std::istreambuf_iterator<char>{texture_file},
                    std::istreambuf_iterator<char>{}
                };
                if (texture_file.bad()) {
                    // TODO: use log system
                    std::cerr << "Failed to read OBJ diffuse texture: "
                              << texture_path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_READ_FAILED;
                }

                ImageContainer image_container{};
                Texture2D texture{};
                QCE_CRITICAL(import_texture(
                    image_data.data(), image_data.size(), image_container, texture));

                texture.id = texture_path.stem().string();
                loaded_material.albedo_texture = texture.id;
                resources.textures.push_back(std::move(texture));
            }

            resources.materials.push_back(std::move(loaded_material));
        }

        using ObjIndex = std::tuple<int, int, int>;
        const auto max_index = static_cast<std::size_t>(std::numeric_limits<index_t>::max());
        const auto& shapes = reader.GetShapes();
        resources.meshes.reserve(shapes.size());
        model_descriptions.reserve(shapes.size());

        for (const auto& shape : shapes) {
            Mesh loaded_mesh{};
            loaded_mesh.id = shape.name.empty()
                ? "mesh_" + std::to_string(resources.meshes.size())
                : shape.name;
            std::map<ObjIndex, std::size_t> vertex_map;

            for (const auto& obj_index : shape.mesh.indices) {
                if (!is_valid_obj_index(obj_index.vertex_index, attrib.vertices.size() / 3)) {
                    // TODO: use log system
                    std::cerr << "OBJ file contains an invalid position index: " << path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_READ_FAILED;
                }
                if (!is_valid_optional_obj_index(obj_index.normal_index, attrib.normals.size() / 3)) {
                    // TODO: use log system
                    std::cerr << "OBJ file contains an invalid normal index: " << path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_READ_FAILED;
                }
                if (!is_valid_optional_obj_index(obj_index.texcoord_index, attrib.texcoords.size() / 2)) {
                    // TODO: use log system
                    std::cerr << "OBJ file contains an invalid texture coordinate index: " << path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_READ_FAILED;
                }

                const ObjIndex key{
                    obj_index.vertex_index,
                    obj_index.normal_index,
                    obj_index.texcoord_index
                };
                const auto existing = vertex_map.find(key);
                if (existing != vertex_map.end()) {
                    loaded_mesh.indices.push_back(static_cast<index_t>(existing->second));
                    continue;
                }

                if (loaded_mesh.vertices.size() > max_index) {
                    // TODO: use log system
                    std::cerr << "OBJ file exceeds the configured mesh index width: "
                              << path.string() << '\n';
                    return ErrorCode::E_ENG_FILE_READ_FAILED;
                }

                const auto vertex_index = loaded_mesh.vertices.size();
                vertex loaded_vertex{};

                const auto position_offset = obj_index.vertex_index * 3;
                loaded_vertex.position.arr[0] = attrib.vertices[position_offset];
                loaded_vertex.position.arr[1] = attrib.vertices[position_offset + 1];
                loaded_vertex.position.arr[2] = -attrib.vertices[position_offset + 2];

                if (obj_index.normal_index >= 0) {
                    const auto normal_offset = obj_index.normal_index * 3;
                    loaded_vertex.normal.arr[0] = attrib.normals[normal_offset];
                    loaded_vertex.normal.arr[1] = attrib.normals[normal_offset + 1];
                    loaded_vertex.normal.arr[2] = -attrib.normals[normal_offset + 2];
                }

                if (obj_index.texcoord_index >= 0) {
                    const auto texcoord_offset = obj_index.texcoord_index * 2;
                    loaded_vertex.texture_coordinates.x() = attrib.texcoords[texcoord_offset];
                    loaded_vertex.texture_coordinates.y() = 1.0f - attrib.texcoords[texcoord_offset + 1];
                }

                loaded_mesh.vertices.push_back(loaded_vertex);
                vertex_map.emplace(key, vertex_index);
                loaded_mesh.indices.push_back(static_cast<index_t>(vertex_index));
            }

            for (std::size_t index = 0; index + 2 < loaded_mesh.indices.size(); index += 3)
                std::swap(loaded_mesh.indices[index + 1], loaded_mesh.indices[index + 2]);

            resources.meshes.push_back(std::move(loaded_mesh));
            model_descriptions.push_back({
                resources.meshes.back().id,
                resolve_material_id(materials, shape.mesh.material_ids)
            });
        }

        return ErrorCode::SUCCESS;
    }
}
