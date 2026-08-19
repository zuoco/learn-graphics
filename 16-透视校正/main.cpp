#include <iostream>
#include <chrono>
#include "application/application.h"
#include "gpu/gpu.h"
#include "gpu/dataStructures.h"
#include "gpu/shader/defaultShader.h"
#include "slint/slint.h"
#include "app.h"

uint32_t WIDTH = 800;
uint32_t HEIGHT = 600;

uint32_t positionVbo = 0;
uint32_t colorVbo = 0;
uint32_t uvVbo = 0;
uint32_t ebo = 0;
uint32_t vao = 0;

DefaultShader* shader = nullptr;

math::mat4f modelMatrix;
math::mat4f viewMatrix;
math::mat4f perspectiveMatrix;

float angle = 0.0f;
float cameraZ = 2.0f;

void transform() {
    angle += 0.5f;

    // modelMatrix = R_y(angle)：绕 Y 轴旋转 angle 弧度的纯旋转矩阵（无平移、无缩放）
    // 设 c = cos(angle)，s = sin(angle)，矩阵为：
    //     [ c    0    s    0 ]
    //     [ 0    1    0    0 ]
    //     [ -s   0    c    0 ]
    //     [ 0    0    0    1 ]
    modelMatrix = math::rotate(math::mat4f(1.0f), angle, math::vec3f{ 0.0f, 1.0f, 0.0f });


    // cameraModelMatrix = T(0, 0, cameraZ)：沿 Z 轴正方向平移 cameraZ 的平移矩阵（cameraZ = 2.0f）：
    //     [ 1    0    0    0 ]
    //     [ 0    1    0    0 ]
    //     [ 0    0    1    2 ]
    //     [ 0    0    0    1 ]
    //
    auto cameraModelMatrix = math::translate(math::mat4f(1.0f), math::vec3f{ 0.0f, 0.0f, cameraZ });
    //     [ 1    0    0     0 ]
    //     [ 0    1    0     0 ]
    //     [ 0    0    1    -2 ]
    //     [ 0    0    0     1 ]
    viewMatrix = math::inverse(cameraModelMatrix);
}

void render() {
	// 更新变换矩阵
    transform();
    shader->mModelMatrix = modelMatrix;
    shader->mViewMatrix = viewMatrix;
    shader->mProjectionMatrix = perspectiveMatrix;

    sgl->clear();              // 清屏, 防残影
    sgl->useProgram(shader);   // 选着色器
    sgl->bindVertexArray(vao); // 选顶点布局
    sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);  // 选顶点索引

    // 三角形绘制管线:
    // EBO 索引从 0 开始，共 3 个元素（对应 3 个顶点）
    sgl->drawElement(DRAW_TRIANGLES, 0, 3);
}

void prepare() {
    shader = new DefaultShader();

    // perspectiveMatrix = P(fovy, aspect, n, f)：透视投影矩阵
    // fovy = 60°，aspect = 800/600 ≈ 1.333，n = 0.1，f = 100
    // 设 tanHalf = tan(fovy/2) = tan(30°) ≈ 0.5774，矩阵为：
    //     [ 1/(aspect·tanHalf)      0            0           0       ]
    //     [        0            1/tanHalf        0           0       ]
    //     [        0                0        -(f+n)/(f-n)  -2fn/(f-n) ]
    //     [        0                0            -1           0       ]
    // 代入数值：
    //     [ 1.2990    0         0         0     ]
    //     [   0     1.7321      0         0     ]
    //     [   0        0      -1.0020   -0.2002 ]
    //     [   0        0        -1        0     ], 这一行使 w = -z_view，透视除法产生近大远小效果
    perspectiveMatrix = math::perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 100.0f);

    float positions[] = {
        -0.5f, -0.5f, 0.0f,  // Point 1, 左下角
        -0.5f, 0.5f, 0.0f,   // Point 2, 左上角
        0.5f, -0.5f, 0.0f,   // Point 3, 右下角
    };

    // RGBA
    float colors[] = {
        1.0f, 0.0f, 0.0f, 1.0f, // 左上角, 红色
        0.0f, 1.0f, 0.0f, 1.0f, // 左下角, 绿色
        0.0f, 0.0f, 1.0f, 1.0f, // 右下角, 蓝色
    };

    // 每个顶点的 UV 纹理坐标
    float uvs[] = {
        0.0f, 0.0f,
        0.0f, 1.0f,
        1.0f, 0.0f,
    };

    uint32_t indices[] = { 0, 1, 2 };

    ebo = sgl->genBuffer();
    sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, ebo);
    sgl->bufferData(ELEMENT_ARRAY_BUFFER, sizeof(uint32_t) * 3, indices);
    sgl->bindBuffer(ELEMENT_ARRAY_BUFFER, 0);

    vao = sgl->genVertexArray();
    sgl->bindVertexArray(vao);

    // 创建一块 GPU 缓存，存放位置 VBO 数据
    // 此时放到缓存中的是[x, y, z], 不是 [x, y, z, w]
    auto positionVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, positionVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 9, positions);
    sgl->vertexAttributePointer(0, 3, 3 * sizeof(float), 0);

    auto colorVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, colorVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 12, colors);
    sgl->vertexAttributePointer(1, 4, 4 * sizeof(float), 0);

    auto uvVbo = sgl->genBuffer();
    sgl->bindBuffer(ARRAY_BUFFER, uvVbo);
    sgl->bufferData(ARRAY_BUFFER, sizeof(float) * 6, uvs);
    sgl->vertexAttributePointer(2, 2, 2 * sizeof(float), 0);

    sgl->bindBuffer(ARRAY_BUFFER, 0);
    sgl->bindVertexArray(0);
}

slint::Image createImageFromFrameBuffer(FrameBuffer* frameBuffer) {
    slint::SharedPixelBuffer<slint::Rgba8Pixel> buffer(
        static_cast<int>(frameBuffer->mWidth),
        static_cast<int>(frameBuffer->mHeight)
    );

    RGBA* src = frameBuffer->mColorBuffer;
    slint::Rgba8Pixel* dst = buffer.begin();

    for (uint32_t y = 0; y < frameBuffer->mHeight; ++y) {
        for (uint32_t x = 0; x < frameBuffer->mWidth; ++x) {
            uint32_t srcIdx = y * frameBuffer->mWidth + x;
            uint32_t dstIdx = (frameBuffer->mHeight - 1 - y) * frameBuffer->mWidth + x;
            dst[dstIdx].r = src[srcIdx].mR;
            dst[dstIdx].g = src[srcIdx].mG;
            dst[dstIdx].b = src[srcIdx].mB;
            dst[dstIdx].a = src[srcIdx].mA;
        }
    }

    return slint::Image(buffer);
}

int main() {
    sgl->initSurface(WIDTH, HEIGHT, nullptr);
    prepare();

    auto appWindow = AppWindow::create();
    appWindow->show();

    slint::Timer timer;
    timer.start(slint::TimerMode::Repeated, std::chrono::milliseconds(1000), [&]() {
        render();
        auto image = createImageFromFrameBuffer(sgl->getFrameBuffer());
        appWindow->set_render_image(image);
    });

    slint::run_event_loop();

    delete shader;
    return 0;
}
