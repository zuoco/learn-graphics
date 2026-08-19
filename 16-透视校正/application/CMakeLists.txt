file(GLOB_RECURSE APP ./ *.cpp)

add_library(applicationLib_16 ${APP})

target_link_libraries(applicationLib_16 PUBLIC Slint::Slint)
