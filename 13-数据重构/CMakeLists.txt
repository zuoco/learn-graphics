cmake_minimum_required(VERSION 3.16)

project(Graphic)

set(CMAKE_CXX_STANDARD 17)

file(GLOB copyResources "./assets")
file(COPY ${copyResources} DESTINATION ${CMAKE_BINARY_DIR})

set(CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint")
if(NOT TARGET Slint::Slint)
        find_package(Slint REQUIRED)
    endif()

add_subdirectory(application)
add_subdirectory(gpu)

add_executable(softRenderer_13 main.cpp)
slint_target_sources(softRenderer_13 app.slint)

target_link_libraries(softRenderer_13 PRIVATE applicationLib_13 gpuLib_13 Slint::Slint)

install(TARGETS softRenderer_13 DESTINATION bin)
