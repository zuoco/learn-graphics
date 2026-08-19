#include "main.h"
#include "application/application.h"
#include "gpu/gpu.h"

/*
 * 三维变换的实现（缩放/平移/旋转）
 * 讲授视图变换与投影变换
 * 实现一个三维旋转的三角形
 */

// ==========================================================================
//  3D 变换管线 —— 全局状态变量
// ==========================================================================
//
//  本章演示一个完整的 3D 渲染管线：
//    模型空间 → 世界空间 → 视图空间 → 裁剪空间 → NDC → 屏幕空间
//
//  涉及的四个核心矩阵（MVP + 屏幕映射）：
//    modelMatrix       模型矩阵   —— 把物体从模型空间变换到世界空间
//    viewMatrix        视图矩阵   —— 把世界空间变换到相机/视图空间
//    perspectiveMatrix 透视投影矩阵 —— 把视图空间变换到裁剪空间
//    screenMatrix      屏幕映射矩阵 —— 把 NDC 变换到屏幕像素坐标
//
//  整个变换流程（在 transform() 中执行）：
//
//    屏幕坐标 = screenMatrix * perspectiveMatrix * viewMatrix * modelMatrix *
//    局部坐标
//               \__________/   \___________________________________/   \______/
//                屏幕映射                 MVP 矩阵                    模型顶点
//
//  即：局部坐标 --[model]--> 世界空间 --[view]--> 视图空间
//              --[perspective]--> 裁剪空间 --[/w]--> NDC --[screen]--> 屏幕像素
//
//  三角形顶点的两种表示：
//    pos1/pos2/pos3  —— 3D 齐次坐标 (x, y, z, w=1)，在模型空间中定义
//    p1/p2/p3        —— 2D 屏幕坐标 (x, y)，经过完整变换管线后的像素位置
//

// ---- 屏幕空间的三角形顶点（2D 像素坐标 + 颜色 + UV） ----
Point p1;
Point p2;
Point p3;

// ---- 模型空间的三角形顶点（3D 齐次坐标，w=1 表示这是一个点） ----
math::vec4f pos1;
math::vec4f pos2;
math::vec4f pos3;

// ---- 四个变换矩阵 ----
math::mat4f modelMatrix;       // 模型矩阵：平移/旋转/缩放物体
math::mat4f viewMatrix;        // 视图矩阵：模拟相机的位置和朝向
math::mat4f perspectiveMatrix; // 透视投影矩阵：近大远小的透视效果
math::mat4f screenMatrix;      // 屏幕映射矩阵：NDC[-1,1] → 屏幕像素坐标

// ---- 动画参数 ----
float angle = 0.0f;     // 绕 Y 轴的旋转角度（弧度），每帧递增
float cameraPos = 5.0f; // 相机沿 Z 轴的后退距离（值越大，相机越远）
uint32_t WIDTH = 800;   // 视口宽度（像素）
uint32_t HEIGHT = 600;  // 视口高度（像素）

Image *texture;

//
//
// ==========================================================================
//  transform() — 每帧执行一次，完成完整的 3D 顶点变换管线
// ==========================================================================
//
//  管线流程（7 步完成 3D 顶点从局部坐标到屏幕像素的变换）：
//  [局部坐标] :
//      -> [model]       -> 世界空间
//      -> [view]        -> 视图空间
//      -> [perspective] -> 裁剪空间
//      -> [/w]          -> NDC
//      -> [screen]      -> 屏幕像素
//
//  矩阵乘法顺序（列向量，从右往左依次应用）：
//    sp = perspectiveMatrix * viewMatrix * modelMatrix * pos
//
//
void transform() {
  // ---- 1. 更新动画参数 ----
  angle += 0.01f;
  cameraPos += 0.01f;

  // 1. 创建一个单位矩阵，然后再该矩阵上叠加旋转矩阵
  modelMatrix =
      math::rotate(math::mat4f(1.0f), angle, math::vec3f{0.0f, 1.0f, 0.0f});

  // 2. 相机位置： cameraModelMatrix 表示相机在世界空间中的位置和朝向——把它想成"如果相机是一个物体，它摆在世界中哪里"
  // cameraModelMatrix 做的事：从世界原点出发，沿 Z 轴正方向移动 cameraPos
  auto cameraModelMatrix =
      math::translate(math::mat4f(1.0f), math::vec3f{0.0f, 0.0f, cameraPos});
  // cameraModelMatrix：世界原点 → 相机位置。它描述"相机这个物体在世界中怎么摆"
  // viewMatrix：相机位置 → 世界原点。它描述"从相机眼里看，世界应该怎么反向移动"
  // 一个世界空间中的向量乘以 viewMatrix，结果就是该点在相机空间中的坐标。
  viewMatrix = math::inverse(cameraModelMatrix);

  // ---- 3. 顶点变换 ----
  // viewMatrix * modelMatrix * pos1  三角形在"相机眼中"的位置就确定了
  // 后续 perspectiveMatrix 再做透视投影，把三角形从"相机眼中"的位置，变换到"屏幕上"的位置
  auto sp1 = perspectiveMatrix * viewMatrix * modelMatrix * pos1;
  auto sp2 = perspectiveMatrix * viewMatrix * modelMatrix * pos2;
  auto sp3 = perspectiveMatrix * viewMatrix * modelMatrix * pos3;

  // ---- 5. 透视除法： 裁剪空间 -> NDC ----
  // 经过透视投影后，w 分量携带了深度信息（不再是 1）。
  // 将 (x, y, z, w) 各分量除以 w，得到标准化设备坐标 (NDC)。
  // NDC 范围：x in [-1, 1], y in [-1, 1], z in [-1, 1]
  sp1 /= sp1.w;
  sp2 /= sp2.w;
  sp3 /= sp3.w;

  // ---- 6. 屏幕映射： NDC -> 屏幕像素坐标 ----
  // screenMatrix 把 [-1, 1] 映射到 [0, WIDTH] x [0, HEIGHT]
  sp1 = screenMatrix * sp1;
  sp2 = screenMatrix * sp2;
  sp3 = screenMatrix * sp3;

  // ---- 7. 写入 2D 屏幕顶点 ----
  // 只取 x 和 y 作为像素位置（后续章节会用 z 做深度测试）
  p1.x = sp1.x;
  p1.y = sp1.y;
  p2.x = sp2.x;
  p2.y = sp2.y;
  p3.x = sp3.x;
  p3.y = sp3.y;
}

