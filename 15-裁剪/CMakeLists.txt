#需求的最低cmake程序版本
cmake_minimum_required(VERSION 3.12)

#本工程的名字
project(Graphic)

#本工程支持的C++版本
set(CMAKE_CXX_STANDARD 17)

# 设置Slint路径
set(SLINT_COMPILER "${CMAKE_SOURCE_DIR}/slint/bin/slint-compiler" CACHE STRING "Path to the slint-compiler executable")
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint/lib/cmake/Slint")
if(NOT TARGET Slint::Slint)
        find_package(Slint REQUIRED)
    endif()

# Slint 依赖的系统库
find_package(Freetype REQUIRED)
find_package(Fontconfig REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBINPUT REQUIRED libinput)
pkg_check_modules(XKBCOMMON REQUIRED xkbcommon)
pkg_check_modules(UDEV REQUIRED libudev)
pkg_check_modules(GBM REQUIRED gbm)
pkg_check_modules(SEAT REQUIRED libseat)

file(GLOB copyResources "./assets")
file(COPY ${copyResources} DESTINATION ${CMAKE_BINARY_DIR})

add_subdirectory(application)
add_subdirectory(gpu)

#本工程所有cpp文件编译链接，生成exe
add_executable(softRenderer_15 "main.cpp")

# 编译Slint UI文件
slint_target_sources(softRenderer_15 "ui/appwindow.slint")

target_link_libraries(softRenderer_15 PRIVATE
    applicationLib_15 gpuLib_15 Slint::Slint
    Fontconfig::Fontconfig Freetype::Freetype
    ${LIBINPUT_LIBRARIES} ${XKBCOMMON_LIBRARIES}
    ${UDEV_LIBRARIES} ${GBM_LIBRARIES} ${SEAT_LIBRARIES}
)


install(TARGETS softRenderer_15 DESTINATION bin)
