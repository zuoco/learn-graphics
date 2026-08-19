#需求的最低cmake程序版本
cmake_minimum_required(VERSION 3.16)

#本工程的名字
project(Graphic)

#本工程支持的C++版本
set(CMAKE_CXX_STANDARD 17)

file(GLOB copyResources "./assets")
file(COPY ${copyResources} DESTINATION ${CMAKE_BINARY_DIR})

add_subdirectory(application)
add_subdirectory(gpu)

# Qt6 Quick 提供 QML 窗口与事件循环
find_package(Qt6 REQUIRED COMPONENTS Quick)
qt_standard_project_setup()
# QML 文件位于 ui/ 子目录，需要子目录自带 qmldir 声明类型
qt_policy(SET QTP0004 NEW)

#本工程所有cpp文件编译链接，生成exe
qt_add_executable(softRenderer_22
	main.cpp
	ui/rendererbridge.h
	ui/rendererbridge.cpp
)

#QML 打进资源文件
qt_add_qml_module(softRenderer_22
	URI SoftRenderer
	VERSION 1.0
	QML_FILES ui/main.qml
)

target_link_libraries(softRenderer_22 PRIVATE applicationLib_22 gpuLib_22 Qt6::Quick)

install(TARGETS softRenderer_22 DESTINATION bin)
