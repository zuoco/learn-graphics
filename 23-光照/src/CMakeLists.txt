add_subdirectory(application)
add_subdirectory(gpu)

# 这是 CMake 里最基础的“生成可执行文件”声明.
# 这是 Qt 对标准 add_executable() 的封装。对 Qt 6 来说，它和普通 add_executable() 行为一致，但会自动带上 Qt 相关的处理, 比如后续qt_add_qml_module 需要识别这个 target。
# 如果项目不写 main.cpp 之外的任何 Qt 内容，它其实等价于 add_executable(softRenderer_23 main.cpp)。
qt_add_executable(softRenderer_23
    main.cpp  # 当前目录下仅有一个 main.cpp 文件
)


# 这个宏依赖同一文件里 target_link_libraries(... Qt6::Quick) 提供的 Qt Quick 支持；没有 Qt6::Quick 链接，QML_ELEMENT 的注册机制就不可用。
qt_add_qml_module(
    # 把 softRenderer_23 这个可执行程序声明成一个 Qt QML 模块的宿主，并让 CMake 自动完成 QML 模块注册、类型注册和 qmldir 生成。
    # 必须是 qt_add_executable 创建的同名 target。Qt 会把模块绑定到这个目标上，编译时生成类型注册代码，运行时通过该程序的 QML 引擎加载。
    softRenderer_23 
    
    # 模块的标识符，也就是 QML 文件里 import SoftRenderer 使用的名字。  
    URI SoftRenderer
    # 模块版本。Qt 6 里版本是可选的，import SoftRenderer 不带版本号也能用；写 1.0 相当于声明 import SoftRenderer 1.0。
    VERSION 1.0

    # 属于该模块的 QML 文件。
    # 构建时会被 qmlcachegen 预编译（语法错误会在构建期暴露），并且按文件名导出为一个类型：Main.qml → SoftRenderer.Main，所以其他 QML 里可以直接 Main {}。
    QML_FILES
        ui/Main.qml

    # 模块包含的 C++ 文件（头文件也要列上，因为类型扫描读的是头里的宏）。qt_add_qml_module 会用 qmltyperegistrar 扫描这些文件
    SOURCES
        ui/rendererbridge.h    # 里有 QML_ELEMENT + QML_SINGLETON，所以 RendererBridge 会注册成 SoftRenderer 模块里的单例，QML 里直接 RendererBridge.keyPressed(...) 调用
        ui/rendererbridge.cpp
        ui/frameview.h         # 里有 QML_ELEMENT，所以 FrameView 注册成可实例化的 QML 类型，ui/Main.qml 里用它显示帧缓冲
        ui/frameview.cpp
)


target_link_libraries(softRenderer_23
    PRIVATE
        applicationLib_23
        gpuLib_23
        Qt6::Quick
)

target_include_directories(softRenderer_23
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

# 出厂资源: 与可执行文件同目录部署, 运行时按 applicationDirPath 解析
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/assets/
    DESTINATION ${CMAKE_INSTALL_BINDIR}/assets
)

install(TARGETS softRenderer_23
    DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# 开发态: configure 时把资源拷贝进 build 目录,支持从 build 目录直接运行
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/assets
    DESTINATION ${CMAKE_BINARY_DIR}
)
