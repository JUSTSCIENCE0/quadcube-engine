# Copyright (c) 2026, Yakov Usoltsev
# Email: yakovmen62@gmail.com
#
# License: MIT

cmake_minimum_required(VERSION 3.22)

project(qce-sdk-core)

if (NOT TARGET tinyobjloader)
    FetchContent_Declare(
        tinyobjloader
        GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git
        GIT_TAG        45636bdcef1a4fec140346b90c0b50bf0bc3e23b # release 2026-06-19
    )
    set(TINYOBJLOADER_BUILD_C_LIBRARY OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(tinyobjloader)
endif()
set_property(TARGET tinyobjloader PROPERTY FOLDER "externals")
if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    target_compile_options(tinyobjloader PRIVATE /wd4456)
elseif ((CMAKE_CXX_COMPILER_ID MATCHES "GNU") OR (CMAKE_CXX_COMPILER_ID MATCHES "Clang"))
    target_compile_options(tinyobjloader PRIVATE -Wno-shadow)
endif()

if (NOT TARGET fastgltf)
    FetchContent_Declare(
        fastgltf
        GIT_REPOSITORY https://github.com/spnda/fastgltf.git
        GIT_TAG        87cfbceeeda127ccc9092694279437b700046119 # v1.0.1
    )
    set(FASTGLTF_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(fastgltf)
endif()
set_property(TARGET fastgltf PROPERTY FOLDER "externals")
if (MSVC)
    target_compile_options(fastgltf PRIVATE /wd4456 /wd4458)
    if (TARGET fastgltf_simdutf)
        target_compile_options(fastgltf_simdutf PRIVATE /wd4310 /wd4702)
    endif()
endif()

if (NOT TARGET stb)
    include(${CMAKE_SOURCE_DIR}/cmake/AddSTB.cmake)
endif()

include(${CMAKE_SOURCE_DIR}/cmake/FindCompressionator.cmake)

find_package(ktx REQUIRED)

set(QCE_IMPORTERS_HDRS
    include/qce/importers/gltf.hpp
    include/qce/importers/obj.hpp
    include/qce/importers/texture.hpp
)

set(QCE_BINARY_SERIALIZATION_IMPL
    src/gltf_loader.cpp
    src/obj_loader.cpp
    src/texture_loader.cpp
    src/stb_image.cpp
)

add_library(${PROJECT_NAME} STATIC)
target_sources(${PROJECT_NAME}
    PUBLIC
        ${QCE_IMPORTERS_HDRS}
    PRIVATE
        ${QCE_BINARY_SERIALIZATION_IMPL}
)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        include/
)

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        quadcube-engine

        KTX::ktx
        Compressonator
        tinyobjloader
        fastgltf::fastgltf
        stb
)
