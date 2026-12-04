// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#define CLI_CONFIGURATION \
    CLI_REQUIRED_PROPERTY(input, SYMBOL(i), input_file, \
        "Input OBJ, glTF, GLB, KTX2, PNG, or JPEG file path", \
        std::string, BaseValidator) \
    CLI_REQUIRED_PROPERTY(conversion, SYMBOL(c), conversion, "Output format", \
        std::string, ListValidator, "to_json", "to_bin") \
    CLI_OPTIONAL_PROPERTY(mesh-output, WO_SYMBOL, mesh_output_directory, \
        "Output directory for meshes; meshes are not saved when omitted", \
        std::string, "", BaseValidator) \
    CLI_OPTIONAL_PROPERTY(material-output, WO_SYMBOL, material_output_directory, \
        "Output directory for binary materials; materials are not saved when omitted", \
        std::string, "", BaseValidator) \
    CLI_OPTIONAL_PROPERTY(texture-output, WO_SYMBOL, texture_output_directory, \
        "Output directory for textures; textures are not saved when omitted", \
        std::string, "", BaseValidator)

#define CLI_ABOUT \
    "Copyright (c) 2026, Yakov Usoltsev\n" \
    "Email: yakovmen62@gmail.com\n" \
    "License: MIT"

#include <cu/cli-utils.hpp>

#include <qce/ancillary/extensions.hpp>
#include <qce/ancillary/error_codes.hpp>
#include <qce/loaders/binary/gltf.hpp>
#include <qce/loaders/binary/obj.hpp>
#include <qce/loaders/binary/texture.hpp>
#include <qce/loaders/write.hpp>

#define CU_ENUMS_DESCRIPTION \
    CU_BEGIN_ENUM(Conversion) \
        CU_ENUM_UNIT(to_json) \
        CU_ENUM_UNIT(to_bin) \
    CU_END_ENUM(Conversion)
#include <cu/enum-utils.hpp>
#undef CU_ENUMS_DESCRIPTION

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

template<typename T> struct is_optional : std::false_type {};
template<typename T> struct is_optional<std::optional<T>> : std::true_type {};
template<typename T> inline constexpr bool is_optional_v = is_optional<std::remove_cv_t<std::remove_reference_t<T>>>::value;

static inline bool is_model_file_extension(const std::string& extension) {
    auto ext = extension;
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (!ext.empty() && ext.front() == '.')
        ext.erase(0, 1);
    return ext == QCE::OBJ_MODEL_CONTAINER ||
           ext == QCE::GLTF_MODEL_CONTAINER ||
           ext == QCE::GLB_MODEL_CONTAINER;
}

static inline bool is_texture_file_extension(const std::string& extension) {
    auto ext = extension;
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (!ext.empty() && ext.front() == '.')
        ext.erase(0, 1);
    return ext == QCE::KTX_TEXTURE_CONTAINER ||
           ext == "png" ||
           ext == "jpg" ||
           ext == "jpeg";
}

static inline bool ensure_output_directory_exists(const std::filesystem::path& output_directory) {
    std::error_code error;
    const auto output_path_exists = std::filesystem::exists(output_directory, error);
    if (error) {
        std::cerr << "Failed to inspect output path: " << output_directory.string()
                    << " " << error.message() << std::endl;
        return false;
    }
    if (output_path_exists) {
        const auto output_is_directory = std::filesystem::is_directory(output_directory, error);
        if (error) {
            std::cerr << "Failed to inspect output path: " << output_directory.string()
                        << " " << error.message() << std::endl;
            return false;
        }
        if (!output_is_directory) {
            std::cerr << "Output path is not a directory: "
                        << output_directory.string() << std::endl;
            return false;
        }
        return true;
    }

    if (std::filesystem::create_directories(output_directory, error))
        return true;

    if (error) {
        std::cerr << "Failed to create output directory: " << output_directory.string()
                    << " " << error.message() << std::endl;
        return false;
    }
    const auto output_is_directory = std::filesystem::is_directory(output_directory, error);
    if (error) {
        std::cerr << "Failed to inspect output path: " << output_directory.string()
                    << " " << error.message() << std::endl;
        return false;
    }
    return output_is_directory;
}

static inline bool is_single_filename_component(const std::string& name) {
    const std::filesystem::path path{name};
    return !name.empty() && name != "." && name != ".." &&
        !path.has_parent_path() && !path.has_root_name() &&
        !path.has_root_directory() && path.filename().string() == name;
}

