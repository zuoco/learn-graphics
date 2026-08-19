cmake_minimum_required(VERSION 3.12)
project(Graphic)
set(CMAKE_CXX_STANDARD 17)

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint")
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

add_executable(softRenderer_16 "main.cpp")
target_link_libraries(softRenderer_16 PRIVATE
    applicationLib_16 gpuLib_16 Slint::Slint
    Fontconfig::Fontconfig Freetype::Freetype
    ${LIBINPUT_LIBRARIES} ${XKBCOMMON_LIBRARIES}
    ${UDEV_LIBRARIES} ${GBM_LIBRARIES} ${SEAT_LIBRARIES}
)
target_include_directories(softRenderer_16 PRIVATE "${CMAKE_SOURCE_DIR}/slint/include")

slint_target_sources(softRenderer_16 app.slint)

install(TARGETS softRenderer_16 DESTINATION bin)
