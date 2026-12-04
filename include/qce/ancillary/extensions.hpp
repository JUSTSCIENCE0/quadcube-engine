// Copyright (c) 2026, Yakov Usoltsev
// Email: yakovmen62@gmail.com
//
// License: MIT

#pragma once

namespace QCE {
    static constexpr auto DIRECTX12_SHADER_BYTECODE = "cso";
    static constexpr auto VULKAN_SHADER_BYTECODE    = "spv";

    static constexpr auto KTX_TEXTURE_CONTAINER     = "ktx2"; // ktx texture
    static constexpr auto OBJ_MODEL_CONTAINER       = "obj";  // wavefront obj model
    static constexpr auto GLTF_MODEL_CONTAINER      = "gltf"; // glTF JSON model
    static constexpr auto GLB_MODEL_CONTAINER       = "glb";  // glTF binary model

    static constexpr auto TEXTURE_CONTAINER       = "qctx"; // quadcube texture
    static constexpr auto MESH_CONTAINER          = "qcsm"; // quadcube static mesh
    static constexpr auto SCENE_CONTAINER         = "qcsd"; // quadcube scene description
    static constexpr auto MATERIAL_CONTAINER      = "qcmd"; // quadcube material description
    static constexpr auto ANIMATION_CONTAINER     = "qcta"; // quadcube transform animation
    static constexpr auto SYSTEM_CONFIG_CONTAINER = "qcsc"; // quadcube system configuration
}