void render() {
  transform();

  sgl->clear();
  sgl->drawTriangle(p1, p2, p3);
}

void prepare() {
  // 加载纹理，这里没有使用，这里使用纯色
  texture = Image::createImage("assets/textures/goku.jpg");

  // 1. 设置三个顶点的属性（颜色和纹理坐标）
  p1.color = RGBA(255, 0, 0, 255); // 红色
  p1.uv = math::vec2f(0.0f, 0.0f);

  p2.color = RGBA(0, 255, 0, 255); // 绿色
  p2.uv = math::vec2f(1.0f, 1.0f);

  p3.color = RGBA(0, 0, 255, 255); // 蓝色
  p3.uv = math::vec2f(1.0f, 0.0f);

  // 2. 设置三个顶点的3D位置（齐次坐标）
  // 这些位置构成一个三角形，使用齐次坐标表示（w=1.0 表示这是一个点）
  pos1 = {-1.5f, 0.0f, 0.0f, 1.0f};
  pos2 = {1.5f, 0.0f, 0.0f, 1.0f};
  pos3 = {0.0f, 2.0f, 0.0f, 1.0f};

  // 3. 计算【透视投影矩阵】 —— 将视锥体内的顶点变换到裁剪空间
  // 
  // 完整矩阵（列主序）：
  //   | 1.299   0       0        0    |
  //   |   0    1.732    0        0    |
  //   |   0      0    -1.002   -0.200 |
  //   |   0      0      -1        0   |
  perspectiveMatrix = math::perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 100.0f);

  // 4. 创建【屏幕变换矩阵】: 将标准化设备坐标(NDC)转换为屏幕像素坐标
  // 矩阵形式（WIDTH=800, HEIGHT=600）：
  //   | 400   0    0   400 |   NDC x∈[-1,1] → 屏幕 x∈[0,800]
  //   |  0   300   0   300 |   NDC y∈[-1,1] → 屏幕 y∈[0,600]
  //   |  0    0   0.5  0.5 |   NDC z∈[-1,1] → 深度 z∈[0,1]
  //   |  0    0    0    1  |
  screenMatrix = math::screenMatrix<float>(WIDTH, HEIGHT);
}

int main(int argc, char *argv[]) {
  // 获取 Application 单例
  Application &app = Application::getInstance();

  // 初始化 GPU
  sgl->initSurface(app.getWidth(), app.getHeight());

  // 准备3D变换数据，创建变换矩阵
  prepare();

  auto mainWindow = MainWindow::create();

  mainWindow->on_close_requested([&app]() { app.quit(); });

  // 创建渲染定时器，约60fps(刷新率)
  slint::Timer renderTimer(
      std::chrono::milliseconds(16), [&mainWindow, &app]() {
        if (!app.isAlive())
          return;

        // 渲染一帧： 光栅化并将结果写入到GPU帧缓存区
        render();

        // 获取 GPU 帧缓存区使用权
        FrameBuffer *fb = sgl->getFrameBuffer();
        if (!fb) {
          return;
        }

        int width = fb->mWidth;
        int height = fb->mHeight;

        // 图像缓存区：将GPU渲染结果拷贝到这里，便于刷新到屏幕上
        slint::SharedPixelBuffer<slint::Rgba8Pixel> pixelBuffer(width, height);
        auto *dest = pixelBuffer.begin();

        // 逐像素拷贝：GPU帧缓存区 -> 图像缓存区
        for (int y = 0; y < height; ++y) {
          int srcY = height - 1 - y;
          for (int x = 0; x < width; ++x) {
            int srcPos = srcY * width + x;             // 计算 GPU 颜色缓冲中的源像素位置（已做 Y 轴翻转）
            RGBA &pixel = fb->mColorBuffer[srcPos];    // 读取 RGBA 颜色值
            int destPos = y * width + x;               // 计算 Slint 像素缓冲中的目标位置
            dest[destPos] = slint::Rgba8Pixel{pixel.mR, pixel.mG, pixel.mB, pixel.mA};   // 将 RGBA 颜色写入 Slint 像素缓冲
          }
        }

        // 刷新屏幕
        mainWindow->set_frame_buffer(slint::Image(pixelBuffer));
      });

  mainWindow->run();

  // 清理资源
  Image::destroyImage(texture);

  return 0;
}
