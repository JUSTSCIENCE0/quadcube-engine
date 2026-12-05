# Copyright (c) 2025, Yakov Usoltsev
# Email: yakovmen62@gmail.com
#
# License: MIT

cmake_minimum_required(VERSION 3.22)

project(game-demo)

add_executable(${PROJECT_NAME}
    main.cpp
    mesh_deformator.hpp
    mesh_deformator.cpp
    custom_components.hpp
    custom_components_mjson.h
    custom_components_binary.hpp
)

target_compile_definitions(quadcube-engine
    PUBLIC
        QCE_ECS_ADDITIONAL_COMPONENTS_DEFINITION="../apps/game-demo/custom_components.hpp"
        QCE_ECS_ADDITIONAL_COMPONENTS_MJSON="../apps/game-demo/custom_components_mjson.h"
        QCE_ECS_ADDITIONAL_COMPONENTS_BINARY="../apps/game-demo/custom_components_binary.hpp"
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        quadcube-engine
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

qce_import_texture(
    ${PROJECT_NAME}
    "${CMAKE_CURRENT_LIST_DIR}/../common/assets/textures/edges.bc7.ktx2"
    "${CMAKE_CURRENT_LIST_DIR}/../common/assets/textures/edges.bc7.qctx"
)
qce_import_texture(
    ${PROJECT_NAME}
    "${CMAKE_CURRENT_LIST_DIR}/../common/assets/textures/squares.bc7.ktx2"
    "${CMAKE_CURRENT_LIST_DIR}/../common/assets/textures/squares.bc7.qctx"
)

qce_create_resources_directory(${PROJECT_NAME})
set(SHADERS_QCE
    simple_vs
    simple_ps
)
use_qce_shaders(${PROJECT_NAME} ${SHADERS_QCE})
qce_add_assets(${PROJECT_NAME} "${CMAKE_CURRENT_LIST_DIR}/../common/assets" FALSE) # TODO: add option to copy assets to resources directory
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    qce_copy_configs_directory(${PROJECT_NAME} "${CMAKE_CURRENT_LIST_DIR}/../common/configs_win")
endif() # Windows
qce_copy_scenes_directory(${PROJECT_NAME} "${CMAKE_CURRENT_LIST_DIR}/../common/scenes")

set_property(TARGET ${PROJECT_NAME} PROPERTY FOLDER "apps")
target_interface_group(common-utils)
target_interface_group(quadcube-engine)
