add_library(applicationLib_23 STATIC
    application.cpp
    application.h

    camera.cpp
    camera.h

    image.cpp
    image.h

    stb_image.h
)

target_include_directories(applicationLib_23
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)
