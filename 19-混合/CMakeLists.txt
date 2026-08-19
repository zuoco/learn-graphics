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

#Slint SDK 路径（list(APPEND) 不遮蔽命令行 -D 传入的 cache 变量，同 17/18 课）
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/slint")

if(NOT TARGET Slint::Slint)
	find_package(Slint REQUIRED)
endif()

# Slint 依赖的系统库（修复: 链接 libslint_cpp.a 需要的系统依赖，同 17/18 课）
find_package(Freetype REQUIRED)
find_package(Fontconfig REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBINPUT REQUIRED libinput)
pkg_check_modules(XKBCOMMON REQUIRED xkbcommon)
pkg_check_modules(UDEV REQUIRED libudev)
pkg_check_modules(GBM REQUIRED gbm)
pkg_check_modules(SEAT REQUIRED libseat)

#本工程所有cpp文件编译链接，生成exe
add_executable(softRenderer_19 "main.cpp")

slint_target_sources(softRenderer_19 ui.slint)

target_link_libraries(softRenderer_19 PRIVATE
	applicationLib_19 gpuLib_19 Slint::Slint
	Fontconfig::Fontconfig Freetype::Freetype
	${LIBINPUT_LIBRARIES} ${XKBCOMMON_LIBRARIES}
	${UDEV_LIBRARIES} ${GBM_LIBRARIES} ${SEAT_LIBRARIES}
)
target_include_directories(softRenderer_19 PRIVATE "${CMAKE_SOURCE_DIR}/slint/include")

install(TARGETS softRenderer_19 DESTINATION bin)
