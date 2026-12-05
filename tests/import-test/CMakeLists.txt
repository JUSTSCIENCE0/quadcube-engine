# Copyright (c) 2026, Yakov Usoltsev
# Email: yakovmen62@gmail.com
#
# License: MIT

cmake_minimum_required(VERSION 3.22)

project(import-test)

include(GoogleTest)

add_executable(${PROJECT_NAME}
    gltf-test.cpp
    texture-test.cpp

    main.cpp
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        qce-sdk-core
)

gtest_discover_tests(${PROJECT_NAME})

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/../common
)

set_property(TARGET ${PROJECT_NAME} PROPERTY FOLDER "tests")
target_interface_group(common-utils)
target_interface_group(quadcube-engine)