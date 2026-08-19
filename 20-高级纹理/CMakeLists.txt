#需求的最低cmake程序版本
cmake_minimum_required(VERSION 3.12)

#本工程的名字
project(Graphic)

#本工程支持的C++版本
set(CMAKE_CXX_STANDARD 17)

set(CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint")
if(NOT TARGET Slint::Slint)
        find_package(Slint REQUIRED)
    endif()

add_subdirectory(application)
add_subdirectory(gpu)

#本工程所有cpp文件编译链接，生成exe
add_executable(softRenderer_20 "main.cpp")

target_link_libraries(softRenderer_20 PRIVATE applicationLib_20 gpuLib_20 Slint::Slint)

slint_target_sources(softRenderer_20 ui/app.slint)

add_custom_command(TARGET softRenderer_20 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:softRenderer_20>/assets"
)

install(TARGETS softRenderer_20 DESTINATION bin)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION bin)
