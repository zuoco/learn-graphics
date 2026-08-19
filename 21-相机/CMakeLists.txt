#需求的最低cmake程序版本
cmake_minimum_required(VERSION 3.12)

#本工程的名字
project(Graphic)

#本工程支持的C++版本
set(CMAKE_CXX_STANDARD 17)

file(GLOB copyResources "./assets")
file(COPY ${copyResources} DESTINATION ${CMAKE_BINARY_DIR})

add_subdirectory(application)
add_subdirectory(gpu)

# 设置Slint SDK路径
set(CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint")
if(NOT TARGET Slint::Slint)
        find_package(Slint REQUIRED)
    endif()

#本工程所有cpp文件编译链接，生成exe
add_executable(softRenderer_21 "main.cpp")

slint_target_sources(softRenderer_21 ui.slint)

target_link_libraries(softRenderer_21 PRIVATE applicationLib_21 gpuLib_21 Slint::Slint)

install(TARGETS softRenderer_21 DESTINATION bin)
