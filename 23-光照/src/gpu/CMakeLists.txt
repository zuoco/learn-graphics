add_library(gpuLib_23 STATIC
    gpu.cpp
    gpu.h

    bufferObject.cpp
    bufferObject.h

    clipper.cpp
    clipper.h

    frameBuffer.cpp
    frameBuffer.h

    raster.cpp
    raster.h

    shader.cpp
    shader.h

    texture.cpp
    texture.h

    vao.cpp
    vao.h

    dataStructures.h

    shader/defaultShader.cpp
    shader/defaultShader.h

    shader/lightShader.cpp
    shader/lightShader.h

    shader/textureShader.cpp
    shader/textureShader.h
)

target_include_directories(gpuLib_23
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)
