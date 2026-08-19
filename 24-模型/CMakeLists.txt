cmake_minimum_required(VERSION 3.21)

project(Graphic
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt Quick 支持
find_package(Qt6 REQUIRED COMPONENTS Quick)
qt_standard_project_setup(REQUIRES 6.10)

# System assimp
# 注意: 必须在 add_subdirectory(application) 之前,
#       application/CMakeLists.txt 引用了 ${ASSIMP_INCLUDE_DIRS}
find_package(PkgConfig REQUIRED)
pkg_check_modules(ASSIMP REQUIRED assimp)

include_directories(
    SYSTEM ${ASSIMP_INCLUDE_DIRS}
)

link_directories(
    ${ASSIMP_LIBRARY_DIRS}
)

add_subdirectory(application)
add_subdirectory(gpu)

qt_add_executable(softRenderer_24 "main.cpp")

qt_add_qml_module(softRenderer_24
    URI SoftRenderer24
    VERSION 1.0
    QML_FILES
        ui/Main.qml
    SOURCES
        ui/rendererbridge.h
        ui/rendererbridge.cpp
        ui/frameview.h
        ui/frameview.cpp
)

target_link_libraries(softRenderer_24 PRIVATE
    applicationLib_24
    gpuLib_24
    Qt6::Quick
    ${ASSIMP_LIBRARIES}
)
target_link_options(softRenderer_24 PRIVATE ${ASSIMP_LDFLAGS_OTHER})

target_include_directories(softRenderer_24
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

add_custom_command(TARGET softRenderer_24 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:softRenderer_24>/assets"
)

install(TARGETS softRenderer_24 DESTINATION bin)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION bin)