static inline std::string make_collision_key(const std::filesystem::path& path) {
    auto key = path.filename().string();
    std::transform(key.begin(), key.end(), key.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return key;
}

static inline bool append_resource_output_path(
        const std::filesystem::path& output_directory,
        const std::string& mesh_id,
        const std::string& extension,
        std::set<std::string>& output_names,
        std::vector<std::filesystem::path>& output_paths) {
    if (!is_single_filename_component(mesh_id)) {
        std::cerr << "Resource name must be a single filename component: "
                    << mesh_id << std::endl;
        return false;
    }

    auto output_path = output_directory / (mesh_id + extension);
    if (!output_names.insert(make_collision_key(output_path)).second) {
        std::cerr << "Multiple resources map to the same output file: "
                    << output_path.string() << std::endl;
        return false;
    }

    output_paths.push_back(std::move(output_path));
    return true;
}

template<typename Resource>
std::string get_resource_extension() {
    if constexpr (std::is_same_v<Resource, QCE::Mesh>)
        return QCE::MESH_CONTAINER;
    else if constexpr (std::is_same_v<Resource, QCE::MaterialParams>)
        return QCE::MATERIAL_CONTAINER;
    else if constexpr (std::is_same_v<Resource, QCE::Texture2D>)
        return QCE::TEXTURE_CONTAINER;
    else
        static_assert(std::is_same_v<Resource, void>, "Unsupported resource type");
}

template<typename Resource>
bool prepare_resource_output_paths(
        const std::vector<Resource>& resources,
        const std::filesystem::path& output_directory,
        std::vector<std::filesystem::path>& output_paths) {
    if (!ensure_output_directory_exists(output_directory))
        return false;

    std::set<std::string> output_names;
    output_paths.clear();
    output_paths.reserve(resources.size());

    const std::string extension = "." + get_resource_extension<Resource>();

    for (const auto& resource : resources) {
        std::string resource_id;
        if constexpr (is_optional_v<decltype(resource.id)>) {
            if (!resource.id.has_value()) {
                std::cerr << "Resource has no ID" << std::endl;
                return false;
            }
            resource_id = resource.id.value();
        } else
            resource_id = resource.id;

        if (!append_resource_output_path(
                output_directory, resource_id, extension, output_names, output_paths)) {
            return false;
        }
    }
    return true;
}

template<typename T>
bool save_to_file(
        const T& data,
        const std::filesystem::path& output_path,
        Conversion conversion) {
    switch (conversion) {
    case Conversion::to_json: {
        auto path = output_path;
        path.concat(".json");
        if (QCE::write_to_json(path, data) != QCE::ErrorCode::SUCCESS) {
            std::cerr << "Failed to write JSON file: " << output_path.string() << std::endl;
            return false;
        }
        break;
    }
    case Conversion::to_bin:
        if (QCE::write_to_binary(output_path, data) != QCE::ErrorCode::SUCCESS) {
            std::cerr << "Failed to write binary file: " << output_path.string() << std::endl;
            return false;
        }
        break;
    default:
        std::cerr << "Unknown conversion type" << std::endl;
        return false;
    }

    return true;
}

static inline int import_model(
        const std::filesystem::path& input_path,
        const std::filesystem::path& mesh_output_directory,
        const std::filesystem::path& material_output_directory,
        const std::filesystem::path& texture_output_directory,
        Conversion conversion) {
    if (mesh_output_directory.empty() &&
        material_output_directory.empty() &&
        texture_output_directory.empty()) {
        std::cerr << "At least one output directory must be specified" << std::endl;
        return -1;
    }

    QCE::ModelResources resources{};
    std::vector<QCE::ModelDescription> model_descriptions{};
    auto input_extension = input_path.extension().string();
    std::transform(input_extension.begin(), input_extension.end(), input_extension.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (!input_extension.empty() && input_extension.front() == '.')
        input_extension.erase(0, 1);

    QCE::ErrorCode load_result{};
    if (input_extension == QCE::OBJ_MODEL_CONTAINER)
        load_result = QCE::load_obj_file(input_path, resources, model_descriptions);
    else if (input_extension == QCE::GLTF_MODEL_CONTAINER ||
                input_extension == QCE::GLB_MODEL_CONTAINER)
        load_result = QCE::load_gltf_file(input_path, resources, model_descriptions);
    else {
        std::cerr << "Unsupported input file extension: " << input_extension << std::endl;
        return -1;
    }

    if (load_result != QCE::ErrorCode::SUCCESS) {
        std::cerr << "Failed to load model file: " << input_path.string()
                    << " " << QCE::describe_error(load_result) << std::endl;
        return -1;
    }
    if (resources.meshes.empty()) {
        std::cerr << "Model file contains no meshes: " << input_path.string() << std::endl;
        return -1;
    }

    std::vector<std::filesystem::path> output_paths;
    if (!mesh_output_directory.empty() &&
        !prepare_resource_output_paths(
            resources.meshes,
            mesh_output_directory,
            output_paths))
        return -1;

    std::vector<std::filesystem::path> material_output_paths;
    if (!material_output_directory.empty() &&
        !prepare_resource_output_paths(
            resources.materials,
            material_output_directory,
            material_output_paths)) {
        return -1;
    }

    std::vector<std::filesystem::path> texture_output_paths;
    if (!texture_output_directory.empty() &&
        !prepare_resource_output_paths(
            resources.textures,
            texture_output_directory,
            texture_output_paths)) {
        return -1;
    }

    if (!mesh_output_directory.empty()) {
        for (std::size_t mesh_index = 0; mesh_index < resources.meshes.size(); ++mesh_index) {
            const auto& mesh = resources.meshes[mesh_index];
            const auto& output_path = output_paths[mesh_index];
            if (!save_to_file(mesh, output_path, conversion))
                return -1;
                std::cout << "Wrote mesh: " << output_path.string() << std::endl;
        }
    }

    if (!material_output_directory.empty()) {
        for (std::size_t material_index = 0;
                material_index < resources.materials.size(); ++material_index) {
            const auto& material = resources.materials[material_index];
            const auto& output_path = material_output_paths[material_index];
            if (!save_to_file(material, output_path, conversion))
                return -1;
            std::cout << "Wrote material: " << output_path.string() << std::endl;
        }
    }

    if (!texture_output_directory.empty()) {
        for (std::size_t texture_index = 0;
                texture_index < resources.textures.size(); ++texture_index) {
            const auto& texture = resources.textures[texture_index];
            const auto& output_path = texture_output_paths[texture_index];
            if (!save_to_file(texture, output_path, conversion))
                return -1;
            std::cout << "Wrote texture: " << output_path.string() << std::endl;
        }
    }

    return 0;
}

static inline int import_texture(
        const std::filesystem::path& input_path,
        const std::filesystem::path& texture_output_directory,
        Conversion conversion) {
    if (texture_output_directory.empty()) {
        std::cerr << "An output directory for the imported texture must be specified" << std::endl;
        return -1;
    }

    auto input_extension = input_path.extension().string();
    std::transform(input_extension.begin(), input_extension.end(), input_extension.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (!input_extension.empty() && input_extension.front() == '.')
        input_extension.erase(0, 1);

    QCE::Texture2D texture{};

    QCE::ErrorCode import_result{};
    if (input_extension == QCE::KTX_TEXTURE_CONTAINER)
        import_result = QCE::import_ktx2_texture(input_path, texture);
    else if (input_extension == "png" || input_extension == "jpg" || input_extension == "jpeg") {
        std::ifstream input_file(input_path, std::ios::binary | std::ios::ate);
        if (!input_file.is_open()) {
            std::cerr << "Failed to open input texture: " << input_path.string() << std::endl;
            return -1;
        }

        const auto image_size = static_cast<std::streamoff>(input_file.tellg());
        if (image_size < 0) {
            std::cerr << "Failed to determine input texture size: "
                      << input_path.string() << std::endl;
            return -1;
        }
        if (image_size == 0) {
            std::cerr << "Input texture is empty: " << input_path.string() << std::endl;
            return -1;
        }
        if (image_size > std::numeric_limits<int>::max()) {
            std::cerr << "Input texture is too large: " << input_path.string() << std::endl;
            return -1;
        }
        if (!input_file.seekg(0, std::ios::beg)) {
            std::cerr << "Failed to seek input texture: " << input_path.string() << std::endl;
            return -1;
        }

        std::vector<uint8_t> image_data(static_cast<std::size_t>(image_size));
        if (!input_file.read(
                reinterpret_cast<char*>(image_data.data()),
                static_cast<std::streamsize>(image_data.size()))) {
            std::cerr << "Failed to read input texture: " << input_path.string() << std::endl;
            return -1;
        }

        QCE::ImageContainer image_container{};
        import_result = QCE::import_texture(
            image_data.data(), image_data.size(), image_container, texture);
    } else {
        std::cerr << "Unsupported texture file extension: " << input_extension << std::endl;
        return -1;
    }

    if (import_result != QCE::ErrorCode::SUCCESS) {
        std::cerr << "Failed to import texture: " << input_path.string()
                  << " " << QCE::describe_error(import_result) << std::endl;
        return -1;
    }

    texture.id = input_path.stem().string();
    std::vector<QCE::Texture2D> textures;
    textures.emplace_back(std::move(texture));
    std::vector<std::filesystem::path> output_paths;
    if (!prepare_resource_output_paths(
            textures, texture_output_directory, output_paths))
        return -1;

    const auto& output_path = output_paths.front();
    if (!save_to_file(textures.front(), output_path, conversion))
        return -1;

    std::cout << "Wrote texture: " << output_path.string() << std::endl;
    return 0;
}

int main(int argc, char* argv[]) {
    CU::CLIConfig cli_config{};
    if (!CU::parse_cli_args(argc, argv, &cli_config))
        return -1;

    const auto conversion = Conversion_from_string(cli_config.conversion.c_str());
    if (conversion == Conversion::E_Conversion_UNKNOWN) {
        std::cerr << "Unknown conversion type: " << cli_config.conversion << std::endl;
        return 1;
    }

    const std::filesystem::path input_path(cli_config.input_file);

    if (is_model_file_extension(input_path.extension().string()))
        return import_model(
            input_path,
            cli_config.mesh_output_directory,
            cli_config.material_output_directory,
            cli_config.texture_output_directory,
            conversion);

    if (is_texture_file_extension(input_path.extension().string()))
        return import_texture(
            input_path,
            cli_config.texture_output_directory,
            conversion);

    std::cerr << "Unsupported input file extension: "
              << input_path.extension().string() << std::endl;
    return -1;
}
