#递归将本文件夹下所有cpp放到FUNCS中
file(GLOB_RECURSE APP ./  *.cpp)

#将FUNCS中所有cpp编译为funcs这个lib库
add_library(applicationLib_12 ${APP} )

target_link_libraries(applicationLib_12 PUBLIC Slint::Slint)
target_include_directories(applicationLib_12 PUBLIC ${CMAKE_BINARY_DIR})

slint_target_sources(applicationLib_12 ${CMAKE_CURRENT_SOURCE_DIR}/../ui/app.slint NAMESPACE ui)
